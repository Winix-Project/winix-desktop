# Development log

Current public identity: **Winix Desktop 0.1.0 Beta**, package and launch command
**winix-desktop**. The [current Beta receipt](release-validation-20261128.md)
records the accepted installer hashes and completed checks. Dated entries retain
earlier engineering versions, pending stages, failures and their later fixes;
actual historical binary names and hashes are not rewritten. Raw QA, profiles,
desktop captures and before-copies remain local. Local validation is separate
from public release publication.

## 2026-11-22 15:10 — Winix Desktop 0.0.10 (Africa/Tunis)

### Reason and scope

Create the first independent Winix Desktop prototype with the requested desktop
background menu. Match the reference menu's appearance and New-item policy while
requiring no other Winix product or shared Winix package. This work does not
modify the Explorer project or replace any distribution Plasma/KIO component.

### Behavior and implementation

- `src/desktopplugin.{h,cpp}` and `src/metadata.json` implement the public Plasma
  ContainmentActions plugin `org.winix.desktop.contextmenu`. The plugin supplies
  the complete background action order using the existing Folder View.
- `src/menubuilder.{h,cpp}` presents View, extracted Sort by, inert Refresh,
  separator, Paste, Undo, Open in Terminal, separator, New, separator, Display
  settings, Personalise, separator, Enter Edit mode. Native actions retain their
  callbacks and enabled/checked state through forwarding actions. Terminal opens
  in the actual local desktop folder; Personalise uses the native configuration
  action; edit mode uses the native Corona action; display settings launches the
  native KScreen module. Unsupported/policy-restricted actions are disabled.
- `src/menustyle.{h,cpp}` owns the copied/adapted renderer and independent palette.
  Geometry matches the reference menu; all separators are thin. Only the two
  settings commands draw icons. Check/radio marks and submenu arrows remain.
  Shortcut hints and mnemonic underlines are hidden recursively; native shortcut
  handlers are retained. Style changes are restricted by an instance-specific
  menu marker and do not alter the Plasma-wide palette.
- `src/officetemplates.{h,cpp}` and `resources/templates/` bundle all three Office
  templates. New uses Folder, separator, Text Document, Word, PowerPoint, Excel,
  then remaining native templates. Native folder/text creation and dialogs are
  forwarded. Office creation uses KIO, non-overwriting writes, native errors,
  directory notifications and the native file-Undo manager.
- `winixdesktoprc` is the independent appearance configuration. Dark is default;
  System uses native colors. No Explorer preference or color provider is read.
- `tools/winix-desktop` manages per-user activation and records/restores the prior
  right-button plugin. Later manual selections are preserved. Its small settings
  launcher uses KDialog. `tools/install-local.py` copies complete runtime files,
  updates the library atomically, scopes the plugin search path to Plasma, and
  removes its own files while restoring the prior selection.
- `CMakeLists.txt` and `packaging/debian/` build an independent native plugin and
  binary Debian package. Distribution dependencies are determined with
  dpkg-shlibdeps. Release builds omit the QA methods and do not contain RPATHs
  into a source/build/dependency workspace. The package builder refuses a
  diagnostics-enabled build. License and provenance are included.

### Verification and QA-driven fixes

- Release CMake build and the three CTest checks passed: menu ordering/state and
  callback contracts; plugin load/unload with owned and externally styled menus;
  real KConfig activation/rollback in a disposable profile.
- Native checks in a private, headless KWin/Plasma Wayland session passed: actual
  file copy/paste and Undo, source preservation, actual folder/text creation and
  bundled DOCX/PPTX/XLSX creation, ZIP member validation, and native Undo for each
  created item. Temporary items were removed. Clipboard state belongs to that
  isolated session and is restored by a separate clipboard-owner process.
- Repeated native popup openings and root/View/Sort/New render captures were
  checked. Outputs are under `work/qa/nested/`. The root contains exactly two
  rendered command icons, and all inspected submenus hide icons and shortcuts.
- Initial QA exposed a shutdown lifetime bug: menu destruction callbacks could
  access an already-destroyed derived-member map. The destructor now disconnects
  menu callbacks before destroying member widgets. A focused plugin-unload
  regression exercises this ordering and checks external-style restoration.
- An early in-process clipboard probe was unsuitable for Wayland and caused a
  temporary hang during live testing. It was removed. Interactive QA now runs
  only in a disposable compositor/bus/profile, with its own clipboard owner.
  The smoke test refuses the normal desktop environment. Cold native naming
  dialogs are handled after NameFinderJob and filename validation complete.
- A binary package was unpacked and loaded with the Explorer source directory
  hidden by a mount namespace and with ordinary system libraries only. The
  final package is rechecked the same way. Source/runtime audits contain no
  Explorer build paths, linkage, palette provider or shared Winix dependency.
- The independent release plugin is copied into the user's local installation
  and enabled on the main desktop. The test-only service environment is removed.
  Other suite source trees remain unchanged.

### Reproduction

Follow `docs/build-and-install.md`. Standard checks:

```sh
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-release --output-on-failure
python3 tests/run-nested.py
python3 packaging/debian/build-package.py work/build-release
```

The nested check requires a separately configured diagnostics-enabled
`work/build`; the installed/release build uses diagnostics OFF. Test source and
protocol notices are retained under `tests/`. The first source snapshot is in a
new Git repository on branch main; no commit has been created.

### Limits

Target tested: Debian 13 amd64, Plasma desktop/workspace 6.3.6, libplasma 6.3.5,
Qt 6.8.2 and KF6 6.13. Live X11 and installation of the .deb on a second physical
machine are not verified. The package is built/unpacked/loaded; the main desktop
uses the complete user-local release installation. Folder View is required for
file commands. Existing native naming dialogs remain. The launcher manages
activation only; later menu additions and a shared package are deferred.

Run `winix-desktop --disable` before raw apt removal. Root maintainer scripts do
not edit users' profiles; automatic rollback during raw package removal is not
implemented in this initial package. The local removal tool restores the menu
and removes its own integration files.

## 2026-11-22 15:39 — 0.0.11: New icons and functional flat View (Africa/Tunis)

### Reason and resulting behavior

Implement the requested New-menu artwork and direct View commands with real
functionality while retaining independent packaging and native file operations.
Root icons stay limited to the two settings commands. Every New command now
draws artwork. View contains seven native sizes, separator, Arrange Left to
Right / Arrange Right to Left, separator, Align Left / Align Right, separator,
Show previews, Locked, Show Desktop Icons. No nested View menu remains.

### Files and implementation

- `resources/icons/`, `src/menuicons.{h,cpp}`, `officetemplates.cpp`, and CMake
  bundle twelve SVGs. The Office icons match the reference bytes; folder/text/link
  artwork comes from the same Win11 theme. Original GPL-3.0 COPYING, AUTHORS
  and content hashes are retained and installed. `qt6-svg-plugins` and
  `libqt6svg6` are declared dependencies. Code remains GPL-2.0-or-later; the
  combined artwork/plugin is distributed as GPL-3.0. No source/theme installation
  from another Winix product is accessed at runtime.
- `MenuBuilder::buildView` flattens native size/alignment actions with their
  callbacks and state. Arrange presets invoke horizontal arrangement (0) and
  the requested alignment (0/1), rather than renaming native vertical flow.
  Alignment alone preserves the active flow. `bind` resynchronizes after a
  trigger, including reselecting an exclusive action, and guards proxy lifetime.
- `DesktopPlugin::restore`, `desktopFolderView`, and `applyIconVisibility` locate
  the Plasma 6.3 Folder View after UI readiness and change only its item
  visibility. A bounded timer covers startup. Hiding clears stale selection;
  files, models, filters and widgets remain. `[DesktopIcons][<containment-id>]
  Visible` in `winixdesktoprc` persists the choice. Unloading restores standard
  visibility; re-enabling restores the saved choice. An unsupported view disables
  the checkbox. `src/desktopinputitem.{h,cpp}` supplies a non-visual right-button
  input item in the same layer, invoking the native menu while the icon view is
  hidden. This preserves the route to unhide icons without changing files or
  intercepting other mouse buttons. The version-specific PlasmaQuick/QML bridge uses system
  libraries; it does not replace Plasma files or introduce a Winix dependency.
- Read native containment settings directly from `config().group(General)`,
  matching Plasma's containment branch. This also uses the configured desktop
  URL for Terminal/Office creation instead of an applet Configuration/General
  group. CMake/plugin/README version is 0.1.1; packaging derives its version from
  the CMake cache. The README/build/provenance guides describe the new controls.

### Checks and observed results

- Three CTest checks passed in diagnostic and release builds. Expanded contracts
  cover the exact flat order, native callbacks, repeated radio selection, dynamic
  enabled state, bundled SVG rendering, activation rollback and plugin unload.
- The isolated native Wayland session passed all seven size changes, both
  horizontal directions and actual GridView flow/layoutDirection, both
  alignments, and previews/lock with native saved configuration. Existing
  paste/Undo and Folder/Text/DOCX/PPTX/XLSX creation/Undo checks passed.
- Show Desktop Icons hid/restored the actual view without changing model row
  counts, file bytes or filter settings. Viewport captures visually retain the
  wallpaper while hiding the fixture icons. A second Plasma process restored
  the hidden preference; its checkbox restored visibility afterward.
- Captures/results are in `work/qa/nested/`. Diagnostic methods are compiled out
  of release. Main-desktop input and clipboard were not used for interactive QA
  in this update. A prior source/render snapshot is retained at
  `work/qa/before-view-icons/`, alongside the original 0.1.0 package/source.
- Updated 0.1.1 packaging is checked by unpacking/loading with other Winix source
  directories hidden, checking system-only dependencies and no build RPATH, and
  copying the release plugin to the independent local installation.

### Limits

Target tested: Debian 13 / Plasma 6.3 Wayland. X11 and another physical machine
remain unverified. Disable before raw package removal as documented. No shared
Winix package was created; the Explorer source tree was only read for artwork.

## 2026-11-22 15:54 — 0.0.12: Initial desktop icons (Africa/Tunis)

### Reason and resulting behavior

Make creating This PC, Home folder, Recycle Bin and Settings one of the first
installation tasks. Bundle their actual SVG files so installation and desktop
appearance do not require another Winix project or an external icon theme.
Local installation creates all four immediately. The binary package installs a
KDE first-login setup entry, and enabling the plugin also runs setup immediately.
No root maintainer script edits user profiles. Existing files are preserved;
repeated installation, activation and login do not recreate icons deliberately
deleted or renamed after initial setup.

### Files and implementation

- `resources/desktop-icons/{this-pc,home,trash,settings}.svg` are real bundled
  files. The first three match Explorer's This-PC, Home and RecycleBin-empty bytes;
  Settings comes from the same installed Win11 theme. Updated
  `resources/icons/provenance.json` records origins, GPL-3.0 and SHA-256 hashes.
  Existing Win11 COPYING/AUTHORS are included in package artwork documentation.
- `tools/winix-desktop`: `desktop_directory` reads the quoted XDG desktop
  assignment without executing shell configuration. Disabled desktop directories
  are skipped. `desktop_artwork` locates independent installed resources;
  `desktop_exec` handles Desktop Entry argument/string escaping. The generated
  This PC launcher uses the installed command's absolute path. Python is the
  executable so launchers also work with percent signs and quotes in that path.
- `setup_desktop_icons` uses exclusive file creation and separate per-user state
  at `$XDG_STATE_HOME/winixdesktop/desktop-icons.json`. A file lock serializes
  simultaneous login/enable calls. Creation hashes permit selective rollback.
  `--remove-desktop-icons` removes unchanged generated files, preserves edits
  and symlinks, and opts out of later login setup. Explicit setup re-enables it.
  Menu disable remains separate and restores only the previous context menu.
- Home and Trash are native `file:` and `trash:` links. Settings launches KDE
  `systemsettings`. `open_this_pc` launches optional `winixexplorer thispc:/`
  through PATH; without Explorer it opens `/` through the default file manager.
  The known limitation without the optional This PC plugin is Explorer's own
  native fallback to Home. No other Winix package is required by Desktop.
- `tools/install-local.py` copies artwork and an absolute-command autostart entry,
  creates icons during installation, and removes unchanged generated icons on
  local uninstall. Artwork remains if a modified generated entry is retained.
  `packaging/org.winix.Desktop.Icons.desktop` provides KDE-only first-login setup.
- `CMakeLists.txt`, `src/metadata.json`, README and package documentation use
  0.1.2. CMake installs the autostart entry under the full system configuration
  path (`/etc/xdg/autostart` for `/usr`), rather than `/usr/etc`.
  The package declares that entry as a conffile and adds explicit `xdg-utils`
  and `systemsettings` runtime dependencies. The bundled SVGs, notices and
  documentation are installed independently of the menu's compiled resources.

### Checks and observed results

- Four release CTest checks passed: menu contracts, plugin loading, real KConfig
  activation/rollback, and initial desktop icons. The last check exercises four
  concurrent setup processes, exact file ownership/hashes, repeated setup,
  GLib execution of generated launchers using paths with spaces/percent/dollar/
  quotes/backslash, optional Explorer and filesystem fallback, Settings dispatch,
  deleted icons, edited files, pre-existing symlinks and disabled XDG desktops.
- The actual local installer ran twice in a disposable profile and produced
  exactly four icons; local removal removed its unchanged icons, command,
  artwork and autostart entry. Only systemd calls were stubbed in that check.
  Native activation tests use real KConfig and a separate desktop directory.
- A separate headless Plasma 6.3 / Wayland session displayed all four entries
  in the real Folder View. Its model reported exactly four visible items.
  `work/qa/desktop-icons-native/desktop-initial-icons.png` was visually inspected:
  each requested label and bundled SVG is rendered. Model evidence and results
  are saved alongside it. No main-desktop input or clipboard was used.
- An initial broad native smoke run exited before reaching the icon check in
  the existing hidden-view context-menu test. The focused icon suite uses a
  separate QA profile/directory and passed; this change does not claim to
  resolve that separate behavior.
- Built/unpacked the 0.1.2 Debian package and checked the four artwork files,
  executable command, autostart path, conffile and declared dependencies. The
  user-local installation was updated and the four icons created on the current
  desktop. Prior local integration files are in `work/qa/desktop-icons-before/`.

Reproduction from the repository root:

```sh
cmake --build work/build-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-release --output-on-failure
WINIX_DESKTOP_QA_SUITE=desktop-icons \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/desktop-icons-native" python3 tests/run-nested.py
python3 packaging/debian/build-package.py work/build-release
python3 tools/install-local.py --build work/build-release
```

The native check requires the documented diagnostics-enabled `work/build`;
release packaging requires diagnostics OFF. A real second-user first login,
X11 and installing the .deb on a second physical machine remain unverified.
Package uninstall does not remove users' desktop files: run the explicit icon
removal command before apt removal if desired. No commit was created; this
repository still has its initial untracked source snapshot.


## 2026-11-22 15:57 — View/New final integration checks (Africa/Tunis)

The requested New artwork and flat View controls are included in the current
0.1.2 project alongside the separately developed Refresh and initial-desktop-icon
changes. All twelve menu SVGs remain compiled into this plugin. The visible
alignment labels are **Align Left** and **Align Right**.

`src/desktopinputitem.{h,cpp}` retains right-button access to the native menu
when the Folder View is hidden. The isolated native check opens that menu with
real Wayland input while hidden, restores the icons, and compares model rows,
filter settings and file contents. The input helper now lets Plasma bind the
new seat device before sending events; immediate device removal previously
caused a false failure even with visible icons. The restart assertion also waits
for the documented asynchronous visibility restore instead of checking its
first ready frame.

`tests/nested-session.py` supports the scoped `view` suite; it runs the menu,
seven sizes, two arrangement directions, both alignments, previews, lock,
native Paste/Undo, five New types and visibility/restart checks. It leaves the
separate Refresh and initial-launcher suites available independently. Use:

```sh
WINIX_DESKTOP_QA_SUITE=view \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/view-icons-final" python3 tests/run-nested.py
```

The release CTest suite passed all four checks. Actual menu and desktop captures
are recorded under `work/qa/view-icons-final/`; all interactive checks use a
private compositor, clipboard, XDG profile and bus. The local deployment is an
atomic copy of the release plugin; enabling/reloading takes effect in the
current user's Plasma session. No other Winix package is required.

