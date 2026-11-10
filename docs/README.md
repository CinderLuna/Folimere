# Development documentation

Read the document for the task. Implemented behavior and future scope are separate.

| Document | Purpose |
| --- | --- |
| [Architecture](ARCHITECTURE.md) | Ownership, dependencies, document/view and persistence contracts. |
| [Engineering guidelines](ENGINEERING.md) | Applicable Qt/LLVM/security rules, checks and scope boundaries. |
| [Feature reference](features/README.md) | Current menus, tools and workflows. |
| [Backlog](BACKLOG.md) | Open reports, product decisions and release gates. |
| [Roadmap](FEATURE_PLAN.md) | Uncommitted future capabilities. |
| [Validation](VALIDATION.md) | Tests, native checks, synthetic probes and manual acceptance. |
| [Windows chrome](TITLEBAR_PLAN.md) | Exact-version native integration and macOS boundary. |
| [Themes and search](THEMES_AND_SEARCH.md) | Semantic roles, settings and cache ownership. |
| [Project launcher](PROJECT_LAUNCHER.md) | Startup, discovery, safe creation and handoff. |

Decisions preserve rationale: [Qt](decisions/0001-qt-validation.md),
[shared scenes and finite paths](decisions/0002-local-project-workspace.md),
[characters](decisions/0003-character-profiles.md),
[workspace versus recovery](decisions/0004-workflow-and-session-recovery.md),
[launcher and prerelease policy](decisions/0005-project-launcher-and-prerelease-policy.md).

Update contracts when behavior changes. Keep execution logs, raw measurements and
generated fixtures out of these references.
