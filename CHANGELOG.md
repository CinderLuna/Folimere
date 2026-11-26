# Changelog

All notable changes to Folimere will be documented in this file.

## [0.1.0-beta] - 2026-11-26

### Added
- **Project Launcher**: Dedicated startup dialog with recent/folder project listing, New/Open, missing-file Locate, recovery checkpoint review, and interactive tutorial launch.
- **Novel-First Workspace**: Rich-text scene editor (`QTextEdit`), split-pane editing, Outline view, finite reading paths, derived story graph, and character profiles.
- **Local Proofing**: Offline Hunspell 1.7.2 spellchecking with bundled `en_US` and `en_GB` UTF-8 dictionaries and support for installing additional local UTF-8 `.aff`/`.dic` pairs.
- **Data Safety**: Bounded file reads, atomic saves (`QSaveFile` without direct-write fallback), SHA-256 digest checks, cooperative `.lock` files, `.bak` previous-save backups, and debounced recovery checkpoints.
- **Themes & Accessibility**: Light/Dark/System appearance modes, 7 color themes including High Contrast, keyboard navigation, and Qt accessibility contract tests.
- **Export**: Plain-text and Markdown export per reading path.
- **FOSS Packaging**: Licensed under **LGPL-3.0-or-later** (`COPYING.LESSER` / `LICENSE` + `COPYING`), with SPDX headers, `THIRD_PARTY_NOTICES.md`, and `tools/Deploy-Windows.ps1` portable bundle script.

### Known Limitations (0.1.0 Beta)
- **Platform Support**: Targets 64-bit Windows 10/11 (exercised with Qt 6.9.3 / MinGW 13.1). Linux and macOS are not yet qualified.
- **Data & Backup Guarantees**: Debounced checkpoints do not protect every keystroke or guarantee physical power-loss durability. Keep independent backups outside the working folder. Structural scene/character deletion does not have undo/trash.
- **Accessibility & Input**: Automated Qt accessibility tests pass, but full assistive-technology review (Windows Narrator) and Indic/CJK/RTL IME testing remain in progress.
- **Binary Distribution**: Source builds and portable `dist\Folimere` bundles are unsigned; signed installers and file associations are planned for a future release.