## 2026-11-22 16:04 — Native desktop Refresh (Africa/Tunis)

### Reason and behavior

Replace the enabled but inert Refresh placeholder with Plasma's native action
for the Folder View belonging to the current containment. Refresh now rereads
that model's current directory and updates the displayed files through KIO.
Manual icon positions and the chosen display settings are retained. An absent
or incompatible native model/action disables the command. Native F5 remains
owned by Folder View; no additional shortcut or Winix dependency is introduced.

### Files and implementation

- `src/desktopplugin.{h,cpp}`: `desktopFolderModel()` locates the existing native
  model through the checked Plasma 6.3 view bridge. `desktopRefreshAction()`
  checks `action(QString)` before fetching `action("refresh")` through the Qt
  meta-object interface. `contextualActions()` passes the native QAction to the
  builder. No private Plasma header, model URL change, layout reset or new
  directory lister is needed in the release implementation.
- `src/menubuilder.{h,cpp}`: add `NativeActions::refresh` and use the existing
  guarded `bind()` forwarding. Native enabled state, destruction and rebinding
  are followed; repeated menu construction keeps one callback per activation.
- `tests/menu-test.cpp`: verify forwarding, disabled/missing native action,
  replacement/destruction, repeated binding and the absence of a proxy shortcut.
- Development-only diagnostics inspect native item names/URLs/byte sizes,
  visible grid slots, actual delegate coordinates, saved positions and native
  display properties. Their mutation hooks require both diagnostics opt-in and
  `WINIX_DESKTOP_ISOLATED_QA=1`, and are compiled out of the release plugin.
- `tests/refresh-smoke.py` and `tests/nested-session.py`: native Wayland input
  selects the actual menu command with Home/Down/Down/Enter and separately
  presses F5. This avoids assuming compositor-chosen popup screen coordinates.
  The private test pauses the lister, process-local watchers and KDED's
  `desktopnotifier` before each negative control. Listing `desktop:/` can reload
  that module on demand, so the test pauses it again before each file change.
  The unchanged stale listing is asserted before invoking Refresh. Watchers,
  notifier, temporary files and display choices are restored on exit.
- `tests/wayland-input.c` supports native keyboard events for these checks.
  `tests/run-nested.py` accepts a separate QA build/directory and propagates a
  nonzero child exit even if a partial results file exists. Use a short QA path
  because KIO's Unix sockets can exceed their path limit in a long directory.
  `tests/native-smoke.py` obtains its clipboard helper from the selected build.
- README and the installation guide document real Refresh behavior, support
  limits and reproducible focused QA. Concurrent desktop-icon/hidden-input work
  was preserved; this change does not modify the Explorer project.

### Checks and observed results

- Four CTest checks passed in the independent diagnostic and release builds:
  menu contract, plugin loading/unloading, activation rollback and desktop icons.
- The isolated focused suite passed: real menu activation lists a deliberately
  missed new file; rename/delete/changed raw byte size reconcile correctly;
  manually moved anchor icons retain their grid slots and pixel coordinates;
  six repeated refreshes preserve all slots, geometry and persisted positions;
  native Name order, right alignment, icon size, Locked, previews, filters and
  URL remain unchanged; F5 repairs a separate stale listing; Refresh updates
  the model while icons remain hidden; visibility survives a Plasma restart.
- The before/after desktop captures were visually inspected. Evidence is under
  `work/qa/rfa/` and the final focused run under `work/qa/rfc/`.
- The broader native suite under `work/qa/rfb/` passed its size/arrangement,
  alignment, preview/lock, Paste/Undo and five New/Undo cases, then failed the
  background right-click accessibility assertion while icons were hidden.
  This was an unclassified automation failure, not a confirmed application
  defect. The later right-click audit below corrects the earlier user-facing
  description of a hidden-icons problem. This run was not a full-suite pass.
  The focused hidden-icons Refresh test opens the popup through the diagnostics
  bridge and then activates the actual action through native keyboard input.
- Release symbol/string checks contain no test hooks; the plugin has no RPATH.
  The verified release plugin was atomically copied to the existing independent
  user-local installation, with the previous binary saved under
  `work/qa/rf-live/installed-plugin-before.so`, then Plasma was restarted.
  A read-only live-desktop comparison of all captured settings and saved icon
  positions before/after restart was identical. Winix Desktop remains enabled.
  Live-state evidence is under `work/qa/rf-live/`.

### Reproduction and limits

```sh
cmake -S . -B work/build-refresh -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_PREFIX_PATH="$PWD/work/deps/usr" -DCMAKE_INSTALL_PREFIX=/usr \
  -DBUILD_TESTING=ON -DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=ON
cmake --build work/build-refresh -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-refresh --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-refresh" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/rf" WINIX_DESKTOP_QA_SUITE=refresh \
  python3 tests/run-nested.py
```

Release: use `work/build-refresh-release`, `CMAKE_BUILD_TYPE=Release` and
`WINIX_DESKTOP_ENABLE_DIAGNOSTICS=OFF`, then run CTest and
`python3 packaging/debian/build-package.py work/build-refresh-release`.
The target exercised is Debian 13 / Plasma 6.3.6 / Wayland. X11, multiple
monitors and a separately configured remote/custom desktop URL were not
exercised in this task. Recheck the native QML/meta-object bridge on other
Plasma versions. The source tree is uncommitted; no revision is claimed.

Final packaging check: `winix-desktop_0.1.2_amd64.deb` was built from the
independent release build; its staged plugin loaded successfully with ordinary
system libraries only and no RPATH. The installed plugin hash matches the tested
release. Package/source hashes and the verification summary are saved under
`work/qa/rf-live/`; the focused final run in `work/qa/rfc/` passed all six cases.


## 2026-11-22 16:16 — Restore independent native Arrange and Align (Africa/Tunis)

Correct the combined Arrange callbacks introduced in 0.1.1: they selected both
horizontal flow and an alignment, making the two groups overlap. In
`src/menubuilder.cpp`, Arrange Horizontally now forwards only native arrangement
0 and Arrange Vertically forwards only native arrangement 1. Align Left/Right
retain their single native alignment callback. All four entries use the same
lifetime-guarded proxy binding as other native commands, including checked and
enabled state. No Plasma files or native implementation were modified.

`tests/menu-test.cpp` now counts the original QActionGroup signals to prove
that Arrange never triggers Align and Align never triggers Arrange. It also
checks independent enabled states and repeated radio selection. The existing
native smoke test uses the corrected IDs and both flow modes. A focused
`tests/arrangement-native.py` suite verifies all four real combinations of
row/column flow and left/right alignment against Plasma's saved configuration
and actual GridView properties. It restores the initial choices. README and
the build guide describe these independent controls.

Observed checks: all four release CTest checks passed; the isolated native
Arrange suite exited 0 with all four combinations and repeated selection passing.
Evidence and the actual View capture are under `work/qa/ar1/`. No live mouse or
clipboard input was used. Diagnostics remain disabled in the release build.

```sh
cmake --build work/build-arrange-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-arrange-release --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-arrange" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/ar1" WINIX_DESKTOP_QA_SUITE=arrange \
  python3 tests/run-nested.py
python3 packaging/debian/build-package.py work/build-arrange-release
```

The release plugin is copied atomically to the existing per-user installation
and Plasma is reloaded for the current session. This change adds no dependency
on another Winix product. Target tested: Debian 13 / Plasma 6.3.6 / Wayland.

## 2026-11-22 16:16 — 0.0.13: Default left-hand desktop icon column (Africa/Tunis)

### Reason and resulting behavior

Apply the requested top-to-bottom sequence at the left edge of the desktop:
This PC, Home folder, Recycle Bin, Settings. Make it the initial installation
layout and apply it to the existing desktop. The native layout uses Columns,
Align Left and manual sorting, so alphabetical order cannot change the sequence.
This is a one-time default; later manual positioning survives login, activation,
reinstallation and Plasma restart. The explicit `--arrange-desktop-icons`
command restores the initial column when requested.

### Files and implementation

- `tools/winix-desktop`: `request_desktop_icon_layout` stores the target XDG
  desktop URL and a unique request in `[DesktopLayout]` of `winixdesktoprc`.
  KConfig notification wakes an already-active plugin; an inactive plugin reads
  the pending request when activated. Setup records `layout_requested` in the
  existing locked icon state, avoiding repeated placement. Existing 0.1.2 icon
  installations queue the new initial layout once when upgraded. Removal
  cancels pending placement, and deleted launchers are not recreated by arrange.
- `src/desktopplugin.{h,cpp}`: a KConfigWatcher and bounded 100-ms retry wait for
  the native Folder View, the requested files and usable grid geometry.
  `applyInitialIconLayout` updates only arrangement/alignment/sortMode through
  Plasma's public KConfigPropertyMap, respecting immutable settings. It then
  enumerates the actual native positioner URLs and moves the present generated
  shortcuts in one batch to slots 0–3. Other files occupying those slots move
  to available slots. The native positioner owns overlap handling and persisted
  screen/resolution positions; no screen coordinates or grid sizes are assumed.
  Clear native selection afterward, and save AppliedRequest only after the
  resulting slots match the requested sequence. Unsupported views retain a
  pending request and do not receive fabricated positions.
- `CMakeLists.txt` links the installed `KF6::ConfigQml` public API and bumps the
  project to 0.1.3; plugin metadata and README follow. Debian build dependencies
  explicitly include `libkf6config-dev`; dpkg-shlibdeps supplies the matching
  runtime dependency. Artwork and other Winix projects are unchanged.
- `tests/desktop-icons.py` checks initial request creation, unchanged request on
  repeated setup, a new explicit arrangement request and cancellation on icon
  removal. `tests/desktop-icons-native.py` checks actual native slot/delegate
  geometry, an existing unrelated file, preservation of a subsequent manual
  move, explicit column restoration and persisted order after restarting Plasma.
  The focused desktop-icons branch in `tests/nested-session.py` performs that
  second-process check. README/build instructions document defaults and restore.

### Checks and observed results

- Independent diagnostic and release builds passed all four CTest checks:
  menu-contract, plugin-load, activation-rollback and desktop-icons.
- The focused native Wayland suite passed in `work/qa/icol/`. In the real
  Folder View, the four delegates occupy x=0 and successive cell-height rows
  in the exact requested order. The existing fixture's contents survived and
  its slot stays outside the four reserved positions. Repeated initial setup
  preserved a manual move to slot 8, explicit arrange restored the column,
  and a second Plasma process loaded the same column. The final capture
  `work/qa/icol/desktop-initial-icons.png` was visually inspected.
- Updated the existing local installation from `work/build-icon-column-release`
  and restarted the user's Plasma service to load the new release plugin.
  Read-only live inspection confirmed native 1536x864 positions (column,row):
  This PC (0,0), Home (0,1), Trash (0,2), Settings (0,3). All captured settings
  outside arrangement/alignment/sortMode/positions were identical, including
  icon size, previews, filters and URL. All pre-existing desktop file content
  hashes matched. Snapshots, before/after state and the previous binary/command
  are retained under `work/qa/icon-column-live/`.
- The 0.1.3 binary package is built from the verified independent release build;
  its command, artwork, activation entry, native plugin and license notices are
  included. Release diagnostics remain disabled. Source remains uncommitted.

### Reproduction and limits

```sh
cmake --build work/build-icon-column -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-icon-column --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-icon-column" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/icol" WINIX_DESKTOP_QA_SUITE=desktop-icons \
  python3 tests/run-nested.py
cmake --build work/build-icon-column-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-icon-column-release --output-on-failure
python3 packaging/debian/build-package.py work/build-icon-column-release
```

The diagnostic build uses diagnostics ON; the release build uses Release/OFF.
Both use the documented local `work/deps/usr` prefix on this machine. Target
verified: Debian 13, Plasma 6.3.6, Wayland. The checked native QML positioner
bridge requires rechecking on other Plasma versions. X11, multiple monitors,
remote desktop URLs and a separate physical-machine .deb installation were not
exercised. The column requires enough vertical cells for the present shortcuts;
otherwise the request stays pending. The default request is applied when the
Winix Desktop plugin is enabled and its Folder View is ready.

## 2026-11-22 16:19 — Correct the hidden-icons right-click report (Africa/Tunis)

The user reports that real desktop right-click opens the menu normally while
icons are hidden. The earlier answer overstated an isolated automated assertion
as an established application problem. That conclusion was not supported.

A controlled probe used the same diagnostic plugin as the original Refresh
verification, a private virtual KWin/Plasma session, three disposable files and
a manually moved icon. The simulated right-click failed to open the menu with
icons visible as well as hidden. Opening the menu through the diagnostic bridge
worked in both cases; native keyboard activation of Refresh succeeded, and
before/after grid slots, saved positions and display settings remained identical.
Showing icons again restored the same manual layout. Results and full state
snapshots are in `work/qa/rc6/results.json` and
`work/qa/rc6/pointer-control-evidence.json`. The probe and private-session runner
are retained under `work/qa/` for reproduction.

The headless pointer simulation remains unclassified. Its failure in both
visibility modes does not establish an application defect caused by hiding
icons. A trial that kept the virtual input device connected did not explain
the failure and was reverted. Concurrent edits also changed the View action
IDs during one broader run; that old-binary/new-expectation mismatch is not
application evidence. Temporary test experiments were reverted, preserving the
concurrent work. No application code was changed, rebuilt, installed or restarted
for this correction. Do not propose a product fix based solely on the earlier
hidden-icons assertion. The user's manual result and the automated observations
must be reported separately.


## 2026-11-22 16:20 — Restore native Arrange wording (Africa/Tunis)

At the user's request, restore the native wording with the parent-group prefix
needed by the flat View menu: **Arrange Left to Right** and **Arrange Top to
Bottom**. Align Left and Align Right remain as before. This is a label-only
change in `src/menubuilder.cpp`; native action IDs, single-action forwarding,
row/column flow and independent alignment behavior are unchanged.

Update the existing label expectation in `tests/menu-test.cpp`, README and the
installation guide. Rebuild the diagnostics-OFF release in
`work/build-icon-column-release`, run its four CTest checks, regenerate the
0.1.3 package/source artifacts, and atomically update the existing local plugin.
Reloading Plasma applies the labels to the current user session. No native
Plasma files, user arrangement preferences or other Winix project are modified.

Observed result: all four release CTest checks passed, including the restored
label contract and the independent native callback assertions.


## 2026-11-22 16:25 — Small as the initial icon size; reinstall 0.0.14 (Africa/Tunis)

### Reason and behavior

Set the requested default desktop icon size to **Small**, and reinstall the
current independent Winix Desktop build for this user. Small is Plasma 6.3's
native icon size index 2. Apply it once per Folder View containment on first
activation, including the first activation after upgrading an existing
installation. Subsequent user size choices survive restart, reactivation and
reinstallation. The separate explicit arrangement command preserves size.

### Implementation and files

- `src/desktopplugin.{h,cpp}`: add `applyInitialIconSize` to the existing bounded
  view-ready retry. Use the native `KConfigPropertyMap` through `QQmlProperty`
  and `writeConfig`, respect immutable `iconSize`, and record successful setup
  as `[DesktopIcons][<containment-id>] InitialSizeApplied=true` in
  `winixdesktoprc`. Visibility restoration still runs on every retry, even if
  size initialization is unavailable. No global Plasma defaults are modified.
- `tests/desktop-icons-native.py`: extend the isolated native test to check
  size index 2 and the real Small menu action's checked state. Select Very Small
  through its native action afterward, repeat login setup, then start a second
  Plasma process and verify that choice and its checked state persist. Retain
  the original column, file-preservation and manual-position assertions.
- README and `docs/build-and-install.md`: document the initial default,
  one-time upgrade behavior and persistent later choices; use the current
  source's 0.1.4 package version in installation examples.

### Checks and observed results

- Independent Release builds in `work/build-small-release` (diagnostics OFF)
  and `work/build-small` (diagnostics ON) succeeded. All four CTest checks
  passed in each: menu-contract, plugin-load, activation-rollback, desktop-icons.
