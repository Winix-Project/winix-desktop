# Build, install and restore

The current product is **Winix Desktop 0.1.0 Beta**. The source minimum is
KDE Plasma 6.3, Qt 6.8 and KDE Frameworks/ECM 6.9. Distribution
validation and exact library ABI boundaries are recorded in [compatibility](compatibility.md).
The [current Beta receipt](release-validation-20261128.md) binds completed
installed/native/lifecycle checks to the exact installer bytes. New source or
binary changes need their own relevant acceptance.
Folder View is required for file commands and the item experience. Its desktop
item, background, drop and rename menus are in scope. Panels/widgets are excluded.

## System build dependencies

```sh
sudo apt install build-essential cmake extra-cmake-modules qt6-base-dev qt6-declarative-dev \
    libplasma-dev libkf6config-dev libkf6kio-dev libkf6service-dev libkf6i18n-dev libkf6windowsystem-dev libkf6guiaddons-dev libqt6svg6 qt6-svg-plugins \
    dpkg-dev python3 desktop-file-utils libglib2.0-bin libkf6config-bin
cmake -S . -B work/build-release -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON
cmake --build work/build-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-release --output-on-failure
```

A source build creates a native development bundle for the SDK's Plasma ABI.
For the universal release, build an ABI 7 adapter from the same source in its
native SDK, then record that adapter's package dependencies there:

```sh
python3 tools/debian-module-dependencies.py /path/to/abi7-build
```

Copy its `winixdesktop/` bundle into the baseline build environment and assemble
the single release package there:

```sh
python3 packaging/debian/build-package.py work/build-release \
    --adapter-bundle /path/to/abi7-build/winixdesktop
```

The DEB builder requires both ABIs 6 and 7, matching source identities, and diagnostic
hooks OFF in every adapter. It keeps the baseline core/tools and their baseline
dependencies. See [architecture](architecture.md) for native bundle assembly.

### Fedora SDKs and one RPM

Install the packages listed in `tools/fedora-build-dependencies.txt` inside
dedicated Fedora SDKs. The baseline SDK is Fedora 41 (Qt 6.8, Plasma ABI 6).
Configure the full common product there with:

```sh
cmake -S . -B work/build-release -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib64 \
    -DCMAKE_INSTALL_SYSCONFDIR=/etc -DBUILD_TESTING=OFF \
    -DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=OFF
cmake --build work/build-release --parallel 2
python3 tools/rpm-module-dependencies.py work/build-release
```

Configure the same source and release options in Fedora 42 for ABI 7 and
Fedora 45 for ABI 8. Those SDKs only need the
`winixdesktop-adapter-bundle` target, followed by the dependency recording
command above. Copy their `winixdesktop/` directories into the baseline SDK
and assemble:

```sh
python3 packaging/rpm/build-package.py work/build-release \
    --adapter-bundle /path/to/abi7-build/winixdesktop \
    --adapter-bundle /path/to/abi8-build/winixdesktop
```

The result is `work/packages/winix-desktop-0.1.0-0.1.beta.x86_64.rpm`. All three
adapters must have matching product/source/core identities and diagnostics OFF.
RPM records normal common dependencies and conditional native ELF requirements;
there is no separate package per Fedora release and no compilation at install.
Install it on Fedora KDE with `sudo dnf install ./winix-desktop-0.1.0-0.1.beta.x86_64.rpm`.
User activation and restoration use the same commands described below. Remove
with `sudo dnf remove winix-desktop` after disabling the integration.

`tools/fedora-native-test-dependencies.txt` lists private Wayland QA tools.
Build a separate diagnostics-enabled tree with testing ON for CTest and the
native suites; never package that tree. Each SDK and the assembled payload must
pass their release gates before delivery.

A historical workstation build downloaded missing development packages with
`apt-get download` into a project-local `work/deps/` prefix. This private cache
is not a required repository input. New builds use the documented native SDK
packages; no other Winix workspace is part of the build prefix.

## Debian package

```sh
sudo apt install ./work/packages/winix-desktop_0.1.0~beta_amd64.deb
winix-desktop --initialize
```

