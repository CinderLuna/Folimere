# Folimere architecture

C++17 / Qt Widgets desktop application. [Features](features/README.md) describe behavior;
[decisions](README.md) preserve rationale; [backlog](BACKLOG.md) tracks open work.

## Ownership and dependencies

`desktop → application services → storage → story`

Story records use Qt Core value types, never widgets/engine pointers. Storage does not
read UI state. Application text rendering may use Qt Gui without desktop dependencies.

| Boundary | Owner |
| --- | --- |
| Domain | `story/Project.*`, `Scene.h`, `Character.h`: UUIDs, finite paths, validation, chapters and cast. |
| Persistence | `storage/ProjectStore.*`: schema/digest/backup/atomic write; `SceneStore.*`: legacy reader/baseline; `RecoveryStore.*`: checkpoints/discovery. |
| Pure services | `application/Editing.*`, `Manuscript.*`, `Search.*`, `ProjectLibrary.*`, `Proofing.*`: import/matching, output, search, library/identity/create and spelling. |
| Session | `MainWindow.*`: project, lazy scene documents, active route/selection/counts/navigation. `MainWindowFiles.cpp`: locks/files; `MainWindowSession.cpp`: workspace/recovery. |
| Orchestration | `MainWindowUi.cpp`, `MainWindowActions.cpp`, `MainWindowEditing.cpp`, `MainWindowCharacters.cpp`, `MainWindowDocking.cpp`: controls, structural dialogs, readers/replace/import/export, cast/profiles and pane placement. |
| Views | `WriterPane.*`: pages/cursors/dragging; `ManuscriptEditor.*`: native editing/selection paint/zoom; `CharacterEditor.*`: profile controls and appearance metadata; `PathsView.*`: derived graph. |
| Appearance/navigation | `Theme.*`, `MainWindowAppearance.cpp`, `MainWindowSearch.cpp`, `WindowHeader.*`, `WindowsChrome.cpp`. |
| Help | `MainWindowHelp.cpp`, `MainWindowKeyboard.cpp`, `MainWindowTour.cpp`, `TutorialCoach.*`. |

## Story, documents and panes

UTF-8 `folimere-project` version 2 owns scenes, chapters, characters and named ordered
paths. Occurrences reference scene/chapter UUIDs. A scene appears at most once per path,
chapter groups stay contiguous, and the union of consecutive path edges is acyclic.
Edges are derived, not independent records. Iterative topological validation avoids
stack exhaustion. Unused scenes remain records; independent prose requires duplication.

MainWindow owns one lazy QTextDocument per opened scene. Views share contents, layout
and undo. Synchronize HTML before save/duplicate/export; serialized records are not a live
prose API. One document has one wrapping width: the narrowest visible view, restored when
splitting ends. Different scenes wrap independently. Metadata/structure have no project undo.

The persistent Characters panel occupies one WriterPane tab. Moving it never clones forms;
closing hides it under the window with profiles retained. Project replacement clears it.
Profile changes use normal dirty/save handling; profiles/cast stay out of manuscript output.

Docking requires guarded internal QMimeData, valid source ownership and the same window;
a matching serialized MIME/UUID is insufficient. Moving preserves page/cursor/document/undo.
Duplicate views merge; a sole scene tab can create a shared split view. Empty panes normalize
on events. At most two panes; no floating/cross-project transfers. A sole Characters panel
cannot create a duplicate split.

## Persistence and identity

ProjectLibrary resolves existing files or existing-parent aliases; Windows comparison is
case-insensitive. Open/save locks, recents and export guards use the same identity. Symlink/
junction aliases are covered; distinct hard links are not compared through native file IDs.

Save synchronizes/validates records, checks expected SHA-256, validates existing primary/
backup, atomically copies previous bytes to `.bak`, then replaces primary with QSaveFile.
Direct-write fallback is disabled. Malformed/unsupported backups block replacement and
remain untouched. Failed saves retain dirty memory and visible Save As/error actions;
recovery errors must not hide unresolved save failure. QLockFile coordinates cooperating
sessions; arbitrary external writers can race check/commit. One backup is not history or
power-loss protection.

`storage/FileLimits.h` bounds reads before parsing, including files growing during read.
Project/legacy/checkpoint JSON is limited to 128 MiB; plain-text import to 32 MiB.
Save enforces the same serialized ceiling before touching backups or the destination.
These are resource-safety ceilings, not a measured performance envelope.