- The focused native Wayland suite in `work/qa/sm1/` passed. A new desktop used
  Small with its native action checked; later Very Small remained selected
  after repeated setup and a fresh Plasma process. Initial column and manual
  placement checks passed. The Small screenshot was visually inspected.
- Reinstalled with `tools/install-local.py` from the verified release build,
  then explicitly restarted `plasma-plasmashell.service` because an already
  enabled menu does not trigger a restart in the activation helper. The live
  desktop (containment 153) reports `iconSize=2`, its initialization marker is
  saved, and the active Plasma process maps the installed release plugin. The
  installed plugin bytes match the release build.
- Reinstallation also ran the existing 0.1.4 managed Trash-link upgrade from
  the current source. Its new content hash matches the ownership record; all
  other previously captured desktop file hashes remained unchanged. Source,
  previous plugin/command/configuration, live state and verification are saved
  in `work/qa/default-small-live/`. Existing initial icon slots remain the
  requested This PC / Home / Recycle Bin / Settings column.
- No commit was created; this repository's current source is uncommitted.

### Reproduction and limits

```sh
cmake -S . -B work/build-small-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_PREFIX_PATH="$PWD/work/deps/usr" \
  -DBUILD_TESTING=ON -DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=OFF
cmake --build work/build-small-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-small-release --output-on-failure
cmake -S . -B work/build-small -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_PREFIX_PATH="$PWD/work/deps/usr" \
  -DBUILD_TESTING=ON -DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=ON
cmake --build work/build-small -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-small --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-small" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/sm1" WINIX_DESKTOP_QA_SUITE=desktop-icons \
  python3 tests/run-nested.py
python3 tools/install-local.py --build work/build-small-release --enable
systemctl --user restart plasma-plasmashell.service
python3 packaging/debian/build-package.py work/build-small-release
```

Verified target: Debian 13 / Plasma 6.3.6 / Wayland. X11, multiple monitors and
immutable administrator settings were not exercised. The existing native QML
view bridge requires rechecking on other Plasma versions; an unavailable or
immutable native size setting leaves initialization pending. Release diagnostics
are disabled. A separate physical-machine system-package installation was not
performed; the live deployment uses independent per-user files.

## 2026-11-22 16:34 — Single-checkbox activation settings (Africa/Tunis)

### Reason and behavior

Provide the requested initial graphical interface with one option, **Enable
Winix Desktop**, enabled by default for a new installation and freely reversible.
Replace the former two-command kdialog menu with a small native Qt Widgets
window and Close. Read the current configured menu on opening. Apply a toggle
immediately through the existing activation/rollback command, including the
per-user Plasma shell restart. Keep the interface responsive while applying and
temporarily prevent another toggle or closing. Display errors as plain text and
reread the configured state after an apply failure; a successful configuration
write followed by a failed restart must not display an invented rollback.

Default activation runs once during a new local installation, or at first KDE
login / explicit `--initialize` for the system package. Keep an initialization
marker after disabling. Later login/reinstallation preserves that choice, as
well as any subsequent native menu selection. Migrate an older installation
identified by its existing activation or desktop-icon state without overriding
its current menu. Disabling restores the previous menu and retains desktop files.

### Implementation and files

- `src/settingsdialog.{h,cpp}` and `src/settingsmain.cpp`: native one-checkbox
  window, asynchronous QProcess status/apply operations, accessible native
  controls, error recovery and dynamically sized error text. No Qt Python binding
  or other Winix project is required.
- `tools/winix-desktop`: open settings with no arguments or `--settings`; locate
  the installed sibling GUI executable, preserving `--no-restart`. Add
  `initialize`, atomic activation-state writes and a file lock shared by
  initialization/enable/disable so overlapping startup calls retain the original
  rollback target. Retain the existing activation and icon-management behavior.
- `CMakeLists.txt`: build/install the GUI independently from the plugin and add
  its focused Qt contract test. The concurrent feature work advances the project
  to 0.2.0; README, package example and plugin metadata use that current version.
- `tools/install-local.py`: copy/remove the GUI executable, initialize a fresh
  installation by default, preserve an existing choice, and give both launchers
  an installed absolute command with Desktop Entry argument escaping.
- `packaging/org.winix.Desktop{,.Icons}.desktop`: retain the settings launcher
  identity, add Arabic launcher descriptions, and initialize once at KDE login.
  `packaging/debian/build-package.py` includes the GUI in shared-library dependency
  discovery and removes the obsolete kdialog runtime dependency.
- README and installation guide explain default initialization, persistence,
  settings access and the Plasma restart. `tests/settings-test.cpp`,
  `tests/integration-settings.py` and `tests/desktop-icons.py` cover the new
  behavior through the real CLI/KConfig in disposable profiles.

### Verification and live installation

- Release configuration in `work/build-settings-release` has diagnostics OFF.
  The GUI and its test build successfully without compiling the menu plugin.
  The focused CTest settings-contract passes. The same Qt test runs on real
  Wayland, using temporary XDG paths and a fake systemctl; all scenarios pass:
  initial checked state, one checkbox, disable/restore, reopen unchecked,
  repeated initialization, restart failure with truthful saved state, recovery,
  and an unavailable activation helper. No test restarts the user's shell.
- Visually inspected enabled and error screenshots, including the native dark
  Wayland style, under `work/qa/settings-20261122/wayland/`. Corrected clipped
  error text by allowing the dialog layout to fit the wrapped label.
- Activation/rollback tests pass, including four overlapping first-initialization
  processes, later native selections and migration of an older disabled profile.
- The full desktop-icon/local-installer test passes with a staged copy of the
  previously installed release plugin and the new GUI. It verifies default
  activation, disabled choice preserved on reinstall, GUI install/remove,
  existing file/link preservation and the prior icon/launcher contracts.
- Python compilation and desktop-file-validate pass for the changed commands,
  tests and launchers.
- Deployed only the verified GUI, CLI and two launchers to the current user's
  independent installation with the retained
  `work/qa/settings-20261122/deploy-settings.py`. `deployment.json` proves the
  configured menu remains enabled and the installed plugin hash is identical
  before/after: `3c6b45cac9e0ba63711f9f896c2bd4471a135c069600e20d88e55511749190a4`.
  Installed GUI bytes match the release target. Launchers validate successfully.
  Opened the installed settings window for review without restarting Plasma.

### Reproduction and limits

```sh
cmake -S . -B work/build-settings-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_PREFIX_PATH="$PWD/work/deps/usr" \
  -DBUILD_TESTING=ON -DWINIX_DESKTOP_ENABLE_DIAGNOSTICS=OFF
cmake --build work/build-settings-release --target winix-desktop-settings settings-test -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-settings-release \
  -R '^settings-contract$' --output-on-failure
WINIX_DESKTOP_SETTINGS_QA_DIR="$PWD/work/qa/settings-20261122/wayland" \
  QT_QPA_PLATFORM=wayland ./work/build-settings-release/settings-test
dbus-run-session -- python3 tests/integration-settings.py \
  "$HOME/.local/share/winixdesktop/plugins/plasma/containmentactions/org.winix.desktop.contextmenu.so"
dbus-run-session -- python3 tests/desktop-icons.py \
  work/qa/settings-20261122/install-build/org.winix.desktop.contextmenu.so
```

The first attempted whole-project build encountered transient compile errors in
concurrent DesktopExperience/new-file-menu work. That feature work and its plugin
deployment are outside this settings change; no new full-plugin build or Debian
package is claimed here. The verified settings component is installed alongside
the existing release plugin. Settings state represents the configured menu;
restart errors are shown explicitly. The full physical-desktop disable/enable
cycle was not run; rollback was exercised through real KConfig in isolated
profiles, with systemctl mocked in the GUI tests. No commit was created.

## 2026-11-22 16:28 — 0.0.14: Automatic empty/full Recycle Bin artwork (Africa/Tunis)

### Reason and resulting behavior

Switch the desktop Recycle Bin image automatically when Trash becomes empty
or nonempty. Bundle both images directly from Winix Explorer, without requiring
its source tree, installed theme or any other Winix runtime. Retain the existing
shortcut name, native Trash actions and left-hand icon column.

### Files and implementation

- Added real `resources/desktop-icons/trash-empty.svg` and `trash-full.svg`,
  byte-identical to Explorer's `places/RecycleBin-empty.svg` and
  `RecycleBin-full.svg`. Updated `resources/icons/provenance.json` with origins,
  original Win11 revision, GPL-3.0 and content hashes. The existing retained
  Win11 COPYING/AUTHORS cover both files. Keep `trash.svg` as a compatibility
  snapshot for pre-existing references.
- `tools/winix-desktop` generates the native Trash link with the full image in
  `Icon` and empty image in KDE's `EmptyIcon`. Native KFileItem selects between
  them using KDE/KIO's aggregate `trashrc` state, rather than scanning one local
  Trash directory or inferring state from completed file operations.
- `upgrade_trash_icon` updates only a recorded, regular, non-symlink Trash entry
  whose content still matches its owned hash. The replacement changes the icon
  fields atomically, retains permissions and updates that hash. Repeated setup
  leaves an already-upgraded file unchanged. User edits and deleted/replaced
  links are preserved; layout request IDs and other shortcut files are untouched.
- `src/desktopplugin.{h,cpp}` watches the native `trashrc` with KDirWatch, including
  first creation and atomic replacement. `refreshTrashIcon` emits a targeted
  KDirNotify FilesChanged notification for the displayed generated Trash link.
  Native KIO then rereads its image; the shortcut is not rewritten per state
  change, and no custom scanning loop, transfer engine or background daemon is
  introduced. This covers the observed cold-profile gap where Plasma's native
  DesktopNotifier had started before `trashrc` existed and missed its creation.
- Diagnostic `desktopViewState` reports each native KFileItem's selected icon
  path, compiled out of release. Runtime image selection stays in KIO.
- CMake/plugin metadata use 0.1.4. Existing asset-directory installation includes
  both new SVGs in local and Debian deployments. README/build/provenance guides
  explain behavior, upgrades, compatibility and the reviewed KDE owning sources.
  Concurrent native arrangement wording and Small-size-default work is retained.

### Checks and observed results

- All four CTest checks passed in both independent diagnostic and release builds.
  Desktop-entry checks cover both image fields, managed legacy-link migration,
  updated ownership hashes, unchanged layout request, repeat setup, user edits,
  generated link permissions and normal local install/remove. The validator
  allows only its known diagnostic for KDE's legacy non-X-prefixed EmptyIcon;
  any other malformed desktop-entry diagnostic fails the check.
- `tests/trash-native.py` and the focused private-session branch in
  `tests/nested-session.py` exercised real native KIO moves/restores. In a new
  profile with no prior `trashrc`, Empty → Full → Empty → Full changed the
  actual Folder View icon without Refresh, repeated setup or a shortcut rewrite.
  The owned fixture was then restored after a second Plasma process loaded the
  full image, returning to the empty image. Recorded grid slots, arrangement,
  alignment, icon size, visibility and shortcut hash were preserved.
- The first run without the targeted watcher reproduced a stale empty image
  after the first Trash operation. With the watcher, the cold-profile transition
  passed. Restart checks compare persisted slots/configuration rather than
  incidental startup font/grid pixel metrics; captures preserve visual evidence.
- Final focused results/captures are in `work/qa/tr4/`. Both empty/full captures
  were visually inspected: the image changes and the requested column remains.
  All operations use the private profile's owned fixture; the user's real Trash
  was not emptied, modified or used for test transfers.
- Updated the existing local release deployment and reloaded Plasma. The current
  managed Trash shortcut contains both bundled paths and its updated hash;
  the existing native Empty=false state selects the full image. A read-only
  comparison preserved native settings and normalized saved icon positions,
  and all other desktop shortcut hashes matched. Prior files and before/after
  evidence are in `work/qa/trash-live/`.
- The 0.1.4 Debian package includes both exact SVG copies, executable setup,
  native release plugin, notices and documentation. Release diagnostics are OFF.
  No Git commit was created; the source tree remains an uncommitted snapshot.

### Reproduction and limits

```sh
cmake --build work/build-trash -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-trash --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-trash" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/tr4" WINIX_DESKTOP_QA_SUITE=trash \
  python3 tests/run-nested.py
cmake --build work/build-trash-release -j4
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-trash-release --output-on-failure
python3 packaging/debian/build-package.py work/build-trash-release
python3 tools/install-local.py --build work/build-trash-release
```

Diagnostic build: RelWithDebInfo/diagnostics ON. Release: Release/diagnostics OFF.
Both use this machine's documented independent `work/deps/usr` prefix.
Verified on Debian 13 / Plasma 6.3.6 Wayland / KIO 6.13. X11, a separate physical
machine's .deb installation and live external-volume Trash transitions were not
exercised. The latter use KIO's existing aggregate status; there is no separate
Winix per-volume inference. The creation-gap fallback runs in the active plugin.


## 2026-11-22 17:46 (Africa/Tunis) — 0.0.20 independent desktop menus and Experience

### Request and resulting behavior

Bring every applicable Winix Explorer context-menu surface and file Experience
into Winix Desktop, including single/multiple files/folders, mixed selections,
links, This PC, Recycle Bin, creation, rename, selection and same-folder paste.
The implementation is a maintained local source/resource snapshot with independent
settings, assets, build and deployment. Explorer is not loaded or required.
Existing standalone settings/activation and native icon/Trash work is retained.

- A2–A7 file/folder/mixed/link profiles, B12/C4 desktop-icon adaptations,
  A11/A12 actual Trash background/items, A14 name editing and F1 external drops
  join the existing A1 background/New menu. Open with, Compress, sharing, tags,
  Copy To/Move To and native extra services keep their original callbacks/state.
- Added real Copy as path, Duplicate, Create shortcut, explicit Trash/permanent
  delete, folder terminal/Places/Start pinning, conditional sharing and KDE system
  commands. This PC Properties opens About this System when present; Recycle Bin
  Properties targets trash:/. Original entry properties remain separately available.
- Folders, text and DOCX/PPTX/XLSX create available default names, then immediately
  open the in-view editor without a name-only popup. Reservations/collisions do
  not overwrite existing files. Escape retains the created item; Enter renames.
  Optional native template/link dialogs retain their necessary inputs. A local
  preference can restore the previous name-dialog behavior.
- Single rename retains native geometry/extension selection. Multiple-item
  F2/Rename uses KDE's batch dialog, matching Explorer. Inline commits use
  KIO CopyJob rename so Undo contains a real operation. KDirModel 6.13's original
  SimpleJob path recorded an empty Rename command during QA. First Undo restores
  the default name, then another Undo removes the original creation.
- Dark Experience adds full gray item/hover highlights, blue native-geometry
  selection rectangle, white-border rename with blue selected text/white letters,
  yellow ordinary folders and thin neutral scrollbar thumbs. System uses native
  colors; FullItemSelection=false restores native highlighting. Specialized
  folder artwork, previews, actual selection and native scrollbar input survive.
- Same-folder paste uses - Copy / - Copy (2) before the last extension, with
  concurrent reservation. Cut/move, foreign-folder conflicts and other clipboard
  payloads keep KIO handling. Clipboard changes refresh native action states.
  Ctrl+Shift+N, Ctrl+V and Alt+double-click Properties are covered.
- Everything is scoped to this containment and its menus. Native callbacks,
  enabled/checked state and extra actions survive. Unloading restores native
  bindings/editor/paste routing. There is no global Plasma palette change or
  replacement file-transfer engine.

### Files and integration

- `src/itemmenus.{h,cpp}`, `resources/menus/windows-commands.json`: classification,
  copied profiles, native QAction ordering and label restoration. Reordering
  never empties a visible DropMenu, which otherwise cancels its native DropJob.
- `src/desktopexperience.{h,cpp}`: checked FolderModel/QML bridge, populated
  KFileItem unwrapping, paste policy, new-item selection, CopyJob rename, batch
  rename, added commands, clipboard, name-menu and native-drop integration.
  Drop application actions are integrated at aboutToShow after Plasma finalizes
  them. Wayland activation tokens are captured before the menu surface closes.
- `src/desktopnewfilemenu.{h,cpp}`, `newfilemenuutils_p.h`,
  `defaultitemcreation_p.h`, `samefolderpaste.{h,cpp}`: locally maintained copies
  with independent names/preferences and retained license notices.
