# Working on Folimere

Folimere is a novel-first Qt desktop storywriting application. Implemented behavior and future product scope are documented separately.

## Read only what your task needs

- `docs/README.md`: development documentation map and decision links.
- `docs/ARCHITECTURE.md`: ownership, dependencies and contracts.
- `docs/ENGINEERING.md`: applicable Qt/LLVM/security rules, enforcement and explicit scope exceptions.
- `docs/features/README.md`: implemented menus, tools and workflows.
- `docs/BACKLOG.md`: open reports, product decisions and release gates.
- `docs/FEATURE_PLAN.md`: proposed scope, not implementation authorization.
- `docs/VALIDATION.md`: repeatable checks and measurement limits.
- `docs/THEMES_AND_SEARCH.md`: semantic roles, preferences and cache ownership.
- `docs/TITLEBAR_PLAN.md`: exact-version native adapter constraints.
- `docs/PROJECT_LAUNCHER.md`: startup/library/create behavior.
- `README.md`: configure, build, test and launch commands.

## Rules

- Use C++17 and Qt 6.8+ APIs. Match the compiler ABI to the installed Qt kit.
- This app is unreleased. Earlier development projects/settings have no compatibility guarantee; do not add migrations solely to preserve them. Unsupported files must still remain untouched.
- Keep story records free of widget pointers. Storage does not depend on desktop/editor code.
- Keep UI state owned by the window; persistent scene identity belongs to the scene record.
- Never overwrite malformed or unsupported-version files. Never enable direct-write fallback.
- Report failed saves visibly and retain dirty in-memory content. Do not claim crash-safe or battery-efficient behavior without evidence.
- Make focused changes. Introduce abstractions only when a concrete second use or boundary needs them.
- Add meaningful tests for changed storage, recovery, or story rules. Do not duplicate implementation details in tests.
- Update architecture/decision documentation when ownership or contracts change. Keep this file a map, not a project history.
- No background polling, network calls, or continuous rendering loops without a demonstrated need.
- Do not load a real manuscript into diagnostics or committed fixtures. Fixtures must be synthetic or explicitly licensed.
- Do not add generated builds, personal projects, or raw machine measurements to source control.
- No subagents unless the user explicitly requests them for the current work.

## Required verification

Run `cmake --build build` and `ctest --test-dir build --output-on-failure` using the matching Qt/compiler runtime environment. See README for Windows setup. Run the fixture probe when document performance or persistence changes. Report which checks ran and which manual checks remain.
