# Themes and search internals

User controls/fields are in [appearance](features/APPEARANCE_AND_DESKTOP.md) and
[search](features/CHARACTERS_AND_SEARCH.md). This page defines developer contracts.

## Semantic appearance

ThemeManager owns theme, appearance, persistence and application palette. Defaults are
Slate + Follow system; unknown settings use those defaults. QSettings under Cinderluna/
Folimere stores `ui/theme` and `ui/appearance`, independently of projects. A failed write
reports session-only application. Native color-scheme changes are event-driven; explicit
appearance uses Qt's app-local override. Windows receive the same change signal. When
Windows High Contrast is active, ThemeManager detects the state through `SPI_GETHIGHCONTRAST`,
queries active system colors, and generates high-contrast rules with solid borders and
prominent focus outlines.

ThemeColors supplies background, panel, chrome, text, secondary text, border, accent,
selection, selected-text and high-contrast roles. Stylesheets, icons and graph consume these roles.
Adding a theme requires identifier, light/dark roles, menu choice and contrast tests.
Custom/executable theme import is absent. Palette changes must not modify HTML/digests;
default foreground follows palette, explicit manuscript colors stay fixed. Body/selection
contrast tests do not certify every native/disabled/hover/accessibility state.

## Search ownership

MainWindowSearch owns completer/model and lazy closed-scene plain-text cache.
application/Search performs literal matching without widgets. Open documents supply unsaved
text; edits/deletions invalidate scene entries and project changes clear all state. No
periodic indexer exists. Cold parsing/search is synchronous and needs size profiling.

Search is debounced 180ms and caps combined results at 50, with character hits first.
Excerpts use grapheme boundaries. Results carry typed UUID targets, not widget pointers.
Activation opens references outside the active route without changing membership/export.
The activation guard suppresses app refresh only, retaining Qt textChanged notifications
so its clear icon updates. Queued completion cleanup must preserve a newer different query.
Tests isolate settings; never change a developer's real preferences for diagnostics.
