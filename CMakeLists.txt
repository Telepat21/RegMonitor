cmake_minimum_required(VERSION 3.16)
project(RegMonitor VERSION 1.0 LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "RegMonitor працює лише у Windows (використовує WinAPI реєстру).")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(regcore STATIC
    src/core/ChangeEvent.cpp
    src/core/RegKey.cpp
    src/core/RegValue.cpp
    src/core/Snapshot.cpp
    src/core/DiffEngine.cpp
    src/core/RegistryWatcher.cpp
    src/log/Logger.cpp
)
target_include_directories(regcore PUBLIC src)
target_compile_definitions(regcore PUBLIC
    UNICODE _UNICODE NOMINMAX
    _WIN32_WINNT=0x0601 WINVER=0x0601)
target_link_libraries(regcore PUBLIC advapi32)

if(MSVC)
    target_compile_options(regcore PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/W4>")
else()
    target_compile_options(regcore PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra>")
endif()

add_executable(RegMonitor WIN32
    src/main.cpp
    src/ui/MainWindow.cpp
    src/ui/BrowseDialog.cpp
    src/ui/app.rc
)
target_include_directories(RegMonitor PRIVATE src/ui)
target_link_libraries(RegMonitor PRIVATE regcore comctl32 comdlg32 user32 gdi32)

if(MSVC)
    target_link_options(RegMonitor PRIVATE /MANIFEST:NO)
else()
    target_link_options(RegMonitor PRIVATE -municode -static)
endif()
