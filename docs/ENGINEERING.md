# Engineering guidelines

Folimere applies the relevant guidance from the local `F:/CL/AI` LLVM, Qt and security
collections. These collections target several different projects; they are not one
compatible style specification. This page resolves applicability for this repository.

## Applicable rules

- C++17 without compiler extensions; UTF-8 without BOM, LF and spaces. Preserve local
  four-space/Allman style and trailing-underscore members. LLVM's maintenance rule
  prohibits wholesale style-only rewrites; its two-space/80-column/PascalCase variables
  conflict with Qt and are not adopted. `.clang-format` is authoritative locally.
- Self-contained guarded library headers; forward declarations where complete types are
  unnecessary. Test builds compile each source header independently. Tools may use pragma once.
- QObject parent ownership or explicit RAII; QPointer for independently destructible
  observers. Non-QObject ownership uses RAII. Shared atomic cancellation tokens are
  intentionally shared values, never shared ownership of parented QObjects.
- Every QObject subclass has its own Q_OBJECT. Use qobject_cast for runtime checks, not
  standard RTTI or property-name assumptions. GUI objects/documents stay on the GUI thread;
  worker jobs receive immutable values and reject stale generations. Join before teardown.
- Validate all external files before session replacement; preserve unsupported/malformed
  files and dirty memory. Bound reads before parsing: projects/legacy scenes/checkpoints
  128 MiB; plain-text imports 32 MiB; dictionary imports retain their 16/64 MiB limits.
  Save checks its serialized ceiling before touching primary/backup. These are safety
  limits, not a supported responsiveness envelope or protection against every memory spike.
- No shell execution from application input, unsafe C buffer copying, implicit network
  service, secrets in diagnostics or personal manuscripts in tests.
- Const iteration for read-only shared containers; views when their backing storage
  lifetime is known. Do not replace owning strings with dangling views or detach loops
  intentionally mutating records. Maintain explicit error results and readable APIs.
- First-party builds use warnings-as-errors, old-cast/virtual/undef diagnostics and stack
  protection. Windows link flags enable ASLR/NX/high-entropy VA where supported; MSVC
  adds CFG/SDL. Vendored headers are SYSTEM includes, not rewritten to match local style.
- Tests own widgets locally through stack/RAII and use validated OS temporary directories.
  Suite-lifetime temporary settings directories are deliberate RAII fixtures, not widgets.
  Prefer state/signal waits and actionable assertions over guessed positive delays.
  Two native caption regressions deliberately observe the backend's delayed timer interval;
  these bounded negative-observation windows are documented exceptions, not readiness sleeps.

## Checks

```powershell
python tools/Check-Engineering.py
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

The script checks only mechanical encoding/guards/selected forbidden tokens. It is not
a security analyzer or certification. Clang may report parent-owned Qt actions or queued functors as leaks; inspect their actual ownership instead of disabling ownership checks globally. Configure `FOLIMERE_CLANG_TIDY=ON` to run the pinned
local tool against first-party compilation with `.clang-tidy`; it needs a compatible
compiler/header environment. `FOLIMERE_CLANG_TIDY_EXTRA_ARGS` accepts a semicolon-separated list of kit-specific flags. `FOLIMERE_MSVC_ANALYZE=ON` enables `/analyze` on MSVC.
`FOLIMERE_SANITIZERS=ON` supports separate non-Windows GCC/Clang ASan/UBSan builds with a
matching Qt kit, including Hunspell instrumentation. The installed Windows MinGW kit is
not sanitizer-qualified. Do not mix compiler ABIs or count an unrun tool as passed.

## Scope boundaries

Qt/LLVM framework exports, ABI freezes, Q_PRIVATE macros, LLVM containers/casts/IR tooling,
Qt Creator Utils/plugin/d-pointer/ASCII rules, QML, Flang and libc are not Folimere APIs.
Do not introduce those dependencies or private Qt macros. This unreleased application
does not promise binary/data compatibility. Conventional Qt child pointers remain valid
ownership; blanket conversion to shared_ptr would introduce double deletion.

No web server, SQL, account authentication, credential store or application IPC service
exists, so web/IPC-specific controls do not require inventing those features. User-selected
Open/Save paths are not restricted to an artificial repository sandbox. Path restrictions
apply to internal recovery/library identities and protected output destinations.

SSDF/Scorecard organization and release controls are separate from source correctness:
remote branch protection/review permissions, signing credentials, SBOM/provenance, dependency
advisories, fuzzing, independent sanitizer runs and a real disclosure contact remain release
work in [BACKLOG](BACKLOG.md). No external scans, destructive testing or remote policy
changes are authorized by this review. Local synthetic validation follows [VALIDATION](VALIDATION.md).
