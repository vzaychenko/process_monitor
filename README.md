# Process Monitor (WinAPI, C++23, Unicode)

A compact Windows desktop tool that shows a non-flickering list of active processes and a smooth, live GDI+ RAM usage
graph (last 60 seconds).  
You can terminate a selected process via a button or context menu. The app logs all user actions and errors to a Unicode
log file.

## The project FS structure

```
process-monitor/
├─ .clang-format
├─ CMakeLists.txt
├─ README.md
├─ res/
│  ├─ app_manifest.xml
│  ├─ process_manager.ico
│  ├─ resource.rc
├─ src/
│  ├─ AppWindow.hpp
│  ├─ AppWindow.cpp
│  ├─ ErrorUtil.hpp
│  ├─ ErrorUtil.cpp
│  ├─ Logger.hpp
│  ├─ Logger.cpp
│  ├─ MemoryGraph.hpp
│  ├─ MemoryGraph.cpp
│  ├─ ProcessEnumerator.hpp
│  ├─ ProcessEnumerator.cpp
│  ├─ Resource.h
│  ├─ main.cpp
```

## Features

- **Process table** (PID, Name, Executable path, Working Set memory, Threads, Start time).
- **Smooth updates every second** without flicker:
    - ListView with `LVS_EX_DOUBLEBUFFER` and redraw suppression, preserves top item and selection.
    - Separate threads for **process enumeration** and **memory graph** updates.
- **Memory graph (GDI+)**:
    - Shows the **sum of processes Working Set** as a **ratio of total physical RAM**.
    - Non-flickering double-buffered rendering.
- **Terminate process** via **button** and **context menu**.

## Reguriments

- Windows 10/11 32/64
- CMake v.4.0 or higher
- Visual Studio 2022 (v143) or newer

## Build (CMake + Visual Studio)

> Tested with Visual Studio 2022 under Windows 11 x64 Pro.

```bash
git clone https://github.com/vzaychenko/process_monitor.git
cd process_monitor
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```