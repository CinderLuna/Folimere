# Menus, shortcuts and action surfaces

[Feature index](README.md). Source: [MainWindow](../../src/desktop/MainWindow.cpp), [UI wiring](../../src/desktop/MainWindowUi.cpp), [structural actions](../../src/desktop/MainWindowActions.cpp), [file actions](../../src/desktop/MainWindowFiles.cpp), [appearance menus](../../src/desktop/MainWindowAppearance.cpp), [formatting](../../src/desktop/FormattingToolbar.cpp).

All rows below are connected unless marked otherwise. A dash means no application-assigned shortcut. Labels omit mnemonic ampersands. Qt **standard keys** resolve through the runtime/platform: verify the actual menu label before promising an OS-specific binding. Fixed keys are literal assignments in source. Menus operate on the session's selected scene/path, which can differ from a hidden manuscript tab when Characters is open.

## File

| Action | Shortcut assignment | Behavior and cancellation/error |
| --- | --- | --- |
| New project | Qt New (normally Ctrl+N on Windows) | Save/Discard/Cancel guard when dirty; creates one chapter, one scene and Main manuscript in memory, without choosing a file yet. |
| Open… | Qt Open (normally Ctrl+O) | File picker, dirty guard, cooperative lock and complete validation before replacing the session. Failure keeps the current project. |
| Open sample project | — | Dirty guard; replaces the session with synthetic Last Train North, alternate route and sample characters. Does not overwrite a file. |
| Save | Qt Save (normally Ctrl+S) | Chooses a path for unsaved/imported legacy work; otherwise saves current project. Visible status on failure; dirty content retained. |
| Save As… | Qt SaveAs (normally Ctrl+Shift+S) | Chooses a destination and makes it the active project file after success. This is an independent file copy, not a new project identity. |
| Open recovery copy… | — | Choose a `.bak`; validate, then open as dirty unsaved work so a separate destination can be chosen. Separate inactive-checkpoint review is also offered at startup. |
| Recover unsaved edits… | — | Review inactive local checkpoints, open as a dirty copy, or explicitly delete a checkpoint. Also offered at startup after interruption. |
| Import plain text… | — | UTF-8 source picker, title/scene-break/content preview, transactional creation of independent scenes. |
| Export selected path… | — | Choose Plain text/Markdown and destination; writes only the selected route; reports success/failure. Route/order/exclusion/output preview precedes the destination picker. |
| Exit | Qt Quit (platform binding) | Save/Discard/Cancel guard; window close uses the same rule. Cancel or failed save prevents closing. |

See [file contracts](PROJECT_FILES_AND_RECOVERY.md) for backup, conflict and destination rules.

## Edit

| Action | Shortcut assignment | Target |
| --- | --- | --- |
| Undo | Qt Undo (normally Ctrl+Z) | Focused text field, otherwise active Write document. Manuscript views share document history. Not a project-structure undo stack. |
| Redo | Qt Redo (runtime/platform binding) | Focused field/scene history. Enabled when redo is available. |
| Find… | Qt Find (normally Ctrl+F) | Switches to Write and prompts for literal text in the selected scene; searches forward, retries from start, reports no match. It does not search/replace character fields. |
| Replace… | Fixed Ctrl+H | Literal scene/path/project preview with case/whole-word options; replace one selected match or all; one undo step per affected scene. |
| Bold | Qt Bold (normally Ctrl+B) | Checkable action, same object as toolbar Bold. |
| Italic | Qt Italic (normally Ctrl+I) | Checkable action, same object as toolbar Italic. |

Underline has a Qt Underline shortcut (normally Ctrl+U) in the formatting toolbar, **not an Edit menu entry**. There are no application menu entries for Cut/Copy/Paste/Select all; editable Qt controls provide their native clipboard/selection behavior and context menus. Edit → Replace… / Ctrl+H offers previewed literal scene/path/project replacement. No custom context menu registry or shortcut settings dialog exists. Native text shortcuts stay with the focused field; Bold/Italic/Underline outside manuscript cannot modify hidden manuscript formatting. Physical input-method checks remain pending.

## View

