# Winix Desktop 0.1.0 Beta — installed-package validation

Recorded: 2026-11-28, Africa/Tunis. The release task completed these checks locally; repository preparation subsequently cross-checked installer bytes and existing installed/native/lifecycle receipts. No remote release or hosted CI result is claimed.

## Accepted installers

GitHub download filename: `winix-desktop_0.1.0.beta_amd64.deb`. The local validation artifact was named `winix-desktop_0.1.0~beta_amd64.deb`; the public attachment has identical bytes and SHA-256. Its internal Debian package version remains `0.1.0~beta`.

| Package | Bytes | SHA-256 |
| --- | ---: | --- |
| `winix-desktop_0.1.0.beta_amd64.deb` | 566496 | `adfa63ae7b0b45f371d560476247acb56a485e8782a924810b95befbed211d8e` |
| `winix-desktop-0.1.0-0.1.beta.x86_64.rpm` | 799755 | `0d02ad3efb18ef98e46ab6eb3c180546e2d936e03c6861a7506e27f21acbb9e6` |

Both packages report **0.1.0 Beta**, use the **winix-desktop** public command and preserve the approved descriptions, JokanderX identity/contact and project URLs.

## Installed matrix

The same DEB passed all five Debian/Ubuntu states; the same RPM passed all five Fedora states. Each state passed installed metadata, owned payload hashes and the real native runtime preflight, followed by all eight private native interaction suites.

| System | Package | Loaded Plasma ABI | Runtime Qt | Native suites |
| --- | --- | ---: | --- | ---: |
| Debian 13 | DEB | 6 | 6.8.2 | 8/8 |
| Ubuntu 25.04 | DEB | 6 | 6.8.3 | 8/8 |
| Ubuntu 25.10 | DEB | 6 | 6.9.2 | 8/8 |
| Ubuntu 26.04 | DEB | 7 | 6.10.2 | 8/8 |
| Ubuntu 26.10 | DEB | 7 | 6.11.2 | 8/8 |
| Fedora 41, updated | RPM | 6 | 6.8.3 | 8/8 |
| Fedora 42 | RPM | 7 | 6.10.2 | 8/8 |
| Fedora 43 | RPM | 7 | 6.10.3 | 8/8 |
| Fedora 44 | RPM | 8 | 6.11.2 | 8/8 |
| Fedora 45 | RPM | 8 | 6.11.2 | 8/8 |

**Eighty effective native suites** passed: experience, menus, view, rename, Trash, arrangement, desktop icons and Refresh on each of the ten states. They exercise native callbacks, actual file operations, inline/batch naming, clipboard effects, selection, icon visibility/layout, restart and stale-view negative controls.

The interaction suites use a separately built diagnostics-enabled adapter from the identical production native source identity. The installed diagnostics-disabled release payloads are checked separately; these are distinct scopes. Five native SDK builds also recorded 9/9 CTest groups in the release task.

Production native source identity:

`5a67f91fcb3065b63b07a0e009b8ff65afda4ff6469a17cdf5269fcebc0eeb31`

All adapters in the accepted release payloads have developer diagnostics disabled. Native components are selected automatically; no runtime compilation or separate Winix package is required.

## Lifecycle and retained failures

Both actual archived 0.3.1 legacy installers passed an explicit local transition to the public Beta. Disabled preferences survived initialization/reinstallation, a user-edited generated shortcut and user document remained identical, and remove/direct reinstall preserved profile data. Debian purge also preserved user data. Actual older binary identities and hashes were not rewritten or given an artificial epoch.

Final DEB/RPM lint recorded zero errors, with conventional package warnings retained. Earlier permission/documentation and private native-fixture failures remain beside exact-hash rechecks. Fixture corrections wait for real view/input/dialog readiness and preserve the original native callback, byte-content, cancellation, clipboard and unchanged-layout assertions. No production UI change was needed for those fixture issues.

## Evidence and scope

The existing private release workspace retains `desktop-installed-deb-matrix.json`, `desktop-installed-rpm-matrix.json`, per-target installed metadata/preflight receipts, `desktop-suite-results.tsv`, per-suite `results.json`, lifecycle receipts, build inputs, corresponding source and notices. This public summary contains no private desktop profiles, raw captures or user documents.

Repository preparation independently hashed the two files above and cross-checked all ten installed state receipts, all eighty successful native suite status entries and both lifecycle receipts. It did not repeat native tests or rebuild the installers.

Coverage is the recorded KDE Plasma Folder View states on amd64/x86_64. X11, physical multi-monitor behavior, live SMB/SFTP, other desktops, other CPU architectures and unknown future Plasma contracts are not certified by these checks. A loadable adapter alone cannot prove every private Folder View interaction remains compatible.

Later documentation-only changes do not change or recertify installer bytes. See [testing](testing.md), [compatibility](compatibility.md), [architecture](architecture.md) and the [development log](development-log.md) for maintained guidance and dated history.
