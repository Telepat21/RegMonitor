#include "DiffEngine.h"

static std::wstring TypedString(const RegValue& v)
{
    return RegTypeToString(v.type) + L": " + v.ToString();
}

static std::wstring TreeSummary(const KeyNode& node)
{
    if (!node.complete)
        return L"(вміст не зчитано)";
    size_t keys = 0, values = 0;
    CountTree(node, keys, values);
    return L"підключів: " + std::to_wstring(keys - 1) +
           L", значень: " + std::to_wstring(values);
}

static void DiffValues(const KeyNode& o, const KeyNode& n, const std::wstring& path,
                       std::vector<ChangeEvent>& out)
{
    for (const auto& [name, oldVal] : o.values) {
        std::wstring shown = DisplayValueName(name);
        auto it = n.values.find(name);
        if (it == n.values.end())
            out.push_back(MakeEvent(ChangeType::ValueRemoved, path, shown,
                                    TypedString(oldVal), L""));
        else if (it->second.type != oldVal.type)
            out.push_back(MakeEvent(ChangeType::TypeChanged, path, shown,
                                    TypedString(oldVal), TypedString(it->second)));
        else if (it->second.data != oldVal.data)
            out.push_back(MakeEvent(ChangeType::ValueModified, path, shown,
                                    oldVal.ToString(), it->second.ToString()));
    }
    for (const auto& [name, newVal] : n.values) {
        if (o.values.count(name) == 0)
            out.push_back(MakeEvent(ChangeType::ValueAdded, path,
                                    DisplayValueName(name), L"", TypedString(newVal)));
    }
}

static void DiffNodes(const KeyNode& o, const KeyNode& n, const std::wstring& path,
                      std::vector<ChangeEvent>& out)
{
    if (!o.complete || !n.complete)
        return;

    DiffValues(o, n, path, out);

    for (const auto& [name, oldChild] : o.subkeys) {
        std::wstring childPath = path + L"\\" + name;
        auto it = n.subkeys.find(name);
        if (it == n.subkeys.end())
            out.push_back(MakeEvent(ChangeType::KeyRemoved, childPath, L"",
                                    TreeSummary(oldChild), L""));
        else
            DiffNodes(oldChild, it->second, childPath, out);
    }
    for (const auto& [name, newChild] : n.subkeys) {
        if (o.subkeys.count(name) == 0)
            out.push_back(MakeEvent(ChangeType::KeyAdded, path + L"\\" + name, L"",
                                    L"", TreeSummary(newChild)));
    }
}

void CountTree(const KeyNode& node, size_t& keys, size_t& values)
{
    keys++;
    values += node.values.size();
    for (const auto& [name, child] : node.subkeys)
        CountTree(child, keys, values);
}

std::vector<ChangeEvent> DiffSnapshots(const KeyNode& oldRoot,
                                       const KeyNode& newRoot,
                                       const std::wstring& rootPath)
{
    std::vector<ChangeEvent> out;
    DiffNodes(oldRoot, newRoot, rootPath, out);
    return out;
}
