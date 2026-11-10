# 0002 — Local project workspace and explicit reading paths

Status: implemented.

Explicit finite paths keep shared-scene identity consistent across Write, Outline, Paths and export.

## Model

A project owns stable scene and chapter records. Each named reading path is an explicit finite sequence of scene occurrences with path-specific chapter membership. Scene content and metadata are shared by identity. A scene appears at most once in a path, chapter groups remain contiguous, and the union of path edges must be acyclic.

For this milestone, graph connections are **derived from consecutive occurrences in the saved paths**. The model does not store a separate independent graph. This prevents graph/path divergence while the initial route-authoring workflow is established. Free connection authoring will require a later design and schema decision.

Creating an alternate path copies the selected route and inserts a new scene after the anchor, rejoining the next existing scene. Authors can remove a scene from that route without deleting its content or affecting other routes. An unused scene can be added back from Scene → Add existing scene to path. Independent prose uses Duplicate scene; opening another tab does not duplicate content.

## Persistence and compatibility

Current `folimere-project` version 2 stores scenes, chapters, paths and characters as readable JSON. The old `folimere-scene` format remains readable through an in-memory conversion. The application refuses to overwrite that original during migration; Save As creates the project file.

QSaveFile with direct-write fallback disabled preserves atomic replacement behavior. Before overwriting, the application checks an expected SHA-256 content digest and validates the existing format, then writes one previous-save backup. QLockFile prevents cooperating simultaneous opens. Digest checking does not eliminate races with arbitrary writers between the check and commit and is not a sync/conflict-merge system.

## UI and ownership

MainWindow owns the session. Its implementation is separated into UI construction, session/navigation, structural actions, and file actions. WriterPane owns editor tabs, while the session owns a lazily created QTextDocument for each opened scene. Multiple views of one scene share the same document and undo history.

QTextDocument has one text layout. All views of the same document receive one explicit wrapping width: the narrowest visible view. This avoids hidden editors leaving a document wrapped at an obsolete split-pane width. Different scenes can wrap independently. Truly independent wrapping for two views of the same scene would need a different document/view strategy.

The graph is rebuilt on structural/view changes, counts on debounced edits, and saving after 1.5 seconds of inactivity in a located project. No repeating application polling timer or continuous rendering loop is introduced.

## Boundaries

Permanent scene deletion has an impact confirmation, but project trash is not implemented. Recovery opens a previous-save backup as an unsaved project. Independent debounced checkpoints cover completed unsaved snapshots; pending keystrokes are not journaled. Export is selected-path text or Markdown, not DOCX/typesetting. Native UI implementation follows the selected visual family; it is not a pixel-identical reproduction of generated images.
