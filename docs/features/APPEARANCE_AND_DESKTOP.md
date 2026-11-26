# Themes, workspace and native desktop behavior

[Feature index](README.md). Sources: [Theme](../../src/desktop/Theme.cpp), [appearance wiring](../../src/desktop/MainWindowAppearance.cpp), [UI](../../src/desktop/MainWindowUi.cpp), [header](../../src/desktop/WindowHeader.cpp), [Windows adapter](../../src/desktop/WindowsChrome.cpp), [fullscreen/session](../../src/desktop/MainWindow.cpp). Detailed native constraints: [titlebar plan](../TITLEBAR_PLAN.md).

## Theme and appearance — Implemented, platform validation incomplete

View → Theme chooses a built-in palette; View → Appearance independently chooses Light, Dark or Follow system. Default: Slate + Follow system. Each has semantic background/panel/chrome/text/muted/border/accent/selection/selected-text colors consumed by widgets, icons and graph.

| Theme | Light direction | Dark direction |
| --- | --- | --- |
| Olive | Ivory/neutral surfaces, olive accents | Neutral charcoal, pale olive accents |
| Forest | Ivory/neutral surfaces, forest accents | Neutral charcoal, soft green accents |
| Parchment | Warm ivory, brass/brown accents | Warm charcoal, pale brass accents |
| Slate | Cool pale gray, blue accents | Blue charcoal, pale blue accents |
| Aubergine | Pale lavender, violet accents | Deep plum, dusty lavender accents |
| Rosewood | Warm stone, rose accents | Brown/rose charcoal, muted rose accents |
| High Contrast | Pure white surfaces, black text, navy selection, solid borders | Pure black surfaces, white text, cyan selection, solid borders |

Application-wide QSettings keys `ui/theme` and `ui/appearance` store stable lowercase choices. Unknown theme falls back to Slate; unknown appearance to Follow system. Failed settings write reports that the choice only applies for the session. System changes are event-driven through Qt style hints and Windows setting change messages (`WM_THEMECHANGED`, `WM_SETTINGCHANGE`), not polled. When Windows High Contrast is enabled, Folimere automatically adapts to system contrast theme colors (`COLOR_WINDOW`, `COLOR_WINDOWTEXT`, `COLOR_HIGHLIGHT`, `COLOR_HOTLIGHT`), enforces visible borders on interactive controls, and renders thick focus indicators. High Contrast can also be chosen directly from the Theme menu. Themes are built-ins, not imported/executable community themes.

Theme changes do not rewrite scene HTML/project files. Default manuscript text follows palette text; explicitly colored text/highlight remains fixed. Toolbar color indicators retain last chosen color; neutral graphite/white book icon stays independent of theme. Source SVGs and Fluent icon attribution live under assets; operating-system executable icon/installer packaging is a separate release task.

Automated tests check prose and selection contrast for all fourteen light/dark palettes, saved choice reload, high-contrast borders and focus indicators, and unchanged document/file content. They do not certify every disabled/hover/focus color, native dialog, OS transition or assistive technology.

## Layout and workspace restoration

The desktop starts at 1440×1024 with minimum 960×650. Header contains book mark, menus, separator, project name, search with right-aligned Ctrl+K hint and caption controls where supported. Left navigator has persistent Write/Outline/Paths/Characters tabs. The manuscript modes share the self-explanatory route selector, without a redundant MANUSCRIPT heading; center owns two formatting rows and document views; right has continuous Scene/Notes/Proofing inspector and narrow edge handle.

Splitters resize panels. Collapsing inspector leaves an 18px handle; its disabled divider uses ordinary cursor instead of resize cursor. Inspector contents scroll at short heights. Explicit formatting overflow keeps clipped tools reachable. Standard QStatusBar resize grip has six theme-colored painted dots while keeping QSizeGrip's behavior/visibility. Status height is kept stable through label/content changes. These details need current human visual feedback.

Theme/appearance and per-file workspace snapshots are implemented cross-launch UI preferences. Active route/view, last scene/cursor/selection/scroll, tab order, panel widths, open profiles, split arrangement and inspector state restore on reopening. Graph viewport/layout, window geometry and color-tool choices are not restored. There is no navigator hide action, reset-layout command, complete focus mode, UI font-scale preference or preferences/settings dialog. F11 hides OS frame but does not implement a distinct writing focus mode.

## Windows header and controls — Implemented on audited Qt 6.9.3 only

Expanded client title area is enabled only for the Windows platform plugin when both compile-time and runtime Qt equal 6.9.3. Qt 6.8+ remains the general API target, but unaudited builds/runtimes and other platforms retain conventional window frames. Do not enable the custom backend for a new Qt version without a fresh backend audit.

