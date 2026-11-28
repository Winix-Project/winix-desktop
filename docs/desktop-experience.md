# Desktop menu and experience coverage

Bin commands use **Move to Recycle Bin**, **Empty Recycle Bin** and
**Configure Recycle Bin…**. These labels belong to this plugin's menus. The
bin-background Empty proxy follows the native action's availability and callback;
Plasma's original action and shared KDE translations are preserved. Native
Plasma dialogs and other applications keep their own translated wording.

Winix Desktop owns its copied menu profiles, templates, artwork, preferences and
adapters. It neither loads Explorer modules nor reads Explorer configuration.
KDE Plasma 6.3.6 / Qt 6.8 / KF6 6.13 was the original integration baseline;
[current compatibility](compatibility.md) and [Beta validation](release-validation-20261128.md)
record the later native adapter coverage. Runtime transfer,
rename, permission checking, Trash and Undo remain KDE operations.

## Menus

| Desktop surface | Reference profile | Policy |
| --- | --- | --- |
| Background | A1 | Existing Winix Desktop View/Sort/Refresh/Paste/Undo/New/settings layout retained |
| One file, unknown type, application launcher or ordinary URL shortcut | A2 | Native Open/Open with; file operations; path/sharing/tags; native extras; Properties; no copy/move destination menus |
| One folder | A3 | Open/tab/window/split/Open with/terminal; available Paste; file operations; path/sharing/pins; extras; Properties |
| File or folder symlink | A4 | Show Target; folder navigation when applicable; terminal; item operations; no Create shortcut |
| Multiple files | A5 | File-operation profile; Explorer's exclusions applied before native extras |
| Multiple folders | A6 | Open/tabs/Open with/terminal; folder operations; no Paste or Places pin; native multi-rename retained |
| Mixed selection | A7 | Mixed-operation profile; native capability intersection retained |
| Trash folder background | A11 | View, Sort, Refresh; Paste, Undo, Empty; Properties; creation omitted |
| Trash item/selection | A12 | Restore; permitted clipboard/delete operations; path; Properties; generic file services omitted |
| Inline name editor | A14 | Undo/Redo; Copy/Cut/Paste/Delete/Clear; Select All, with native availability |
| Supplied Home / Settings icons | A4 / A2 with supplied-shortcut filtering | Existing opening/rename/other commands; Hide instead of removal; Properties |
| This PC desktop icon | B12 adapted to desktop | Open, supported Start/partition command, Rename, Hide and Properties |
| Supplied Recycle Bin shortcut | C4 adapted to desktop | Open, native Empty and available configuration, Rename, Hide and Properties |
| External drop | F1 | Native Copy Here, Move Here, desktop shortcut, symbolic Link Here; extras; Cancel |
| Descendant menus | Same owning surface | Open with applications retain their icons; command icons otherwise omitted, except New |

Ordinary executable/URL launchers, hidden items, read-only items
and missing/broken links use the corresponding file/folder/link profile. The
managed This PC shortcut is recognized independently of an installed Explorer.
Its existing launcher opens the installed Explorer optionally, or the default
file manager's filesystem root independently. Home/Trash links use KDE handlers;
Settings uses System Settings. This PC's primary Properties opens KDE About this
System when that module is available, matching the reference. Recycle Bin's
primary Properties targets `trash:/`. Generic Open with, compression, sharing, tags,
administrator, duplication, shortcut-creation and destination services are
omitted from these two dedicated icon menus.

The four supplied `org.winix.Desktop.{ThisPC,Home,Trash,Settings}.desktop` files
also omit Open with, Copy, Cut, Duplicate Here, Compress, Move to Recycle Bin,
Delete/Delete Permanently, Share, Assign Tags, Copy as path and Shortcut
properties, including those inside generic service containers. Recognition uses
the file identities, independent of translated or customized display names.
Hide occupies the permanent-delete position and forwards Plasma's native `del`
action, including its enabled state, permission checks and configured KDE
confirmation. It permanently deletes the selected desktop entries, never their
targets, and never moves them into Trash. Rename and the other applicable
commands remain available. The same filtering applies to a selection composed
entirely of supplied shortcuts; mixed selections retain the ordinary menu.
Deleted shortcuts remain absent under the existing one-time icon setup policy.
Ordinary files, other launchers/links and Trash contents keep their current
operations. No new icon visibility preference is used.

The copied JSON supplies ordering, not all of Explorer's removal policy. The
independent `itemmenus.cpp` also applies the host's exclusions before lookup and
before wildcard extras: Copy To, Move To, split-view copy/move destinations,
Activities, Move to New Folder and slideshow providers
are omitted throughout item menus, including when nested in a generic Actions
container. Empty containers/separators are removed. File, multiple-file and
mixed selections omit Open in Terminal; every multiple selection omits Paste.
Single folders and folder links retain Paste only when the native action is
available. Item menus omit Create New, and single links omit Create shortcut.
Duplicate uses the reference label Duplicate Here. Unknown providers remain
available for ordinary file/folder/link/selection menus. Trash contents instead
use only the reference Restore/clipboard/permanent-delete/path/Properties set;
This PC and Recycle Bin use their explicit desktop profiles.

Matching uses stable native action identities where available and the owning
KDE translation domains for unnamed providers. Filtering does not delete or
trigger the native action, change its availability, or filter application,
tag, template or sharing commands inside their own submenus. Forbidden
destination services are also removed from generic service containers.
The separate desktop background, inline editor and native drop profiles keep
their own rules. No Explorer source or configuration is loaded at runtime.

