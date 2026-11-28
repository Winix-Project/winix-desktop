# Source and asset provenance

Winix Desktop 0.1.0 Beta is an independent project. Its implementation is licensed
GPL-2.0-or-later. The menu geometry/renderer and Office-template handling were
adapted from the existing Winix Explorer menu implementation as a local source
snapshot on 2026-11-22. Those files already declared GPL-2.0-or-later. The copied
and adapted implementation is maintained here; no Explorer source directory,
binary, configuration, runtime provider, or shared Winix package is accessed.

The independent menu colors freeze the reference background #2c2c2c, border
#4b4b4b, hover #414141, text #ffffff, disabled #969696, separator #404040.
The renderer preserves the reference 12 logical-pixel font, 25 logical-pixel
minimum row height, 220 logical-pixel minimum content width, 32 logical-pixel
label inset and thin device-pixel separator/border drawing. Longer labels may
increase a menu's width. Appearance is applied per menu, never globally to Plasma.

The three blank Office templates are copied into the project's resources and
compiled into the plugin. Their content hashes are:

| Resource | SHA-256 |
|---|---|
| `resources/templates/blank.docx` | `7ed21fab7fff77345e1e9e8483c36f280f8135658ca0beded48dc360bcc57ce3` |
| `resources/templates/blank.pptx` | `fbe0220d5b95d77f43e56c39b5048b7f103d02bbe4dae984df6505674a65b2fd` |
| `resources/templates/blank.xlsx` | `abf5279e476b41500366c5706946bb9787fc413c13331b0143030103bd40f836` |

The host integration uses the installed KDE public APIs. Original owning sources
were reviewed at the installed Plasma versions:

- https://github.com/KDE/libplasma/blob/v6.3.5/src/plasmaquick/plasmoid/containmentitem.cpp
- https://github.com/KDE/plasma-workspace/blob/v6.3.6/containmentactions/contextmenu/menu.cpp
- https://github.com/KDE/plasma-desktop/blob/v6.3.6/containments/desktop/package/contents/ui/FolderViewLayer.qml
- https://github.com/KDE/plasma-desktop/blob/v6.3.6/containments/desktop/plugins/folder/viewpropertiesmenu.cpp

View/Sort separation recognises the native sort group's KDirModel sentinel
rather than translated labels. This native menu structure is a tested Plasma
6.3 compatibility assumption and should be rechecked when updating Plasma.
No Plasma or KIO library is replaced or bundled in the binary package.

`tests/protocols/fake-input.xml` is a test-only KDE plasma-wayland-protocols
snapshot from `src/protocols/fake-input.xml`, copyright Martin Graesslin (2015),
LGPL-2.1-or-later. Its original notices and the LGPL-2.1 license are retained.
It is used exclusively in the isolated QA compositor, never in installed code.

## Historical engineering milestones

The version labels in the following provenance sections are the development
labels used when each component was added. They are origin records, not public
releases or a claim that 0.1.0 Beta follows that numeric ordering. Original
component notices, source hashes and actual historical binary identities are
preserved. Current combined/component licensing is summarized in the
[license map](licensing.md).

## 0.1.1 bundled New-menu artwork

`resources/icons/` contains actual SVG files rather than theme/source-tree
symlinks. The three Office icons are byte-identical to the reference Winix
context New menu. Folder, text, empty-file, symlink and application-link artwork
comes from the same installed Win11 icon theme used by that menu. Resource
filenames, origin descriptions and SHA-256 hashes are recorded in
`resources/icons/provenance.json`. Win11's original GPL-3.0 COPYING and AUTHORS
are retained beside the assets and installed with the package documentation.
The code remains GPL-2.0-or-later; the combined plugin with GPL-3.0 artwork is
distributed under GPL-3.0. This does not add any other Winix package dependency.

## 0.1.2 initial desktop artwork