Existing v1 projects currently load without characters; legacy single-scene conversion
requires Save As and cannot overwrite its original. Readers are not compatibility promises:
unreleased formats/settings may change. Unsupported files always remain untouched.

Workspace snapshots are versioned QSettings data keyed by file identity and checked against
project UUID. Store IDs/positions, never pointers/prose; ignore stale IDs. MainWindow tracks
collapsed chapter IDs per route across rebuilds; selected-route collapse also persists.
Window geometry/graph viewport are outside workspace restoration.

Checkpoints are separate complete projects with active-session locks. Discovery excludes
active owners, includes backup-only checkpoints under the logical primary lock and never
scans CWD for empty input. Blank settings use app-data recovery. Review opens dirty copies;
originals are never automatically replaced. Successful saves retain a current checkpoint;
accepted close/discard/project switch clears only that session's checkpoint. Debouncing
leaves a loss window, especially during continuous typing.

## Scheduling

| Work | Trigger |
| --- | --- |
| Autosave | Single-shot 1.5s inactivity for located nonlegacy projects. |
| Recovery | Independent single-shot 750ms inactivity, including never-saved work. |
| Counts | 250ms debounce; affected scenes only, whitespace tokenization. |
| Search | 180ms debounce, lazy closed-scene cache; unsaved documents authoritative; clear on project switch. |
| Layout | Coalesced zero-delay response to focus/resize/split, no periodic reflow. |
| Proofing | 650ms typing debounce, IME deferral; explicit cancellable manuscript review. |
| Inspector | User-requested 180ms reversible width animation; focus/restoration immediate; reflow after completion. |

Serialization, cold search and graph rebuilding remain synchronous; measure large projects.
No continuous rendering/polling loop. See [validation](VALIDATION.md).

## Formatting, display and chrome

FormattingToolbar targets a guarded active Write editor. Refresh blocks signals and never
edits prose. Body/H1/H2 change size without forcing bold; no selection changes insertion
format only. Selected size changes clear conflicting pixel/relative overrides while preserving
other attributes. Formats save in HTML; last tool colors are window state. ColorPalette owns
accessible swatches; UiIcons supplies licensed theme-aware SVGs and tab-overflow chevrons.

EditorZoom uses a document-owned paint device with logical DPI and matching viewport,
changing glyph/layout scale without HTML/format/undo edits. Rebind the document paint device
after replacing viewport. Persist `ui/editorZoom` (50–200%); explicit pixel text/images stay
pixel-sized. Rounded selection is paint-only, falling back to native geometry for bidi,
nested frames/tables, complex selections and endpoint paragraphs over 4096 characters.

Theme/appearance do not rewrite prose. [Theme/search contracts](THEMES_AND_SEARCH.md) define
semantic roles and cache ownership. Metadata labels render literal plain text. Title elision
uses actual allocated width; default Untitled novel uses filename for display without changing
metadata. Search-result clearing must preserve Qt textChanged observers and a newer query.
[Windows chrome](TITLEBAR_PLAN.md) owns native adapter constraints and fullscreen behavior.

## Proofing, startup and help

Window-owned ProofingController's sleeping worker exclusively owns Hunspell. Only immutable
snapshots cross threads. Generation/project/language/text checks reject stale results. Join/
destroy the controller before documents. Diagnostics/Ignore once are transient ExtraSelections,
not HTML/dirty/undo. Project language/words and optional scene override save with records;
personal words/live preference use settings. Reset retains document baselines; vocabulary
candidate validation prevents unsavable projects. See [proofing](features/PROOFING.md).

ProjectLauncher owns selection UI; ProjectLibrary owns metadata-only bounded discovery,
recents and safe create. A hidden candidate MainWindow loads the request; show only on
success, otherwise return to selection. Recovery/tutorial are explicit choices.

Tutorials are independent synthetic UUID-named files, validated/locked/saved normally.
Reset retains old copies; resume checks identity. Progress is settings UI state. TutorialCoach
uses guarded real controls, event-driven spotlight and mascot bubble; modals pause it.
Focused text controls retain native shortcuts; modals isolate background commands. Save
failure status does not create repeated modal autosave errors.

`tools/qt-widget-inspector` is independent. Default-off FOLIMERE_DEVTOOLS links developer
targets only. Its application-owned controller holds guarded widget references and copies
layout metadata excluding prose/field values. See [integration guide](../tools/qt-widget-inspector/README.md).
