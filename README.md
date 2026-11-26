# Folimere

A novel-first, linear/nonlinear desktop storywriting application under Cinderluna, built with C++17 and Qt Widgets.

This initial beta release targets 64-bit Windows (Windows 10 and 11). Linux support is not yet implemented.

Normal startup opens a separate [project launcher](docs/PROJECT_LAUNCHER.md) with recent/folder projects, New/Open, missing-file Locate and recovery/tutorial choices. The editor appears only after a project opens successfully. This unreleased application makes no compatibility guarantee for earlier development projects or settings.

Current behavior is documented in the [feature reference](docs/features/README.md).
Use the [development index](docs/README.md) for architecture and decisions,
[backlog](docs/BACKLOG.md) for open work, [roadmap](docs/FEATURE_PLAN.md) for proposed
capabilities, and [validation](docs/VALIDATION.md) for required checks.

Local projects support scene rich-text editing, two panes, Outline, finite reading paths,
a derived graph, characters, search, local Hunspell spelling and text/Markdown export.
Autosave, cooperative locks, digest checks, a previous-save backup and independent
recovery checkpoints protect completed writes. There is no account or network service.
The app is unreleased: keep independent backups. Debounced checkpoints can lose newer
keystrokes and do not establish physical power-loss safety.

## Build on Windows

Requires CMake 3.24+, Ninja, and a Qt 6.8+ desktop kit with Widgets and Test. Use the compiler supplied for that Qt kit. This machine has Qt 6.9.3 and MinGW 13.1; the unrelated compiler on global PATH is different.

Run in PowerShell, changing the first two paths for another installation:

```powershell
$qtPrefix = 'F:\Apps\Qt\6.9.3\mingw_64'
$compilerBin = 'F:\Apps\Qt\Tools\mingw1310_64\bin'
$env:PATH = "$compilerBin;$qtPrefix\bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$qtPrefix\plugins\platforms"
$env:QT_FORCE_STDERR_LOGGING = '1'
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qtPrefix" "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe"
cmake --build build -j 4
ctest --test-dir build --output-on-failure
.\build\folimere.exe
```

Use the commands above from your editor or terminal. Machine-specific VS Code launch/tasks, `.clangd`, and compilation databases stay local and are excluded from Git. Keep `.clang-format` shared for consistent source formatting.

After building, double-click `run.bat` in the project root to launch with the matching
Windows Qt/MinGW runtime. It also forwards arguments, for example `run.bat --sample`
or `run.bat "C:\Stories\Novel.folimere"`. For another installation, set
`FOLIMERE_QT_ROOT` and `FOLIMERE_MINGW_BIN` to your matching kit paths.

## Local proofing

Edit > Proofing > Check scene (F7) opens the Proofing inspector tab. Choose a project
language explicitly; scenes inherit it or override it. Native Hunspell 1.7.2 and US/UK
English dictionaries are bundled offline. Additional UTF-8 dictionary pairs can be
installed locally. There is no grammar server or manuscript transmission. See
[proofing controls and manual checks](docs/features/PROOFING.md),
[Hunspell source notice](third_party/hunspell/README.folimere.md), and
[dictionary notices](assets/dictionaries/README.folimere.md).

Generated builds, measurements, personal projects/backups, local editor settings,
`.clangd` and compilation databases stay out of Git. Review `git status --short` and
`.gitignore` before staging. Recreate synthetic projects with the fixture generators;
do not publish locally edited manuscripts. `.gitattributes` preserves vendored bytes.
Folimere uses LGPL-3.0-or-later; retain [dependency notices](THIRD_PARTY_NOTICES.md).

## License

Copyright (C) 2026 Folimere contributors.

Folimere is free software: you can redistribute it and/or modify it under the terms
of the GNU Lesser General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version.

Folimere is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See [LICENSE](LICENSE) ([COPYING.LESSER](COPYING.LESSER)) and [COPYING](COPYING)
for the complete terms.

SPDX identifier: **LGPL-3.0-or-later**. Unless otherwise identified, this covers Folimere's
original source, build/test tooling, documentation and original project assets.
Third-party components retain their own licenses and notices; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). No trademark rights or endorsement
are granted in the Folimere or Cinderluna names and marks.

The license applies to the software, not to the stories you write with it. You retain
control of your original manuscripts and exports.

## Contributing

Contributions are welcome! See [CONTRIBUTING.md](CONTRIBUTING.md),
[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), [CHANGELOG.md](CHANGELOG.md), and
[SECURITY.md](SECURITY.md).
