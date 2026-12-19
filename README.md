# RegMonitor — монітор стану реєстру Windows

Курсовий проєкт з дисципліни «Системне програмне забезпечення».
Тема: «Розробити програму для моніторингу стану обраного реєстру».

Мова: C++17. Інтерфейс: чистий Win32 API (без MFC і Qt).

## Можливості

- вибір кореневого розділу (HKCR, HKCU, HKLM, HKU, HKCC) і шляху ключа, вручну або через діалог з деревом ключів;
- моніторинг лише самого ключа або разом з усіма підключами;
- 32- чи 64-бітне представлення реєстру (`KEY_WOW64_32KEY` / `KEY_WOW64_64KEY`);
- типи змін, які програма розпізнає:
  - додано або видалено ключ;
  - додано, змінено або видалено значення;
  - змінено тип значення;
- для кожної зміни показано старе й нове значення, з розбором типів REG_SZ, REG_EXPAND_SZ, REG_MULTI_SZ, REG_DWORD, REG_QWORD і REG_BINARY;
- кольорова таблиця подій; подвійний клік відкриває подробиці;
- журнал у CSV поруч з exe (`RegMonitor_log.csv`) і експорт таблиці в CSV;
- налаштування зберігаються в `HKCU\Software\RegMonitor`;
- гарячі клавіші: F5 запускає моніторинг, Shift+F5 зупиняє, Ctrl+S експортує.

## Структура проєкту

```
CMakeLists.txt
src/
  core/                      ядро (не залежить від інтерфейсу)
    RegKey.*                 RAII-обгортка HKEY, розбір шляхів, тексти помилок
    RegValue.*               значення реєстру та його текстове подання
    Snapshot.*               знімок ключа (рекурсивне дерево KeyNode)
    DiffEngine.*             порівняння двох знімків → список ChangeEvent
    RegistryWatcher.*        робочий потік: RegNotifyChangeKeyValue + знімки
    ChangeEvent.*            структура події
  log/Logger.*               запис CSV (UTF-8, WinAPI CreateFile/WriteFile)
  ui/                        інтерфейс Win32
    MainWindow.*             головне вікно, віртуальний ListView
    BrowseDialog.*           діалог вибору ключа (TreeView, ліниве завантаження)
    app.rc, resource.h       меню, діалог, версія
    app.manifest             візуальні стилі, DPI, asInvoker
  main.cpp                   wWinMain
```

## Принцип роботи

1. Ключ відкривається з правом `KEY_READ` (воно містить і `KEY_NOTIFY`).
2. Робочий потік підписується на зміни через `RegNotifyChangeKeyValue`. Підписка асинхронна, через подію (event), з фільтром `REG_NOTIFY_CHANGE_NAME | REG_NOTIFY_CHANGE_LAST_SET`. Після підписки потік робить знімок ключа.
3. Потік чекає функцією `WaitForMultipleObjects` на одну з двох подій: «реєстр змінився» або «зупинитися».
4. Коли реєстр змінюється, потік чекає 200 мс (debounce), поновлює підписку (вона одноразова), робить новий знімок і порівнює його з попереднім. Знайдені зміни передаються в інтерфейс.
5. Інтерфейс отримує зміни через потокобезпечну чергу: на одну пачку подій надсилається одне `PostMessage(WM_APP_EVENTS)`.

Оптимізація: якщо `LastWriteTime` ключа (з `RegQueryInfoKey`) не змінився, його значення не перечитуються, а копіюються з попереднього знімка.

Обмеження: `RegNotifyChangeKeyValue` не повідомляє, *що саме* змінилося і *який процес* це зробив. Саме тому програма порівнює знімки. Щоб визначити процес, потрібен ETW або драйвер (як у Process Monitor). Також кілька змін за час debounce об'єднуються в одну різницю.

## Збирання

Потрібні Windows 10 або 11 і Visual Studio 2022 з компонентом «Desktop development with C++». CMake входить до складу VS.

**Варіант 1 — Visual Studio:**
1. File → Open → Folder… і вибрати папку проєкту (VS сам розпізнає `CMakeLists.txt`).
2. Вибрати конфігурацію `x64-Release`.
3. Build → Build All.
4. Запускати `RegMonitor.exe`.

**Варіант 2 — командний рядок** (Developer Command Prompt for VS 2022):
```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\RegMonitor.exe
```

**Варіант 3 — MinGW-w64 (MSYS2):**
```bat
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