First-time initialization enables Winix Desktop and restarts
`plasma-plasmashell.service` for this user. It records the
previous desktop background right-button plugin and changes only that trigger
for desktop containments. Panel triggers, widgets and wallpaper are preserved.
The initial icon layout described below is applied once. Nothing is enabled
globally by the root package installation itself. Initialization runs at the
first KDE login; the command above applies it immediately. Repeating it preserves
the current selection. `winix-desktop --enable` explicitly enables it again.

The package installs a KDE autostart entry in `/etc/xdg/autostart/` to create
**This PC**, **Home folder**, **Recycle Bin** and **Settings** at each user's first
login, together with default activation for a new profile. `--enable` also
performs that initial icon setup immediately, including when
the menu is already enabled. Root package scripts never edit home directories.
The local installer creates the same four icons immediately during installation.

Artwork is copied into `share/winixdesktop/desktop-icons/` under the installed
prefix (the XDG data directory for a local installation), with the original
license and hashes in the artwork notices. No installed Explorer icon theme or
source tree is needed. This PC uses `winix-explorer thispc:/` when that optional
application is available on PATH; otherwise it opens `/` in the default file
manager. Home and Trash use native `file:` / `trash:` links. Settings runs KDE
`systemsettings`, not this plugin's activation dialog. `xdg-utils` and
`systemsettings` are explicit runtime dependencies.

Recycle Bin uses the bundled `trash-empty.svg` and `trash-full.svg`, copied from
Winix Explorer's corresponding Recycle Bin artwork. The native KDE link's
`EmptyIcon` selects the empty image; `Icon` supplies the full image. KIO reads
the existing `[Status] Empty` value in `trashrc`, including Trash locations on
other mounted filesystems. Normal native Trash operations update that state.
The active plugin also watches the state file, including its first creation,
and sends a targeted native icon-change notification for the displayed Trash
link. This covers a new profile where KDE's desktop notifier started before
`trashrc` existed. No recurring scan or shortcut rewrite is needed.

Installation upgrades an old generated Trash link only if its recorded content
hash still matches. It atomically replaces its icon fields, retains permissions,
updates the recorded hash, and preserves the existing layout request and slots.
Edited, deleted or replaced links are retained. The legacy `trash.svg` asset
remains available for existing references. Both new images and their original
license/provenance are included in the local and Debian installations.

Setup reads the user's XDG desktop directory without executing its configuration
as shell code. A disabled desktop directory (equal to the home directory) is
skipped. Existing filenames, including symlinks, are never replaced. Setup is
recorded in `$XDG_STATE_HOME/winixdesktop/desktop-icons.json`; subsequent login,
enable and installation calls preserve icons the user deleted or renamed.
The icon setup has separate state from the menu's activation/rollback state.

The initial layout uses native Columns, Align Left and manual sorting. Its first
four grid slots are This PC, Home folder, Recycle Bin and Settings, in that order
from top to bottom. Initial setup queues a request in `[DesktopLayout]` of
`winixdesktoprc`; the active plugin waits for the actual Folder View and its
listing/grid, then moves the icons through Plasma's native positioner. If the
plugin is not yet enabled, that request is applied on first activation. Existing
items occupying those four slots are moved to available slots; no files are
replaced. Native Plasma persists the resulting positions for the screen.

The request is marked complete once applied. Subsequent login, enable, restart
and reinstall preserve user changes to the layout. To explicitly restore the
initial column while Winix Desktop is active, use:

```sh
winix-desktop --arrange-desktop-icons
```

The layout command preserves icon size, wallpaper, widgets, previews, visibility
and the folder's files. Missing/deleted initial icons are not recreated by this
command. A disabled, inaccessible or incompatible Folder View retains the
request for a later activation. Icon removal cancels a pending layout request.

To remove the generated icons, use:

```sh
winix-desktop --remove-desktop-icons
```

Only files whose contents still match the generated hashes are removed. Edited
or renamed items are retained. Login setup stays disabled after this removal;
`winix-desktop --setup-desktop-icons` explicitly creates the initial set again.
Disabling the context menu alone does not remove the desktop icons.

Open **Winix Desktop** from the applications menu, or run `winix-desktop`
(equivalently `winix-desktop --settings`). The native Qt window has one checkbox,
**Enable Winix Desktop**, plus Close. It reflects the current configured menu;
checking/unchecking applies immediately through the existing activation helper
and restarts Plasma's shell. The window stays responsive during activation,
temporarily prevents another toggle or closing, and displays command/read/restart
errors. After a failed apply it rereads the configured state, including when the
configuration write succeeded but the restart failed. Reopen the settings window
after resolving an unavailable helper or a configuration read error.