- `resources/qml/Experience.qml`, `RenameEditor.qml`: reversible appearance,
  native name geometry and input. Initially unavailable delegate roles have
  explicit boolean guards to avoid startup QML warnings. Delegate lifecycle is
  event-driven; there is no permanent appearance polling loop.
- `src/desktopplugin.{h,cpp}`, `menubuilder.{h,cpp}`: owning-view/menu routing,
  New/template callbacks, Trash background, tooltip restoration and compile-time
  isolated-QA hooks. `experiencepreferences.h` owns the four independent defaults.
- CMake and Debian control add local resources and public KF6 WindowSystem /
  GuiAddons dependencies. README, build guide, coverage matrix and provenance
  record behavior, copied sources/licenses and limits. LGPL-3.0 text is installed.
  No Explorer source or Word command-review document was edited.

### Checks and observed results

- Diagnostic and Release builds succeeded; all six CTest suites passed in each:
  settings-contract, desktop-experience, menu-contract, plugin-load,
  activation-rollback and desktop-icons. The new tests cover original QAction
  identity/state/label restoration, native drop activation, concurrent creation
  collisions/content and three concurrent same-folder copies/last-extension names.
- `work/qa/v10/` (Dark) and `work/qa/v12/` (System, FullItemSelection=false)
  each passed ten real Wayland/KWin/Plasma/KIO groups: eight item-menu types;
  five inline creation types; Escape; batch rename with original contents;
  item/rubber selection; Alt-double-click Properties; two same-folder pastes;
  Copy as path/shortcut; all five external drop commands; real Trash/Restore
  with A11/A12 menus. Menus, name editing, selection and dialogs have captures.
  Dark captures were visually inspected. Filesystem effects and source retention
  are asserted; verification is not limited to appearance.
- `work/qa/v8/` passed nine existing view/creation/Undo groups: seven icon sizes,
  independent arrangement/alignment, previews/lock, native paste/Undo, all five
  New formats/Undo, hidden-icon menu access and visibility across Plasma restart.
- Native input goes only to a private compositor/session bus and disposable
  desktop. The fixture fixes its keyboard layout to US and prevents private
  welcome/session-restore windows from covering the desktop. Drag tests cross
  the source widget's drag threshold and keep its surface mapped between drops;
  otherwise System-mode mapping/input timing intermittently lost a source drag
  before any desktop DropJob was created. Diagnostic-only default-item deletion
  confirmation additionally requires the isolated-QA flag/private desktop path.
- Final release `ldd -r` has no missing/unresolved dependency; readelf has no
  RPATH/RUNPATH. Diagnostic exported methods and external Winix libraries are
  absent. Evidence: `work/qa/unify/` build/CTest/native logs,
  `dependencies-final.log`, `release-validation.json` and `copied-source.json`.
- Installed the final Release build locally and reloaded Plasma. The new process
  maps the installed plugin and its SHA-256 matches the build. Existing desktop
  file hashes, Experience configuration and activation choice are unchanged.
  Native layout is semantically identical; only serialized entry order changed.
  The reloaded live session has no plugin QML warnings. Recoverable prior files
  and evidence are in `work/qa/unify/install-before/`, `install-after.json`,
  `live-qml-check.json`; original source backup: `before-source.tar.gz`.
- Additional `work/qa/v13/` passed the full Dark suite including actual context-menu
  Rename with multiple items and cancel-without-changes, in addition to committed
  F2 batch rename. A final icon pass marks all native Open with application actions,
  including pre-existing/lazy submenu entries, while leaving command icons hidden.
  `work/qa/v14/` then passed a focused native pass across all eight item-menu
  types, asserting application icons throughout Open with submenus.
- Built and inspected `work/packages/winix-desktop_0.2.0_amd64.deb`: standalone
  release plugin/settings/CLI, current documentation and license notices are
  present; no source symlinks, diagnostics or external Winix dependencies.
- No Git commit was created; this repository remains an untracked source snapshot.

### Reproduction and limits

```sh
cmake --build work/build-unify -j3
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/experience-final" WINIX_DESKTOP_QA_SUITE=experience \
  python3 tests/run-nested.py
WINIX_DESKTOP_QA_SYSTEM=1 WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/system-final" WINIX_DESKTOP_QA_SUITE=experience \
  python3 tests/run-nested.py
cmake --build work/build-unify-release -j3
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify-release --output-on-failure
python3 tools/install-local.py --build work/build-unify-release
python3 packaging/debian/build-package.py work/build-unify-release
```

Verified on Debian 13 / Plasma 6.3.6 / KIO 6.13 / Wayland. Physical multi-monitor
or scaled-output input, X11, remote-protocol naming/paste and installing the .deb
on a separate clean machine were not tested. Conditional third-party services
retain their native code and are not all executed by the suite. Tabs, pane / Places
panel / header menus and Explorer's This PC dashboard have no desktop UI
counterpart; the coverage matrix records those boundaries. New Plasma versions
must recheck the guarded native QObject/QML bridge.


## 2026-11-22 18:01 (Africa/Tunis) — 0.0.21 remove folder-hover arrow and preview

The user reported a cyan upward-arrow overlay which turns green when pressed
and opens an unwanted, sometimes empty popup. Inspection of the installed Plasma
6.3.6 FolderItemDelegate.qml identified the lazily created folder popup button
(element=open), not a Winix context-menu command or a shortcut indicator.

- `resources/qml/Experience.qml`: the per-delegate adapter follows the native
  implementation's popupButton, including asynchronous delegate loading and
  repeated hover recreation. Reversible bindings set both visible and enabled
  false, removing its drawing and hit target. Any preview opened through another
  native path is dismissed on the next QML turn, after native initialization.
  Ordinary icon selection, activation, context menus and file operations are
  untouched. The rule applies in Dark and System independently of full highlight.
- No system Plasma QML or native popups preference is edited. Disabling/unloading
  this adapter removes its bindings and restores native controls. Native selection
  markers are outside the reported folder-preview behavior and remain unchanged.
- `src/desktopplugin.cpp`: diagnostic-only hoverButtons inventory records actual
  lazy button visibility/enabled state, preview existence and former corner point.
- `tests/no-popups-native.py`, `tests/nested-session.py`: private Wayland regression
  uses real pointer hover/press/release. It proves the native button was created,
  remains hidden and disabled across three hover cycles per folder, shows no green
  pressed overlay and opens no preview. Pressing its former corner still selects
  the ordinary item, and the normal context menu and file contents survive.
- CMake, plugin metadata and README now identify 0.2.1; README/coverage document
  the removed preview behavior. Release diagnostics remain OFF.

Both diagnostic and Release builds succeeded without compiler warnings/errors.
All six Release CTest suites passed. The focused native test passed in Dark
(`work/qa/no-popups/`) and System with FullItemSelection=false
(`work/qa/no-popups-system/`). The Dark pressed-state capture was visually
inspected. Relevant native logs contain no plugin QML warnings. These are
actual isolated Plasma/KWin tests, not input to the user's running session.

Installed the final Release build locally and restarted plasma-plasmashell.service.
The running process maps the exact installed/build hash; release diagnostics are
absent. The reloaded live session has no plugin QML warnings, native popup
preferences are unchanged and existing desktop-file hashes match the before
snapshot. Evidence: `work/qa/no-popups-live.json`; recoverable previous plugin,
config and hashes: `work/qa/no-popups-before/`. Built the independent 0.2.1 Debian
package with current documentation and notices. No commit was created.

Reproduce with:

```sh
cmake --build work/build-unify -j3
cmake --build work/build-unify-release -j3
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify-release --output-on-failure
WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify" \
  WINIX_DESKTOP_QA_DIR="$PWD/work/qa/no-popups-recheck" WINIX_DESKTOP_QA_SUITE=no-popups \
  python3 tests/run-nested.py
```

Repeat the native command with WINIX_DESKTOP_QA_SYSTEM=1 and another disposable
QA directory for System. Verified on Plasma 6.3.6 / Wayland; X11 and independent
physical multi-monitor interaction were not exercised. The native delegate
property contract remains version-specific, as recorded in the coverage guide.


## 2026-11-22 19:38 (Africa/Tunis) — Match Dark inline rename geometry to Explorer

The desktop's name field inherited QQC2's six-pixel top/bottom/left padding,
with a different right inset driven by the native scrollbar. A one-line name
therefore occupied 30 logical pixels instead of the QWidget reference's 20,
and the selected text was displaced horizontally. The field origin was based
on the outer grid delegate, omitting Plasma's fractional-pixel loader offset.
At fractional scale this could leave uneven/clipped-looking frame edges.
The old height cap and scrollbar gutter could also alter wrapping and width.

- `resources/qml/RenameEditor.qml` now has a Dark-only geometry path: one logical
  pixel of padding on every side, the actual label font, native text rendering,
  and a frame origin mapped from the real label and aligned to device pixels.
  The width is the label width plus its frame, fixed throughout editing.
  Height follows the wrapped text and shrinks when text is shortened, bounded
  by the available parent space. Both scrollbar gutters are disabled in Dark.
  Content-height changes schedule remeasurement for non-keyboard input too.
