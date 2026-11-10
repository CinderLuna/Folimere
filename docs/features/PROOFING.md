# Local spelling proofing

Implemented with Hunspell 1.7.2; LanguageTool/grammar remains deferred.

## Entry points

- Edit > Proofing > Check scene (**F7**) expands the inspector and opens Proofing.
- Check manuscript reviews only the selected reading path, using unsaved text where open.
- Proofing is the third inspector tab beside Scene and Notes; its selection restores with the workspace.
- Project language is explicit, initially **Do not check**. Scene language inherits it or overrides it, including Do not check.
- US and UK English are bundled offline. Install dictionary accepts a new matching UTF-8 .aff/.dic pair. Other encodings are rejected; existing dictionaries are never overwritten. Imported dictionary language codes appear in the selector.
- Check spelling while typing is an application preference; checking waits 650ms after edits and suspends during IME composition. Grammar and auto-correction are absent.

## Reviewing and correcting

Misspellings receive a theme-aware wavy underline. The unfinished word under the caret is left quiet during live checking; explicit review marks it too. Select an issue to reveal/select the word and load suggestions. Previous/Next navigate the issue list. Replace creates one undoable edit, uses the original word's first-character formatting, and preserves surrounding content. Suggestions are limited to 12; issue counts are bounded to 2,000 per scene with an explicit limit message.

Right-click a checked misspelling for a Spelling submenu containing suggestions and ignore/dictionary actions; ordinary editing commands remain available. Suggestions load on demand in the worker. Outdated menu actions and results are discarded after content/language/project changes.

- **Ignore once:** this occurrence until the scene changes or project resets; never persisted.
- **Ignore in this project:** accepts the normalized word throughout this project; travels with saves/recovery.
- **Add to personal dictionary:** accepts the word for this dictionary language on this computer.
- **Project vocabulary…:** edit/remove accepted words; optionally stage character names/aliases for review before Save. Cancel leaves vocabulary unchanged.
- **Personal dictionary…:** edit/remove local accepted words for the selected scene's effective language.

Proofing metadata never adds text formatting or changes prose undo history. The worker owns the engine; snapshots carry generation/project/language/text checks. Split views share scene results, rendered independently. Cancellation retains completed results. Edits discard the changed scene's stale results and cancel a running review; live checking can then resume.

## Boundaries

Only installed dictionaries are offered, with missing saved language codes explicitly marked. Unicode word boundaries and apostrophe handling preserve UTF-16 cursor offsets; normalization does not rewrite prose. English checking skips foreign-script words instead of labeling all such words English errors. This is not automatic mixed-language detection. Very long tokens (>128 UTF-16 units) are skipped; punctuation, dictionary quality, compounds and language-specific segmentation still require language-by-language acceptance. Imported dictionaries are local user-installed data; retain their licenses. Notices for Hunspell and bundled dictionaries are available under Edit > Proofing.

Project and per-scene language/vocabulary persistence, malformed-field protection, real engine suggestions, Unicode offsets, dictionary installation/refusal to overwrite, non-mutating checks, one-step correction undo, stale checks/project switches, split-view decorations and ignore ownership have automated coverage in proofing_tests. Native language composition and assistive technology remain manual qualification. No battery-efficiency claim has been established.

## Manual feedback run

1. Open Proofing, choose English (United States), type `This is a speling test.` and move the caret away. After the pause, speling should have a wavy underline. F7 should show it in the list even if the caret is still on it.
2. Right-click speling, wait for suggestions, choose spelling. Surrounding rich text should stay unchanged. Ctrl+Z should undo that correction in one step.
3. Use each ignore action on separate examples. Project vocabulary should follow Save/reopen; personal vocabulary should also apply in another project with the same language. Remove words through their vocabulary dialogs and check again.
4. Check the same scene in split views, at 50/100/200% zoom and light/dark themes. Both views should show matching diagnostics and retain readable selection behavior.
5. Switch this scene to Do not check and press F7. No spelling issues should appear. Re-enable inheritance and verify the selected project dictionary is used.
6. Start manuscript checking, then cancel or edit a scene/switch projects. Old results must not highlight unrelated words or modify text.
7. Review staged character names; Cancel must leave the vocabulary unchanged. Save should accept the reviewed names.
8. Type with your usual IME. There should be no correction/selection movement during composition; checking resumes after committing it. Test F7, issue list, suggestions and dialogs with keyboard and screen reader.

Imported dictionaries require complete valid UTF-8, a bounded positive
allocation-count header, and a nonreserved language code with absolute validation
anchors. Unsavable registry names are omitted. Vocabulary edits validate a candidate
project before committing, so the 50,000-word project limit cannot make the current
project unsavable. Proofing configuration changes preserve existing document text
baselines; formatting-only edits do not discard valid diagnostics.
