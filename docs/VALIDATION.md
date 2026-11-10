# Validation guide

Use synthetic projects and isolated test settings. Never load personal writing into
probes, diagnostic logs or committed fixtures. Build/runtime setup is in [README](../README.md).

## Required checks

```powershell
python tools/Check-Engineering.py
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

Use the matching Qt/compiler environment. Nine suites cover storage, project, editor,
accessibility, selection, launcher, search, proofing and widget inspector. Check CTest's registered list
when changing build options. Coverage includes negative save/backup cases, structural
validation, shared undo, conflicts, checkpoint subprocess interruption, workspace state,
import/export privacy and non-mutating proofing/theme/zoom.

Test builds also compile first-party headers independently under strict warnings.
See [engineering](ENGINEERING.md) for static-analysis/sanitizer configuration and scope.

Offscreen tests do not establish native Windows behavior. Run native checks serially:

```powershell
$env:QT_QPA_PLATFORM = 'windows'
.\build\editor_tests.exe nativeCaptionHelpersDoNotKeepTheTransitionTimerRunning nativeFullscreenRestoresForegroundAndSinglePressRouting nativeTitlebarSystemMenuSupportsMouseAndKeyboard captionButtonsUseSystemCommandsAndFullscreenHasNoCaption nativeEditorMouseCursorUsesSystemIBeamAcrossZoom
```

The cursor test needs desktop pointer access; a sandbox skip is not a pass. Restore any
platform override afterward. Screenshots are opt-in with FOLIMERE_TEST_SCREENSHOTS=1;
routine checks do not require image inspection. Injected events/hit results cannot certify
physical Snap Layouts, IME or accessibility.

## Synthetic fixtures and persistence probe

Run after persistence or document-performance changes:

```powershell
.\tools\New-ManuscriptFixture.ps1 -Paragraphs 2000 -OutputPath fixtures/manuscript.html
.\build\folimere_probe.exe fixtures/manuscript.html
```

Require successful exit and `roundtrip_verified` / `recovery_roundtrip_verified` true.
The probe times load/layout, edit/undo, serialization, save/backup/reopen and recovery for
one large document. It is not key-to-photon latency, whole-project scale or energy use.
Use Windows rendering for meaningful native fonts. For comparisons repeat at least five
times under fixed conditions; retain ignored raw JSON, fixture size, Qt/compiler/build mode.
Use the [UI fixture guide](../fixtures/UI_EDGE_CASES.md) for overflow/metadata cases.

## Physical acceptance

The `accessibility` suite queries public QAccessible interfaces for launcher actions,
editor text/selection, inspector names/label relationships/focus, tab selection, proofing
language/issues/action states, and tutorial instructions/controls. It observes a real
editor NameChanged event after renaming. Keyboard regressions cover Ctrl+W, retained
unsaved text, split cleanup, final-tab focus and modal isolation. It is registered in
CTest and can also run natively as `build/accessibility_tests.exe -platform windows`.
This checks Qt accessibility contracts; actual Windows UI Automation exposure and Narrator
speech/reading order still require qualification. Do not mark UI-06 complete from these tests.

For the Narrator pass, open a synthetic project through the launcher using the keyboard;
verify names and unavailable actions. Navigate prose, selection and inspector labels;
rename a scene and verify its announced identity. Switch/close tabs and verify focus,
use F7 to review a misspelling and suggestions, then traverse/dismiss the guided tutorial.
Listen for missing/duplicated announcements and ensure focus never jumps to hidden content.

Record OS/Qt/build, input method, scaling, result and issue reference. Use disposable data.

| Area | Task and expected result |
| --- | --- |
| Startup | Launcher only on ordinary start; create/open/Locate/remove/tutorial/recovery/cancel. No blank editor on failure; Remove leaves files intact. |
| Writing | Type/paste/select mixed Unicode, style selection/insertion, undo, save/reopen, shared splits and tab reopening. No-selection style clicks leave existing prose unchanged. |
| Keyboard | Complete create/write/metadata/characters/routes/replace/split/export without mouse. Native metadata undo, isolated formatting, modal Cancel preserving state. |
| Language | Actual Indic/CJK IME commit/cancel/undo and Arabic/bidi punctuation/selection. Script-containing fixtures are insufficient evidence. |
| Structure | Empty chapters, all-path manager Apply/Cancel/rehome, fork/rejoin/shared versus duplicate/remove/delete. Invalid order rejects transaction. |
| Proofing | [Feedback run](features/PROOFING.md#manual-feedback-run); no stale offsets or persisted underline formatting. |
| Recovery | Interrupt synthetic process after a checkpoint and inside debounce window. Review opens dirty copy/Save As, original untouched. Check backup-only fallback and active lock exclusion. |
| Failure | Unwritable/full/disconnected location, malformed/future primary/backup, external changes and competing lock. Visible failure and dirty memory retained; Save As available. Process termination is not power loss. |
| Native UI | All resize edges, maximize/restore/minimize, taskbar bounds, Snap hover/Win+Z, system menu, cursor, docking and physical mixed DPI. One-press F11 normal/maximized on second machine, including popup/focus/task-switch cases. |
| Presentation | Long literal titles/routes, narrow/short sizes, themes, zoom, inspector motion, tab overflow, coach placement/resume/modal pause and help tasks. |
| Accessibility | Actual screen-reader names/roles/focus/announcements, keyboard, scaling/high contrast, proofing and tour. Review remains incomplete. |
| Distribution | Clean-machine runtime plugins/fonts/icons/notices, command-line open, installer/signing/file associations and failure paths. |

Open reports live in [BACKLOG](BACKLOG.md). An offscreen tour visibility timeout has been
observed; rerun/native success did not establish a fix. Investigate recurrence rather than
silently increasing its timeout.

## Performance and power

Use `tools/Measure-Idle.ps1 -AppProcessId <PID> -Seconds 30` externally for blank/loaded
idle, typing, scrolling and saves separately. Record focus/foreground/minimized state;
caret blinking can cause work. CPU percent is of one core; ending memory is not peak
memory. Neither is an energy estimate.

Measure long multi-scene search/graph/replace/proofing with agreed size/latency budgets.
For battery use the same laptop, power mode, brightness, refresh rate, network, battery
range and background workload. Alternate/repeat equal-duration off-AC baseline and app
workloads; state instrumentation resolution and incremental energy budget. Do not infer
battery hours from short CPU samples or power-loss safety from atomic writes.
