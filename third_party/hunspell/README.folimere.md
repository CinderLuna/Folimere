# Hunspell 1.7.2

Sources from https://github.com/hunspell/hunspell/tree/v1.7.2 (src/hunspell).
Only the native library sources/headers and license notices are vendored. Folimere builds
these as a static C++ library with HUNSPELL_STATIC; no runtime downloads are used.

Local modification: src/csutil.cxx myopen uses C++17 std::filesystem::u8path on
Windows, allowing Unicode dictionary/temporary paths with MinGW and MSVC. The
application passes UTF-8 paths on Windows. All other upstream sources are unchanged.
The LGPL-2.1-or-later licensing alternative is selected for this integration with
GPL-3.0-or-later Folimere. Preserve the original upstream copyright/tri-license headers,
all included license texts, and the documented patch. Provide the included library
source and COPYING.LESSER with distributions, together with the applicable GPL text.

Bundled dictionaries are separate works; see assets/dictionaries/README.folimere.md.
