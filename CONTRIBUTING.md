# Contributing to Folimere

Thank you for your interest in contributing to Folimere!

## License

Folimere is licensed under **LGPL-3.0-or-later** (see [LICENSE](LICENSE) and [COPYING.LESSER](COPYING.LESSER)). By submitting a pull request, you agree that your original contributions are licensed under **LGPL-3.0-or-later** with copyright retained by the respective contributors (`Copyright (C) 2026 Folimere contributors`).

## Development Setup (Windows)

Requires CMake 3.24+, Ninja, Python 3, and a Qt 6.8+ desktop kit with Widgets and Test (tested with Qt 6.9.3 and MinGW 13.1).

```powershell
$qtPrefix = 'F:\Apps\Qt\6.9.3\mingw_64'
$compilerBin = 'F:\Apps\Qt\Tools\mingw1310_64\bin'
$env:PATH = "$compilerBin;$qtPrefix\bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$qtPrefix\plugins\platforms"
$env:QT_FORCE_STDERR_LOGGING = '1'
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qtPrefix" "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe"
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

## Coding Standards & Checks

- Follow [docs/ENGINEERING.md](docs/ENGINEERING.md) and `.clang-format`.
- C++17 without compiler extensions; UTF-8 without BOM, LF line endings, 4-space indentation, Allman braces.
- Include the SPDX header on all new first-party source files:
  ```cpp
  // SPDX-License-Identifier: LGPL-3.0-or-later
  // Copyright (C) 2026 Folimere contributors.
  ```
- Run the engineering check and test suite before opening a PR:
  ```powershell
  python tools/Check-Engineering.py
  cmake --build build -j 4
  ctest --test-dir build --output-on-failure
  ```
- Never include personal manuscripts or private data in tests, fixtures, or screenshots.

## Pull Request Process

1. Fork `https://github.com/CinderLuna/Folimere` and create a focused branch.
2. Keep changes scoped and add unit/integration tests in `tests/` for storage, recovery, or story-model behavior.
3. Update relevant documentation in `docs/` when changing user-facing behavior or architecture.
4. Ensure all 8 CTest targets and `python tools/Check-Engineering.py` pass cleanly.