Commands are real operations. Installed KDE extensions such as Compress, Share,
Assign Tags and other services keep their callbacks and availability. Local-only
services receive the physical file URLs, as in Explorer, and are merged with
native services without duplicate commands. Unsupported
services are not fabricated. Start pins use KDE Activities favorites; application
desktop entries are copied into this product's own namespaced launchers before
pinning. Places pins use KFilePlacesModel. Sharing is offered when KDE's Samba
properties plugin is installed. Ordinary file launchers do not gain folder pins.
Desktop shortcuts use Type=Link; Link Here
remains the native filesystem symbolic-link operation. Source files and clipboard
are preserved by shortcut creation. Pinning changes a preference only when its
command is explicitly selected.

Folder tab/window/split commands invoke an installed Winix Explorer or Dolphin;
tab commands use its existing D-Bus window where available. The native default
Open action remains bold and retains its callback, with a named application
entry forwarded from Open with. Files without an associated application keep
only the native Open with chooser. Executable service commands such as Run In
Konsole retain their callbacks even when they share a terminal icon. Trash Cut uses Plasma's native clipboard
encoder and KDE's cut metadata. Its URL payload retains `trash:/` rather than
physical/portal paths so KIO removes the matching Trash entry and metadata;
Paste and transfer remain KIO operations.

New retains the native template/theme icon selection, including size-specific
theme variants. Bundled artwork is used when an icon is absent. HTML File is
omitted by template identity; Link to Location (URL) remains available even when
the installed theme gives it the same icon.

Tabs, split panes, column headers, breadcrumb/history/Places-panel menus and the
Explorer dashboard's drive/network management surfaces belong to the Explorer
window. They are not desktop surfaces. Their absent host UI is not recreated by
this containment plugin. Drives or network folders displayed through an ordinary
desktop URL/link retain their actual installed KDE service actions.

## Experience

| Feature | Desktop behavior |
| --- | --- |
| New item naming | Available default names; no name-only popup; native in-view rename after successful KIO creation |
| Office formats | Local bundled DOCX/PPTX/XLSX templates, same create/rename flow |
| Name collisions | Asynchronous existence checks, reserved candidates and non-overwriting creation; repeated defaults use (1), (2), etc. |
| Enter / Escape | Commit through native rename / retain the newly created default item |
| Same-folder paste | Copy suffix before the last file extension; directories retain their complete basename; concurrent names reserved |
| Other paste | Cut, foreign-directory conflicts and non-file clipboard payloads keep native handling |
| Clipboard updates | Refresh native action availability, including before opening a context menu |
| Item highlight | Full native item frame; Dark uses translucent white (15% hover, 30% selected), revealing the wallpaper; normal icon colors/native selection mechanics; System follows the theme |
| Drag rectangle | Dark uses #400078d7 fill and #0078d7 one-pixel border; native geometry/animation/selection retained |
| Rename appearance | Dark: one-logical-pixel square white frame, symmetric one-pixel padding, #0078d7/white selection; pixel-aligned label position, fixed width and actual wrapped text height with shrink; native extension handling retained |
| Multiple-item rename | Native KDE batch rename dialog for F2 and Rename, matching Explorer; single items stay inline |
| Folders | Bundled yellow plain-folder icon; previews and specialized folder artwork remain native |
| Scrollbars | Dark 5.6/7.6 logical-pixel neutral thumbs, preserving the native hit area and input; System retains native appearance |
| Alt + double-click | Native Properties for the clicked item; ordinary activation and other modifiers retained |
| Folder hover previews | No native arrow button or preview popup; ordinary icon selection/activation/context menus retained, in both Dark and System |
| Item hover tooltips | No name/type/size tooltip for files, folders or shortcuts, including truncated labels; native hover tracking retained in both Dark and System; native tooltip binding restored when the plugin is removed |
| Focus underline/selection mode | Plasma already supplies neither Explorer's dotted name underline nor its selection-mode bars |

Pane dividers, tabs, title bars, status/detail/checksum/preview panels have no
counterpart in a desktop containment. Their Explorer implementations are not
loaded. The desktop wallpaper and application-wide palette are not changed.

## Independent preferences

`winixdesktoprc` contains:

```ini
[Appearance]
Mode=Dark

[Experience]
InlineNewItemNaming=true
AutoNameSameFolderCopies=true
FullItemSelection=true
AltDoubleClickProperties=true
```

All four experience defaults are true. New-item and paste preferences are read
for new operations; highlight and Dark/System appearance load when the plugin
attaches. Restart Plasma after changing visual preferences. The settings window
continues to manage the separate Enable Winix Desktop checkbox.

The appearance adapter applies reversible bindings only inside the native
desktop view. Unloading restores native rendering and paste-action callbacks.
Native menu objects, dynamic checked/enabled state and extra commands survive
layout changes. Input routing uses the current desktop/window and exact native
action identities; panels, widgets and unrelated windows are excluded.

Wayland naming captures an xdg activation token from the menu's input event
before its surface closes. The token activates the desktop editor after KIO
creation succeeds. Creation errors do not open a name editor. A hidden or
unsupported view is not replaced with an application-wide overlay.

## Verification

```sh
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/experience" WINIX_DESKTOP_QA_SUITE=experience \
  python3 tests/run-nested.py
```

The native suite uses a private D-Bus/KWin/Plasma session, disposable desktop and
clipboard owner, and one persistent fake-input device. It prevents private
welcome/session-restore windows from covering the fixture desktop. No input is
sent to the user's running desktop. Final observed results and remaining
platform limits are recorded in the development log.

The inline editor is a local Plasma-derived component. Commits use
`KIO::moveAs` and record a Rename command, as Explorer does, instead of
KDirModel 6.13's SimpleJob path. This preserves actual operations for Undo.
Creating and then naming an item records two KDE operations: Undo restores its
default name, then a second Undo removes the newly created item. Existing
items receive the ordinary rename Undo operation. Native position notifications
continue through the current Folder View model.