`resources/desktop-icons/` contains four independent, non-symlink SVG snapshots.
This PC, Home and Trash are copied byte-for-byte from Winix Explorer's
`changes/additions/assets/icons/places/This-PC.svg`, `Home.svg`, and
`RecycleBin-empty.svg`. Their recorded upstream is the Win11 icon theme at
revision `a5b460a407da143b32f19a503d7fcebb3edf2371`, respectively
`src/apps/22/applications-system-symbolic.svg`,
`src/places/scalable/user-identity.svg` and `src/places/scalable/user-trash.svg`.
Settings is a snapshot of the installed Win11 theme's
`apps/scalable/preferences-system.svg`. All four are GPL-3.0; the retained
Win11 COPYING and AUTHORS apply. Their source descriptions and SHA-256 hashes
are in `resources/icons/provenance.json`, under `../desktop-icons/` keys.

These desktop SVGs are installed as ordinary package files because Plasma
reads desktop-entry artwork outside the plugin. The desktop launchers use
absolute paths to that installed copy. No other Winix project is required for
the artwork, installer or native Home/Trash/Settings behavior. The optional
This PC launch uses the installed `winix-explorer` public command through PATH, with
the default file manager's filesystem root as an independent fallback.

## 0.1.4 dynamic Recycle Bin artwork

`resources/desktop-icons/trash-empty.svg` and `trash-full.svg` are byte-identical
copies of Winix Explorer's `changes/additions/assets/icons/places/`
`RecycleBin-empty.svg` and `RecycleBin-full.svg`. Their original Win11 sources are
`src/places/scalable/user-trash.svg` and `user-trash-full.svg` at revision
`a5b460a407da143b32f19a503d7fcebb3edf2371`. Both are GPL-3.0; retained Win11
COPYING/AUTHORS cover them. Independent copied files, upstream revision and
SHA-256 hashes are recorded in `resources/icons/provenance.json`. The prior
`trash.svg` snapshot is retained for compatibility with existing references.

