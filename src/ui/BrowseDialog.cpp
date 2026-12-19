#include "BrowseDialog.h"
#include "resource.h"
#include "../core/RegKey.h"

#include <commctrl.h>
#include <cwchar>

struct BrowseState {
    HKEY root;
    REGSAM wowFlags;
    std::wstring path;
};

static std::wstring ItemText(HWND tree, HTREEITEM item)
{
    wchar_t buf[300] = L"";
    TVITEMW it{};
    it.mask = TVIF_TEXT;
    it.hItem = item;
    it.pszText = buf;
    it.cchTextMax = 300;
    TreeView_GetItem(tree, &it);
    return buf;
}

static std::wstring ItemPath(HWND tree, HTREEITEM item)
{
    HTREEITEM parent = TreeView_GetParent(tree, item);
    if (!parent)
        return L"";
    std::wstring parentPath = ItemPath(tree, parent);
    if (parentPath.empty())
        return ItemText(tree, item);
    return parentPath + L"\\" + ItemText(tree, item);
}

static HTREEITEM InsertItem(HWND tree, HTREEITEM parent, std::wstring text, bool hasChildren)
{
    TVINSERTSTRUCTW ins{};
    ins.hParent = parent;
    ins.hInsertAfter = TVI_LAST;
    ins.item.mask = TVIF_TEXT | TVIF_CHILDREN;
    ins.item.pszText = &text[0];
    ins.item.cChildren = hasChildren;
    return TreeView_InsertItem(tree, &ins);
}

static bool HasSubkeys(HKEY parent, const std::wstring& name, REGSAM wowFlags)
{
    RegKey key;
    DWORD count = 0;
    if (key.Open(parent, name, KEY_READ | wowFlags) == ERROR_SUCCESS)
        RegQueryInfoKeyW(key.Get(), nullptr, nullptr, nullptr, &count, nullptr,
                         nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    return count > 0;
}

static void LoadChildren(HWND tree, HTREEITEM item, const BrowseState* state)
{
    if (TreeView_GetChild(tree, item))
        return;

    RegKey key;
    if (key.Open(state->root, ItemPath(tree, item), KEY_READ | state->wowFlags) != ERROR_SUCCESS)
        return;

    wchar_t name[256];
    DWORD len = 256;
    for (DWORD i = 0; RegEnumKeyExW(key.Get(), i, name, &len, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; i++) {
        InsertItem(tree, item, name, HasSubkeys(key.Get(), name, state->wowFlags));
        len = 256;
    }
}

static HTREEITEM FindChild(HWND tree, HTREEITEM parent, const std::wstring& name)
{
    HTREEITEM child = TreeView_GetChild(tree, parent);
    while (child && _wcsicmp(ItemText(tree, child).c_str(), name.c_str()) != 0)
        child = TreeView_GetNextSibling(tree, child);
    return child;
}

static void SelectPath(HWND tree, HTREEITEM item, std::wstring path, const BrowseState* state)
{
    LoadChildren(tree, item, state);
    TreeView_Expand(tree, item, TVE_EXPAND);

    while (!path.empty()) {
        size_t slash = path.find(L'\\');
        HTREEITEM child = FindChild(tree, item, path.substr(0, slash));
        if (!child)
            break;
        item = child;
        LoadChildren(tree, item, state);
        TreeView_Expand(tree, item, TVE_EXPAND);
        path = (slash == std::wstring::npos) ? L"" : path.substr(slash + 1);
    }
    TreeView_SelectItem(tree, item);
    TreeView_EnsureVisible(tree, item);
}

static INT_PTR CALLBACK BrowseDlgProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BrowseState* state = (BrowseState*)GetWindowLongPtrW(dlg, DWLP_USER);
    HWND tree = GetDlgItem(dlg, IDC_TREE);

    switch (msg) {
    case WM_INITDIALOG: {
        state = (BrowseState*)lParam;
        SetWindowLongPtrW(dlg, DWLP_USER, lParam);
        HTREEITEM rootItem = InsertItem(tree, TVI_ROOT, RootKeyName(state->root), true);
        SelectPath(tree, rootItem, state->path, state);
        return TRUE;
    }

    case WM_NOTIFY: {
        NMTREEVIEWW* tv = (NMTREEVIEWW*)lParam;
        if (tv->hdr.code == TVN_ITEMEXPANDINGW) {
            LoadChildren(tree, tv->itemNew.hItem, state);
        } else if (tv->hdr.code == TVN_SELCHANGEDW) {
            std::wstring full = JoinRegistryPath(state->root, ItemPath(tree, tv->itemNew.hItem));
            SetDlgItemTextW(dlg, IDC_BROWSE_PATH, full.c_str());
        }
        return FALSE;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
            state->path = ItemPath(tree, TreeView_GetSelection(tree));
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
            EndDialog(dlg, LOWORD(wParam));
        return TRUE;
    }
    return FALSE;
}

bool ShowBrowseDialog(HWND owner, HINSTANCE inst, HKEY root, REGSAM wowFlags, std::wstring& path)
{
    BrowseState state = { root, wowFlags, path };
    if (DialogBoxParamW(inst, MAKEINTRESOURCEW(IDD_BROWSE), owner, BrowseDlgProc, (LPARAM)&state) != IDOK)
        return false;
    path = state.path;
    return true;
}
