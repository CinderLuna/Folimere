# Characters, references and search

[Feature index](README.md). Sources: [Character record](../../src/story/Character.h), [CharacterEditor](../../src/desktop/CharacterEditor.cpp), [character orchestration](../../src/desktop/MainWindowCharacters.cpp), [pure search](../../src/application/Search.cpp), [search UI](../../src/desktop/MainWindowSearch.cpp). Ownership/schema rationale: [decision 0003](../decisions/0003-character-profiles.md).

## Library and profile tabs — Implemented

Choose Characters in the navigator or View menu. The Characters panel opens as a document tab in the active writing pane; the formatting toolbar, scene inspector, scene tabs, selected route and split layout remain available. Prose formatting is disabled while the panel is active. A local filter and character list appear on the left, Add character at the bottom. Cards show name plus optional role/group; the empty/no-match list is explicit. Selecting/clicking opens a profile; opening it again reuses its tab. Tabs can be reordered/closed; closing does not delete records or changes. The outer Characters document tab can dock between writing panes or split away when another document remains in the source pane. Individual profile tabs remain inside the panel. Closing the outer tab hides the panel and retains its open profiles until the project is replaced; reopening Characters restores them.

Project → Add character or library button immediately creates a UUID-backed New character and opens/selects its name. Name uniqueness is not required. Profiles are project-wide; alternate-route events belong in their scenes, not competing profile overrides.

| Field | Type/requirement | Editing/persistence |
| --- | --- | --- |
| Name | Required nonblank string | Valid edits update record, list and tab label. Blank editing completion restores the last valid name. |
| Aliases | Optional free text | Can describe multiple aliases; not separately identified alias records. |
| Pronouns | Optional free text | No required vocabulary or inference. |
| Role | Optional free text | Shown on library card and included in local filter. |
| Group | Optional free text | Shown/filterable; not a multi-group hierarchy or managed tag system. |
| Description | Optional plain text | Profile details, not manuscript prose. |
| Motivation | Optional plain text | General motivation, not an arc timeline. |
| Private notes | Optional plain text | Locally searchable, excluded from manuscript export. |

All fields save in version-2 project records and participate in dirty/autosave handling. Input controls preserve native local text undo; CRUD/links/deletion have no project undo stack. Profile edits update the session immediately; no separate Apply button is required. There are no portraits, attachments, rich profile documents, custom fields or profile export.

## Scene appearances and cast — Implemented

**Profile Link scenes…:** modal checkable list of all project scenes, with route-membership tooltips and current links checked. OK applies the selected cast memberships for this character; Cancel applies nothing. The profile's appearance list derives from those UUID links, not automatic name matching.

**Appearance filter:** All reading paths shows linked scenes once in project-record order, with all route names or Not in a reading path. A named-path filter shows appearances in that path's occurrence order. No results gives a disabled explanatory row. Activate an appearance to switch to Write and open its scene. If outside the current manuscript route it opens as a reference; the active route and export order do not silently change.

**Scene inspector:** Characters in this scene lists all characters with checkboxes. Checking adds a unique scene-to-character reference; unchecking removes it. Double-click/activation opens the profile. These links are shared wherever the scene is used. Duplicating a scene copies its cast; deleting a scene keeps character records. Scene-name or path changes refresh appearance metadata. Profile views retain lightweight scene/title/route/link information rather than owning manuscript documents.

**Delete character…:** confirmation names the character and number of linked scenes. Yes removes the profile and every cast link; scene prose remains untouched. Cancel preserves everything. No character trash, mention rewriting or structural undo exists.

## Local character filter — Implemented

The library search field filters name, aliases, role and group using a case-insensitive literal substring; no two-character minimum. It does not filter description/motivation/notes or the global scene list. Clearing restores the list. Query/selection are session state, not saved preferences. It is distinct from title-bar project search.

## Title-bar project search — Implemented, advanced scope partial

