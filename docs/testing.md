# Testing and validation

Source checks, isolated application tests, diagnostics-enabled interaction tests and installed release-payload checks have different scopes.

## Public source and documentation

```sh
python3 -B tools/check-public-source.py --json work/qa-public-review/source-check.json
python3 -B -m unittest discover -s tests -p 'test_publication.py' -v
```

These standard-library checks cover the current proposed inventory, private paths, common credential patterns, local Markdown targets, approved screenshot digests/metadata, SVG content and the exact three bundled Office template inputs. They do not compile or activate the plugin.

## Application and native integration

Build in the matching distribution SDK using [the build guide](build-and-install.md). For the regular CTest suite:

```sh
QT_QPA_PLATFORM=offscreen dbus-run-session -- ctest --test-dir work/build-release --output-on-failure
```

The configured suites cover menu/experience contracts, settings, runtime selection, activation rollback, desktop icons, portability and Folder View integration.

Actual desktop interaction needs a separate diagnostics-enabled build and the isolated runner:

```sh
WINIX_DESKTOP_QA_BUILD=work/build-diagnostics \
  WINIX_DESKTOP_QA_DIR=work/qa/menus WINIX_DESKTOP_QA_SUITE=menus \
  python3 tests/run-nested.py
```

Use the documented native test dependencies and private KWin/D-Bus/input fixtures. Tests must not send input to the running personal desktop. Release adapters must have diagnostics disabled; never package the diagnostic tree.

## Current Beta artifacts

The [2026-11-28 validation receipt](release-validation-20261128.md) records one identical DEB on Debian 13 and Ubuntu 25.04/25.10/26.04/26.10, and one identical RPM on Fedora 41/42/43/44/45. All ten states passed installed payload/preflight checks and eight private native interaction suites.

Native interaction suites use diagnostics-enabled adapters built from the same production native source identity. Installed diagnostics-disabled release payload hashes and preflight are checked separately. These results are not interchangeable with a hosted CI result, a source-only check or acceptance of an altered installer.

Legacy transition/removal/reinstallation and user-data retention are recorded with the exact package hashes. Earlier engineering package versions remain dated history.

## Repository preparation

The [source-review receipt](validation/2026-11-28-source-review.json) records local documentation, screenshot and publication-tool preparation. No new native build, host installation or desktop acceptance is implied by that review.

The GitHub workflow checks source and documentation only. It has no deployment or package-publishing job. Keep VM disks, private profiles, operation data, captured desktops and raw receipts under ignored `work/`.

X11, physical multi-monitor behavior, live network filesystem scenarios, other desktop environments and other CPU architectures have no expanded certification from this preparation.
