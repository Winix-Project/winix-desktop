# KDE compatibility

Winix Desktop targets Debian 13, Ubuntu KDE 25.04 and later, and Fedora KDE 41 and
later, using KDE Plasma 6 with Folder View. Other desktop environments are
outside the release scope. Runtime code, resources and configuration remain
independent of Explorer and every other Winix product.

## One package, native adapters

Version 0.1.0 Beta provides one amd64 Debian package with a shared common core and
native adapters for Plasma library ABIs 6 and 7, and one x86_64 RPM containing
ABIs 6, 7 and 8, with Fedora 41 as its common binary baseline. The small public plugin
selects the ABI already loaded by Plasma; it never chooses by distribution name
or Ubuntu release. Only the selected adapter is loaded. The baseline common
core, settings and helper binaries are identical across targets within each
package family.
See [architecture](architecture.md) for the boundaries and assembly procedure.

There are no exact-version equality pins in the direct package dependencies.
Common dependencies use the baseline SDK's minimum requirements, with
alternative Plasma library families. The inactive newer adapter does not impose
its newer Qt minimum on an older desktop. Native workspace packages provide
their matching libraries; a separate runtime preflight resolves and instantiates
the selected module before activation.

This permits ordinary future distribution upgrades while their dependencies and
integration contracts remain compatible. It cannot promise compatibility with
an unknown future Plasma ABI or private Folder View change. A new ABI is added
inside the same product package through a normal product update. Users do not
need to choose a different application build for each Ubuntu release. Do not
rename Plasma dependencies or create compatibility symlinks between ABIs.

## Current Beta results

The [2026-11-28 release validation](release-validation-20261128.md) records the
same final DEB on Debian 13 and Ubuntu 25.04/25.10/26.04/26.10, and the same final
RPM on updated Fedora 41 and Fedora 42/43/44/45. All ten installed states passed
metadata/payload/preflight checks and eight private native interaction suites.
Both actual-legacy lifecycle cases also passed. Installed release adapters have
diagnostics disabled; the interaction tests use a separate diagnostics-enabled
build of the identical native source identity.

The exact package hashes and limits belong to those bytes. Older development
receipts below describe their original environments and do not approve a changed
installer. Repository documentation preparation is a separate source-only check.

## Integration contracts

Runtime discovery follows Qt plugin paths, independent user-local paths and the
configured KDE prefix. There are no hard-coded Debian multiarch paths in runtime
selection. A broken local copy is reported instead of silently loading a system
copy. The preflight is read-only and runs in a separate offscreen process; it
reports the selected and loaded ABI, adapter build version and Qt version.

`FolderViewBridge` centralizes private QML/view discovery and native action
lookup. Delegate labels come from the model's public DisplayRole when available,
with guarded legacy fallbacks. New required delegate roles and old implicit
model objects are supported. Naming hooks and editor property types are checked
before replacing an editor. New typed editors use the shell's own bound factory,
retaining their native type and commit callback. Creation selects the mapped
grid slot and waits for its delegate before naming. Missing hooks preserve
native handling. Accepted batch-rename dialogs retain their strategy until the
native asynchronous job completes; rejected dialogs are released. Directory creation identifies the
directory command rather than a private template resource's filename.

Menus preserve native callbacks, enabled/checked state and file operations.
Native QWidgetAction widgets remain attached when ordinary actions are reordered.
Hidden C++ symbols prevent Qt private inline helpers compiled in different SDKs
from overriding each other through the shared core.
Native clipboard tests check KDE's virtual URLs and perform actual Trash
Cut/Paste, including contents and removal of the original Trash metadata.
The plugin applies its palette only to its own menus. Activation/rollback and
generated shortcuts remain reversible per user; package installation does not
rewrite user profiles as root.

## Build and verification environments

`tools/debian-build-dependencies.txt` and
`tools/debian-native-test-dependencies.txt` record SDK and native QA requirements.
Their Fedora counterparts are `tools/fedora-build-dependencies.txt` and
`tools/fedora-native-test-dependencies.txt`.
Their distribution-specific package names are build recipes, not runtime APT
queries. The baseline SDK is Debian 13; the additional ABI 7 adapter is built in
an Ubuntu 26.04 SDK from the same source identity. The SDK release numbers do not
restrict the package to those distribution releases.

`tools/run-environment.py` uses a distribution filesystem, read-only source,
private work/home and process namespace, and no host system/session bus. It
imports nothing from Explorer. Provisioning requires a dedicated
`.winix-desktop-environment.json` marker. Bubblewrap/fakeroot belong to the build
workflow, not the installed product.

Fedora uses dedicated copy-on-write SDK overlays and booted test VMs. With
`--overlay`, the runner mounts the lower SDK read-only; provisioning requires
Desktop's marker in the writable overlay and never edits the lower filesystem.
The ABI 7 SDK is Fedora 42 (Qt 6.10); ABI 8 uses Fedora 45 (Qt 6.11). RPM's native
adapter ELF requirements are conditional on the active Plasma SONAME, so an
inactive adapter does not impose its newer Qt minimum on Fedora 41.

The amd64 release matrix covers Debian 13 and Ubuntu KDE 25.04, 25.10, 26.04 and
26.10. Ubuntu 25.10 and 26.10 use dedicated booted QEMU overlays; the other
targets use isolated distribution roots with real headless KWin/Plasma sessions.
Native experience, menus and view suites exercise actual file operations,
inline/batch rename, Trash/Restore, visibility, layout and shell restart. The
same combined diagnostic payload is used across the matrix. Release packages
have diagnostic entry points disabled in every adapter. The historical 0.0.31 development DEB
verification binds the same installed package checksum and payload on all five
targets, including remove/reinstall/purge preservation. The frozen 0.0.30 development DEB and
its earlier verification remain available separately.

The Fedora x86_64 matrix is 41, 42, 43, 44 and 45. The release verification
artifact records each installed Qt/Plasma version, selected adapter, native
suite results, dependency resolution and remove/reinstall checks against the
same RPM checksum. A build alone is insufficient to validate a target.

Keep native QA paths short because Unix socket paths are limited. Tests use
their own compositor, bus, clipboard and disposable desktop; no input is sent to
the real session. `tools/check-installed.py --output /path/to/result.json`
checks an installed release with disposable profiles and no live shell.

Exact receipts, package hashes and observed limitations accompany the local
release. X11, physical multi-monitor input and other CPU architectures
remain separate validation work. The historical 0.0.22 single-ABI package is historical;
its Debian/Ubuntu 25.04 results did not establish newer-ABI support.