- `src/desktopexperience.cpp` supplies the independent Desktop appearance choice
  when creating the editor. Existing colors remain local (#141414 background,
  white square border/text and #0078d7 selection). Native extension selection,
  F2/context-menu entry, Enter, Escape and the original KIO commit are retained.
  System continues through its prior geometry path. No setting or dependency.
- Diagnostic-only `src/desktopplugin.cpp` reports actual text/document/label/frame
  geometry and device-pixel ratio. `tests/rename-native.py` runs in the isolated
  compositor; the nested runner adds the rename route and an output-scale option.
  README and provenance are updated. Release diagnostics remain off.

Checks: both builds passed without compiler warnings. All six Release CTest
suites passed. The native Dark matrix passed at three icon sizes with left/right
alignment, one/two-line file names and a folder, basename selection, long unbroken
bulk edits, Arabic, shortening and Escape (72 captured editor states). A real
keyboard replacement retained .txt and Enter committed via KIO without changing
contents. Context-menu Rename and newly created folder naming passed separately.
The System control passed with native insets, long text and the same callbacks.
Its initial test incorrectly required a zero right inset even when the native
scrollbar was visible; the assertion was corrected. Existing native System
scrollbar binding warnings remain outside this Dark geometry change.

The standalone QWidget reference in work/ compares these actual desktop states
with a QTextEdit configured with Explorer's current font, zero document margin,
one-pixel square frame and word-boundary-or-anywhere wrapping. All 72 line-count
and height comparisons passed, plus every edge of all 18 unscaled captured frames
was uninterrupted white. A separate verified devicePixelRatio=1.25 native run
passed 72 more comparisons; its frame/text images were inspected. The earlier
--scale run only enlarged the virtual output and is not counted as fractional-DPR
coverage. Physical multi-monitor hardware and X11 were not tested.

Reproduce with `cmake --build work/build-unify -j3`, then set
WINIX_DESKTOP_QA_BUILD=work/build-unify and WINIX_DESKTOP_QA_SUITE=rename for
`tests/run-nested.py`; use a fresh QA directory and QT_SCALE_FACTOR=1.25 for
fractional DPR. Release build is work/build-unify-release. Evidence, recoverable
backups and the reference utility are under work/qa/rename-parity-20261122.

Installed only the tested Release plugin and reloaded Plasma. The running PID
515792 maps the new plugin; desktop files and Experience preferences match the
before snapshot. Installed hash is 2a5cc29b499ba679cecece51553b145b134e3307a49d6075e559149d42584cb5.
No new QML errors were emitted. No commit was made in the untracked snapshot.


## 2026-11-22 19:57 (Africa/Tunis) — Translucent desktop item highlights

The requested hover/selected examples show the wallpaper through a neutral
highlight. `resources/qml/Experience.qml` now composites white at 15% opacity
for hover and 30% for selected items in Dark. Selection remains stronger when
another window owns focus. This replaces the previous opaque #292929 hover
and #444444/#2b2b2b focused/unfocused selection backgrounds. Only the local
highlight rectangle's RGBA fill changes: icons, text, frame geometry, hit targets,
native selection and FullItemSelection=false are unchanged. System keeps the
existing theme-derived colors. No preference, shared dependency or API added.
README and the desktop experience table document both alpha values.

Diagnostic and Release builds passed. All six Release CTest suites passed.
The existing native no-popups/selection/context-menu checks passed in two private
Wayland sessions with flat #101010 and #d0d0d0 wallpapers. Actual captured pixels
match alpha compositing within one channel level: dark background 16 becomes
52 on hover and 88 on selection; light background 208 becomes 215 and 222.
This verifies real transparency rather than a fixed gray. Inspected captures
for both states; ordinary selection, suppressed preview arrows, context menus
and fixture contents remain correct. Initial long QA runtime paths prevented
KIO from listing fixtures; the final runs use short hi-dark/hi-light paths.
No product workaround was added. Physical output/X11 checks were not repeated
for this fill-only change; no new permanent test was added.

Reproduce with `cmake --build work/build-unify -j3` and
`cmake --build work/build-unify-release -j3`, then the existing
`tests/run-nested.py` with WINIX_DESKTOP_QA_SUITE=no-popups. The retained
work/qa/transparent-highlights-20261122/run-wallpaper.py wrapper additionally
selects a private flat wallpaper via WINIX_DESKTOP_QA_WALLPAPER_COLOR. Raw build,
CTest/native logs, pixel probe, source/plugin backups and captures are retained
under work/qa/transparent-highlights-20261122 and work/qa/hi-dark / hi-light.

Atomically installed only the Release plugin (SHA-256
177366897b8ced48fbeb8e5a3f0333c02bd90c5b7aa2ad1a46e5b4d847dab4b4)
and reloaded Plasma. PID 521238 maps its exact installed inode. Desktop-file hashes
and Experience preferences match the saved snapshot, and there are no new
plugin QML errors. The change is active. No commit or package release was made.


## 2026-11-22 20:19 (Africa/Tunis) — Match Explorer item-menu exclusions

The user found desktop commands that had already been removed from Explorer.
The independently copied windows-commands.json matched the reference exactly,
but it described grouping only. Explorer also excludes providers and constructs
different actions in its host's winixexplorercontextmenu.cpp. Desktop had copied
the ordering and then appended every unpositioned native action as an extra,
reintroducing Activities, Move to New Folder, multiple-selection Paste and
Create shortcut for a single link. The before-run captures reproduce this.

- src/itemmenus.cpp now applies an independent, surface-specific removal policy
  before lookup and wildcard extras. Activities, Move to New Folder and slideshow
  providers are removed, including generic Actions containers; newly empty
  containers/separators are omitted. Native action objects are detached rather
  than deleted or triggered. Stable native IDs and providers' owning translation
  domains handle unnamed KDE actions, mnemonics and shortcut suffixes. Ordinary
  unknown providers are still retained. Application, template, tag, sharing and
  destination submenu contents keep their own commands.
- A2/A5/A7 omit terminal; A5/A6/A7 omit Paste. Single folders/folder links retain
  available native Paste. Item Create New and A4 Create shortcut are omitted.
  Duplicate uses the reference label Duplicate Here. A12 follows the host's
  dedicated Restore/clipboard/permanent-delete/path/Properties command set,
  excluding generic providers such as Administrator, Empty Bin and Plasma Vaults.
  B12/C4 retain their explicit desktop location/shortcut operations, including
  original Shortcut properties, without generic Open with/compression/sharing/
  tags/administrator/duplication/shortcut-creation/destination commands.
- src/desktopexperience.cpp::addItemActions no longer creates redundant Open for
  Trash contents or Create shortcut for a single link. Background, New submenu,
  inline editor and drop menus keep their separate policies. The source/resource
  copy, colors, preferences and build remain independent of other Winix projects;
  no dependency or shared package was added. README and the coverage, provenance
  and build/check documentation describe the policy and reproduction.
- tests/experience-test.cpp exercises nine surfaces with both clipboard states,
  provider matching in English/French/Arabic, preserved callbacks/checked state,
  valid extensions and protected descendant menus. tests/menu-parity-native.py,
  dispatched by tests/nested-session.py's menus suite, verifies real native menus
  in a private compositor. Its 23 selections cover file/unknown/image/archive/
  read-only/launcher/folder, file/folder/broken symlinks, local/URL shortcuts,
  multiple/heterogeneous/mixed selections and This PC/Recycle Bin, repeated with
  empty and populated clipboards. Five more cases cover Trash selection shapes.

Checks: diagnostics and Release builds passed without compiler warnings; all
six Release CTest suites passed. Both Dark and System native runs passed all 51
menu cases plus retained single-folder Paste and Trash/Restore callback checks
(53 reported checks each). Folder Paste targeted the selected folder and
retained source bytes; Restore recovered the selection and original contents.
The existing full experience suite additionally passed inline creation/naming,
Copy as path, real Create shortcut, same-folder copy naming, native Copy/Move/
Link/drop-shortcut/Cancel, and Trash/background/Restore checks. Inspected actual
Dark file/folder/mixed menu captures for order, removed entries and separators.
English/French/Arabic provider-label tests passed; actual full native menu runs
used the session's English locale. X11 and physical multi-monitor output were
not tested. No Explorer source or command-review document was modified.

Reproduce: cmake --build work/build-unify -j3; build work/build-unify-release
likewise, then ctest --test-dir work/build-unify-release --output-on-failure.
Run tests/run-nested.py with WINIX_DESKTOP_QA_BUILD=work/build-unify,
WINIX_DESKTOP_QA_SUITE=menus and a fresh short WINIX_DESKTOP_QA_DIR under work/;
add WINIX_DESKTOP_QA_SYSTEM=1 for System. WINIX_DESKTOP_QA_SUITE=experience runs
the existing operation suite. Source audit hashes, before/after command lists,
raw build/test logs, source/plugin backups and installation manifests are in
work/qa/menu-parity-20261122. Verified native runs/captures are work/qa/mp-dark3,
work/qa/mp-system and work/qa/mp-ops; earlier failed runs identified additional
generic Trash providers and are not counted as successful verification. No
commit was made in this untracked source snapshot.

Atomically installed the tested Release plugin (SHA-256 bf04dabd7852b183d4a0751006e0017cd3b44a09668b1081e7a2fc02116d66d5) and reloaded Plasma. PID 534213 maps its exact installed inode. Desktop file/link manifests and winixdesktoprc match the saved before snapshot. The updated menus are active. No package was built or published.


## 2026-11-22 20:44 (Africa/Tunis) — Hide for the four supplied desktop shortcuts

At the user's request, supplied Home, This PC, Recycle Bin and Settings menus
omit Open with, Copy, Cut, Duplicate Here, Compress, Move to Recycle Bin,
Delete/Delete Permanently, Share, Assign Tags, Copy as path and Shortcut
properties wherever offered. Hide takes the permanent-delete position and
permanently deletes the selected desktop-entry shortcut through KDE. Rename
and remaining applicable commands, native permissions and configured deletion
confirmation remain available. No icon visibility setting or dependency added.

`src/itemmenus.cpp::managedDesktopShortcuts()` recognizes the four supplied
`org.winix.Desktop.{ThisPC,Home,Trash,Settings}.desktop` identities independently
of translated/customized display names. Empty, ordinary mixed and Trash-item
selections retain their current policy; all-supplied selections receive the
same filtering as single icons. `src/itemmenus.h` declares this predicate and
the optional selection flag for `arrangeItemMenu()`. The existing A2/A4/A5 and
B12/C4 layouts remain in use. `excludedShortcutCommand()`,
`excludedItemAction()` and `pruneServiceContainers()` filter before lookup and
wildcard extras, including generic nested service containers. Ordinary entries,
files, background/editor/drop menus and Trash contents retain their policy.

`src/desktopexperience.cpp::addItemActions()` creates Hide through the existing
native-command forwarding helper, targeting Plasma's `del` QAction. Its enabled
state and callback continue to follow the native source. `prepareMenu()` passes
the actual selection scope. KDE removes the selected .desktop files without
following their targets or putting them in the Recycle Bin. The initialized icon
setup policy already leaves removed shortcuts absent at login/repeated enable.
README and `docs/desktop-experience.md` document the final behavior.

Extended `tests/experience-test.cpp` with identity, selection scope, exclusion
and disabled-Hide cases, and `tests/menu-parity-native.py` with all four menus,
clipboard states, all-supplied and ordinary mixed selections, plus native
permanent-deletion cancellation/confirmation for each supplied icon. Reproduce:
`cmake --build work/build-unify -j3`, build `work/build-unify-release` likewise,
then `QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify-release --output-on-failure`.
All six Release CTest suites passed. Run `tests/run-nested.py` with
`WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify"`,
`WINIX_DESKTOP_QA_SUITE=menus` and a fresh short QA directory under work/;
add `WINIX_DESKTOP_QA_SYSTEM=1` for System. Final private Wayland runs
`work/qa/hide-dark4` and `work/qa/hide-system` each passed 67 menu/callback checks.
Escape retained each fixture byte for byte; Enter on the focused native Delete
Permanently button removed each actual fixture. Home sentinel contents,
unrelated files and the complete Trash-file manifest stayed intact. Inspected
the four Dark icon menus, native confirmation and System Home capture.

Earlier native runs exposed QA assumptions about the confirmation label,
accelerator and pointer activation. Using the native focused button resolved
these without a runtime workaround. A temporary diagnostic inventory experiment
was fully restored: `src/desktopplugin.cpp` matches the saved before snapshot.
X11, physical multi-monitor input and other languages were not rerun.

Atomically installed the tested Release plugin with SHA-256
`51dfe7040f0c5be594679627895d0cc0cb145db6c4d0a4a5ed4c298911d875d8`, then restarted
`plasma-plasmashell.service`. PID 555635 maps its exact installed inode. The
four real desktop shortcuts, icon-setup state and `winixdesktoprc` match the
before manifest; no user icon was deleted by installation or tests. Backups,
build/test logs, source diff and installation/verification manifests are under
`work/qa/hide-icons-20261122`; final native receipts remain in the two session
directories. Release diagnostics remain disabled. No package was published or
commit made in this untracked source snapshot.


## 2026-11-22 21:15 Africa/Tunis — Apply Recycle Bin naming from Explorer independently

**Request/result.** Updated the desktop product after Explorer's bin-name change. Independent `resources/menus/windows-commands.json`, `src/itemmenus.cpp` and `src/desktopexperience.cpp` now use Move to Recycle Bin, Empty Recycle Bin and Configure Recycle Bin… for their applicable commands. Updated native-menu expectations, documentation, historical explanatory wording, the titles of the three independently bundled bin SVGs, their source references and recorded provenance hashes. No artwork geometry, runtime dependency on Explorer, global Plasma translation/palette, operation or preference change was introduced. Stable trash filenames/protocol/action IDs remain native.

**Background command scope.** `MenuBuilder::bind()` is available as the existing static proxy-binding helper. `DesktopPlugin::contextualActions()` binds the plugin's `m_emptyTrash` proxy to Folder View's native Empty action with its local label, retaining availability, lifetime and callback. It does not rename Plasma's original action. Item menu labels continue to restore the native text when the menu goes away. Plasma-owned dialogs and other KDE applications retain their own translated wording; Explorer's temporary catalog registration is never loaded into Plasma. Updated `docs/desktop-experience.md` documents that boundary.

**Verification.** Release diagnostics remain OFF. Both Release and diagnostic builds passed; all **6/6 Release CTest suites** passed on the final current sources. Added `ExperienceTest::recycleBinLabelsAreLocal()` to check menu presentation/restoration, framework-translation isolation, native callbacks and the background proxy's enabled-state forwarding; its explicit British English run passed. The existing isolated native Wayland menu/operation suite passed **68 checks** in both the English and British English runs, including supplied-icon, multi-selection, restore and native permanent-deletion cancellation/confirmation cases. Inspected the British English bin menu. Every copied artwork hash matches its provenance record. Initial runs overlapped separate in-progress HTML-template edits and failed that unrelated fixture; those edits were retained and their final rebuilt suite passes. No unrelated edits were reverted or attributed to this naming change.

**Delivery and reproduction.** Built with `cmake --build work/build-unify-release --parallel 3` and the diagnostic `work/build-unify` equivalent. Run `LANG=en_US.UTF-8 LC_ALL=en_US.UTF-8 LANGUAGE=en QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify-release --output-on-failure`. Native checks use `WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify" WINIX_DESKTOP_QA_SUITE=menus WINIX_DESKTOP_QA_DIR="$PWD/work/qa/recycle-gb" LANG=en_GB.UTF-8 LC_ALL=en_GB.UTF-8 LANGUAGE=en_GB python3 tests/run-nested.py`. Installed with `python3 tools/install-local.py --build work/build-unify-release`, preserving the existing enabled choice, then restarted `plasma-plasmashell.service`. PID **586273** maps the exact tested installed plugin inode. Its SHA-256 is `d57e0a20b10d0b37a3f81c71f764b1a575109ec77c8e51a31c1ae964541f365c`. The four actual desktop shortcuts, independent configuration and setup/activation state match the immediately-before-install hashes. No user icon was deleted, recreated or moved by this update. Backups, source/file hashes, build/test/native logs, provenance checks and installation/mapping receipts are under `work/qa/recycle-bin-20261122/`; native receipts/captures are in `work/qa/recycle-menus/` and `work/qa/recycle-gb/`. No native X11, distribution package or commit is claimed for this untracked snapshot.

**Later session state.** A final read after the successful install-time comparison observed only `[DesktopIcons][153] Visible` changing from true to false. The current visibility choice was preserved; shortcuts, setup/activation state and all other configuration bytes still match the pre-install snapshot. This later session change was not reverted or attributed to the naming update. See `work/qa/recycle-bin-20261122/post-restart-state.json`.


## 2026-11-22 21:25 (Africa/Tunis) — Remove desktop item hover tooltips

The user requested removal of the name/type/size popup shown when hovering over
an Office document. Plasma 6.3.6 enables the native ToolTipArea whenever either
its tooltip preference is enabled or the label is truncated, so changing the
preference alone would leave the reported shortened-name case active.

`resources/qml/Experience.qml` now follows each lazily loaded delegate's toolTip
and reversibly binds only its `active` property to false. The native item remains
enabled for hover tracking, highlights, selection and menus. This applies to
files, folders and shortcuts in Dark and System, independently of full-item
highlighting, and retains the existing folder-arrow/preview suppression. The
original native binding is retained through Binding.RestoreBindingOrValue;
no system Plasma QML or persistent tooltip preference was changed.

`src/desktopplugin.cpp` adds diagnostic-only tooltip existence, activation,
containsMouse and truncated-label observations. `tests/no-popups-native.py`
extends the existing isolated Wayland test with actual pointer movement over a
text file, long Word/Excel document names, a folder and a desktop shortcut. Each
is hovered twice for 1.6 seconds; native hover tracking remains true and tooltip
activation remains false. Both Office labels are confirmed truncated. Existing
folder-arrow, selection, context-menu and fixture-content checks still pass.
README.md and docs/desktop-experience.md document the behavior.

Built both work/build-unify and work/build-unify-release with
`cmake --build <build> --parallel 3`. All six final Release suites passed with
`QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-unify-release --output-on-failure`.
Native tests passed using `WINIX_DESKTOP_QA_BUILD="$PWD/work/build-unify"
WINIX_DESKTOP_QA_SUITE=no-popups WINIX_DESKTOP_QA_DIR="$PWD/work/qa/tt-dark2"
python3 tests/run-nested.py`, and again with WINIX_DESKTOP_QA_SYSTEM=1 and
work/qa/tt-system. Inspected Dark Word and System Excel captures. The first
extended test reached the shortcut case but used its filename instead of its
native display-name geometry key; the fixture lookup was corrected before both
successful final runs. Native X11 and physical multi-monitor input were not run.

Installed via `python3 tools/install-local.py --build work/build-unify-release`
and restarted plasma-plasmashell.service. PID 596732 maps the exact installed
plugin inode; build and installed SHA-256 both equal
`f3f40a016f774cb25ef449ece784247fce94a30f281b3aa3ac16bb455e79426c`.
Release diagnostics remain OFF. The 13 recorded desktop/configuration/setup
paths match their pre-install values. Source/plugin backups, diff, build/test
logs and verification receipt are in work/qa/tooltips-20261122; native results
and captures are in work/qa/tt-dark2 and work/qa/tt-system. No package or commit
was created in this untracked source snapshot.


## 2026-11-22 22:24 Africa/Tunis — Match the actual Explorer item menus and remove destinations

**Problem and result.** Desktop had explicitly constructed KFileCopyToMenu and
retained Copy To / Move To through wildcard extras. The copied command JSON
orders commands; the Explorer host also decides which providers and opening
commands exist. The previous expectation matrix missed that composition layer.
Removed destination-menu construction and exclude copy/move destinations from
all item profiles and nested generic service containers. The existing supplied
Home/This PC/Recycle Bin/Settings Hide policy and subsequent tooltip/bin-name
changes were preserved. Explorer production source, preferences, installed
plugins and COMMAND-REVIEW.docx were not modified by this correction.

**Implementation.** `src/itemmenus.cpp` applies native-identity/translated-domain
exclusions and the actual file/folder/multiple/mixed/link/Trash policies. Ordinary
.desktop URL links use the file profile; supplied shortcuts retain their named
policy. Unknown service commands sharing a host icon remain distinct: Run In
Konsole must not become the omitted Open in Terminal command. Native drop labels
and folder-navigation capitalization are retained. `src/desktopexperience.cpp`
merges physical-file KFileItemActions services without duplicate actions, places
these services in the reference order, preserves the native bold default Open
callback and its named Open with entry, and supplies folder application offers
under the native openwith action authorization. Files without an associated app
keep the chooser without a fabricated Open. Installed Winix Explorer/Dolphin
commands implement folder window/tab/split actions; tab uses an existing native
D-Bus window. Capability intersections, native actions, callbacks and enabled
states remain in effect. Folder pin/sharing rules follow the appropriate surface.

Trash Cut is presented because Plasma hides its native Cut action for Trash.
It uses the native Copy encoder and KDE cut metadata without enabling or changing
the hidden action. Its URLs remain trash:/ and its physical/portal URL payload
is omitted, so native KIO Paste moves through the Trash worker and removes both
the stored file and its .trashinfo. The actual pointer-driven test verifies
clipboard URLs/cut state, exact moved contents, removed metadata, a clean Trash
listing and restoration of the remaining items. Earlier QA exposed the orphaned
metadata left by passing the resolved local source; that was corrected.

`src/menubuilder.cpp` excludes HTML by template identity and retains Link to
Location (URL), including when the theme gives both the same icon. Native
size-specific template/theme icons are retained, with independent bundled
fallback/Office artwork. Menu drawing remains scoped to this plugin. The release
links no Explorer library and does not load its configuration or modules.

**Native visual evidence.** Built a QA-only reference against the actual current
Explorer host and a freshly built current Context Menu plugin, with its actual
user menu preferences. The source/rule hashes are in reference-audit.json. Final
private Wayland runs `work/qa/vp18` (Dark) and `work/qa/vp19` (System) each passed
**73 menu/callback checks** and **224 paired image comparisons**, totalling **448
pairs / 896 menu images, zero differing pixels**. Comparisons also require equal
rows, labels/order, enabled/default/checkable/checked state, submenu flags and
geometry. Cases cover 30 selections with empty/full clipboards: text, genuinely
unassociated binary, executable, image, archive, read-only file/folder, ordinary
launcher/URL entry, file/folder/broken symlinks, multiple files/folders/images,
heterogeneous/mixed selections and supplied shortcuts; plus five Trash shapes,
the native rename menu and real file/folder drop menus. The common New submenu
and all seven installed submenu types are paired. The separately customized
supplied icons and desktop-specific background controls are explicitly listed
as exceptions, exercised against their existing desktop contract, and are not
claimed identical to Explorer's different host UI. Reviewed contact sheets for
every root family and submenu type in both appearances. The self-contained
`visual-comparison.html` includes every paired image and a searchable viewer.

The reference and Desktop have separate sycoca caches. Sharing a cache across
their distinct configurations had intermittently emitted “No ksycoca database
available” and temporarily omitted application offers in reference captures.
A separate reference-cache plus completed kbuildsycoca6 initialization resolved
that QA failure; final runs contain no such errors. Captures use native keyboard
submenu navigation, visible/polished widgets, a pointer outside the popup and
scroll the selected reference item into view before renaming. QT_HASH_SEED=0
normalizes tied application ranking. Actual installed Claude service entries
are included in the final comparisons; none of those service callbacks were
triggered or sent data. All input and file effects remain in disposable sessions.

**Other checks and reproduction.** Both independent Release builds passed.
All **6/6 final Release CTest suites** passed; the focused native delivery suite
on the final diagnostic build passed **72 checks**. The full experience suite
in `work/qa/evfinal` passed its 10 grouped checks, including actual template
creation, single/multiple rename, rename Undo, same-folder paste, real external
Copy/Move/shortcut/symlink/Cancel drops, Trash/Restore and A11 background rules.
Unit regressions cover exclusions across profiles/clipboard states and translated
provider labels, nested service scope, common service icons, callbacks/state and
HTML/URL-template identity. Release QA hooks are compiled out and verified absent
from exported symbols. No native X11, physical multi-monitor input, other theme
or live translated-language visual run is claimed; provider-label unit checks
include English, French and Arabic.

Build with `cmake --build work/build-visual --parallel 3` and the
work/build-visual-release equivalent. Run `QT_QPA_PLATFORM=offscreen
dbus-run-session -- ctest --test-dir work/build-visual-release --output-on-failure`.
Optional paired reference helpers/build inputs are kept in this QA directory:
`build-probe.py`, `explorer-probe.cpp`, `run-visual.py`, `compare.py`,
`review-sheets.py`, and `build-report.py`. Run `python3
work/qa/menu-visual-20261122/run-visual.py <fresh-dark-name>` and again with
`<fresh-system-name> system`, then compare each work/qa/<name> directory with
compare.py. These are reference-only QA dependencies, not Desktop build/runtime
requirements. The regular isolated matrix remains `WINIX_DESKTOP_QA_BUILD=work/build-visual
WINIX_DESKTOP_QA_SUITE=menus WINIX_DESKTOP_QA_DIR=work/qa/<fresh-name>
python3 tests/run-nested.py`. Build/test/native/comparison logs and source hashes
are retained beside the helpers; successful final native receipts are in vp18,
vp19 and mf-delivery.

**Delivery.** Atomically replaced only the installed user-local plugin and
restarted plasma-plasmashell.service. PID **647437** maps its exact
installed inode **6351925**. Release/installed SHA-256:
`321d0c4a83d2dbb7399aa10f812478ba1095041a90ffb9028f81f29d8f6e79fc`.
All **11** immediately recorded desktop/configuration/setup paths
match their pre-install state, including the current hidden-icon preference;
no user icon was recreated, deleted or moved. The previous plugin/control files
are under delivery-before and exact hashes/mapping are in delivery-verification.json.
No distribution package, commit or publication was made in this untracked
snapshot. README.md, desktop-experience.md, build-and-install.md and provenance.md
were updated with the corrected behavior and validation scope.

## 2026-11-26 12:58 (Africa/Tunis) — 0.0.22 initial distribution portability

**Reason and scope.** The user selected KDE Plasma as the integration scope and
requested initial removal of Debian-specific runtime assumptions, verification
on Debian/Ubuntu before distribution, and Fedora as a later stage. Explorer's
isolated filesystem workflow was inspected read-only and adopted as a pattern;
Desktop still imports no Explorer code, runtime, shared package or preferences.

**Implementation.** `src/runtimeprobe.cpp` and its CMake target discover plugins
through Qt, XDG and the configured KDE installation location, and instantiate
the actual candidate in a separate offscreen process. An incompatible local
candidate is not hidden by a compatible system copy. The production CLI's new
`--check` reports paths, Qt/runtime load errors, build-time Plasma version,
required commands and the active user-service state. This is a user-facing
runtime health check, distinct from the opt-in native QA hooks that remain OFF
in Release builds. No Python Qt binding or other Winix package was added.

`tools/winix-desktop` no longer scans `/usr/lib/*/qt6/plugins` for activation.
It checks loadability before mutation and requires an active Plasma service for
immediate reload. Failed/timed-out reloads restore the previous configured
selection, including the implicit native default, and preserve activation state.
Initial shortcut creation follows successful application. Disabling does not
depend on the helper. `tools/install-local.py` installs/removes the helper and
supports explicit `--no-restart` installation/removal for offline profiles.

`src/folderviewbridge.{h,cpp}` centralize view/action lookup and private naming
capability checks; `desktopplugin.cpp` and `desktopexperience.cpp` use them.
Naming hooks are checked before replacing native editors/callbacks. Existing
supported native menu, creation, paste, rename and appearance behavior is retained.
This is an initial boundary, not a claim that every private QML/delegate contract
has become a stable public Plasma API.

**Independent verification tools.** `tools/run-environment.py` mounts distribution
roots with read-only source, private work/home/process state and no host D-Bus.
Only roots explicitly marked for Desktop can be provisioned. Common Debian/Ubuntu
build and native QA dependency lists are maintained in `tools/`. The native
runner discovers ActivityManager from its D-Bus service and accepts both common
qdbus names. `tools/check-installed.py` checks installed files, real loader
compatibility, first activation, shortcut assets, disabling and repeated setup
in disposable profiles. The Debian builder includes the new helper in ELF
dependency generation, rejects stale project-version caches, and removes the
unused product dependency on qdbus (retained for QA). Project/metadata/README
version is 0.2.2; build/install/compatibility documentation is updated.

**Initial checks.** All 7 initial local Release CTest suites passed. The new runtime
suite exercises real plugin loading in Debian-style, Fedora-style and custom
Qt paths, corrupt-local-plugin precedence, read-only inspection, missing-service
preflight, reload rollback, deferred activation and recovery without the helper.
Existing desktop-icon tests also cover the installed helper and offline installer.
Native Debian Wayland receipts in `work/qa/p26e2`, `p26m` and `p26v2` passed
10 operation groups, 72 menu/operation checks and 9 desktop/view checks.
The file menu capture was visually inspected. One initial drag/cancel pointer
run failed; a fresh isolated run passed all five real external drop actions
without a product workaround. A legacy view check still expected every New
icon to be bundled; it was corrected to the already documented behavior:
native folder/text/template icons, with bundled Office artwork. The full view
suite then passed. An initial overlong native QA path exceeded Unix socket
limits; fresh short QA paths were used thereafter. Initial failed receipts remain.

**Distribution environments.** Dedicated roots are under the external
`WinixDesktop-builds/` directory. Debian 13 uses the verified cached base archive
SHA-256 `05d41866443cc69c093ea001c398444b698a0bc21f99701c2aaa11071dc2a6ff`;
the shared Explorer root is not modified. Ubuntu 25.04 uses the official Ubuntu
OCI amd64 manifest/layer recorded beside its root; downloaded layer SHA-256 is
`c62190a9ab61c5fadad5c83c08965df006562241538b21f41b5efd457dc50ccf`.
Package provisioning is isolated and uses each distribution's own repositories.
Detailed logs, prior-source backup and the candidate inspection are retained in
`work/qa/portability-20261126/`. Final distribution results and package receipt locations are recorded below.

**Boundaries.** No Fedora package/support claim, Ubuntu 26.04/Plasma `.so.7` ABI
claim, native X11, other architecture or physical multi-monitor certification is
made. An absence of exact-version dependency pins does not bridge different
Plasma SONAME families. This repository remains an untracked snapshot; no commit
or remote publication has been made by this work.

**Final source/native verification — 2026-11-26 13:59 (Africa/Tunis).** Local
Release, cold Debian 13 and independent Ubuntu 25.04 source builds each passed
all **8/8 CTest suites**. The eighth suite, `folder-view-compatibility`, checks
click hit-testing, stale hover correction and preservation of editor/unsupported
view handling. Cold roots use their own compilers, Qt and KDE packages; exact
package inventories are in `work/qa/portability-20261126/*-packages.tsv`.

A real Ubuntu discrepancy was found: Plasma 6.3.4 reuses stale hover state when
opening the next right-click menu. The guarded FolderView bridge now refreshes
the actual clicked delegate; blank desktop clicks clear native selection before
opening containment actions. Editor/widget input is excluded. Native item actions
still execute the installed KDE callbacks, with their original enabled states.
System Plasma QML files are not changed. Relevant files are
`src/folderviewbridge.{h,cpp}`, `src/desktopplugin.cpp`,
`tests/folderviewbridge-test.cpp` and `tests/experience-native.py`.

Debian native receipts `p26eg`, `p26mg` and `p26vg` passed **10 experience groups,
72 menu checks and 9 view checks**. Ubuntu receipts `u26e9`, `u26m` and `u26v`
passed the same groups/checks with native Plasma 6.3.4, Qt 6.8.3 and KF6 6.12,
using the Debian-built diagnostic plugin. The independent Ubuntu Release build
also passed all eight suites. The Ubuntu folder-menu image was visually checked.
Final repeated experience receipts, including Ubuntu System appearance, are
indexed in the external release report. All native input goes only to a private
headless compositor and session bus, not the user's live desktop.

QA corrections preserve meaningful native assertions: batch rename accepts the
native 01/02 or 1/2 padding and still verifies both names and exact contents.
Drop tests locate empty desktop space afresh because Plasma can place the first
copied icon at the previous drop point; dropping again on that new file exercises
a different native action. The external helper arms a drag at the real toolkit
threshold and the test explicitly activates its source window, waits for prior
drag completion and retains input/result diagnostics. Initial failed receipts
remain for investigation; no production transfer callback was replaced.

The minimal Ubuntu OCI image excludes `/usr/share/doc/*` by default. Its dedicated
DPKG recipe now includes Winix Desktop's document directory, so package integrity
checks cover the complete product payload. No exclusion or package policy was
changed on the host. Native QA also creates its KDE service cache only inside
the disposable profile, enabling the compositor's input permission check on a
minimal image. The two dedicated roots passed `dpkg --audit` after provisioning.

**Package delivery and audit.** The release DEB is built in the cold Debian 13
root with diagnostics OFF, stripped binaries, generated ELF dependencies and
payload MD5 records. The exact file is installed on both distribution roots.
`tools/check-installed.py` covers real loader/paths, read-only inspection,
initialization/artwork, disable/reinitialize preservation and generated-shortcut
cleanup. Package verification, disabled-profile remove/reinstall/purge checks,
artifact SHA-256 values, ELF audit and the source snapshot are recorded in the
local bundle's `release-verification.json` and `SHA256SUMS`; keeping final hashes
outside packaged documentation avoids a self-referential checksum. The release
bundle is under `work/packages/debian13-ubuntu2504-amd64/`. The user's installed
live Desktop has not been replaced and no remote release has been published.

## 2026-11-26 22:02 (Africa/Tunis) — 0.3 native adapter architecture

**Reason and authorization.** The user requested the best architecture and runtime
efficiency for one Desktop product across Debian and Ubuntu KDE 25.04 and later.
The 0.2.2 path/activation portability work did not remove its native Plasma ABI
coupling. The user explicitly authorized implementation after discussing that
limitation. No separate program variant per Ubuntu release is introduced.

**Implementation in progress.** CMake now builds a Plasma-independent dispatcher,
a shared private menu/resources core with SONAME 1, and a native containment-action
adapter for the SDK's actual Plasma SONAME. `src/pluginloader.cpp` uses the public
KPluginFactory custom-factory interface and selects the Plasma ABI already loaded
by its host. `src/runtimeplatform.{h,cpp}` reads ELF dependencies and loaded
SONAMEs without importing Plasma types; mixed loaded families are rejected.
`src/modulebundle.{h,cpp}` validates source/product/core contracts, contained paths,
file hashes and selected native dependencies before factory instantiation. Only
one adapter is loaded/cached. No background service or IPC hop is added.

`src/runtimeprobe.cpp` no longer links Plasma. It identifies the installed shell's
native dependencies in its private offscreen process and exercises the same
factory. `--plugin-file` replaces the old `--plugin` spelling that QApplication
consumed as its own option. Reports include selected and actually loaded ABIs.
A legacy directly linked entry point is rejected before introducing another ABI.

`tools/assemble-bundle.py` merges independently built adapters while retaining
the baseline common core/tools. `tools/debian-module-dependencies.py` records each
module's dependencies in its native SDK. The Debian builder requires both current
ABIs (6 and 7), consistent source identities and diagnostics OFF for a universal
release. Baseline common requirements are retained, with alternative native
Plasma families rather than requiring the inactive family's newer Qt on old
systems. Module resolution and package installation remain release gates.
`tools/install-local.py` copies the whole bundle, replaces mapped ELF files by
rename, and installs its manifest last. Removal includes its private modules.

**Checks already observed.** Debian diagnostic and Release builds passed all
9 CTest suites; the same compiled diagnostic product passed the suites on Ubuntu
25.04. New checks cover ELF parsing, loaded-family discovery with harmless SONAME
fixtures, mixed-family rejection, dispatcher/probe/common-core dependency bounds,
stale bundles and damaged common code. Existing activation, icons, editor/menu
contracts and destruction/rollback tests operate on complete copied bundles.
Native Debian receipts `a6e2`, `a6m` and `a6v` passed 10 experience groups, 72 menu
checks and 9 view checks, including actual transfers, rename, Trash/Restore and
shell-restart state. No live user session was replaced or restarted.

**Environments.** Baseline builds use the existing dedicated Desktop Debian 13
SDK and Ubuntu 25.04 runtime root. Ubuntu 26.04 has its own verified official OCI
root, repository packages and work/home directories under `WinixDesktop-builds`.
SDK provisioning never runs host APT. Ubuntu 25.10/26.10 checks use new disposable
QEMU overlays over powered-off Explorer QA images, keeping their backing images
read-only; guest mutations and private compositor input belong only to Desktop's
new overlays. Their SSH transport uses the existing QA key without placing it
in source or product artifacts. The project still has no Explorer dependency.

The new architecture is documented in `docs/architecture.md`. Final ABI 7 native
results, exact universal package verification and delivery receipts follow after
those gates complete. Earlier failed experimental receipts remain under
`work/qa/architecture-20261126/`; no remote release is being published.


### 2026-11-26 22:56 — multi-ABI native compatibility corrections

**Changes.** The source identity and manifest now bind dispatcher, common core
and adapters to the same build input. Both SDK builds use the adapter's final
origin-relative RPATH even before installation, preventing SDK 7 assembly from
retaining a build-tree search path or an empty current-directory entry. Only
`$ORIGIN/..` locates the private shared core; no absolute SDK/build directory is
part of the installed search path.

Native matrix testing exposed and corrected four actual differences: newer KIO
retains closed batch-rename dialogs, newer delegates use required roles and omit
old name/label/model aliases, the built-in directory template changed its URL,
and newer native Trash Cut exports physical file URLs. The adapter clears the
closed dialog reference, reads model DisplayRole with guarded delegate fallbacks,
accepts labelArea, identifies Directory.desktop independently of its template
URL, and preserves the native Cut encoder before normalizing both KDE and
standard URI formats to the Trash worker. Real Cut/Paste must preserve contents,
remove the original file and remove its trashinfo. Ordinary Trash-link shortcuts
also retain native Copy/Cut when a newer FolderModel omits those menu entries.

**Observed verification.** Both SDKs passed all 9 CTest suites after the native
corrections. Debian 13, Ubuntu 25.10, 26.04 and 26.10 passed the complete native
experience (10), menu (72) and view (9) suites, including state after shell
restart, before the final RPATH-only assembly correction. The final payload is
being run across all five targets, including Ubuntu 25.04; its exact source,
module and package hashes and installed lifecycle receipts belong to the
release-verification artifact rather than an assumption from a successful build.

**QA reliability.** Repeated private sessions now reset their disposable
profiles, including clipboard history and Trash, and allow cold desktop-worker
startup before checking fixture listings. The clipboard helper records both
standard URI-list and KUrlMimeData's preferred KDE URLs. Native input links libm
for newer libwayland and uses only the private compositor's development input
permission override. Qt's software scene graph belongs only to QA. No live
host desktop, user profile, system Plasma file or Explorer environment changed.


### 2026-11-26 22:59 — 0.0.30 architecture and native release gates complete

The final assembled diagnostic payload, including the final adapter RPATH,
passed 10 experience groups, 72 menu checks and 9 view/restart groups on each of
Debian 13 and Ubuntu KDE 25.04, 25.10, 26.04 and 26.10. Both SDKs passed all 9
CTest suites. The same dispatcher, baseline shared core and tools were used
throughout; the shell selected adapter ABI 6 on the first three targets and ABI
7 on the latter two. Visual inspection of the Ubuntu 26.10 folder menu and inline
folder editor also passed. No source or payload change remained necessary after
these gates.

Reproduction uses the dedicated SDK runner and the same combined native bundle
with `WINIX_DESKTOP_QA_SUITE=experience|menus|view`, then the universal Debian
builder with the dependency-recorded ABI 7 bundle. The QA orchestration and raw
receipts are under `work/qa/architecture-20261126/`. The source snapshot,
release DEB and machine-readable verification are delivered together under
`work/packages/debian-ubuntu-kde-amd64/`. That verification binds the exact
package, all installed regular files, each native payload and source identity;
it records installed preflight/activation/artwork cleanup, clean DPKG audit and
remove/reinstall/purge preservation of a disabled profile and edited shortcut.
Diagnostics remain OFF in both release adapters. This is a local delivery;
the live host installation and remote releases are unchanged.

Support is KDE Plasma 6 Folder View on the tested amd64 matrix. The product no
longer needs a user-selected build per Ubuntu release. An unknown future Plasma
ABI or private interface change can still require an ordinary update within the
same package. Fedora, X11, other architectures and physical multi-monitor input
remain separate validation work.


### 2026-11-27 13:06 — 0.0.31 unified Fedora KDE RPM and native compatibility

**Change and architecture.** `packaging/rpm/build-package.py` assembles one
`winix-desktop-0.3.1-1.x86_64.rpm`, without a Fedora-release suffix. Fedora 41
supplies the common Qt 6.8 baseline and Plasma ABI 6 adapter; native Fedora 42
and 45 SDKs supply ABIs 7 and 8. The source/version/core contract is checked at
assembly. Normal automatic common ELF requirements remain enabled, while each
adapter's complete native requirements are conditional on its Plasma SONAME.
The private core is resolved within the package and is not advertised as a
system library. System Settings is required by its installed command path;
Fedora's package is named plasma-systemsettings. Standard Fedora stripping runs
before the final bundle hashes are recorded. Autostart is config(noreplace);
there are no root profile-editing scriptlets or compile-at-install steps.

**Cross-SDK correctness.** CMake hides C++ and inline symbols and rejects
unresolved core/adapter links. `src/coreexport.h` and the common public headers
export only the Winix API. A real Qt 6.8/6.11 crash was traced to interposition
of incompatible private QPodArrayOps implementations; their symbols now remain
local to each module. `src/itemmenus.cpp` retains native QWidgetAction widgets
and rearranges ordinary actions around them, preserving widget identity,
callbacks, disabled/checked state and native relative order. This fixes the
newer native set-folder-icon provider's widget-recreation crash.

**Folder View and KIO.** `folderviewbridge.*`, `desktopexperience.*` and
`resources/qml/Experience.qml` check typed editor capabilities, create the
installed native editor through its bound factory, and preserve the native
commit callback. Typed null and editor restoration use QML property writes.
New-item naming maps the selected model row to its grid slot and waits for the
actual delegate. Delegate labels/frame/tooltip discovery accepts newer layouts.
Batch rename retains its dialog strategy until the native asynchronous job
reports completion/error, rather than deleting it at window acceptance. Real
multi-file enumeration and contents are tested; the expected numbering remains
strict. Older generic editors retain the existing KIO CopyJob/Undo behavior.

**Build isolation and QA.** `tools/run-environment.py --overlay` keeps a lower
SDK read-only, with Desktop-only writable layers and provisioning markers.
`tools/fedora-*-dependencies.txt` record native build/QA packages. Source copies
for incremental VM builds refresh timestamps when their contents change; a
stale object cannot silently survive a source synchronization. The three SDKs
passed all nine CTest suites, including typed-editor creation/restoration,
untyped-null cancellation, asynchronous naming targets and QWidgetAction
identity. Native experience passed on Fedora 41–45; the full menu/view gates,
release dependency/lifecycle checks and exact versions/hashes are recorded in
the accompanying release-verification JSON. The Fedora 41 RPM candidate passed
DNF installation, removal/reinstallation, RPM verify, DNF check and installed
preflight with user-profile/shortcut preservation.

Reproduce with the dedicated SDK recipes in build-and-install.md, record each
native bundle with `tools/rpm-module-dependencies.py`, then run CTest and
`tests/run-nested.py` with `WINIX_DESKTOP_QA_SUITE=experience|menus|view` against
the same assembled diagnostics-enabled payload. QA uses a private solid-color
Folder View desktop, compositor, bus and input seat. KWin drag coordinates use
callDBus; file checks wait for complete contents, and native pointer tests wait
for a rendered delegate after model resets. Release adapters have diagnostics
OFF; `tools/check-installed.py` checks their installed selection, payload,
activation, artwork and cleanup. Raw orchestration/receipts are under
`work/qa/fedora-20261127/`; delivery is `work/packages/fedora-kde-x86_64/`.

The frozen 0.3.0 Debian/Ubuntu bundle and its checksum inventory remain intact.
The live host installation, Explorer sources/lower SDKs and original VM disks
are unchanged. This validates native headless Wayland KDE sessions on x86_64;
X11, physical multi-monitor input and other architectures are separate work.
Future unknown Plasma ABIs/private interfaces may require an ordinary product
update inside this same RPM, without a user-selected package per OS release.


### 2026-11-27 13:21 — 0.0.31 Debian/Ubuntu rebuild and release verification

Rebuild the single amd64 DEB from the same production source identity as the
0.3.1 Fedora release, including its shared Qt symbol-visibility, QWidgetAction,
typed-editor/cancellation/restoration and asynchronous batch-rename corrections.
This step adds no product feature or C++ change. Debian retains native Plasma
ABI 6 and 7 adapters; the common core, dispatcher and tools come from Debian 13,
with the ABI 7 adapter built in its native Ubuntu SDK. Inactive newer adapters
retain the existing baseline dependency policy.

The isolated `tests/native-smoke.py` now reads the Desktop fixture established
by its runner directly. The minimal Debian SDK lacks `xdg-user-dir`; the test
does not need that extra helper to rediscover its own explicit XDG fixture.

Both native SDKs passed all nine CTest suites. Release gates run the same combined
diagnostic payload through the complete experience/menu/view suites on Debian 13
and Ubuntu KDE 25.04, 25.10, 26.04 and 26.10. One unchanged release DEB must pass
APT resolution/installation, installed preflight, payload hashing, DPKG verify
and audit, plus remove/reinstall/purge preservation of disabled preferences,
an edited shortcut and unrelated settings. The delivery verification JSON records
actual results, exact package/library versions, commands and SHA-256 receipts.

Reproduction follows docs/build-and-install.md: compile diagnostics/testing ON
for CTest/native suites, separately build release adapters with diagnostics OFF,
record dependencies with tools/debian-module-dependencies.py, then assemble with
packaging/debian/build-package.py and --adapter-bundle. Orchestration and raw
receipts are under work/qa/deb031-20261127/. Native sessions use private buses,
compositors, input, clipboard and disposable profiles. Lower SDK roots and old
VM disks remain read-only; new SDK work and package writes use dedicated overlays.

Delivery is work/packages/debian-ubuntu-kde-amd64-0.3.1/, containing the DEB,
source snapshot, verification and checksums. The frozen 0.3.0 DEB and 0.3.1 RPM
bundles remain intact. No live host installation or desktop is replaced. Testing
covers native headless Wayland on amd64; X11, physical multi-monitor input and
other architectures remain outside this validation. Unknown future Plasma ABIs
or private interface changes can require a normal update within the same DEB.

## 2026-11-27 18:14 — Retire temporary QA/build environments to reclaim storage

Time zone: Africa/Tunis (24-hour time).

**Reason and authorization:** the user explicitly requested removal of nonessential
build/test environments, temporary VM images and backups while preserving primary
code and important final deliverables. The historical backup was explicitly in
scope after clarification.

**Completed storage cleanup:** permanently removed the four discussed directories
on the external Linux build volume: `WinixCopy-qa`, `WinixDesktop-builds`,
`WinixExplorer-builds` and `WinixExplorer-backups` (including the 2026-11-22 full
backup). Deletion used exact inspected paths with `rm --one-file-system`; no
nested mounts or running QEMU guests were present. Available space increased by
74,384,351,232 bytes. The retired SDK roots and base images must be freshly
recreated/reprovisioned before old QA orchestration commands can run again.

**Preserved and verified:** canonical source, final DEB/RPM/source delivery bundles
and existing project QA receipts remain. Before/after SHA-256 verification passed
for all 937 selected source/deliverable files, with no missing or changed files.
A small local receipt retains 108 image/source metadata and checksum files plus
the inspected disk dependency inventory. It is stored at
the private `cleanup-report.json` for that historical task.
The protected historical command-review Word document in the project was not
opened, verified, modified or deleted. No application installation, code change,
compatibility re-certification or commit was performed.

**Remaining OS blocker:** the two named `MyBooks` directories and eight directly
dependent temporary WinixCopy QA disks under `EncryptedBooks/WinixCopy-qa` remain.
Both NTFS3 filesystems are mounted read-only. Ordinary deletion returned EROFS;
normal UDisks unmount was denied by system authorization and passwordless sudo
is unavailable. Neither mount was changed; no forced mount or filesystem repair
was attempted. These retained dependent disks have lost their retired backing
images and cannot boot until rebuilt. `mount-blocker.json` beside the receipt
records the exact authorization error. Approximately 30.4 GB of the planned
cleanup remains on these two filesystems.

## 2026-11-27 18:17 — NTFS filesystem condition blocks remaining QA cleanup

Time zone: Africa/Tunis (24-hour time).

**Observed result:** the user authorized administrator authentication to finish
removing the previously identified QA data. Authentication succeeded. Ordinary
`mount -o remount,rw` independently failed for `/dev/sdd2` (MyBooks) and
`/dev/sdd5` (EncryptedBooks), with `Volume is dirty and "force" flag is not set`.
Both mounts remain read-only; no additional test files were deleted. The prior
74,384,351,232-byte cleanup on myLinux remains complete; approximately 30.4 GB
of the planned data remains on these two NTFS volumes.

**Read-only diagnosis:** `ntfsfix --no-action` on each device returned 1 and reported
`$MFTMirr does not match $MFT (record 3)`, followed by a remount Input/output error.
This was explicitly a no-action run: the utility's simulated correction/journal
messages do not mean a repair was written. No force mount, driver workaround,
dirty-flag clearing, journal reset or filesystem repair was performed. A repair
would affect the entire volumes, including unrelated important files, and is
outside the requested QA-file deletion scope. The kernel NTFS3 documentation
advises against force mounting a dirty volume; Windows chkdsk is the appropriate
full filesystem checking/repair route after arranging that separate operation.

**Verification and receipts:** all 937 protected source/deliverable hashes still
match. Both remaining named MyBooks directories and all eight dependent
EncryptedBooks QA disks still exist. Details are in the local
`work/qa-storage-cleanup-20261127/cleanup-report.json` and
`ntfs-readonly-diagnostics.json` under the Explorer project. No new product code,
installation, runtime change or commit was made. No credential is stored in the
receipts or development logs.



## 2026-11-28 14:01:29 Africa/Tunis — 0.1.0 Beta release preparation (incomplete)

Reason: apply the approved first public 0.1.0 Beta product identity, unified descriptions, JokanderX contact and actual GitHub source/issue links. Added packaging/org.winix.Desktop.metainfo.xml and tools/product_metadata.py. Saved the pre-edit source baseline and moved old package archives into desktop backapp with verified SHA-256 values.
The transactional follow-up script could not match the expected root assignment in packaging/rpm/build-package.py and exited before writing its pending Desktop/Explorer edits. CMake/plugin version, package builders and README migration remain pending. No new compilation or release checks have run. Work is stopped as explicitly requested for any encountered error.
Affected files so far: packaging/org.winix.Desktop.metainfo.xml, tools/product_metadata.py and this log.

Local preparation/error receipt: stopped-error.json in the private release-preparation workspace
Commit: none.


## 2026-11-28 14:15:58 Africa/Tunis — Resume 0.1.0 Beta release preparation

Resolved the whitespace-sensitive transactional editor mismatch and resumed ordinary error handling as clarified by the founder. The product metadata, canonical descriptions, contact and GitHub URLs are updated. Both native package builders read the same product text; the Beta encodings are 0.1.0~beta for DEB and 0.1.0-0.1.beta for RPM. Public command changes preserve private configuration/log/D-Bus identities. Desktop native adapters and changed Copy capture components require new matching builds.

Checks observed before the release snapshot: all three AppStream files passed appstreamcli validation; 126 Python source files parsed successfully. Explorer tool regressions ran 97 cases, with two archive tests initially blocked by pre-existing private cleanup paths in the development log. Those paths were removed without weakening the publication validator; the seven Fedora packaging tests and checked public-source inventory then passed. Historical development release headings were normalized (for example 0.3.1 to 0.0.31) while actual archived binary names/hashes were preserved. Full native, installed-package, sandbox and lifecycle certification remains required and is recorded with the matching release artifacts. No commit has been made.


## 2026-11-28 14:54:51 Africa/Tunis — Compatibility documentation for the first public Beta

Updated docs/compatibility.md to identify the current universal package as 0.1.0 Beta and distinguish prior development validation (0.0.31, 0.0.30 and 0.0.22) from the new release. Historical artifact identities remain unchanged. This is documentation only; CMake/src/resources and their native adapter source identity are unchanged. Current source/native/installed checks are retained with the new release artifacts rather than claimed from older packages. Commit: none.


## 2026-11-28 15:26:06 Africa/Tunis — Final installed identity and packaging corrections

Updated the RPM description generator to wrap canonical paragraphs at 78 columns while preserving every approved word and paragraph. Native CMake/src/resources identity and behavior are unchanged. Current Debian 13, updated Fedora 41 and Fedora 45 diagnostic/source suites pass all nine CTest groups and release builds have diagnostics disabled. Final package source snapshots include current tools/documentation; installed/native/lifecycle evidence is bound to the resulting package checksum, not to the prior engineering packages.

Scope: ordinary release implementation/test corrections authorized by the founder. No host application installation, public upload, desktop default change or end-user compilation was introduced. Previous failed receipts are retained. Commit: none.


## 2026-11-28 15:53:36 Africa/Tunis — Debian documentation and payload permissions

Lintian found the manually assembled Desktop DEB lacked Debian's conventional copyright and changelog files; its inherited SDK umask also produced group-writable directories and an imported adapter. packaging/debian/build-package.py now writes a conventional copyright index containing the unchanged installed provenance, component licenses and original artwork authors, plus a deterministic gzip changelog for the first public Beta. Both DEB/RPM builders apply umask 022 and normalize staged directory/executable permissions to 0755 and ordinary files to 0644, preserving symlinks. No notices or license grants were removed or changed. CMake/src/resources and the shared native source_id are unchanged, so all five verified native SDK builds remain valid. Fresh package checksums, lint and installed/native/lifecycle verification are required before delivery. Commit: none.


## 2026-11-28 15:59:49 Africa/Tunis — Debian common-license references

The first conventional copyright index duplicated complete GPL/LGPL texts, which Lintian rejects on Debian. The index now retains unchanged original provenance/artwork authors and references Debian's common-license texts, while the already installed original component LICENSE/COPYING/LGPL files remain intact. Changelog bullet lines wrap conventionally. This is packaging documentation only; native source identity and binary code are unchanged. The failed lint result is retained; the corrected DEB is rebuilt and rechecked.


## 2026-11-28 18:49:24 Africa/Tunis — Final public Beta validation complete

Reason: finish the canonical 0.1.0 Beta package rebuild with the founder-approved descriptions, JokanderX/contact and actual Winix project source/issue URLs. Final installers are winix-desktop_0.1.0~beta_amd64.deb and winix-desktop-0.1.0-0.1.beta.x86_64.rpm. Production native source identity remains 5a67f91fcb3065b63b07a0e009b8ff65afda4ff6469a17cdf5269fcebc0eeb31; final release adapters have diagnostics disabled. No shared Winix package, another Winix application or end-user compilation is required. Original component/artwork copyright notices and license grants are retained.

Observed results: the same final DEB passed installed metadata, owned-file hashes and the real native runtime preflight on Debian 13 and Ubuntu 25.04/25.10/26.04/26.10. The same RPM passed on updated Fedora 41, Fedora 42/43/44 and Fedora 45. Each of these ten states passed all eight native interaction suites: experience, menus, view, rename, trash, arrange, desktop-icons and refresh. These UI suites use a separately built diagnostics-enabled adapter with the identical production native source identity; installed diagnostics-disabled payload checks are separate. All five native SDK builds had already passed 9/9 CTest groups and produced release/diagnostic exports. Final package lint has zero errors for both formats; remaining conventional package warnings are recorded with the artifacts.

Private native-session fixture corrections: seed unconditional Paste independently of optional Explorer visual probes; retain actual Wayland input devices and fresh desktop input serials; map/render native dialogs and Qt Quick delegates before sending keys or reading their actual geometry; wait for the first real KIO listing, not merely a callable plugin object. Start the real KDED desktopnotifier before Plasma in the intentionally minimal headless session, as a normal Plasma session does. Compare actual preferences separately from Plasma's new-item changedPositions cache, while preserving exact existing anchor cache/slot/geometry checks and full unchanged-layout comparisons. Native callbacks, file bytes, cancellation, stale-view negative controls, exact clipboard text and all interaction assertions remain. Original failed observations, rechecks of the identical installers, per-suite SHA256 reuse proofs and versioned fixture sources accompany the local validation evidence. No production UI source change was necessary for these fixture issues.

Both actual archived 0.3.1 Desktop legacy packages passed their explicit local transition to 0.1.0 Beta: disabled preference survives initialization/reinstall, a user-modified generated shortcut and user document remain identical, installed payload hashes verify, remove/direct reinstall preserve all profile data; Debian purge also preserves it. No artificial epoch or rewrite of historical binary identities/hashes was used. No physical-device, live SMB/SFTP or full GNOME certification is claimed. This work creates local files; no host application installation, desktop-default change or public release upload was performed. Commit: none.

Final DEB SHA256: adfa63ae7b0b45f371d560476247acb56a485e8782a924810b95befbed211d8e
Final RPM SHA256: 0d02ad3efb18ef98e46ab6eb3c180546e2d936e03c6861a7506e27f21acbb9e6


## 2026-11-28 19:42:14 Africa/Tunis — Place final Beta installers in their owning project

Reason: the founder requested each final DEB/RPM pair inside its project. The verified 0.1.0 Beta installers are now under work/releases/0.1.0-beta/deb and work/releases/0.1.0-beta/rpm. INSTALLERS-SHA256SUMS records the two relative paths and their SHA256 values. Existing identical files were retained; missing files were copied atomically from the completed local release. Both installer hashes match the tested release artifacts, and sha256sum -c INSTALLERS-SHA256SUMS passed. This is artifact placement only; no rebuild, application behavior change or workstation installation. Commit: none.


## 2026-11-28 19:48:24 Africa/Tunis — Prepare public source, product README and three screenshots

**Reason:** the founder requests the same local GitHub preparation used for
Explorer and Copy, supplies three Desktop screenshots and requires review before
any upload. This is source/documentation preparation, separate from the already
completed final Beta installer validation and local artifact placement.

**Product presentation:** rewrite README around the unchanged canonical AppStream
paragraphs and 0.1.0 Beta identity. Add a feature guide and dedicated sections for
appearance, native desktop/item menus, independent icon arrangement/alignment,
visibility, document creation, naming/selection, shortcuts, activation and Linux
packages. Put the three 1920 by 1080 images vertically in their relevant sections:
overview, View menu and New menu. Use descriptive lowercase filenames, retain
original pixels and provide full-resolution links for the two menu captures.
Wallpaper and overall desktop customization shown are examples, not bundled
wallpaper installation. No extra capture or before/after comparison is implied.

**Current documentation and history:** add changelog, contribution/security entry
points, testing, security model, privacy, license map and repository-content
policy. Update architecture's stale 0.3 product label, state the original
experience baseline as historical, clarify the source floors/native SDK recipe,
and link compatibility/build guidance to the accepted current Beta receipt.
Provenance milestone labels remain origin records; preserve original grants,
component authors, template/artwork source hashes and actual historical binary
identities. Add a current-status introduction to this development log without
rewriting the dated failures or pending stages. Complete original before-copies
remain in ignored QA output.

**Publication tooling:** expand .gitignore, add .gitattributes, a standard-library
public inventory/checker and an optional checked exporter. Exclude raw QA,
profiles, package output, VM disks, generated documents and credentials. Reject
private force-added paths before reading them, symlinks, common credentials,
personal absolute paths, unexpected media and unavailable local Markdown targets.
Pin the three existing Office template inputs separately from screenshots. Their
ZIP contents have no external relationships or document text runs. The attributed
Win11 launcher SVG has two embedded PNG shadow/gradient images; inspect both and
accept only that exact provenance digest. Arbitrary embedded images, scripts and
foreignObject remain rejected. Retain copied tooling's source license notices;
there is no runtime import from another Winix checkout.

Add .github source/documentation CI, bug/feature forms and a PR template. Workflow
permissions are read-only, checkout is pinned and credentials are not persisted.
The job checks source and publication boundaries; it does not claim a native
build, hosted success or package deployment. Extend repository guidance with
canonical metadata, historical-identity preservation and owner-review boundaries.

**Existing package evidence cross-checked:** hash the current DEB/RPM and compare
all ten installed metadata/preflight receipts against canonical text and native
source identity. Check all eight successful native suite statuses per target
(80 effective suites), plus both actual-legacy lifecycle receipts. The installed
release adapters have diagnostics OFF; separately built diagnostic interaction
fixtures are a distinct scope. Current local project installer copies match the
accepted external release hashes. These are existing results, not new native
runs. The complete reviewed public summary is docs/release-validation-20261128.md.

**Reproducible verification and results:**

- `python3 -B -m unittest discover -s tests -p 'test_publication.py' -v`: 15 passed,
  zero failed. Exporter coverage uses only an isolated synthetic project.
- `python3 -B tools/check-public-source.py --json work/qa-github-preparation-20261128/source-check.json`:
  145 files, 65 local Markdown links, zero errors, three reviewed
  screenshots, three pinned templates and one exact embedded-artwork asset.
- `appstreamcli validate --pedantic --no-net packaging/org.winix.Desktop.metainfo.xml`:
  exit 0, one retained uppercase-component-ID pedantic hint.
- `desktop-file-validate packaging/org.winix.Desktop.desktop packaging/org.winix.Desktop.Icons.desktop`:
  exit 0. Actionlint 1.7.12 checks the workflow with exit 0.
- All 28 Python source files parse. Public text has no trailing whitespace;
  canonical README paragraphs and numeric CMake/AppStream version agree.
- All 109 pre-existing source/resource/packaging/tool/test files match the
  preparation baseline. `python3 -B tools/assemble-bundle.py --source-id` remains
  5a67f91fcb3065b63b07a0e009b8ff65afda4ff6469a17cdf5269fcebc0eeb31.
  Original screenshot files and their copies match; historical log hashes remain.
- Inspect local gallery renders at widths 1200 and 420: images stack within the
  content width. This is image-layout QA, not a full hosted GitHub rendering.
  No Git index, commit or remote was created or changed.

**Limits:** no application/native rebuild or rerun, host installation, desktop
restart/default change, real user file operation, source export or upload in this
preparation. Current installer bytes are unchanged; later documentation is not
part of their sealed earlier build snapshot. X11, physical multi-monitor, live
network-filesystem and other desktop/CPU acceptance are not expanded.
Private receipts/inventory: work/qa-github-preparation-20261128/.
Commit: none.


## 2026-11-28 20:04:26 Africa/Tunis — Prepare checked local Git and release candidates without publication

Reason: the founder explicitly requests completing all work needed before upload,
while retaining the prohibition on uploading. Clarify local-preparation policy:
checked copies, initial local commits and curated attachments may be prepared;
remote creation/push/public release remain separate owner instructions.

Prepare each initial public commit in a fresh checked copy so the original
mixed development index, working builds and raw QA remain intact. Export through
the project's public-source tool, use only its checked inventory, exclude the
local export manifest from Git, and verify staged blob hashes against the exact
reviewed source files. Keep original notices, licenses, approved images and
native inputs unchanged. Run publication/tool checks in the clean candidate;
record exact test counts, commit IDs, file inventories and asset checksums in
the separate local review receipts. These local IDs do not identify a hosted
revision or a binary rebuilt from the later documentation changes.

Curate only tested DEB/RPM files, reviewed source archives, corresponding native
build source, original notices, a short validation summary and SHA256SUMS.
Preserve sealed build-source archives as historical inputs; current documentation
is in the reviewed source copy. Raw profiles, QA tools/logs, private environment
inventories and VM data stay outside the release selection. Explorer's pinned
Dolphin and FFmpeg source inputs are supplied separately with their notices.

Checks observed before freezing: current public-source inventories pass with no
errors; all six installer files match their accepted hashes; existing final
native/runtime/lifecycle receipts have been cross-checked. Only Markdown/policy
text changed in the development checkouts, and their original Git index hashes
are unchanged. Final clean-copy test and archive results are recorded in the
local publication review; no application/native tests are rerun for these docs.
No host installation, desktop change, package rebuild, remote or upload.
Local commit identifiers: recorded separately after this source snapshot.


## 2026-11-28 20:07:25 Africa/Tunis — Clean publication candidate verification

The freshly exported local candidate passes 15 Python publication/tool
regressions, with zero failures. These are clean-copy source checks, not native
application reruns. The checked/staged inventory matches the reviewed worktree
byte-for-byte, including all pinned binary resources. Original development
indices remain unchanged. Initial local commits, candidate tags, reviewed-source
archives and final checksums are recorded in the separate local review output;
no remote, upload or public release is created.

For the initial import, retain pre-existing blank lines at EOF instead of
rewriting tested native files. Unified source-patch context lines and imported
license formatting have explicit whitespace attributes where applicable. The
staged check uses core.whitespace=-blank-at-eof for inherited EOF blanks; all
source bytes, original copyright texts and patch application inputs remain
unchanged. Later commits continue to use normal source/privacy checks.

Selected release material retains the six tested installer hashes across the
suite, sealed matching build sources and original notices. Only reviewed
validation summaries are selected; the combined private QA/evidence bundle is
not a public release attachment. Current documentation is supplied separately
from the immutable build snapshots. Final candidate manifests, hashes and commit
IDs are local review records. No host application installation or rebuild.


## 2026-11-29 10:20:13 Africa/Tunis — Publish the first public 0.1.0 Beta

Reason: the founder explicitly authorizes uploading this project under
Winix-Project and publishing the ready DEB/RPM as 0.1.0 Beta. Use the already
existing empty public repository and the checked local source candidate.

README now links the Beta release and exact DEB/RPM filenames; CHANGELOG records
the actual publication date, 2026-11-29. AppStream's development/build date stays
2026-11-28, and tested installer/source hashes remain unchanged. Explorer's
current package guides use the same release link. The Actions push trigger is
limited to main, with pull-request/manual runs retained, so pushing the release
tag does not duplicate a complete branch build. No runtime code changed.

Verify pinned Actions commits, source selection, workflow syntax and exact local
assets before pushing. Set repository description/homepage/topics and enable
private vulnerability reporting. Push main and the annotated Beta tag without
force. Create a draft prerelease, upload only the reviewed attachment list and
verify remote asset hashes before publishing. Inspect the actual hosted checks
separately; no hosted success is inferred from the earlier 130 local tests.
Publication IDs, hosted run URLs/results, download/hash verification and exact
completion times are recorded with the local publication receipt. This log
entry precedes upload and does not manufacture a hosted test result.

The publication commit changes documentation and CI triggering only. Recreate
its reviewed-source archive and checksums; preserve the exact earlier sealed
build sources and all original notices. The DEB/RPM are not rebuilt from this
later documentation commit. No host installation, desktop default change,
private QA upload or rewrite of the original development index is performed.

## 2026-11-29 10:57 Africa/Tunis — Match GitHub release download filenames

GitHub normalizes the tilde in an uploaded asset filename to a period. Use `winix-desktop_0.1.0.beta_amd64.deb` in public download links and checksums. The binary bytes, SHA-256, internal Debian version `0.1.0~beta` and completed package validation are unchanged. Earlier local build names remain valid historical records. Update the README, release validation filename mapping and accompanying reviewed-source archive before publishing the draft release. No application source or installed integration changes.

## 2026-11-29 11:43 Africa/Tunis — Make release downloads and installation easy to find

Reason: the owner requests familiar Download/Install instructions for the three published applications. Add a Download & install jump link and a Releases link after the full introduction. Replace the Linux availability heading with Download and install, keep the existing package/architecture and compatibility tables, and link both the current Beta release and the releases index. Include one curl download and one native package-manager install command for each of Debian/Ubuntu DEB and Fedora RPM. The exact v0.1.0-beta URLs intentionally address the published prerelease rather than a stable-only latest redirect. Move the existing enable/restore instructions below package installation, preserving the warning that applying integration changes restarts the Plasma shell and keeping its existing heading anchor.

Affected files: `README.md`, `docs/development-log.md`. These are documentation and navigation changes; existing product paragraphs, feature descriptions, screenshot paths/order, credits and runtime behavior are preserved. Published installer bytes, release tags and GitHub prerelease status retain their existing identities.

Observed verification: tools/check-public-source.py passed (145 files, 66 local Markdown links) and the existing publication suite passed 15/15 tests. Both installation shell blocks passed bash syntax checks; their package filenames match the published assets. Executed each README curl command anonymously in a temporary directory and compared its downloaded byte count and SHA-256 to the release asset record: both installer downloads for this project passed. All six downloads and all 45 existing publication tests passed across the three projects. The APT/DNF installation lines are documented and syntax/filename-checked, not executed on the workstation; the installed-package compatibility evidence remains the earlier release validation. No native build or package installation is part of this documentation update. Local verification receipts stay outside the public source; record the resulting commits and remote checks separately.

## 2026-11-29 11:53 Africa/Tunis — Keep local agent instructions out of public source

Reason: the owner requests that agent instruction files stay local across the Winix projects. Remove AGENTS.md from the published main-branch index with git rm --cached while retaining the exact local file. Add case-insensitive basename patterns for AGENTS.md and AGENTS.override.md to .gitignore and export-ignore attributes at any depth. Extend tools/public_source.py private() to reject those basenames independently of Git ignore rules, before opening their contents. Add root, nested, mixed-case and override instruction paths to the existing force-added-private-file regression fixture. Update docs/repository-content.md to classify instructions as local-only rather than public contributor guidance.

Affected paths: AGENTS.md (index removal only), .gitignore, .gitattributes, tools/public_source.py, tests/test_publication.py, docs/repository-content.md and this log. Local instruction bytes remain unchanged. This changes source publication policy; it does not modify application behavior or tested DEB/RPM bytes. Earlier commits, the published v0.1.0-beta tag and existing release archives retain their historical contents; removing a current tracked file does not rewrite public history.

Observed checks: all 15 project Python tests passed, including rejection of force-added instruction files before reading them. The public-source checker passed (144 files, 66 Markdown links), git check-ignore matched five representative case/depth variants and git check-attr reported export-ignore for each. tools/prepare-public-source.py produced and rechecked a fresh export; its manifest contains no agent instruction paths. The combined three-project test run passed 130 tests. Recheck the final export, current Git trees and instruction-file hashes after this log entry, then publish only the reviewed main-branch changes. Record exact revision/upload results separately. No installed application test, native rebuild, host installation or history rewrite is part of this policy update.
