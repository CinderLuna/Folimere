# Editor, formatting and document views

[Feature index](README.md). Sources: [FormattingToolbar](../../src/desktop/FormattingToolbar.cpp), [ColorPalette](../../src/desktop/ColorPalette.cpp), [WriterPane](../../src/desktop/WriterPane.cpp), [pane docking](../../src/desktop/MainWindowDocking.cpp), [session](../../src/desktop/MainWindow.cpp).

## Writing and edit ownership — Implemented, language qualification partial

Write edits **one scene per tab** in a native QTextEdit. Each page shows chapter/reference breadcrumb, scene title and prose. Scene selection opens/reuses a tab in the active pane. Closing a tab deletes its view, not its scene or unsaved document. In-session documents remain available for saving and reopening; resetting/opening a project recreates the session. A blank project immediately has an editable first scene.

Selection, cursor movement, clipboard and context menu behavior come from Qt. HTML is the stored rich-text representation; prose is not a Markdown source editor or paginated typesetter. Open scene documents are authoritative for unsaved writing; records synchronize before save, export and duplication. Documents initialize with Georgia 14pt, margin 28 and a 145% paragraph-spacing stylesheet; the editor widget stylesheet uses Georgia 15pt. Body/H1/H2 apply their explicit preset sizes. Formatting tools modify manuscript formatting, not separate display-only preferences.

Text edits mark the project dirty, invalidate scene counts/search cache and use the same save path as other records. Readable Unicode round trips are tested; real composition, complex scripts, bidi interaction and platform clipboard fidelity remain unqualified. Rich paste is Qt behavior, without a dedicated paste-cleanup setting, attachment pipeline or guaranteed external-image portability. Local [Hunspell spelling proofing](PROOFING.md) is available. Typewriter scrolling, bookmarks, writing targets, grammar services, footnotes and supported table/image authoring controls remain unimplemented.

## Active-editor formatting contract

The two-row toolbar receives the active Write QTextEdit. Prose controls are disabled when there is no active scene editor; the inspector toggle remains available, including on Characters. The Edit menu reuses some of the same actions. Character-format tools affect selected characters; without a selection they normally set the insertion format. Block tools affect the cursor/selected paragraphs as described below. Switching scenes refreshes tool state without editing the document. Mixed selections are represented by the current cursor format, not a complete mixed-format inspector.

Formatting is persisted in scene HTML and participates in that scene's text undo history. Multiple views of the same scene share it. Structural story changes, route edits, inspector metadata and profile CRUD do **not** have a project undo stack. Native text fields retain local editing undo; the shared Edit-menu Undo routes to the focused supported text control before the manuscript.

## First toolbar row — Implemented

| Tool | Behavior and scope | Bounds/remaining contract |
| --- | --- | --- |
| Text style | Separate exclusive Body / H1 / H2 toolbar buttons, also available in the overflow Text style submenu. With a selection, applies 14pt / 22pt / 18pt only within the selected range. Without a selection, changes only the insertion format for subsequently typed text, like Bold/Italic; existing text and paragraph roles remain untouched. Fully targeted paragraphs also receive the corresponding block heading level; partial paragraph selections retain their paragraph role so surrounding text is not restyled. Retains the original cursor/selection; one grouped edit. Removes pixel-size and relative-size overrides so the chosen size actually renders. | Active style follows the cursor. Presets preserve bold, italic, color and links; weight is controlled independently by Bold. Empty paragraphs carry the chosen size into new typing without changing their block heading role. Fixed built-ins, not user-defined styles; Body is not a clear-all-formats action. |
| Font family | Installed-family QFontComboBox; merges family into selection/insertion format. | Font availability/substitution depends on machine; fonts are not embedded in projects. |
| Font size | Point-size spin box. | 6–96pt through this control; it changes prose formatting, not UI zoom. |
| Increase/decrease size | Increment/decrement size control by one point, subject to its range. | No separate text-scale preference. |
| Undo / Redo | Active manuscript document history, with availability state. | Same-scene views share history; history is in memory, not saved revisions. |

## Second toolbar row — Implemented

| Tool | Behavior and scope | Notes |
| --- | --- | --- |
| Bold | Toggle normal/bold weight. | Checkable; standard Qt Bold shortcut. |
| Italic | Toggle italic. | Checkable; standard Qt Italic shortcut. |
| Underline | Toggle underline. | Standard Qt Underline shortcut; not in Edit menu. |
| Strikethrough | Toggle strikeout. | No assigned shortcut. |
| Text color | Palette swatches, Default (follow theme), More options…. | Bottom bar under A shows last chosen tool color. Default removes explicit foreground using NoBrush, so palette text supplies the color. Explicit RGB remains fixed across themes. |
| Highlight | Palette swatches, No highlight, More options…. | Pen tip shows last chosen highlight; No highlight applies transparent background. |
| Bulleted list | Create a disc list; invoking on matching list removes list membership for affected blocks. | Uses QTextList and scene undo. Not a custom bullet-style picker. |
| Numbered list | Same operation with decimal numbering. | Multi-block indentation retains shared-list numbering; arbitrary numbering/restart controls absent. |
| Decrease/increase indentation | Block indentation or list nesting on affected paragraphs. | Ordinary paragraphs clamp to 0–8; lists to 1–8. Grouped edit; not a draggable ruler. |
| Align left / center / right / justify | Exclusive paragraph-alignment actions. | Does not supply page margins, print layout or export profiles. |
| Line spacing | 100%, 115%, 145%, 150%, 200% proportional paragraph line height. | Menu labels 1, 1.15, 1.45, 1.5, 2 lines; no custom spacing dialog. |
| Clear formatting | Remove affected list membership, reset selected character/current insertion and paragraph formats in one edit block. | Retains text; does not clear synopsis, cast, status or private notes. One undo restores the covered formatting. |
| All formatting tools | Explicit overflow menu retains access at narrow widths. Includes Choose font… and Text style submenu plus shared formatting actions. | Font dialog can set additional QFont attributes. No separate subscript/superscript buttons, case conversion, borders, ruler or table tools. |

