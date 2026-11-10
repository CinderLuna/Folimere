# UI edge-case playground

Story files are intentionally excluded from Git. Generate the synthetic project with `python tools/Generate-UiEdgeCaseFixture.py` from the repository root. If a file already exists, choose a different `--output` path; the generator never overwrites projects.

Open [ui-edge-cases.folimere](ui-edge-cases.folimere) in Folimere. All content is synthetic. Use **Save As** to make a disposable copy before edits, deletion, or recovery tests. The original contains 46 scenes, 12 chapters, 20 characters, and four reading paths. Its long project title is intentional.

This is a visual and interaction test collection, not an exhaustive correctness, performance, accessibility, or recovery certification. Native window behavior and screen-reader navigation still need manual checking.

| Location | What to check and expected behavior |
| --- | --- |
| Start here | Open the first scene for the in-app checklist. |
| Long chapter and scenes 01–04 | Shrink the window and split panes. Sidebar titles should elide with complete hover text, without widening the window. Long words, URLs and paths must not hide adjacent controls. Record clipping or unreachable prose. |
| Chapter rows | Click the arrow and the rest of each row. Both should expand/collapse. Selected scenes should have no detached leading selection rectangle. Check keyboard arrows, hover, focus and both appearances. |
| Scenes 05–07 | Select part of a paragraph and apply H1/H2/Body. Only selected text should change size; bold, italic and color remain independent. With just a caret, existing text must stay unchanged and subsequent typing uses the chosen size. Undo should undo the selection edit in one step. Try list and alignment controls. |
| Scenes 08–09 | Empty scene, blank paragraphs, spaces and tabs should remain editable. Add text and undo. Verify scrolling can reach both the first and final line. |
| Scenes 10–12 | Check Latin, CJK, Hindi, Arabic, Hebrew, combining accents and emoji. Script direction and cursor/selection behavior need manual assessment; glyph appearance depends on installed fonts. |
| Scenes 13–14 | Scroll the long scene and single long paragraph. Try zoom at 50%, 100%, and 200%; reset returns to 100%. Zoom should not modify stored text. Explicit pixel-sized text in scene 06 is a known fixed-size boundary. |
| Empty chapters | Add a scene to the empty chapter. It should be placed inside that chapter. Cancel creation once; cancellation should leave the project unchanged. |
| Duplicate names | Two scenes and two characters intentionally share names. Open both and confirm editing one does not change the other record. |
| Scene 15 | Inspector contains a long synopsis, multiline notes and 20 cast entries. Scroll to the bottom, then Ctrl+Shift+I should reveal/focus the title at the top. Collapse/reopen the panel and verify no clipped controls. |
| Crowded tabs chapter | Open 12 or more scenes. Overflow arrows should be visible, labels should elide, and close buttons remain usable. Reorder/dock tabs and split the workspace. Closing a tab must not delete the scene. |
| Scene 16 and search | Search UI-SEARCH-NEEDLE, NOTE-ONLY-NEEDLE, SYNOPSIS-ONLY-NEEDLE and CHARACTER-ONLY-NEEDLE separately. Check results route to the right content. After choosing a result, an empty search field should not retain its clear icon. |
| Scene 17 | Pasted table is an exploratory layout boundary. Try narrow panes and 200% zoom. Confirm the text after the table is reachable; report oversized cells/clipping. |
| Characters | Open the long-name profile and long description/notes. Fields should wrap/scroll, and the inspector/formatting toolbar should not displace the workspace. |
| Reading paths | Main, long-named alternate, short and intentionally empty paths exercise the picker and empty views. The alternate has a distinct ending; the short path has two scenes. |
| Export | Main-path export should contain the main ending and exclude the alternate-only ending. Notes, synopsis and character profiles must be excluded. Exporting must not change the project. |
| Save/reopen | Save your working copy, close and reopen. Content, selected path, tabs and supported workspace state should restore. No requirement is implied for intentionally unsupported graph/window state. |
| Desktop shell | Inspect long project title next to search at minimum/maximum sizes. Exercise F11, native system menu and caption controls separately; report the exact window state if restoration fails. |

Some edge cases may reveal existing limitations. Record the scene name, theme/appearance, zoom, window/pane size, action and observed result when reporting a problem. Do not infer battery efficiency from this fixture.
