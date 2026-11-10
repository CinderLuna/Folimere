# Structure, inspector, Outline and reading paths

[Feature index](README.md). Sources: [Project rules](../../src/story/Project.cpp), [actions](../../src/desktop/MainWindowActions.cpp), [session/navigation](../../src/desktop/MainWindow.cpp), [UI wiring](../../src/desktop/MainWindowUi.cpp), [PathsView](../../src/desktop/PathsView.cpp).

## Identity and scope

A project owns scenes, chapters, named paths and characters by stable UUID. A scene owns prose/title/synopsis/notes/status/cast. A path is an ordered sequence of scene/chapter UUID pairs. Scene prose/metadata/cast are shared across paths; chapter assignment and order belong to the occurrence in the selected path. Duplicate creates independent scene identity; opening another tab does not.

Persisted changes use project dirty/save/autosave handling. Navigation, selected mode/path, collapsed chapters, panes and tab order restore from per-file application workspace preferences, not project JSON. Graph viewport remains session-only. No structural undo, trash or named checkpoint exists.

## Navigator and chapter operations — Implemented current scope

Manuscript/Characters switches library section. Manuscript offers Write/Outline/Paths plus the route dropdown. Chapter tree follows chapter-group order in the selected route and inserts empty chapters relative to project chapter order. Clicking a full chapter row selects and toggles it; native tree keyboard expansion remains. Chapter rows use semibold labels and larger chevrons with a full-row click target; scenes use compact, consistently indented rows. Rounded selection backgrounds have a theme accent edge, hover is quieter, and keyboard focus has a separate outline. Long titles elide with full-title tooltips. Rebuilds preserve collapsed chapter IDs per reading path within the current window; reopening restores the selected path’s saved collapsed state. Scene selection opens in Write; in Outline/Paths it selects for metadata/graph context.

| Operation | Entry and outcome | Guard/limit |
| --- | --- | --- |
| Add chapter | Project menu or Chapter footer; title prompt, shared chapter record. | Cancel/blank rejected; Manage chapters provides staged add/rename/reorder/removal across all paths. Parts/acts and tree drag reorder remain absent. |
| Rename chapter | Project menu; uses inspector's selected-scene chapter. | Selected empty chapter rows are supported; otherwise uses selected-scene chapter. Manage chapters can rename any chapter. |
| Add scene | Scene menu, navigator footer or Outline header; title prompt. | After selected scene, or end of selected chapter when its row is selected; otherwise uses route insertion defaults. Selecting an empty chapter and creating its first scene needs explicit boundary validation testing. |
| Rename scene | Scene inspector Title field. | Nonblank edits update record/tab/title; blank is restored on editing completion. No dedicated Rename scene menu. |
| Move scene | Scene menu Alt+Up/Down, Outline buttons. | Within same chapter on current route only; rejects boundaries and any union-of-paths cycle. No scene drag reorder. |
| Change chapter | Scene inspector Chapter dropdown. | Removes occurrence and appends within target chapter (or route end), then validates candidate; failure leaves project intact and reports a message. |
| Duplicate | Scene menu. | Includes current unsaved prose, synopsis, notes, status and cast; new UUID/title `(copy)` after anchor; future edits independent. |
| Delete | Scene menu confirmation states affected path count. | Removes scene, tabs/documents and every occurrence. Characters stay. Permanent, no structural undo/trash. |

## Scene and Notes inspector — Implemented

| Control | Meaning and editing behavior |
| --- | --- |
| Title | Required nonblank scene title; saved with scene. |
| Synopsis | Plain-text planning summary; saved separately, shown in Outline and searchable, excluded from manuscript output. |
| Status | Fixed Planned / Draft / Revised choices; shared across routes; text labels carry meaning. No custom status/tag system. |
| Chapter | Selected path's occurrence assignment; unavailable for a reference scene outside that path. |
| Position in chapter | Read-only `n of total`; reference label for out-of-path scene. Not a chapter word total. |
| Word count | Scene prose count; excludes notes and synopsis. |
| Membership text | Names/count of all paths using scene; explains shared edits. |
| Characters in this scene | Check/uncheck UUID links; activate entry to profile. Project-wide cast, not a per-path override. |
| Scene notes | Private plain text saved with scene, searchable and excluded from export. |
| Scene / Notes tabs | Reparent the same notes control into the Notes page; retain one buffer/change connection. |
| Edge handle | Collapse/restore content, retaining narrow handle; save last width in session. Collapsed splitter disables resize interaction. |

Metadata scrolls at shorter heights. The scene inspector remains available while Characters is open. Inspector fields are disabled without a selected scene. Project-wide notes, tags, viewpoint, location, story time and custom fields are absent.

## Outline — Implemented within current fields