| Action/submenu | Shortcut | Effect |
| --- | --- | --- |
| Full screen | Fixed F11; fixed Escape exits | Checkable; remembers normal/maximized state for restoration. Escape does nothing here when not fullscreen. |
| Write / Outline / Paths | — | Select Manuscript and requested view. |
| Characters | — | Select character library/profile workspace; retain manuscript tabs and selected route. |
| Read chapter… / Read manuscript… | — | Read-only current-content dialogs, scoped to selected chapter or full selected path. |
| Toggle split editor | Fixed Ctrl+Backslash | Show/hide second manuscript pane, switch to Write, manage inspector space. |
| Toggle inspector | — | Collapse/restore the Scene/Notes content via the same method as its edge handle. The inspector remains available with Characters. |
| Theme | — | Six exclusive choices: Olive, Forest, Parchment, Slate, Aubergine, Rosewood. |
| Appearance | — | Exclusive Follow system / Light / Dark; independent of Theme. |

## Project

| Action | Shortcut | Effect |
| --- | --- | --- |
| Rename project… | — | Nonblank title prompt; updates header and saved project title. |
| Add chapter… | — | Nonblank title prompt; adds shared chapter identity, initially possibly empty. |
| Rename chapter… | — | Uses the selected scene's chapter in the current path; returns if none. A selected empty chapter row is supported. |
| Add character | — | Immediately creates New character, opens its profile and selects the name field. No creation dialog/cancel stage. |
| Manage chapters… | — | Staged Add/Rename/Up/Down/Remove; explicit all-path chapter group ordering; removal rehomes scenes; Apply or Cancel. |

## Scene

| Action | Shortcut | Effect and guard |
| --- | --- | --- |
| Add scene… | Fixed Ctrl+Shift+N | Title prompt; insert after selection or into selected chapter; open new scene. Cancel/blank does nothing. |
| Duplicate scene | — | Synchronize prose; copy content/metadata/cast to a new UUID, title `(copy)`, insert after selected scene. Independent prose thereafter. |
| Delete scene… | — | Confirm affected-path count and permanent removal; remove scene and every path occurrence. No trash/structural undo. |
| Remove from selected path… | — | Confirm; preserve scene prose, cast and other routes. Validation failure reports a message. |
| Add existing scene to path… | — | Picker of scenes absent from route, title plus short UUID; insert after selection or at end; validate. Explain when no candidates exist. |
| Move up / Move down | Fixed Alt+Up / Alt+Down in navigator/Outline | Move one position within chapter on selected path only; reject bounds, cross-chapter moves and cyclic union order. Not active in text/combo controls. |
| Create alternate path… | — | Dialog with Path name and New scene. Copy route, insert one new scene after anchor, rejoin next shared scene. Blank/invalid anchor reports failure. |
| Rename reading path… | — | Nonblank title prompt; keeps identities/content. |

Project → Manage chapters… provides explicit all-path chapter reorder/removal with scene rehoming. No path delete, scene split/merge or arbitrary connection commands exist.

## Help

| Action | Behavior |
| --- | --- |
| Getting started… | Qt HelpContents (F1 on Windows); modeless offline guide to writing, structure, shared scenes, docking and export. |
| Keyboard shortcuts… | Searchable reference populated from current action/QShortcut bindings and Qt-native clipboard sequences. |
| Saving and recovery… | Offline autosave/checkpoint/backup guidance, failure handling and recovery limits. |
| Welcome… | Optional in-editor introduction with New/Open/Tutorial/Continue choices. Ordinary startup now uses the separate project launcher, including recovery. |
| Open / resume tutorial… | Opens a separate UUID-named synthetic practice file, preserving current-project Save/Discard/Cancel handling. |
| Guided tutorial | Resumes the 11-step Cinderluna spotlight tour, with Back/Next/Try it/Close. Controls remain interactive and modals pause the overlay. |
| Tutorial checklist | Reopens seven self-marked tasks for the practice project; if not in tutorial, opens/resumes it first. |
| Start a fresh tutorial… | Confirms, creates a new practice file and empty checklist; retains previous practice file and handles unsaved current work. |
| About Folimere… | App/Qt build/runtime version, ABI/platform, exercised kit boundary and embedded Fluent MIT notice. LGPL-3.0-or-later application notice and full License tab; binary release qualification remains pending. |