A fresh local installation is enabled by default. For a system package this
occurs at first KDE login or explicit initialization. Existing installations
are migrated without overriding their current menu. Disabling keeps a persistent
initialization marker, so login and reinstallation do not enable it again.
Existing custom menu selections are restored and later native changes retained.
Desktop icons remain on disk when the checkbox is cleared.

Use `winix-desktop --status` to inspect the configured state. `--no-restart`
defers changes to the next Plasma start, including when passed with `--settings`.
Use `winix-desktop --check` for a read-only JSON report of the installed plugin,
its load result, selected and loaded Plasma ABI, adapter build version, Qt version, Qt
plugin search paths, missing runtime commands and availability of the active
Plasma user service. A successful load is a binary compatibility check; it does
not certify every Folder View operation. No Python Qt binding is needed.

Activation probes the actual plugin in a separate offscreen process before
changing the desktop selection. An incompatible local copy is reported instead
of silently accepting another system copy. The live-restart path requires an
active `plasma-plasmashell.service`; use `--no-restart` for deliberate offline
configuration. A failed or timed-out reload restores the previous menu selection
and retains its activation state. Enabling creates initial icons only after the
selection/reload succeeds. Disabling remains available even if the runtime
probe/plugin is missing or incompatible.
User-local activation state is in
`$XDG_STATE_HOME/winixdesktop/integration.json` (normally `~/.local/state/`).

Restore the previous menu before removing the package:

```sh
winix-desktop --disable
sudo apt remove winix-desktop
```

The package does not run per-user settings changes from root maintainer scripts.
If removed before disabling, reinstall and disable, or select **Standard Menu**
for the desktop's right mouse button in Plasma's desktop settings. Automatic
restoration on raw package removal is not implemented in this first version.

## User-local development installation

```sh
python3 tools/install-local.py --build work/build-release
```

Add `--no-restart` when installing into an offline user profile for the next KDE
login. This avoids contacting the user's service manager. The installer includes
the independent `winix-desktop-runtime` helper alongside the settings program.

This copies the plugin, command, native settings executable and desktop entry into independent user-local
locations, together with the bundled SVGs and a per-user autostart entry. There are
no symlinks to the source tree. First installation initializes default activation;
subsequent installations preserve the choice. Add `--enable` only to explicitly
enable an existing disabled installation. The plugin is under
`~/.local/share/winixdesktop/plugins/`. A namespaced systemd drop-in and Plasma
environment script add only that plugin search directory. Existing environment
search paths remain available. Updates replace the loaded plugin file atomically.

Remove this deployment with:

```sh
python3 tools/install-local.py --remove
```

Local removal also removes unchanged generated desktop icons and its autostart
entry. Artwork is retained if an edited generated icon still refers to it.
For the system package, remove the icons before uninstalling if desired; package
removal does not delete files in users' home directories.

Remove the local deployment before installing the system DEB or RPM, to avoid an
older user-local plugin taking precedence over the packaged plugin.

## Appearance and templates

The independent `winixdesktoprc` preference `[Appearance] Mode=Dark` (default)
uses the bundled menu colors. `Mode=System` uses the desktop palette for these
menus. Restart Plasma after changing it. No Explorer preferences are read.
The settings window manages activation only. It uses Qt Widgets already needed
by the plugin; no Python Qt binding or `kdialog` is required.

The New menu preserves folder/text/template semantics, adds the bundled Office
formats in the reference order, and retains other native templates. By default
it creates a free name asynchronously through KIO and opens the native desktop
name editor; Enter accepts and Escape retains the new item. Target/application
configuration dialogs are retained. Name reservation and non-overwriting KIO
requests handle repeated/concurrent creation. See desktop-experience.md for the
independent preferences, copied source provenance and menu coverage.

## Refresh

Refresh forwards `FolderModel::action("refresh")` for the containment whose menu
is open. Plasma's own callback calls `KDirLister::updateDirectory` on its current
directory; native F5 continues to use the existing Folder View keyboard handler.
The plugin does not recreate the view, change its URL, reset its layout, or add
another shortcut. The native action's enabled state and lifetime are followed.
An unavailable model/action disables Refresh.