An uneditable, single-selection chapter-grouped tree table shows Scene, Synopsis, Status and Words. Column widths/stretch and word wrapping support inspection. Select a scene to inspect metadata, double-click or use Open in Write to edit. Add scene/Move up/Move down use the same operations as menus. Count updates refresh the visible Outline.

There is no direct cell editing, sorting/filtering UI, multiselect/batch edits, card board, arbitrary drag ordering or timeline. Chapter reassignment and deletion live in the shared inspector/menu, not dedicated table tools. Structural operations are selected-route operations; shared content remains shared.

## Reading paths — Implemented finite-route subset

| Operation | Behavior | Remaining scope |
| --- | --- | --- |
| Select path | Dropdown rebuilds navigator/inspector/visible view/counts. Retains selected scene if present; otherwise chooses first occurrence or none. Existing tabs can remain explicit references. | Selection restores from compatible per-file workspace preferences. |
| Create alternate path | Menu/Paths button; prompt for route name and new scene. Copy selected route, insert one new scene after included anchor, then rejoin next shared scene; activate new path/Paths view. | Not a general graph-edge editor. To replace an original scene, explicitly remove its occurrence afterward. |
| Rename path | Scene menu or Paths footer. | Nonblank title; no path delete, description/notes or path comparison. |
| Include existing scene | Picker excludes scenes already in route; insert after selection or at end using chapter defaults. | Shared identity; validate before commit. Does not invent independent content. |
| Remove from path | Confirmation; delete just this occurrence. | Preserves scene, cast, unused material and other paths. Empty paths allowed. |
| Read/export route | Export follows exact saved occurrence order. | Read chapter / Read manuscript provides current-prose read-only dialogs; export has an order/output preview. No explicit intentional-ending/incomplete endpoint status. |

## Validation — Implemented, repair workflow partial

The model rejects missing/duplicate/colliding UUIDs, blank required titles/names, unsupported scene status, dangling character/chapter/scene references, duplicate cast, repeated scene in one route, noncontiguous chapter groups and cycles in the **union** of all routes' adjacency edges. Reordering/inclusion/chapter changes validate a candidate before committing. A move legal in one path can be rejected because it contradicts another path's shared ordering.

Graph edges derive from consecutive path occurrences. They are not separately authored/stored, so there is no independently editable graph-versus-route consistency system. Unused scenes and empty routes are valid; at least one chapter and path remain required by validation. No automatic repair, dedicated integrity report, reachability analysis, reader choices, conditions, variables or loops exists.

## Paths graph — Implemented visualization, not graph authoring

Shows every unique project scene once, including unused scenes. Topological ranks create a simple automatic vertical arrangement. Directed edges on selected route use accent/solid lines; other connections are dashed/muted. Nodes show title and status, or shared-across-paths text. Selected scene is outlined/highlighted.

Pan with the graphics view's hand-drag behavior; Zoom out is 0.8×, Zoom in 1.25×, Fit fits all items. Selecting a node changes scene context; double-click opens Write. Entering Paths rebuilds and schedules fit. Theme changes rebuild visible graph colors. Layout/zoom are not saved. No moveable-node arrangement, connector handles, edge labels, graph deletion, minimap, filtering/group collapse, scale limits or production-size graph guarantee exists.

## Evidence and acceptance

Project tests: `sampleAndSharedScenes`, `orderIsTransactional`, `removingFromOnePathKeepsSharedContent`, `rejectsBrokenReferencesAndCycles`, character-reference tests. Editor tests cover shared editing, counts/layout refresh, chapter-row toggles, docking and route-aware character appearances. No dedicated physical graph interaction test certifies all gestures/buttons.

Acceptance: linear project without graph; add/rename scenes and empty chapters; move to each boundary; duplicate and verify independent prose/cast; change chapter without breaking another route; create alternate then remove/include scenes; inspect shared memberships; remove from one path versus delete globally; cancel every destructive dialog; try contradictory order and verify rollback; inspect empty route and unused scene; select/double-click/zoom/pan graph. Open work and manual gates are in the [backlog](../BACKLOG.md).

### Suggested chapter titles

Add chapter opens with the next `Chapter N` title prefilled and fully selected. The suggestion is at least the chapter inventory count plus one and advances past existing titles matching `Chapter N` (case-insensitive), so Chapter 1 suggests Chapter 2 and an existing Chapter 9 suggests Chapter 10. Custom titles remain editable; Cancel adds nothing. Titles are stored only after acceptance.

## Chapter manager transaction

Project → Manage chapters stages Add/Rename/Up/Down/Remove in a candidate. Apply validates
and commits; Cancel leaves the session unchanged. Ordering explicitly affects chapter
groups across all paths, preserving scene order within each group. Removal requires another
chapter and moves occurrences to its end per path, retaining prose/UUIDs/cast/unused scenes.
The final chapter cannot be removed. Cyclic or invalid candidates are rejected. This is
rehome, not scene deletion, and has no project-level undo/trash.
