# One product with native Plasma adapters

Winix Desktop 0.1.0 Beta separates distribution-independent code from the binary and
private-QML contracts of the desktop shell. One product bundle can support more
than one Plasma library ABI without loading two incompatible Plasma libraries
into the same process. It does not compile code on the user's machine and does
not introduce a background service or another Winix dependency.

## Components and loading

- `org.winix.desktop.contextmenu.so` is a small KPluginFactory dispatcher. Its
  direct dependencies are Qt Core and KDE CoreAddons, without Plasma or
  PlasmaQuick. It identifies the libraries **already loaded by the host shell**
  using their ELF SONAME, rather than an Ubuntu release number, library filename
  version, or which optional libraries happen to be installed.
- `winixdesktop/libwinixdesktop-core.so.1` contains the common menu construction,
  appearance, document templates and item-command policy. It uses public Qt/KF
  interfaces and is built against the baseline SDK. Its C++ boundary has a
  separately versioned SONAME. It contains no Plasma objects or Folder View
  discovery. Resources and common code are stored and mapped once.
- `winixdesktop/adapters/plasma-N.so` implements the native containment-action
  object, input routing and Folder View/QML integration for library ABI N. The
  dispatcher selects and caches only the matching adapter. The native KDE
  callbacks still execute menu/file operations; the dispatcher does not replace
  the transfer engine or move native UI across process boundaries.
- `winix-desktop-runtime` also has no direct Plasma dependency. In its separate
  offscreen process it inspects the installed `plasmashell` ELF dependencies,
  loads that family's native library, and exercises the same dispatcher and
  factory as the shell. It reports the selected ABI and adapter in JSON.

`bundle.json` binds the common core and adapters to one product version, source
identity and core ABI. Payload hashes, contained paths and selected ELF
Plasma/PlasmaQuick dependencies are checked before native code is instantiated.
An unsupported or mixed ABI, stale bundle or damaged payload fails explicitly.
An invalid local installation continues to take precedence over a system copy;
the check must report that problem rather than quietly select another copy.
Core and adapter links reject unresolved symbols before a bundle can be built.

Adapters use only an origin-relative runtime search path (`$ORIGIN/..`) to locate
their private common core. This is needed for relocatable user-local installs.
No source/build directory is part of the installed runtime search path. The
public dispatcher has no runtime dependency on the private core until an adapter
is actually requested. Module libraries remain loaded for the shell lifetime so
that late Qt/KDE object destruction cannot execute unloaded code.

The common core and adapters hide C++ symbols by default, including inline
template instantiations. Only the explicit Winix core API is exported. This
prevents a newer Qt SDK's private container helpers from interposing on the
baseline core's older helpers inside the same Plasma process. Public Qt binary
compatibility does not make private inline implementation layouts identical.

## Building and assembling

Build the common product and ABI 6 adapter in the baseline SDK for the package
family: Debian 13 for DEB, Fedora 41 for RPM. Build additional adapters from the
**same source identity** in their native SDKs. Assembly keeps
only the baseline common code/tools and adds the other SDK's adapter. It does
not copy a second Qt, KDE installation or common core into the product.

For a development bundle:

```sh
python3 tools/assemble-bundle.py --build /path/to/baseline-build \
    --add-bundle /path/to/abi7-build/winixdesktop --output /path/to/combined-build
```

A native SDK records its adapter's actual Debian dependencies with:

```sh
python3 tools/debian-module-dependencies.py /path/to/abi7-build
```

The Debian builder accepts that directory with `--adapter-bundle`. A unified
DEB requires adapters for library ABIs 6 and 7, diagnostics OFF
in every adapter, and matching source/version/core contracts. The package keeps
baseline common dependencies and alternative Plasma library families. It must
not impose the inactive adapter's newer Qt minimum on the older shell. Native
workspace packages provide that workspace generation's Qt/KF dependencies; the
actual selected module is also resolved and instantiated by the preflight.
Package installation, resolution, upgrades and native behavior must be checked
on each supported workspace generation before publishing a support claim.

For Fedora, record each adapter with `tools/rpm-module-dependencies.py BUILD`.
The RPM builder takes repeated `--adapter-bundle` directories and requires ABIs
6, 7 and 8. Fedora 41 supplies the common baseline; the ABI 7 adapter uses the
Fedora 42 SDK and ABI 8 uses Fedora 45. These are build environments, not package
release restrictions. The package has one product version/revision without an
`fcNN` suffix.

RPM keeps normal automatic ELF requirements for common files. Each native
adapter's complete ELF requirements are conditional on its Plasma SONAME;
the package requires at least one supported Plasma family. An inactive newer
adapter cannot force Qt 6.11 onto an older desktop. The private core SONAME is
resolved within the package and is not advertised as a system library. Normal
Fedora stripping runs before the final bundle hashes are recorded. See RPM's
[boolean dependencies](https://rpm.org/docs/4.20.x/manual/boolean_dependencies.html)
and [dependency generators](https://rpm.org/docs/4.20.x/manual/dependency_generators.html).

Private Folder View integration checks actual capabilities, including typed
editor properties and native bound component factories. On newer shells the
native editor type and its commit callback are retained. Native QWidgetAction
instances remain attached while ordinary menu actions are rearranged; a
provider-owned widget is never destroyed and recreated to change command order.
Batch-rename dialogs remain alive until KIO reports completion or error; closing
an accepted window must not destroy a naming strategy still used by the job.

## Recorded Beta validation

The [2026-11-28 Beta receipt](release-validation-20261128.md) identifies the
accepted DEB/RPM hashes and installed/native/lifecycle scope. Diagnostics-enabled
interaction fixtures and diagnostics-disabled installed payload checks are
recorded separately. Later documentation changes do not alter the native source
identity or recertify those installers.

## Compatibility maintenance

The adapter boundary contains the version-sensitive integration; it does not
turn private Folder View properties into public KDE APIs. Capability guards and
native tests are still necessary when Plasma changes its internals. A new
binary ABI can be added as another internal adapter, and distributed as an
ordinary product update, without asking users to choose an Ubuntu-specific
program variant. A future unsupported ABI is reported, never guessed or aliased.

KDE explains the distinction between Frameworks' compatibility policy and
Plasma's ability to change its binary interface in its
[ABI versioning discussion](https://mail.kde.org/pipermail/kde-core-devel/2026-February/092517.html).
The original 0.2.2 one-ABI package remains a historical artifact; its successful
Debian/Ubuntu 25.04 tests did not establish support for newer Plasma ABIs.