## Color palette details

Both palettes have ten columns of textless swatch buttons, common colors followed by broader neutrals/hues/tints/shades. Accessible labels/tooltips name colors or show hex values. Checked/focus indication and keyboard navigation are provided. Custom choice uses QColorDialog; cancel applies nothing. Selection restores editor focus before applying the new format to avoid a stale insertion color overriding it.

The tool remembers its **last chosen** color for this window, independently of the current caret's color. These choices are not saved as project metadata or cross-launch preferences. Text color starts at Default; highlight starts at pale yellow. Theme refresh changes icon outline/default indicator, without rewriting manuscript formatting. A colored paragraph does not automatically become theme-aware until Default is applied to that text.

## Tabs and split docking

**Ctrl+W** / View → Keyboard navigation → Close current document tab closes the active
pane's current scene or Characters document tab without deleting its data. Closing the
final tab keeps the window open; reopening a scene restores its in-memory writing/undo.

| Interaction | Result | Saved state |
| --- | --- | --- |
| Open an already-open scene | Select its existing tab in that pane. | Scene UUID unchanged. |
| Close/reorder tabs | Close only the view; reorder only the tab strip. | Per-file workspace snapshot; story order unchanged. |
| View → Toggle split editor / Ctrl+Backslash | Show/hide second pane; opening initially views selected scene in second pane and collapses inspector for space. Restores inspector when appropriate. | UI workspace state, no prose save caused by splitting. |
| Drag tab beyond strip to editor edge | Themed preview; left/right creates horizontal split, top/bottom vertical split. A sole tab creates a second view of its document. | Two panes maximum. |
| Drop in another pane center/tab region | Move existing page/editor/cursor; if destination already shows that scene, reuse its view and close duplicate. | No prose or route mutation. |
| Move/close last tab of a split pane | Collapse empty split; promote surviving pages to primary when necessary. | Event-driven normalization. |
| Cancel or invalid/foreign/stale drop | No transfer or story change. | Serialized MIME does not authorize a cross-window move. |

Per-view cursor/scroll state exists while views live. Same-scene views share one document/layout/undo; wrapping width uses the narrowest visible view, so independent widths are not supported. Different scenes can wrap independently. The persistent Characters panel can dock as one document tab; individual profile forms are not cloned. No floating windows, cross-project transfers or more than two panes exist. Per-file workspace snapshots restore tab/pane/cursor state. Native physical drag initiation remains a manual gate even where synthetic drops pass.

## Counts — Partial relative to proposal

The status bar shows selected-scene words, selected-path words and route name. Inspector shows scene words and position within chapter; Outline shows per-scene words. Counts use whitespace-separated tokens from plain prose, exclude metadata/notes/profiles, and count each occurrence once along the selected nonrepeating path. A 250ms debounce updates invalidated scene counts. There is no chapter-total or unique-project-total display, language-aware tokenizer, target progress or session history.

## Reading — Implemented read-only

View → Read chapter… and Read manuscript… open read-only dialogs using current unsaved prose with scene/chapter headings. Empty chapters can be opened via their tree row. Continuous multi-scene editing remains absent; see [file/workspace contracts](PROJECT_FILES_AND_RECOVERY.md).

## Evidence and acceptance

Relevant `editor_tests` cases: `formattingToolbarAndStableStatusHeight`, `compactLayoutCollapseAndNotesShareContent`, `formattingRoundTripsAndClearsInOneUndoStep`, `colorPalettesApplySwatchesAndTintOnlyTheirIconIndicators`, the three document-docking cases, `sharedEditingAutosaveAndReopen`, `closingTabDoesNotDeleteScene`. `storage_tests::richTextRoundTrip` covers stored text/formatting. These cover representative formats, not every tool/selection combination.

Manual acceptance: exercise each row with selected text and insertion cursor, multiple paragraphs, mixed formats and both panes; undo/redo; save/reopen and export; verify palette keyboard access; test rich/plain paste and IME in declared languages. Inspect narrow-window overflow and physical docking. Track missing behaviors in [backlog](../BACKLOG.md).

## Editor zoom and inspector control

The status bar has Zoom out, a percentage/reset button, and Zoom in. View → Editor zoom provides the same commands. Ctrl+Plus or Ctrl+Equals zooms in, Ctrl+Minus zooms out, Ctrl+0 resets, and Ctrl+mouse wheel zooms over manuscript text. Range: 50–200%, in 10% steps. The preference applies across scene tabs and both split views and survives relaunch. It changes point-sized text layout without changing HTML or undo history; pixel-sized text and images keep native pixel dimensions. The Paths graph has its own independent zoom.

The far-right button in the top formatting row collapses/expands the right inspector. It remains usable on a Characters document. The existing edge handle and View command share its state. User toggles use a short width transition; repeated clicks reverse direction. Focus shortcuts and workspace/split restoration remain immediate.

Manual feedback: check toolbar placement at normal/narrow widths; try zoom by buttons, keyboard and Ctrl+wheel; reset to 100%; open the same scene in both split panes and confirm matching text size. Toggle the inspector in both directions and during motion, then check its retained width, collapsed arrow cursor, and restoration after reopening the project. Appearance and comfort on mixed-DPI screens remain manual checks.

The status-bar percentage/reset button reserves a fixed width sized for `200%` using the current UI font. Moving between two- and three-digit zoom levels does not shift neighboring status controls. Theme/font application recalculates this reservation, independently of the current percentage.