Ctrl+K focuses/selects the query. Minimum two trimmed characters; changes clear stale results and debounce for 180ms. Matching is literal/case-insensitive, with no network/indexing service, regex, whole-word, fuzzy matching, filter chips, saved searches or selected-path-only scope.

| Target | Searched fields, in first-match priority |
| --- | --- |
| Characters | Name, Aliases, Role, Group, Pronouns, Description, Motivation, Notes. |
| Unique project scenes | Title, current manuscript plain text, Synopsis, Notes; includes unused scenes and all paths. |

One hit per matching record, first matched field, an excerpt of up to 130 source characters starting up to 35 characters before match, simplified whitespace and leading ellipsis where needed. Character hits are appended before scene hits; the combined displayed model caps at 50. Consequently many character hits can displace scene results. The UI has no result-pagination/total-match count or ranking algorithm. No-match row is disabled. Shared scene occurrences do not multiply hits.

Opened scene documents supply current unsaved text. Closed-scene HTML is parsed/cached lazily; prose edits/deletion invalidate cache, project reset clears it. Character search reads current records directly. Cold-cache search runs synchronously; production-scale responsiveness remains a measurement task.

## Search-result activation and Find

| Action | Result |
| --- | --- |
| Up/Down then Enter, or mouse activation | Open typed scene/character target; dismiss popup and clear query without replacing it with multiline result label. |
| Scene Manuscript hit | Switch Write/open scene; select first matching prose text and ensure visibility. |
| Scene Synopsis/Notes hit | Open scene and expand Scene inspector; focus matching plain-text field and find query. |
| Scene Title hit | Open scene, expand inspector, focus/select title. |
| Character hit | Open/reuse profile in Characters. Does not currently scroll/select the exact matching profile field. |
| Return with query and popup not visible | Refresh results and open first available result. |
| Edit → Find… | Separate literal find in selected scene, switches to Write, retries from document start; no replacement in this quick Find dialog; Edit → Replace provides a separate previewed scene/path/project workflow. |

Search does not mutate project records, route membership or export scope. Its field labels expose private notes locally but do not include them in manuscript export. A search result outside the current route is a reference, not a route switch. There is no history/back/forward or dedicated title-only quick switcher, though project search provides keyboard scene navigation.

## Remaining story-bible scope

Characters are the implemented reference type. Locations, generic research entries, project-wide notes, tags, attachments, citations, relationships, knowledge/continuity tracking, character arcs, automatic mentions, notes-to-reference backlinks and shared series bibles remain absent. Existing character scene appearances provide backlinks only for explicit scene cast.

## Evidence and acceptance

Automated: `editor_tests::characterProfilesLinkScenesSearchAutosaveAndReopen`, `titlebarSearchFindsNotesAndUnsavedWriting`; `project_tests` character identity/link/migration/malformed-file cases; `search_tests` literal Unicode, bounded unique scene hits and character alias/notes priority. These verify model and representative widget interactions, not screen-reader usability or every profile-field focus route.

Acceptance: add two identically named characters and distinguish by ID; edit/clear optional fields and attempt blank name; filter each supported local field; close/reopen tabs; link/unlink via both surfaces and cancel dialog; verify shared-route cast, unused scenes and path-ordered appearances; activate out-of-route scene; search unsaved prose and private profile notes; save/reopen/autosave; delete with Cancel then Yes and confirm prose/other cast survive; reset project without stale tabs. Validate keyboard and screen-reader access manually.

## Literal replacement

Edit → Replace / Ctrl+H targets selected scene, selected path or entire project prose.
Case-sensitive and whole-word options are available. Preview lists scene/excerpt matches;
query/replacement/scope/options changes invalidate it. Apply requires a current preview.
Replace selected match edits one result; Replace all edits each unique scene once using
current unsaved documents. Cancel changes nothing. Titles, synopsis, notes and profiles
are excluded. Formatting outside matches stays intact; undo is one step per affected scene,
not one project transaction. No regex/fuzzy or cross-paragraph query controls are supplied.
