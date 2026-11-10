# Qt Widget Inspector

A self-contained Qt 6.8+ / C++17 developer component, independent of Folimere. Copy this entire directory into another Qt Widgets project, or build its demo on its own. It uses Qt Widgets only; there is no service, network connection, injection, or polling timer.

The inspector runs inside the application being inspected. The standalone demo demonstrates the tool; it does not attach to other running processes. Qt Quick/QML, native OS chrome, and platform-native file dialogs are outside its scope.

## Use

The flat bar floats inside the active application's window. Drag its six-dot handle to move it. Each application window or Qt modal dialog gets its own child bar when activated, avoiding a separate tool window being blocked behind a modal dialog.

- **Select / F8:** toggle inspection. Hover outlines a widget. Left click copies its report to the system clipboard. Selection remains enabled for further clicks. Inspection consumes mouse clicks, double clicks, wheel events, and context menus over application widgets, so they do not activate those controls. Toolbar buttons remain usable.
- **Parent:** select the selected widget's parent and copy its report. Repeat to reach containers, layouts' owner widgets, or the application window.
- **Copy:** copy the selected widget's current report again.
- **Escape:** stop inspecting and restore the widgets' previous mouse-tracking settings. Application shortcuts otherwise continue to work.
- **Hide:** hide the bar and stop inspecting. **Ctrl+Alt+F12** shows/hides it again. These shortcuts apply inside this application only.

The clipboard report contains class, objectName, full widget ancestry, a `findChild` hint for named widgets, parent/global logical geometry, minimum/maximum/preferred size, size policy, font, layout type/margins/spacing/direct item index, screen geometry, Qt version, and application name. List/tree view clicks also capture zero-based model row ancestry and column; tab-bar clicks capture the tab index. Item coordinates describe the moment of capture and can change after reordering.

Editor contents, input values, item display contents, tooltips, arbitrary dynamic properties, screenshots, project files, and source files are not collected. Object names and application names are included. Reports go only to your clipboard; paste one into your conversation together with the requested change. Unnamed widgets use class/sibling positions in the path. A named locator is a search hint: names may be duplicated, so verify its ancestry. There is no automatic C++ source-line mapping.

## Integrate in another project

Use the same Qt kit and compiler ABI as the host application:

```cmake
option(MYAPP_DEVTOOLS "Enable widget inspector" OFF)
if(MYAPP_DEVTOOLS)
  add_subdirectory(tools/qt-widget-inspector)
  target_link_libraries(my_app PRIVATE QtWidgetInspector::Inspector)
  target_compile_definitions(my_app PRIVATE MYAPP_DEVTOOLS)
endif()
```

After constructing `QApplication`, before showing/executing your first window:

```cpp
#ifdef MYAPP_DEVTOOLS
#include "Inspector.h"
#endif

// Inside main(), after QApplication app(argc, argv):
#ifdef MYAPP_DEVTOOLS
qtinspector::Inspector::install();
#endif
```

`install()` is idempotent and returns a controller owned by QApplication. Call it on the GUI thread. Widget references are guarded by QPointer, so closing a window or deleting a selected widget invalidates that selection. The tool does not modify story records, object names, application stylesheets, or files. It adds its own overlay children and temporarily enables mouse tracking only during selection.

## Build independently

```powershell
cmake -S tools/qt-widget-inspector -B build/inspector-standalone -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=F:/Apps/Qt/6.9.3/mingw_64 `
  -DCMAKE_CXX_COMPILER=F:/Apps/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build/inspector-standalone
ctest --test-dir build/inspector-standalone --output-on-failure
```

Put the matching Qt/compiler binaries on PATH to run the demo, or deploy it with `windeployqt`. The usual Qt platform plugin must be available.

## Folimere integration

Configure Folimere with `-DFOLIMERE_DEVTOOLS=ON`. This produces `folimere_inspect.exe` (bar enabled automatically), the normal `folimere.exe` (bar enabled only with `--devtools` or environment `FOLIMERE_DEVTOOLS=1`), and `qt_widget_inspector_demo.exe`. The build option defaults to OFF. The normal project argument and `--sample` can be combined with `--devtools`. Closing the launcher still exits normally.

## Manual feedback

1. Launch the developer build: expect a small flat bar near the bottom of the launcher. Drag the six dots; it must stay inside the window.
2. Enable Select and hover/click New project. Expect an outline and a clipboard report naming `launcherNew`, without opening its dialog.
3. Press Escape, then click New project normally. Expect the creation dialog and a usable inspector bar inside it. Cancel still works after leaving selection.
4. Inspect a project row. Expect the viewport's widget path and a model row path. Press Parent to identify the owning tree. Row contents must not appear in the clipboard report.
5. Hide and reopen the bar with Ctrl+Alt+F12. Inspect the editor, menus, split panes, fullscreen, and your usual display scale. Native title-bar controls and OS file pickers are not QWidget targets. Large system scaling or very small dialogs may leave insufficient room for the full bar.

Automated tests cover report contents, input exclusion, click suppression, clipboard copying, parent navigation, mouse-tracking restoration, destroyed selections, modal dialogs, visibility shortcuts, and model row identification. Physical drag comfort, mixed-DPI behavior, and platform-specific native chrome remain manual checks.

## License

This Folimere-authored tool is licensed under GPL-3.0-or-later. Preserve the included LICENSE when distributing the standalone source.