| Interaction | Current contract | Evidence/boundary |
| --- | --- | --- |
| Drag unused header/project-title space | Native HTCAPTION handling; interactive menu/search controls remain client input. | Physical drag and multiple-monitor behavior manual. |
| Header double-click | Maximize/Restore Down using OS system command. | Native message regression exists. |
| Minimize, maximize/restore, close | App-rendered Windows glyph controls; system commands, with normal save guard on close. | Does not claim animation parity on every OS configuration. |
| Hover maximize | Native HTMAXBUTTON to support Snap Layouts. | Actual OS popup/hover and click cancellation remain manual. |
| Window edges/corners | DPI-aware hit testing/native resize frame. | Real physical edge resize, mixed-DPI moves and monitor transitions manual. |
| Search | Separate shortcut label reserves input space; clear button retained. | Popup/keyboard tests exist; screen-reader order pending. |

The app suppresses conflicting Qt helper controls rather than estimating their reserved geometry. macOS unified title/toolbar behavior is deliberately future work; Linux/macOS release/input/packaging checks have not established support parity. Window caption glyph font availability/fallback remains a deployment consideration.

## Fullscreen — Implemented

F11 or View → Full screen toggles; Escape exits. It remembers windowed geometry and normal/maximized state. On the audited Windows extended-header path, the native surface is hidden/destroyed/recreated with frameless fullscreen flags to remove Qt's stale caption helper; the QWidget/session/documents remain. Exit restores windowed flags and geometry/state. Caption widgets are hidden in fullscreen.

Tests exercise state restoration and check no owned Qt titlebar helper survives fullscreen on the native Windows test path. Manual checks still include dragging/resizing after exit, multiple monitors/DPI, task switching, OS minimize/restore animations and changes during maximized/fullscreen operation.

## Accessibility, language, privacy and release status

Windows Release, RelWithDebInfo and MinSizeRel application targets use the GUI subsystem,
so the executable does not create a console. Debug builds and diagnostic/test executables
retain console output. The developer inspector application follows the same configuration rule.

Automated QAccessible tests cover names/roles, label relationships, focus/selection,
proofing action states and tutorial controls. A real rename notification is observed.
Actual Narrator speech and native accessibility-bridge validation remain pending.

Native controls carry many accessible names and keyboard equivalents; graph can be bypassed using scene/path controls. There is no complete screen-reader/focus-order certification, graph accessibility tree audit, UI localization (`tr()`/translation catalog) rollout or qualified RTL/IME language matrix. Unicode storage tests do not substitute for composition tests. There is no explicit reduced-motion setting or certification of every native animation preference.

No application network service, required account, telemetry, updater, hosted sharing, remote AI or continuous rendering loop is implemented. Probe fixtures are synthetic; neither measured battery efficiency nor broad large-project performance is established. LGPL-3.0-or-later is applied and dependency notices are included. Governance, conduct/security/contribution policies, signed installers, file associations and supported-platform distribution policy remain release work.

## Evidence and acceptance

Editor tests: `themeTextContrast`, `independentThemesPersistWithoutChangingManuscript`, `fullscreenRestoresWindowStateAndHeaderSpace`, `titlebarControlsStayOutsideQtCaptionSlots`, `captionButtonsUseSystemCommandsAndFullscreenHasNoCaption`, `titlebarPolishKeepsShortcutSeparateFromQuery`, `titlebarDoubleClickAndWholeChapterRowToggle`, status/compact-layout tests. Offscreen tests skip some native-only checks; use the Windows run for those.

Manual acceptance: all six themes × Light/Dark/System, color defaults/custom colors, tool focus/hover/disabled states, caption/Snap/resize grip, narrow windows, physical tab docking, DPI/display changes and fullscreen restoration. Then keyboard-only and screen-reader workflows, declared IMEs and long writing sessions on battery. See [backlog](../BACKLOG.md) for sign-off boundaries.

Caption geometry: Windows caption buttons keep their 46px width but expand to the complete header height. The caption strip has no top/bottom/right inset, so minimize/maximize hover and Close's red hover fill reach the titlebar edges while glyphs stay centered. Native hit testing and system-command actions use the expanded widget bounds.

F11 is reserved before focused controls or owned popup shortcut handling can consume it. Each non-repeated unmodified press triggers the existing action once, closing owned menus/dropdowns/search popups first. Modal dialogs and unrelated windows are excluded. Regression checks cover repeated entry/exit with focus retained; native fullscreen surface recreation is unchanged.

Document-tab overflow buttons in both manuscript panes and character profiles use explicit semantic-color chevrons. Qt retains scrolling and enabled-state ownership; icons refresh on theme, style and geometry changes. See the [backlog](../BACKLOG.md) for remaining tour/F11/DPI/corner/help qualification.
