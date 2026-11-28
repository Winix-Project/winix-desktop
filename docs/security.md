# Security model and maintenance

Winix Desktop is a per-user Plasma integration. Its plugin executes inside the desktop shell with the user's permissions. An adapter boundary is not process isolation or an OS sandbox. KDE/KIO owns file I/O, permissions, conflict and authorization dialogs, Trash and Undo.

The bundle manifest binds product version, source identity, core ABI and payload hashes. Runtime selection checks contained module paths, active Plasma ABI and the matching adapter. The separate offscreen runtime probe instantiates the installed plugin before activation; it is a compatibility check, not proof that every private Folder View contract is safe.

Private QML/view discovery checks capabilities and preserves native handling when required hooks are absent. Future changes in Plasma require native interaction tests and, where necessary, a new tested adapter. Normal distribution updates maintain system Qt/KDE libraries; Winix package updates maintain its own core, adapters and copied resources.

Root package installation does not rewrite user profiles. Per-user enable/disable records and restores the prior background-menu choice and restarts the user's Plasma shell when requested. Raw package removal does not automatically restore that choice: disable first. Existing desktop files and user-modified generated shortcuts must survive lifecycle operations.

The supplied shortcut Hide command permanently removes the selected launcher file through native KDE handling, leaving its target intact. Ordinary files retain their native deletion semantics. Commands should not be tested against personal data.

Use only trusted builds and reviewed source/resources. Source checks reject common credentials, unapproved binaries/media and personal paths; they cannot prove the absence of all defects or recognize every secret drawn in an image. Keep diagnostic hooks disabled in public release adapters and private native test input inside disposable sessions.

See [provenance](provenance.md), [compatibility](compatibility.md) and [current validation](release-validation-20261128.md) for exact component scope and evidence.
