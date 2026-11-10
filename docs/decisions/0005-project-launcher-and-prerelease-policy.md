# 0005 — Project launcher and prerelease compatibility policy

Status: implemented, pending physical feedback. Requested by the user before public release.

Ordinary startup should present existing projects and New/Open choices in a smaller window before the full editor. A loaded-project failure must return to that window; a blank workspace must not appear behind it. Recovery and tutorial are explicit launcher choices. File arguments and --sample retain direct development launch paths.

ProjectLauncher returns a request/path without owning story documents. MainWindow is constructed after a choice, stays hidden while loading/creating/recovering, and is shown only on success. Open/recovery/tutorial now return success values. ProjectLibrary stores bounded recents and explicit-folder discovery in application settings and creates a named Project::blank through existing ProjectStore safety rules. It does not parse manuscripts to populate the list, scan disks recursively or poll.

New-project creation never overwrites an existing file. Remove from list affects catalog preferences only. Locate removes an old missing entry only after its replacement opens. Already-current history is not rewritten on every autosave. MainWindow's document/lock ownership and the project storage schema are unchanged.

The user explicitly removed backwards-compatibility requirements for all earlier development projects and settings, including their own files. Future development can change those contracts without migration work merely to preserve unreleased data. This does not authorize deleting files or bypassing validation, digest, backup or no-fallback write safeguards. No format break is required solely to introduce the launcher; existing readers are not a compatibility commitment.

The old automatic welcome/recovery-over-editor startup is replaced by the launcher. Optional Help → Welcome remains inside an already opened editor. There is no migration from earlier workspace-only settings into recent history; a file can be browsed once or discovered from a chosen folder.
