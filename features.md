# Winix Desktop features

Winix Desktop 0.1.0 Beta enhances native KDE Plasma Folder View. KDE continues to own file I/O, permissions, conflicts, Trash, Undo and native callbacks. The project contains its own runtime, artwork, templates and preferences.

## Menus and appearance

- Grouped background commands: View, Sort by, Refresh, clipboard/Undo/terminal, New, display/personalisation and edit mode.
- Context-specific file, folder, symlink, launcher, multiple-selection, Trash and supplied-shortcut menus.
- Compatible installed KDE service actions, including Open with, Compress and sharing where available.
- Coordinated appearance for background, item, drop and inline-name editing menus; shortcut hints and mnemonic underlines are hidden while native shortcuts remain functional.
- Native checkmarks, radio indicators, submenu arrows, enabled state and callbacks.
- Independent Dark/System preferences and per-menu styling. Panels, widgets, wallpaper and Plasma's application-wide palette are preserved.

## View and desktop layout

- Seven native icon sizes in a flat View menu.
- Horizontal rows or vertical columns, independently combined with left or right alignment.
- Native previews and locking controls.
- Persistent Show Desktop Icons control without deleting files, resetting the model or hiding widgets.
- Reachable background menu while the file view is hidden.
- One-time Small icon size and initial shortcut placement; later user choices are retained.

## Creating and naming

- Folder, plain text, DOCX, PPTX and XLSX creation, plus applicable native templates.
- Independent bundled blank Office templates and fallback artwork.
- Available default names with in-place editing after successful creation; Enter commits, Escape retains the default item.
- Native target/options dialogs for commands that need more than a name.
- Same-folder copy naming with ` - Copy`, ` - Copy (2)` and subsequent names; ordinary Cut and other-folder conflict handling.
- Inline single-item rename and native multiple-item rename; KDE Undo remains available.
- Native drop choices for copy, move, link and cancellation, with a desktop-shortcut command for applicable local sources/destinations.

## Desktop item experience

- Full-item hover/selection highlights without recoloring icons.
- Translucent Dark highlights and blue drag-selection rectangle.
- Square Dark rename frame, native extension selection and text-fitted editor height.
- Yellow plain-folder artwork while retaining thumbnails and specialized folder icons.
- Dark scrollbar feedback, with native hit areas and input.
- Alt + left double-click for the clicked item's Properties.
- Suppressed folder hover preview controls and file/folder/shortcut tooltips.

## Supplied shortcuts

- Initial This PC, Home folder, Recycle Bin and Settings shortcuts with independently bundled SVGs.
- Dynamic empty/full Recycle Bin artwork.
- Existing user files, renamed/deleted shortcuts and later positions are respected.
- Hide removes only a supplied shortcut file through KDE's normal confirmation and permission handling.
- This PC opens `thispc:/` with an installed Winix Explorer; otherwise it uses the default file manager's root view.
- Native Home/Trash handlers and System Settings remain available independently.

## Activation and compatibility

- Native settings window with one Enable Winix Desktop checkbox, plus command-line controls.
- First per-user initialization at KDE login, with later disabled choices preserved.
- Reversible previous-menu selection; enable/disable applies through a Plasma shell restart.
- Read-only installed runtime preflight and explicit incompatible-bundle diagnostics.
- Common core with automatically selected prebuilt Plasma adapters: ABIs 6/7 in DEB, 6/7/8 in RPM.
- No runtime source acquisition, compilation, shared Winix package or required Explorer installation.

Exact exercised library states are in [current Beta validation](docs/release-validation-20261128.md). The [experience reference](docs/desktop-experience.md) retains full policy and settings details.

## Boundaries

Folder View is required. Future Plasma private-QML or ABI changes need review and a tested product update; selection cannot guarantee an unknown future interface. The installed plugin runs in Plasma's process and retains the user's permissions. Other desktop environments, physical multi-monitor acceptance and other CPU architectures are not certified by the recorded checks.

Disable the integration before removing a system package; raw package removal does not automatically restore per-user menu selection. Wallpaper and the overall desktop theme shown in screenshots are example configuration.
