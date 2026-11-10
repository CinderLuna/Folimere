# Project launcher

Ordinary startup shows **Folimere — Projects** before constructing/showing the editor.
Recovery and tutorial are explicit choices; Help → Welcome is optional inside the editor.
Command-line project paths and `--sample` bypass selection; failed explicit Open returns
to the launcher after an error. Closing the launcher exits without a blank editor.

## Library and presentation

ProjectLibrary combines up to 30 successful Open/Save recents with `.folimere` files directly
in the selected folder (initially Documents/Folimere). Discovery reads names/timestamps,
not manuscript contents; no recursive scan/network/polling. Path identity resolves existing
files/parents and aliases as described in [architecture](ARCHITECTURE.md).

The slate/charcoal launcher uses `assets/brand/startup-banner.svg`, centered-cropped rather
than stretched, with real branding text. Recent rows group by local file modification date:
Today, This week, This month, Older, Missing files. These are not last-opened dates.
The inset list has name/elided parent folder, full localized timestamp and full-path tooltip.
Group rows use native arrow navigation and cannot open as files. Refresh retains selection
and collapsed groups within the current window. Get started provides the empty introduction.
New/Open stay anchored above the footer; tutorial/folder controls remain below.

Select/activate a row or use Open. Selected project options contains Locate missing project
and Remove from list; unavailable commands disable. Escape/native Close dismiss selection.

- Successful editor Open/Save records history; unchanged autosave history causes no rewrite.
- Choose projects folder changes direct discovery; outside files remain in recents.
- Missing recents remain listed. Locate removes the old entry only after replacement Open
  succeeds; failure/cancel preserves it.
- Remove hides the shortcut/discovery entry, never deletes the file. Explicit Open restores it.

## Safe creation

New project asks for name/location, derives a suggested filename and allows changing it.
The chosen title is stored, rather than retaining Untitled novel. Create validates current
Project::blank records, takes a cooperative lock and writes through ProjectStore with an
empty overwrite digest and no direct fallback. Existing valid/malformed/unsupported targets
are refused. Missing parent directories are created only on explicit Create. Failure retains
input with an actionable error; Cancel creates nothing. Show editor only after successful load.

## Recovery, tutorial and ownership

An inactive checkpoint exposes Recover interrupted session prominently above the list.
Review Cancel returns here; accepting opens a dirty copy for inspection/Save As. Normal
[checkpoint loss/retention limits](features/PROJECT_FILES_AND_RECOVERY.md) apply.
Try the tutorial creates/resumes an independent synthetic practice project and guided tour;
errors return here. Neither path bypasses validation or locks.

ProjectLauncher owns selection/create UI; ProjectLibrary (Qt Core application layer) owns
settings/catalog/discovery/safe create. A hidden candidate MainWindow owns loaded records,
documents and lock, and appears only on success. Failed/canceled candidates are destroyed
before returning to selection. Closing the editor uses its normal unsaved-edit guard.

Earlier development projects/settings have no compatibility guarantee; this does not permit
destructive rewrites/deletion of unsupported data. See [decision 0005](decisions/0005-project-launcher-and-prerelease-policy.md)
and [manual acceptance](VALIDATION.md#physical-acceptance).
