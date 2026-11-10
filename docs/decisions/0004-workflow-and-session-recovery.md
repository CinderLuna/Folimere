# 0004 — Authoring gaps, session state and checkpoint recovery

Status: implemented.

See [file/recovery contracts](../features/PROJECT_FILES_AND_RECOVERY.md), [replacement](../features/CHARACTERS_AND_SEARCH.md#literal-replacement) and [chapter management](../features/STRUCTURE_AND_PATHS.md#chapter-manager-transaction) for UI behavior.

The chapter/manuscript readers are read-only projections of current scene documents. Replacement has explicit literal scope and a mandatory invalidated-on-change preview; edits are grouped per document, not presented as a project-wide undo. Plain-text import validates a candidate before adding independent scenes; export previews the exact selected route and exclusions before writing.

Chapter management is explicitly project-wide. The ordered chapter list controls group reordering across all paths, with scene order retained inside groups. Removal rehomes occurrences rather than deleting prose. Candidate validation preserves finite-route/reference invariants and can reject a move/rehome.

Workspace snapshots belong to MainWindow/application preferences, keyed by source file and checked against project identity. They contain UI identifiers/positions rather than widget pointers or manuscript contents. Deleted IDs and incompatible snapshots are ignored; project JSON remains version 2.

Unsaved content is independent of workspace state and normal autosave. A 750ms single-shot inactivity timer snapshots complete validated project records to a separate recovery directory, including never-saved projects. This concrete persistence boundary justifies the new RecoveryStore module, which reuses ProjectStore atomic/digest/backup rules and owns no widgets. An active-owner lock prevents another window from offering a live checkpoint. On restart an inactive checkpoint opens as unsaved work, never automatically overwriting its source project; its previous valid backup can serve as fallback. Source copies remain until deliberately deleted.

Completed saves retain the latest session checkpoint until normal accepted close or project replacement. An up-to-date checkpoint is reused without another write; if none is current, successful save ensures one exists. Startup can therefore offer a checkpoint after an interruption even when autosave already completed. Normal accepted close/project replacement remove only the current session's checkpoint. Recovery failures retain dirty memory and report visibly. The debounce creates a loss window and can be postponed by continuous typing; this is not a durable per-keystroke journal or a proven power-loss guarantee. Checkpoints do not substitute for revisions, trash, backup rotation, read-only collaboration or independent copies.

The synthetic interruption fixture deliberately exits without close handlers/destructors in a child process. Tests exercise recovery and dead-owner lock handling without loading personal manuscripts or terminating user processes. No background polling, network calls, new runtime service or unsupported direct-write fallback is introduced.
