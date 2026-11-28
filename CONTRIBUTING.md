# Contributing

Start with [building](docs/build-and-install.md), [architecture](docs/architecture.md) and [testing](docs/testing.md).

1. Keep the project independently buildable and installable. Retain copied code/assets, licenses and provenance inside this project.
2. Preserve KDE's native callbacks, enabled/checked state, permissions, file operations and Undo. Apply menu appearance locally; do not recolor Plasma globally.
3. Use guarded Folder View integration and matching native adapters. Keep developer diagnostics disabled in release payloads.
4. Verify affected behavior with isolated profiles and private D-Bus/compositor sessions. Never send test input to a personal desktop.
5. Update maintained docs and the English development log with reasons, affected files/functions, reproducible checks, results and limitations. Use 24-hour Africa/Tunis time.
6. Review publication contents; keep raw QA, profiles, user files, VM disks, credentials and built packages local.

```sh
python3 -B tools/check-public-source.py
python3 -B -m unittest discover -s tests -p 'test_publication.py' -v
```

Screenshots need visual/privacy review and a matching digest. Template updates need review and updated approved checksums; do not allow arbitrary documents in the source. See [repository contents](docs/repository-content.md), [privacy](docs/privacy.md) and [licensing](docs/licensing.md).

Native source changes alter the bundle source identity and require matching rebuilt adapters and package validation. New Plasma families need their own acceptance; an offscreen load probe alone does not validate desktop interactions.