The checked meta-object bridge uses the existing Plasma 6.3 Folder View QML
structure, including while icons are hidden. Recheck this bridge when porting to
another Plasma version. The isolated native test pauses directory auto-update
to prove that menu Refresh and F5 reconcile actual stale listings, and compares
manual icon slots, delegate coordinates, saved positions and display settings.
Its screenshots and `refresh-evidence.json` are saved beside the nested results.
Set `WINIX_DESKTOP_QA_DIR` to a short directory under `work/` (for example,
`work/qa/rf`) to keep a separate QA run without exceeding Unix socket path limits.
`WINIX_DESKTOP_QA_BUILD` selects a separate diagnostics-enabled build, and
`WINIX_DESKTOP_QA_SUITE=refresh` runs the focused Refresh suite. The test also
temporarily unloads the private session's KDED `desktopnotifier` module before
each stale-listing check: `desktop:/` can load it again on demand after listing.
The test restores notifications on exit; the normal desktop is never targeted.

## Diagnostics

Native QA hooks are compiled out by default. For native verification, configure
`work/build` with `-DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=ON`, build it, then run
`python3 tests/run-nested.py`. This starts a headless virtual KWin/Plasma session
on a private bus with a disposable home, clipboard owner and desktop directory.
The fake-input protocol manifest exists only in that private data directory.
No input is sent to the user's running desktop. Additional QA dependencies are
`libwayland-dev`, `libwayland-bin`, `kwin-wayland` and
`kactivitymanagerd`. `native-smoke.py` refuses to run outside the isolated runner.
The package builder refuses a build with diagnostics enabled.

The following checks the actual item-menu exclusion matrix: 30 file/folder/link/
launcher/special-icon selections with empty and populated clipboards, then five
Trash selections and real single-folder Paste/Trash/Restore callbacks:

```sh
WINIX_DESKTOP_QA_BUILD=work/build-unify WINIX_DESKTOP_QA_SUITE=menus \
    WINIX_DESKTOP_QA_DIR=work/qa/menu-check python3 tests/run-nested.py
```

Set `WINIX_DESKTOP_QA_SYSTEM=1` and a fresh QA directory for System mode.
Receipts record every actual menu; key file/folder/selection menus are captured.

To run only menu, file-operation and View/visibility checks (including a Plasma
restart), use `WINIX_DESKTOP_QA_SUITE=view python3 tests/run-nested.py`. The input
helper waits for Plasma to bind the disposable seat device before sending clicks.

## Flat View controls and icon visibility

The default icon size is **Small** (native Plasma size index 2). The plugin
applies it once per Folder View desktop on its first activation, including the
first activation after upgrading an older Winix Desktop installation. It waits
for the native view, respects immutable settings and records
`[DesktopIcons][<containment-id>] InitialSizeApplied=true` in `winixdesktoprc`.
Later size choices are preserved across login, restart, disable/enable and
reinstallation. Explicit icon arrangement also preserves the chosen size.

Icon Size, Arrange and Align no longer have nested menus. Sizes and alignment
commands forward the original Plasma action, including checked/enabled state.
Arrange Left to Right / Arrange Top to Bottom each forward their single native
row/column action and preserve alignment. Align Left / Align Right forward
only their native alignment action and preserve row/column flow. Previews and Locked retain their native functionality.

Show Desktop Icons is a persistent checkbox under View. The setting is
`[DesktopIcons][<containment-id>] Visible=true|false` in `winixdesktoprc`. It
controls the native Folder View QQuickItem, clears hidden selections, and leaves
the model, filtering configuration, desktop widgets and file contents intact.
A non-visual, right-button-only item in the same layer keeps the native context
menu reachable while the icon view is hidden. Other mouse buttons pass through.
The plugin waits for the native UI to be ready before restoring the choice.
Disabling/unloading restores the standard visible view; re-enabling reapplies
the saved preference. This bridge uses the installed Plasma 6.3 PlasmaQuick/QML
structure and requires checking when porting to a different Plasma version.
The option is unavailable if that native view cannot be located.

Bundled New icons include the same Word, PowerPoint and Excel SVG bytes as the
reference menu and Win11 folder/text/link fallback artwork. Available native
template/theme icons are retained, including their size-specific variants.
Rendering requires the distribution Qt SVG icon engine (`qt6-svg-plugins` / `libqt6svg6`),
and never loads an icon from another Winix product at runtime.
