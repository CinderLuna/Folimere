# Development backlog

Only open work belongs here. This list is not implementation authorization or a release
commitment. See [current features](features/README.md), [roadmap](FEATURE_PLAN.md) and
[validation](VALIDATION.md).

## Reports and UI qualification

| Priority | Work | Acceptance |
| --- | --- | --- |
| P1 · UI-01 | Investigate extra F11 restore press on another Windows machine. | One physical press toggles once from normal/maximized, across editor/metadata/menu/completer focus and task switching. Record Windows/Qt/compiler/GPU/scaling/keyboard environment and foreground/focus transitions. Local native passes do not close the report. |
| P1 | Verify actual editor I-beam during normal writing. | Text and blank viewport show the system text cursor after zoom, proofing menus, split changes and fullscreen. Native regression passes; user workflow feedback remains pending. |
| P2 · UI-03 | Refine guided-tour placement and transitions. | Short bubbles, visible targets, predictable Back/Next/Close/resume and modal pauses. Investigate recurrence of the offscreen target-visibility timing failure; rerun and native tour passed without a fix. |
| P2 · UI-04 | Review final corners, spacing and narrow-window polish. | Consistent subtle radius/focus/hover; preserve full-height caption hover, native corners, splitters and text visibility. Existing rounded controls still need final human review. |
| P2 | Qualify title sizing and long metadata. | Long Unicode names elide from actual width, retain full tooltips/accessibility text and avoid search/caption overlap at physical 100/150/200% DPI. Long route/profile labels fit. |
| P3 · UI-05 | Task-test Folimere help. | Writers can find alternate-route, shared-scene and recovery answers plus shortcuts. Keep modeless native help unless task evidence warrants redesign. |
| Release gate · UI-06 | Complete screen-reader review. | Qt accessibility-contract regressions are automated. Windows bridge exposure, Narrator speech/reading order, dialogs, proofing and coach marks still need actual assistive-technology review. |

The native foreground precondition can fail before F11 dispatch in a combined run while
an isolated retry passes. Keep this timing/activation issue open; do not weaken the assertion.

For UI-01 distinguish missed key delivery, lost activation, repeat handling and delayed
state changes before adding another workaround. Any trace must be bounded, explicitly
enabled and exclude prose; no permanent polling.

## Product decisions and unfinished workflows

- Confirm first-release scope; the roadmap is broader than the current application.
- Define structural undo/trash and named revisions. Restoration must retain shared
  identities and all affected paths. Text undo is not project undo.
- Decide backup retention/rotation and whether stronger journaling is needed. Debounced
  checkpoints do not protect every keystroke or establish physical power-loss durability.
- Define chapter and unique-project word counts and language tokenization.
- Separate display font/spacing/writing width from export formatting. Zoom is already
  display-only; font/style tools deliberately edit manuscript formatting.
- Define focus mode and continuous multi-scene editing separately from fullscreen and
  read-only readers.
- Decide whether finite routes satisfy release needs before independent graph edges,
  endpoint status, playthrough or arbitrary connection authoring.
- Define search scopes/filters/ranking/pagination and exact character-field reveal.
  Current global search is character-first, all-project, capped at 50 results.
- Consider window geometry/graph viewport restoration and independent same-scene wrapping
  only if needed; current workspace/layout contracts are narrower.
- Define independent project duplication/archive/asset portability and richer import/export.
  Save As retains project UUID; text/Markdown output excludes private data.
- Assess distinct hard-link aliases before claiming all filesystem aliases share locks
  and export protection. Current identity resolves symlink/junction/case aliases only.
- LanguageTool/grammar remains deferred and unimplemented; any provider needs privacy,
  deployment and performance decisions.

## Release qualification

- Declare supported OS/Qt/runtime kits, languages and manuscript/graph size envelope.
- Complete keyboard-only tasks, actual Indic/CJK composition and Arabic/bidi checks.
- Verify all drag/resize edges, Snap Layout hover, Win+Z, taskbar bounds, mixed DPI and
  native mouse docking; repeat F11 restoration on a second machine.
- Exercise real permission/full-disk/disconnected-location failures, competing locks,
  cancellation and interrupted recovery with disposable synthetic data.
- Measure long sessions, large search/replacement/graph/proofing costs, idle wakeups
  and controlled battery use before responsiveness or energy claims.
- Validate clean-machine packaging, runtime plugins, notices, icons, installer/signing,
  file association and support policy. Add contribution/security reporting guidance.
  GPL-3.0-or-later is already chosen; retain dependency notices.
- Qualify independent ASan/UBSan and parser fuzzing, dependency advisory review, SBOM/
  provenance and remote branch/review permissions. Static-analysis configuration alone
  is not a passed run. Supply a real vulnerability-reporting contact before publication.

Dependency analysis follow-up: clang-tidy also inspected vendored Hunspell 1.7.2 and
flagged null/range/buffer paths in `affentry.cxx`, `affixmgr.cxx`, `hashmgr.cxx`,
`hunzip.cxx` and `suggestmgr.cxx`. These diagnostics are not confirmed exploits;
validate reachability with synthetic malformed dictionaries and sanitizers before
choosing upstream updates or minimal documented patches. Do not report dependency
analysis as clean or rewrite upstream algorithms solely to silence the analyzer.
