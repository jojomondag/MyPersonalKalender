# My Personal Kalender

A personal weekly calendar application built with C++17 and Qt6 Widgets.

![Dark themed weekly calendar with real-time tracking](https://img.shields.io/badge/Qt-6.8.3-green?logo=qt) ![C++17](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus) ![Windows](https://img.shields.io/badge/Platform-Windows-lightgrey?logo=windows)

![My Personal Kalender](Marketing/StartPage%201.0.png)

## Features

- **Live Banner** — Displays the current week number, day, time (with AM/PM), and month/year at the top
- **Weekly Grid View** — 7-day layout (Monday–Sunday) with hourly time labels from 00:00 to 23:00
- **Red Time Indicator** — A horizontal red line with a dot that tracks the current time in real-time, positioned on the correct day column
- **Week Navigation** — Arrow buttons in the calendar header to browse previous/next weeks; click the banner time to snap back to the current week
- **Month Boundary** — A red dashed vertical line appears between days when a week spans two months
- **Recurring Activities** — Right-click the calendar to add, edit, or delete weekly activities with custom colors, stored as JSON
- **Dark Theme** — Modern dark UI with a gradient banner and accent colors

## Building

### Prerequisites

- **Visual Studio 2022/2024** with C++ Desktop workload
- **Qt 6.x** (Widgets, Core, Gui modules)
- **CMake 3.16+**
- **Ninja** (optional, recommended)

### Build Steps

**Option 1 — Using the build script (Windows):**

```cmd
build.bat
```

**Option 2 — Manual CMake:**

```bash
mkdir build && cd build
cmake .. -G Ninja \
  -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

Then deploy Qt DLLs:

```bash
windeployqt build/MyPersonalKalender.exe
```

### Run

```
build\MyPersonalKalender.exe
```

## Usage

| Action | How |
|---|---|
| Navigate weeks | Click `<` / `>` arrows in the calendar header |
| Jump to today | Click the day/time text in the banner |
| Add activity | Right-click on the calendar grid |
| Edit activity | Right-click on an existing activity |
| Delete activity | Right-click on an existing activity and select delete |

Activities are saved automatically to `activities.json` next to the executable.

## Project Structure

```
MyPersonalKalender/
├── CMakeLists.txt
├── build.bat
├── include/
│   ├── mainwindow.h
│   ├── weekview.h
│   ├── activity.h
│   └── activitydialog.h
├── src/
│   ├── main.cpp
│   ├── mainwindow.cpp
│   ├── weekview.cpp
│   ├── activity.cpp
│   └── activitydialog.cpp
└── resources/
    └── resources.qrc
```

## License

Personal project.
