# Third-party components

Folimere's original application code is licensed under **GPL-3.0-or-later**; see
[LICENSE](LICENSE). Upstream files retain their own terms. No trademark rights are granted.

| Component | Location | Upstream terms and notices |
| --- | --- | --- |
| Qt 6 | External build/runtime dependency; Qt binaries are excluded from this source repository | Qt module-specific LGPL/GPL/commercial terms. See https://www.qt.io/licensing/ and https://www.qt.io/development/open-source-lgpl-obligations. Current local builds use shared Qt libraries. |
| Hunspell 1.7.2 | `third_party/hunspell/` | Upstream MPL 1.1 / GPL 2.0-or-later / LGPL 2.1-or-later alternatives; Folimere selects LGPL-2.1-or-later; full notices included. One documented Windows UTF-8 path patch. See `README.folimere.md` there. |
| English Hunspell dictionaries | `assets/dictionaries/` | Separate dictionary terms. Preserve README_en_US.txt, README_en_GB.txt and license.txt; additional LGPL text is in Hunspell's COPYING.LESSER. Pinned upstream revision and provenance are in README.folimere.md. |
| Microsoft Fluent System Icons | `assets/icons/fluent/` | MIT; preserve LICENSE and README.md. Text-color/highlighter indicator modifications are documented. |

Folimere uses Hunspell under its **LGPL-2.1-or-later** alternative, which is compatible
with the chosen application license. Its original tri-license headers and all license
texts are retained; this selection does not remove the upstream alternatives for
upstream files. The Windows UTF-8 path modification is marked in its source.

Keep these notices, the referenced license files, and modified-source notices in source
and binary distribution workflows. Source publication is not a signed binary release;
Qt/compiler runtime redistribution and installer requirements remain separate work.

Folimere's original brand vectors and design references follow the root GPL-3.0-or-later
copyright license unless separately identified. The supplied Cinderluna mascot is a
project-provided asset. No trademark rights or endorsement are granted in names or
logos. Third-party notices remain in place regardless of the application license.
