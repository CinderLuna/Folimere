# Product roadmap

Folimere is a local, offline, novel-first desktop writing application under Cinderluna,
with linear and nonlinear stories sharing one manuscript model. Game writing is a future
expansion. Writing remains the primary view; a graph supports it.

This is future scope for product review, not a checklist or release promise. See
[current features](features/README.md) and [open work](BACKLOG.md).

## Principles

- Shared scenes have one identity/prose buffer; duplication is explicit.
- Named reading paths explicitly choose output order. View arrangement must not silently
  rewrite paths or prose. Finite nonrepeating paths are the current domain.
- Narrative alternatives, prose revisions, undo, trash, checkpoints and backups have
  distinct purposes and restore contracts.
- Private planning material stays out of manuscript output unless explicitly included.
- Imports preserve originals, preview transformations and state fidelity limits.
- Offline use needs no account. Services require demonstrated need, consent and disclosure
  of transmitted text. Battery claims require measurement.

## Candidate capabilities

| Area | Possible additions | Longer-term exploration |
| --- | --- | --- |
| Projects | Author/description metadata, independent duplication, portable archives, reusable templates. | Series workspace and explicit shared-reference ownership. |
| Writing | Continuous editing, focus mode, independent display settings, typewriter scroll, bookmarks, paste cleanup/optional typography, targets/session totals. | Footnotes/endnotes, illustrations/tables with defined storage/export fidelity. |
| Structure | Split/merge previews, card board, parts/acts, viewpoint/location/time, tags, reversible batch changes and plot threads. | Timeline distinct from reading order, custom metadata, optional planning frameworks. |
| Paths | Endpoints and validation repair, comparison/notes, saved graph positions independent of manuscript order. | Grouped/filtered large graphs, minimap, interactive reading, loops with finite export rules. |
| Story bible | Locations/research, project notes, explicit links/backlinks, attachments/citations with relocation rules. | Relationships, continuity/knowledge, arcs and shared series bibles. |
| Revision | Snapshots with restore-preserving-current, trash, text comparison, anchored comments/tasks, prose alternatives and project checkpoints. | Revision passes, reviewer packages and tracked changes with explicit merge ownership. |
| Navigation | Visible scopes/filters, quick scene switcher, history, command palette, case/whole-word and optional validated regex. | Saved dynamic searches. |
| Output | Markdown/DOCX import previews, DOCX/PDF output, export profiles and complete project archive. | EPUB, tool migration, graph interchange, front/back matter. Publication typesetting is outside initial scope. |
| Safety | Structural undo, restore previews, backup retention and recoverable-data tooling. | Stronger journaling after durability/cost requirements are chosen. |
| Desktop | Platform, keyboard, screen-reader, scaling/high-contrast and packaging qualification. | Native macOS chrome after Cocoa validation; other platforms after scope selection. |
| Linguistic tools | Dictionary/language acceptance and proofing performance. | Optional grammar/style/repetition; LanguageTool is deferred. |
| Game writing | Separate model/product design before expanding the novel-first UI. | Dialogue/choices, variables/conditions, simulation, localization, engine export and voice/asset references. |
| Collaboration | Define ownership/conflict semantics first. | Review exchange/sync; real-time multiwriter editing remains uncommitted. |

Choose additions from observed writing needs. Before implementation define entry point,
scope, persistence, cancellation/undo, failure behavior and acceptance scenario.
