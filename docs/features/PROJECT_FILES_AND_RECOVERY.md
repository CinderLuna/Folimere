# Project lifecycle, storage, recovery and export

[Feature index](README.md). Sources: [file orchestration](../../src/desktop/MainWindowFiles.cpp), [ProjectStore](../../src/storage/ProjectStore.cpp), [SceneStore](../../src/storage/SceneStore.cpp), [Project](../../src/story/Project.cpp), [manuscript rendering](../../src/application/Manuscript.cpp), [startup](../../src/desktop/main.cpp).

## Create, open and copy — Implemented subset

Normal startup opens a separate [project launcher](../PROJECT_LAUNCHER.md) before constructing/showing the editor. It lists recent files plus a chosen folder's projects and offers New/Open, Locate/Remove, recovery and tutorial. New asks for name/location and creates a safe named project before opening. Explicit file arguments and --sample bypass selection. Recovery is a prominent explicit launcher choice; cancellation/errors return there without revealing a blank editor. Help → Welcome remains optional inside the editor. No account/network, file-association installer or template library is introduced. Earlier development data/settings have no compatibility guarantee.

File → New/Open/Open sample and window close consult dirty state: Save attempts saving, Discard allows transition, Cancel stays; failed save prevents the guarded transition. Opening validates into a temporary project and takes a cooperative file lock before replacing current records/documents. Errors leave existing writing available. Opening rebuilds the session then restores compatible per-file workspace preferences, ignoring stale scene/character/path IDs.

Rename project changes title, not file path. Save As writes a separate full project and moves the session to it after success; UUIDs remain the same. Ordinary project JSON is self-contained for implemented records; transferring required runtime dependencies and validating another machine/platform are separate. There is no dedicated project-duplicate/new-identity or archive/import workflow, author/pen-name/language/project-description settings, series workspace or portable attachment manager.

## Save and autosave — Implemented, recovery guarantee limited

| Step/condition | Contract |
| --- | --- |
| First Save / Save As | Pick `.folimere` destination; append extension when necessary. Cancel returns without saving. Legacy scene always requires a new destination. |
| Before writing | Synchronize open document HTML; validate all project records/references. Retain current dirty memory if any step fails. |
| Current-file overwrite | Compare current SHA-256 to expected digest. Missing/changed file refuses overwrite and directs Save As. |
| Existing Save As destination | Obtain destination lock; inspect its current digest and validate existing file, then use the same backup/write rules. Picker is responsible for normal overwrite confirmation. |
| Existing valid project | Read previous bytes, atomically write `.bak`, then atomically replace current JSON. Backup failure stops replacement. |
| Atomic writing | QSaveFile with direct-write fallback disabled; no direct-write fallback on failure. |
| Successful completion | Update path/digest/lock; clear project dirty and document modified flags; show Saved locally. |
| Failed completion | Show Save failed/status reason; retain editable in-memory content and dirty state; do not falsely claim a completed save. |
| Autosave | Single-shot 1.5s inactivity timer after changes, only after a file is chosen and not legacy. It uses the same save path. |

Separate recovery checkpoints run after 750ms of inactivity, including never-saved work. There is no continuous polling, separate background save worker, visible progress animation, timed rotating history or per-keystroke durable journal. An unresolved save failure remains explicit during further edits and recovery errors; Save As/details remain available. Counts/search/layout use separate event-driven/debounced timers, not persistence guarantees.

Cooperative QLockFile ownership blocks another cooperating session's open/save destination. There is no read-only fallback, collaborative merge or filesystem watcher. External changes are checked **when saving**, not immediately announced on disk modification. Digest checks do not eliminate a race with an arbitrary noncooperating writer between check and commit.

Atomic replacement and a tested previous-save copy are useful protection; they are not proof of power-loss safety, disk-failure recovery or recovery of the most recent uncheckpointed keystrokes. Save As remains the way to preserve competing versions separately.

## Format version 2

Serialized project/legacy/checkpoint input and output has a 128 MiB safety ceiling.
Oversized files are refused without replacing the session or disk data. Plain-text import
is limited to 32 MiB before decoding. These limits do not establish responsive operation
at those sizes; dirty memory remains available after an oversized save is refused.

UTF-8 readable JSON, `format: folimere-project`, numeric `version: 2`. All UUIDs serialize without braces. Array order is meaningful; unknown future versions are rejected without touching files.

| Record/key | Required current data |
| --- | --- |
| Root | `format`, `version`, `id`, `title`, `scenes`, `chapters`, `paths`, `characters`. |
| Scene | `id`, `title`, HTML `html`, plain `synopsis`, `notes`, `status`, `characters` UUID array. |
| Chapter | `id`, `title`. |
| Reading path | `id`, `title`, ordered `scenes` objects containing `scene` and `chapter` UUIDs. |
| Character | `id`, `name`, `aliases`, `pronouns`, `role`, `group`, `description`, `motivation`, `notes`. Optional profile content still serializes as strings, often empty. |

Project validation requires valid globally unique IDs, nonblank project/scene/chapter/path titles and character names, at least one chapter/path, valid scene status and references, unique scene cast/occurrences, contiguous chapter groups and acyclic union of route adjacency. Duplicate display names are allowed. Unsupported/malformed files are validated before any backup/overwrite attempt and never replaced as a repair shortcut.

This is not a formal external interchange schema with extension preservation. Unknown extra fields are not guaranteed to round-trip. There are no independent edge records, story-state variables, attachments, snapshots, trash, workspace or theme fields in the project format.

## Existing readers and backups

