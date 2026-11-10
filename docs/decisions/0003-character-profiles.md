# 0003 — Project-wide characters and explicit scene cast

Status: implemented.

The first character milestone provides profiles and explicit scene links for novel and branching-story projects. Relationships, arc graphs, automatic name detection, portraits, and route-dependent profile overrides remain future work.

## Records and compatibility

Project owns Character value records: stable UUID, required name, optional aliases, pronouns, role, group, description, motivation, and private notes. Scene owns an ordered, unique list of character UUIDs. Names need not be unique; identity is independent of renaming. A linked scene has the same cast on every reading path that uses it. Route-specific developments belong in scene prose/notes, not competing versions of the profile.

Project validation rejects null/duplicate/colliding character identities, blank names, missing references, and repeated cast entries. Removing a character removes its scene links without editing prose. Removing a scene retains its characters. Appearance lists derive from scene links and reading paths; they are not stored separately. Duplicating a scene copies its explicit cast.

Project JSON version 2 adds a required characters array and required character-UUID arrays on scenes. Version 1 loads with an empty character inventory/cast and is upgraded on a successful save. Existing digest checks and previous-save backup preserve the original version-1 bytes in `.bak`. Old applications reject version 2 instead of silently discarding the new records. Legacy single-scene migration still requires Save As. Invalid or unsupported files are never overwritten; loading validates into a temporary project before replacing session records.

## UI ownership

The navigator provides Write/Outline/Paths/Characters tabs. Characters opens its persistent panel in a writing pane. Characters has a local name/alias/role/group filter and openable profile tabs. Profiles have optional text fields and a path-filtered scene-appearance list; Link scenes provides an explicit checkable selection with cancel. The Scene inspector provides a checkable cast list and profile activation.

MainWindowCharacters owns orchestration, CRUD and scene-link mutations. CharacterEditor owns form controls, a working value, and lightweight appearance metadata; it never owns manuscript documents or storage. Edits immediately update the session, use the existing dirty/save/autosave path, and are excluded from manuscript export. Only the scene QTextDocuments have manuscript undo history; profile text controls retain their normal local editing undo. Character deletion is confirmed and has no project-level undo/trash.

Profile tabs can be reordered/closed inside a Characters panel that occupies a document tab in a WriterPane. Opening Characters keeps the formatting toolbar, scene inspector, scene tabs and split layout available; prose formatting is disabled while the panel is active. The Characters panel can move between panes or split away when another document remains in its source pane. A sole Characters panel cannot create a duplicate split view. Closing its document tab hides the window-owned panel without discarding its profile tabs; project replacement clears those profiles. Individual profile tabs remain inside that panel. Switching sections retains open scene/profile tabs and the selected manuscript route. Opening an appearance switches to Write and opens that scene as a reference when it is outside the active route; it does not switch the route or modify exported membership. Inspector visibility is retained when moving between sections.

Project search includes current profile fields and distinguishes character and scene targets by identity/type. Pure search remains bounded, literal and Unicode-aware; character notes remain private project content even though they can be searched locally. No background polling or network access is introduced.
