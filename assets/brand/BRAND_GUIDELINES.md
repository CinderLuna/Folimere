# Folimere Brand Guidelines

**Version:** 1.0  
**Status:** Approved & Finalized  
**Brand:** Folimere — Novel-First Manuscript & Narrative Studio  
**Substrate:** Desktop C++17 / Qt 6 Framework under Cinderluna  

---

## 1. Brand Concept & Metaphor

**"The Story Leaf"** embodies the philosophical and functional core of Folimere:
* **The Etymological Folio:** Originating from Latin *folium* (meaning both "leaf" and "sheet of paper"), the mark bridges nature and literature.
* **The Branching Story Graph:** Rather than static decorative veins, the leaf’s internal midrib and lateral channels form an active **narrative decision tree**—representing non-linear scene graphs, alternative timelines, and character paths.
* **Non-Monogram Purity:** Moving beyond initials and monograms, the mark stands as an iconic, universal emblem of authorial dedication, creative sanctuary, and distraction-free novel prose.

---

## 2. Color System

Folimere’s color palette evokes deep ancient forest canopies, warm archival parchment, and focused twilight writing sessions.

| Role | Color Name | HEX | RGB | Use Case |
| :--- | :--- | :--- | :--- | :--- |
| **Primary Brand** | Forest Jade | `#2D5A27` | `45, 90, 39` | Primary mark, accent highlights, brand badges |
| **Accent Glow** | Emerald Growth | `#34D399` | `52, 211, 153` | Stem quill line, active scene node, cursor focus |
| **Deep Substrate** | Obsidian Canopy | `#1C2B1A` | `28, 43, 26` | App tile backgrounds, dark-mode window chrome |
| **Canvas Dark** | Graphite Ink | `#121612` | `18, 22, 18` | Distraction-free writing editor background |
| **Canvas Light** | Archival Parchment | `#F8F7F2` | `248, 247, 242` | Light editor canvas, mark fill on dark tiles |
| **Muted Neutral** | Slate Lichen | `#6B7F68` | `107, 127, 104` | Secondary typography, metadata, subtitles |

### Qt Style Sheet (QSS) Tokens
```css
/* Folimere Brand QSS Palette */
@default-brand: #2D5A27;
@default-brand-hover: #356B2E;
@default-brand-accent: #34D399;
@default-surface-dark: #1C2B1A;
@default-editor-bg: #121612;
@default-parchment: #F8F7F2;
@default-text-muted: #6B7F68;
```

---

## 3. Geometry & Clear Space

The mark is constructed on a **256 × 256 unit square grid**:
* **Bounding Box:** Horizontal width 156 units (margins `L50 R50`), Vertical height 183 units (margins `T36 B37`).
* **Clear Space Rule ($X$):** Maintain clear space around the mark equal to the width of the central stem ($X = 12\text{px}$ or $15\%$ of mark height). No typography, icons, or borders may intrude into this exclusion zone.
* **Minimum Sizes:**
  - **Favicon & Inline UI:** $16 \times 16\text{px}$ (uses `dist/folimere-mark-favicon.svg`).
  - **Qt Window Titlebar & Toolbar:** $24 \times 24\text{px}$ (`folimere-icon.svg` or `folimere-mark.svg`).
  - **Desktop Taskbar / Dock Icon:** $48 \times 48\text{px}$ to $256 \times 256\text{px}$.
  - **Horizontal Lockup:** Minimum width $160\text{px}$ to preserve subtitle legibility.

---

## 4. Typography Hierarchy

* **Brand Wordmark:** Modern geometric humanist sans-serif (Inter / Segoe UI / SF Pro), tracking `-0.03em`, Bold (700).
* **Descriptor / Subtitle:** All-caps tracked sans-serif, letter-spacing `0.22em`, Semi-Bold (600), Slate Lichen (`#526650` / `#9CA3AF`).
* **Prose & Editor Type:** Optimized for sustained reading comfort:
  - *Serif Prose:* Georgia, Merriweather, or Literata.
  - *Non-Linear Outlining:* Segoe UI, Inter, or SF Pro Text.

---

## 5. File Inventory & Usage Guide

```text
folimere/assets/brand/
├── folimere-mark.svg             # Primary 100/100 audited vector symbol (256x256)
├── folimere-icon.svg             # Desktop application icon on Obsidian Canopy tile
├── folimere-lockup.svg           # Primary horizontal lockup (for light surfaces)
├── folimere-lockup-dark.svg      # Horizontal lockup (for dark window headers & README)
├── folimere-stacked.svg          # Vertical lockup (for documentation, splash, stickers)
├── favicon.ico                   # Multi-resolution favicon (16, 32, 48px)
├── BRAND_GUIDELINES.md           # This authoritative specification
└── dist/                         # Full multi-format distribution bundle
    ├── folimere-mark-black.svg   # 1-colour black vector
    ├── folimere-mark-white.svg   # 1-colour reversed white vector
    ├── folimere-mark-mono-2d5a27.svg # Forest Jade single-color vector
    ├── folimere-mark-app-icon.svg# Rounded-square app tile vector
    ├── folimere-mark-favicon.svg # High-contrast micro-size vector
    ├── favicon-16/32/48.png      # Raster favicons
    ├── apple-touch-icon.png      # iOS / Safari 180x180 tile
    ├── icon-192.png / icon-512.png # PWA web icons
    ├── site.webmanifest          # PWA web manifest
    └── PNG Renders (16 to 1024px)# Raster outputs across all color variants
```

---

## 6. Usage Rules (Do's and Don'ts)

### Do:
* Use `folimere-lockup-dark.svg` on dark UI chrome, terminal banners, and GitHub dark mode.
* Use `folimere-icon.svg` as the application window icon (`QApplication::setWindowIcon`).
* Maintain clean contrast between the mark and backgrounds (minimum 4.5:1 ratio).

### Don't:
* Do not rotate, skew, stretch, or alter the aspect ratio of the Story Leaf.
* Do not apply heavy Photoshop drop shadows, bevels, or photographic textures over the mark.
* Do not recolor individual leaf lobes into clashing multi-colored gradients.
* Do not place the black mark directly over low-contrast dark surfaces.