| Input/workflow | Behavior |
| --- | --- |
| `folimere-project` v1 | Load with empty character inventory/cast; successful save writes v2 with original previous bytes in `.bak`. Merely opening does not upgrade disk. |
| `folimere-scene` v1 | SceneStore validates; convert to one-scene project in memory. Save As required; original cannot be overwritten through this migration. |
| Current v2 | Load all records; old pre-v2 builds cannot open it. |
| Unsupported version or malformed content | Error, retain current session and original bytes. |
| Open recovery copy… | Select backup, validate and open as unsaved dirty project. Inspect using normal views and choose Save As. It does not automatically repair/replace the original. |

`.bak` is the immediately previous valid save, including before autosave overwrites. It is overwritten on the next successful replacement attempt; it is not named revisions, trash, backup rotation or a second-disk copy. A backup can be valid even if the final current-file commit fails. Startup offers inactive unsaved checkpoints independently of normal .bak recovery. There is no rotating retention policy, encrypted storage or durable last-keystroke guarantee.

For manual inspection: preserve a copy of the JSON/backup first; `paths[].scenes` determines a chosen route's order/chapter; resolve each UUID against `scenes` and `chapters`; scene `html` holds prose. Synopsis/notes/profiles are separate private fields. Use a compatible application for rich-text conversion; do not edit IDs/references casually. A full independent recovery utility or schema-validated repair tool is not shipped.

## Export — Implemented text/Markdown with preview

File → Export selected path… prompts Plain text (`.txt`) or Markdown (`.md`). Rendering synchronizes current documents, starts with project title, emits chapter headings on chapter changes, scene titles, then scene prose in exact selected-route order with blank-line separation. Text uses Qt plain-text conversion; Markdown uses Qt conversion plus generated heading levels 1/2/3 for project/chapter/scene. There is no extra semantic scene-break editor/export setting.

Other routes, unused scenes, synopsis, scene notes and all character profiles/cast metadata are excluded. Formatting fidelity is bounded by plain text/Qt Markdown conversion: rich colors, page layout and arbitrary HTML are not guaranteed. Markdown headings from user titles are not a dedicated escaping/validation pipeline.

QSaveFile writes UTF-8 and reports failure; direct fallback remains disabled. The app rejects the active project path, its `.bak`/`.lock`, and `.folimere` output names. A route/order/output preview flags Planned/empty scenes before export. UTF-8 plain-text import has a separate split/title/content preview. Export profiles, path comparison, printing/PDF/DOCX/EPUB and front/back matter remain absent. Export does not include all branches as a recoverable archive; copying project JSON serves a narrower handoff need.

## Evidence and acceptance

Automated `project_tests` cover round trips, backup/conflict protection, backup failure, newer-version rejection, malformed characters, v1 migration and character integrity. `storage_tests` cover legacy Unicode/rich-text and failed/malformed writes. `editor_tests` cover shared unsaved content, autosave/reopen, conflict-preserving Save As, legacy original preservation, character workflows and private-data export exclusion. Some tests exercise `saveTo`/rendering directly rather than native pickers.

The synthetic fixture probe measures one document and verifies both legacy and current storage, including a synthetic character/cast link. It does not prove whole-project scalability, physical power-loss behavior, recovery journals, IME or battery efficiency. Manual gates include permission/full-disk/disconnected-drive behavior, every save/discard/cancel path, same-file lock contention, export picker cancellation/overwrite, backup opening and cross-machine transfer.

Saves refuse to overwrite an existing malformed/unsupported backup,
leaving project and backup bytes intact and requiring Save As or separate user repair.
A valid backup-only recovery checkpoint is discoverable even if its primary is missing.
Empty recovery-directory preferences use the dedicated app-data default, never CWD.
Save/open locks and export protections resolve filesystem symlink/junction aliases;
true hard-link aliases remain outside this path-based identity model.

## Unsaved checkpoints and workspace state

Recovery uses a separate 750ms inactivity timer, full validated project snapshots and
per-session active-owner locks under AppLocalDataLocation/recovery. An explicit nonblank
`recovery/directory` setting can override it; tests use isolated paths. Active checkpoints
are excluded from review. Backup-only checkpoints are discoverable; prior-valid fallback
is labeled and uses the backup timestamp. Empty discovery requests never scan CWD.

Startup offers recovery prominently in the launcher; File → Recover unsaved edits opens
the same review. Open loads a dirty copy for inspection/Save As, never auto-repairs its
source. Unreadable data stays intact. Delete checkpoint confirms and excludes active owners.
Successful saves retain the latest completed session checkpoint, reusing a current copy;
accepted close/discard/project replacement removes only that session's checkpoint. Continuous
typing can postpone checkpoints. These are neither per-keystroke journals nor revision history.

Workspace preferences are separate versioned QSettings snapshots keyed by resolved file
path and checked against project UUID. Save/close/project switch records route, selection,
scene tabs/order/current tab, cursors/selections/scroll, split placement/sizes/active pane,
inspector state/tab/width, selected-route chapter collapse and Characters panel/profile tabs.
Reopen ignores deleted IDs and clamps cursors; invalid/unknown snapshots are ignored.
No prose/schema edit or content autosave results from restoring UI. Unsaved projects have
no cross-launch file key. Window geometry, graph viewport and navigation history are absent.

## Plain-text import

File → Import plain text accepts UTF-8, rejects decoding/read errors and leaves source
bytes untouched. Preview shows title, destination, scene list and literal content. Import
one scene or split on lines containing only `***` (surrounding whitespace allowed).
Whitespace-only sections are skipped, CRLF/CR normalize to LF, and prose indentation,
trailing spaces and blank lines remain intact. Blank title/empty content blocks confirmation.

Confirm validates a candidate before appending independent scenes after the selected scene
in the active route, using chapter/default insertion rules. Multiple scenes get numbered
titles. HTML-looking text stays literal; Cancel adds nothing. No Markdown/DOCX or encoding
autodetection is provided. Export's route/order/output preview is a separate workflow.