Help is available offline. No update/issue submission or shortcut-customization UI is provided. Recent projects belong to the launcher. Tutorial progress is outside manuscript files. See [manual acceptance](../VALIDATION.md#physical-acceptance).

## Additional View navigation and docking

View → Keyboard navigation: Focus manuscript navigator (Ctrl+Shift+L), Focus writing (Ctrl+Shift+E; reveals scene-end caret), Focus scene inspector (Ctrl+Shift+I; selects Title and scrolls inspector to top), Choose reading path (Ctrl+Shift+R), Focus other editor pane (Ctrl+Shift+P), Next/Previous document tab (Ctrl+Tab / Ctrl+Shift+Tab), Show Write/Outline/Paths/Characters (Ctrl+1/2/3/4).

Close current document tab (**Ctrl+W**) closes the selected tab in the active writing
pane through the same operation as its close button. Scene records, unsaved document
contents and text undo remain available on reopening. Closing a split pane's last tab
normalizes the split; closing the final document leaves the application open and focuses
the navigator. Closing the Characters document hides its retained panel/profile tabs.
The command is disabled in Outline/Paths or with no document and does not act through a modal dialog.

View → Dock active document: Split left/right/above/below and Move to other pane. These use the same two-pane transfer rules as dragging. Move requires an existing second pane. Document-tab cycling is disabled in Outline/Paths. Navigator arrows retain tree focus while previewing scenes; Enter on a scene explicitly focuses writing. Outline Enter also opens writing. [Validation](../VALIDATION.md) define focus/scope and pending physical checks.

## Toolbar menus and non-menu controls

| Surface | Complete current entries/actions |
| --- | --- |
| Text style picker | Body text / Heading 1 / Heading 2; formatted popup previews. |
| Text color | Default (follow theme), common/neutral/saturated/tint/shade swatch grid, More options… color dialog. |
| Highlight color | Broad swatch grid, No highlight, More options… color dialog. |
| Line spacing | 1 / 1.15 / 1.45 / 1.5 / 2 lines. |
| All formatting tools | Choose font…; Text style submenu with all three styles; shared non-widget actions from both formatting rows, including nested color/spacing menus. |
| Manuscript navigator | Persistent Write/Outline/Paths/Characters tabs; reading-path selector; chapter-row expand/collapse; scene selection; Add scene; Chapter. |
| Outline | Add scene; Move up; Move down; Open in Write; double-click scene to Write; single selection to inspector. |
| Paths | Create alternate path; Rename path; Zoom out (0.8×); Zoom in (1.25×); Fit; pan; select/double-click nodes. |
| Inspector | Scene/Notes tabs; fields; cast checkboxes/profile activation; narrow collapse/restore handle. |
| Characters | Local filter; Add character; profile select/reorder/close; editable fields; reading-path appearance filter; scene activation; Link scenes…; Delete character…. |
| Header | Neutral book icon; menus; separator/project title; search; native-system minimize/maximize/restore/close controls on audited Windows runtime. |
| Status bar | Save/failure text and path tooltip; selected-scene/path counts and route name; bottom-right resize grip. |

**New connected workflows:** View → Read chapter… / Read manuscript…; Project → Manage chapters…; Edit → Replace… (Ctrl+H); File → Import plain text… / Recover unsaved edits…. See [file/workspace contracts](PROJECT_FILES_AND_RECOVERY.md), [replacement](CHARACTERS_AND_SEARCH.md#literal-replacement) and [chapters](STRUCTURE_AND_PATHS.md#chapter-manager-transaction).

## Additional keyboard behavior and evidence

Ctrl+K focuses/selects project search. Search popup uses Up/Down/Enter. Color swatches use Left/Right/Up/Down/Home/End and Enter/Space. Qt tree controls provide native keyboard selection and chapter expansion; inspector cast/profile lists support activation. Full application keyboard reachability, menu scope while editing auxiliary fields, and screen-reader announcements remain manual gates.

Source evidence establishes the action registry; existing editor tests cover shared formatting actions, search activation, fullscreen, titlebar commands, chapter interaction, docking and character workflows. They do not physically invoke every menu item or every dialog branch. Use [acceptance checks](../VALIDATION.md#physical-acceptance) before signing off the entire registry.
