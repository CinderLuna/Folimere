# Native title-bar integration

Expanded Windows chrome requires the audited Qt 6.9.3 build/runtime. Other kits/platforms
keep the conventional frame. macOS remains deferred.

## Windows ownership

Qt ExpandedClientAreaHint/NoTitleBarBackgroundHint retain client-frame calculation,
including WM_NCCALCSIZE. Do not add a second frame calculator. CustomizeWindowHint without
Qt title/minimize/maximize/close hints disables Qt helper visuals; WindowHeader owns visible
caption widgets and layout clearance.

Caption buttons are 46 logical pixels wide, full header height, minimum 32px, with no
caption-strip inset. Installed Segoe Fluent Icons (fallback Segoe MDL2 Assets) supplies
E921 minimize, E922 maximize, E923 restore and E8BB close. No Microsoft font is redistributed.
Accessible names/tooltips track state; close hover is red.

WindowsChrome preserves native caption/system-menu/minimize/maximize/resize styles on the
parent HWND. WM_SYSCOMMAND requests delegate minimize/maximize/restore to DefWindowProc;
close follows Qt's save/discard guard. Windows settings determine animations.

WM_NCHITTEST uses per-DPI edges/corners, HTMAXBUTTON on the actual maximize widget,
HTCAPTION on unused header/title and HTCLIENT on menus/search/editor. Maximize press/
release/cancellation use one action path, avoiding Qt helper double dispatch. Native dragging
and double-click delegate to Windows, with Qt startSystemMove/double-click fallback.
Title right-click/Alt+Space use GetSystemMenu/TrackPopupMenuEx and state-dependent native
commands. Interactive controls retain their own context behavior.

The audited Qt helper starts a repeating transition timer even when unused. The adapter
subclasses only owned `_q_titlebar` HWNDs in the current process/GUI thread, cancels timer 1
on attach and after original show/timer handling, and preserves original procedures/teardown.
This exact-version mitigation has no polling; re-audit the backend before expanding support.

## Fullscreen and focus

Entry hides/destroys the native surface, removes expanded hints and adds FramelessWindowHint;
exit recreates the windowed surface. This disposes of Qt's blank caption helper. QWidget/
document/session ownership stays unchanged. Caption widgets hide; prior geometry or maximized
state restores, native styles refresh and foreground/focus restore. A queued follow-up must
not override a newer focus choice.

Unmodified F11 is reserved at ShortcutOverride for this window and owned popups, then fires
once per nonrepeat KeyPress. Close owned menus/dropdowns/completers before toggling; exclude
modals/other windows. Retain QAction's displayed shortcut without duplicate dispatch.
Physical extra-press reports remain open in [backlog](BACKLOG.md).

## Validation and platform boundaries

Native tests cover hit routing, system commands/menu, foreground/focus restoration,
helper disposal and timer rearming. Offscreen runs skip native checks. Physical animations,
all edges, shadows, Snap hover/Win+Z, taskbar bounds and mixed DPI need human verification;
HTMAXBUTTON alone does not prove Snap Layouts appears. See [validation](VALIDATION.md).

For macOS evaluate setUnifiedTitleAndToolBarOnMac(true) with documented limitations;
keep traffic lights left and system menus. Review Fusion/Segoe styling and test Cocoa,
Retina, native shortcuts/double-click preferences, fullscreen, VoiceOver and appearance.
Do not reuse Windows geometry/messages.

## Upstream references

- [Audited Qt v6.9.3 backend](https://github.com/qt/qtbase/blob/v6.9.3/src/plugins/platforms/windows/qwindowswindow.cpp)
- [Qt window flags](https://doc.qt.io/qt-6/qt.html#WindowType-enum)
- [Qt 6.9 QWindow](https://doc.qt.io/archives/qt-6.9/qwindow.html)
- [Microsoft glyphs](https://learn.microsoft.com/en-us/windows/apps/design/iconography/segoe-fluent-icons-font)
- [WM_SYSCOMMAND](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand)
- [Snap Layout hit testing](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-snap-layout-menu)
- [GetSystemMenu](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmenu)
- [TrackPopupMenuEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-trackpopupmenuex)
- [Qt macOS toolbar](https://doc.qt.io/qt-6/qmainwindow.html#unifiedTitleAndToolBarOnMac-prop)