The native link convention was verified against KDE KIO 6.13's
[KFileItem desktop-file icon selection](https://github.com/KDE/kio/blob/v6.13.0/src/core/kfileitem.cpp),
[Trash state updates](https://github.com/KDE/kio/blob/v6.13.0/src/kioworkers/trash/trashimpl.cpp)
and Plasma 6.3.6's
[DesktopNotifier](https://github.com/KDE/plasma-workspace/blob/v6.3.6/kioworkers/desktop/desktopnotifier.cpp).
`EmptyIcon` is a KDE-specific legacy key rather than an X-prefixed freedesktop
extension. The focused validation allows only that known validator diagnostic;
all other desktop-entry diagnostics still fail. Runtime selection, notifications
and file operations remain KDE-owned.


## 0.2.0 independent desktop item menus and experience

Copied from the active Winix Explorer source snapshot on 2026-11-22:

- `context-menu/src/windows-commands.json` → `resources/menus/windows-commands.json`.
  `src/itemmenus.cpp` adapts its command matching, grouping and label restoration
  to native Plasma action identities. Source algorithm: Context Menu's
  `menureview.cpp::Layout::arrange`, GPL-2.0-or-later. Desktop-only This PC/Trash
  entries preserve operations on the actual shortcut instead of inventing a host
  sidebar. Open-with grouping, folder favorites and sharing are adapted from
  `winixexplorercontextmenu.cpp`; launcher favorites follow `storage/startpinning.h`.
- `changes/additions/src/winixexplorernewfilemenu.{h,cpp}` →
  `src/desktopnewfilemenu.{h,cpp}`, renamed to avoid native/Explorer symbol
  collisions. The original KIO code retains David Faure and Sven Leiber's
  copyright and `LGPL-2.0-only OR LGPL-3.0-only` license. Desktop supplies its
  own preference and observer wiring; all Explorer host/export dependencies
  were removed. `newfilemenuutils_p.h` retains Anthony Fieroni and Ahmad Samir's
  LGPL-2.0-or-later notice. `defaultitemcreation_p.h` is the GPL-2.0-or-later
  copied creation policy. The LGPL-3.0 text is bundled and installed under
  the product documentation's licenses directory.
- `explorer-experience/src/samefolderpaste.{h,cpp}` → standalone
  `src/samefolderpaste.{h,cpp}`, GPL-2.0-or-later, with its namespace changed.
  No transfer engine or conflict-handler library is linked from Explorer.
- The local `resources/qml/Experience.qml` implements desktop adapters for
  Explorer's full-item highlight, inline rename, drag rectangle, plain folder
  artwork and scrollbar behavior. Its Dark tokens/thickness values are copied
  from `explorer-experience/colors/dark-tokens.json`, the captured dark palette
  and `scrollbarstyle.cpp`. It is new GPL-2.0-or-later code; it does not replace
  the system's Plasma QML package. Existing bundled folder artwork is reused.

Original source SHA-256 values and exact copy paths are retained in the QA
receipt `work/qa/unify/copied-source.json`. These are provenance only: build and
runtime paths are entirely inside this project or installed KDE dependencies.
No source snapshot revision was available for Explorer; no commit is implied.

The versioned native integration was checked against Plasma 6.3.6 FolderModel,
FolderView/RenameEditor and ContainmentItem, KIO 6.13 DropJob, and KDE's public
KWindowSystem/KWaylandExtras activation API. Reference sources include
[Plasma desktop containment](https://github.com/KDE/plasma-desktop/tree/v6.3.6/containments/desktop),
[KIO DropJob](https://github.com/KDE/kio/blob/v6.13.0/src/widgets/dropjob.cpp) and
[Plasma's desktop view](https://github.com/KDE/plasma-workspace/blob/v6.3.6/shell/desktopview.cpp).
The checked QObject bridge requires review on a different Plasma major/minor
version; the plugin does not compile or patch the system containment.

The bundled `resources/qml/RenameEditor.qml` is adapted from Plasma Desktop
6.3.6's `contents/ui/RenameEditor.qml`, copyright Eike Hein (2014–2015),
GPL-2.0-or-later. The System geometry, extension selection, wrapping and scrolling are
retained; the commit signal uses this project's KIO CopyJob rename policy.
The native Folder View editor property is restored on unload.

Dark rename geometry was updated on 2026-11-22 against the current Explorer
QWidget editor: one-logical-pixel symmetric frame padding, pixel-aligned label
origin, fixed label width and actual wrapped text height. This is an independent
QML implementation, checked against a standalone QWidget reference; no Explorer
binary, source path or settings are accessed by the installed desktop plugin.

## 2026-11-22 item-menu exclusion parity

The item policy in `src/itemmenus.cpp` additionally adapts the active Explorer
host's GPL-2.0-or-later `work/source/src/winixexplorercontextmenu.cpp`, specifically
`addAdditionalActions` (provider and terminal exclusions),
`addDirectoryItemContextMenu` (no item Create New), `createPasteAction` (available
single-folder Paste), the constructor's Create shortcut surface selection and
`addTrashItemContextMenu` (dedicated Trash commands). The copied JSON remains
byte-identical to the reference; it alone never contained these host policies.
The two special desktop icons keep explicit adapted profiles for their location
and actual shortcut, excluding unrelated file-service actions. Current source
hashes and copy verification are recorded in
`work/qa/menu-parity-20261122/reference-audit.json`; no source revision is implied.
The installed plugin remains independent and has no new dependency.


## 2026-11-22 native visual parity correction

`src/desktopexperience.cpp` independently adapts the current Explorer host's
`addOpenWithActions` and `groupOpenWithApplications` behavior, retaining the
native default action and application callbacks. Folder navigation uses installed
file-manager command/D-Bus interfaces; no Explorer binary is linked. Physical-file
service URL normalization uses KFileItemActions and keeps native service actions.
Copy/move destination services are excluded before generic extras and recursively
inside generic service containers. Native drop labels are retained.

`src/menubuilder.cpp` identifies the excluded HTML template by its desktop entry
and preserves native theme/template icons, including size-specific artwork.
Bundled Office and fallback icon provenance above remains applicable. The URL
location template is retained even when it shares the HTML icon.

The optional QA reference is compiled from the actual current Explorer host and
loads a freshly built copy of its current Context Menu plugin, exclusively in a
private diagnostic session. Neither reference code nor configuration becomes a
Desktop build/runtime dependency. Source hashes and copied-rule equality are in
`work/qa/menu-visual-20261122/reference-audit.json`; optional capture/reference
scripts and final paired image receipts are recorded in the development log.

## 2026-11-26 independent environment runner

`tools/run-environment.py` adapts the disposable filesystem/Bubblewrap/fakeroot
pattern from Winix Explorer's `tools/release_environment.py`, inspected on
2026-11-26 with SHA-256
`1cff885c4e0af3aa54fa75366651d66899fa626fe2c89e3b9835415e3ebd5ada`.
The adapted development tool retains GPL-3.0-or-later licensing. It is maintained
within Desktop and imports no Explorer module or shared package. No Explorer
runtime, configuration, source tree or build filesystem is needed by the
installed Winix Desktop product.

The click-target refresh in `src/folderviewbridge.cpp` and its guarded routing in
`src/desktopplugin.cpp` independently adapt the native hit-test/blank-area
selection behavior observed in Plasma Desktop 6.3.6's `FolderView.qml`, compared
with the installed Ubuntu 25.04 Plasma 6.3.4 file. The upstream file credits Eike
Hein (2014–2015) and Harald Sitter (2023), GPL-2.0-or-later. The adapter keeps that
license and does not replace or modify the system's Plasma QML files.


## 2026-11-26 multi-ABI integration

The dispatcher, ELF inspection, bundle assembly/validation and private shared-core
boundary are original Winix Desktop integration. They use KDE's public
KPluginFactory, Qt plugin loader and system libraries without copying Plasma
libraries into the product. The earlier independent Folder View/KNewFileMenu
adaptations retain their original notices.

Delegate capability updates were checked against the official Plasma Desktop
[6.7.5 FolderItemDelegate.qml](https://invent.kde.org/plasma/plasma-desktop/-/blob/v6.7.5/containments/desktop/package/contents/ui/FolderItemDelegate.qml):
the adapter accepts required roles and labelArea without depending on the old
implicit model object or label/name aliases. No installed Plasma QML is edited.
Directory creation identifies Directory.desktop independently of the private
resource URL's spelling. Trash Cut retains the native callback/encoder, then
uses the public KUrlMimeData/KIO clipboard contract to preserve worker-level
move cleanup. These changes do not incorporate a new external runtime.

Native tests use KDE's documented development-only
[KWin permission escape hatch](https://github.com/KDE/spectacle) in a disposable
headless compositor to authorize their fake-input client. This environment
variable and test protocol manifest are never installed as product settings.

## 2026-11-27 Fedora and newer native Folder View

RPM assembly, conditional dependency generation and copy-on-write environment
support are maintained in this project. They import no Explorer runtime/build
module. The lower SDK and VM images used as development references are mounted
read-only; all Desktop provisioning and testing use private writable overlays.

The typed editor, bound component context and delegate-frame capability bridge
were checked against official Plasma Desktop 6.8.3
[FolderView.qml](https://github.com/KDE/plasma-desktop/blob/v6.8.3/containments/desktop/package/contents/ui/FolderView.qml),
[RenameEditor.qml](https://github.com/KDE/plasma-desktop/blob/v6.8.3/containments/desktop/package/contents/ui/RenameEditor.qml)
and [FolderItemDelegate.qml](https://github.com/KDE/plasma-desktop/blob/v6.8.3/containments/desktop/package/contents/ui/FolderItemDelegate.qml).
The bridge creates the installed native editor through its own factory; it does
not copy or replace the newer system QML files. The older adapted editor retains
its existing GPL notices. Selection-to-grid mapping and untyped-null handling
are original guarded integration code.

Private C++ visibility and explicit Winix exports prevent Qt inline container
implementation interposition across SDKs. No Qt implementation was copied.
Native provider-owned QWidgetAction instances stay attached while normal menu
actions are reordered. The native drag test obtains KWin window coordinates
through documented scripting `callDBus`, rather than parsing debug log output.

Private QA uses a minimal Folder View desktop and the installed solid-color
wallpaper plugin. This removes a dependency on a distribution's default wallpaper
image and unrelated panel applets; no production wallpaper or panel is changed.
