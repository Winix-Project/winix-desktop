# Repository contents and publication

This policy prepares the `Winix-Project/winix-desktop` source for local founder review. Explicit preparation instructions may authorize local exports and commits; upload remains a separate action.

## Public source

| Material | Purpose |
| --- | --- |
| README, features, changelog, contribution/security guidance | User and contributor entry points |
| `CMakeLists.txt`, `src/`, `resources/` | Independent plugin, core, adapters, templates and attributed artwork |
| `tools/`, `tests/`, `packaging/` | Build, activation, isolated verification and packaging recipes |
| `docs/` | Maintained guidance, English development history, reviewed validation summaries and screenshots |
| `.github/`, `.gitignore`, `.gitattributes`, `LICENSE` | Source CI/templates, file policy and retained license |

Three supplied screenshots are approved by exact digest. The three existing Office templates are separately pinned binary source resources; arbitrary documents and captures are not public inputs.

## Local-only material

- `AGENTS.md`, `AGENTS.override.md` and case variants at any depth: local agent instructions.
- `work/`, `qa/`, `dist/`, build/install directories, SDKs, staged payloads and compiler output.
- VM disks, installation images, local environments, desktop profiles, user configuration and generated documents.
- Raw logs/captures/receipts, credentials, private keys and editor caches.
- Built DEB/RPM files and corresponding generated archives; reviewed release attachments are separate from source commits.

Ignoring files preserves them locally. It does not remove an already tracked file; the independent checker rejects private files proposed through the Git inventory.

## Review and future export

```sh
python3 -B tools/check-public-source.py
python3 -B -m unittest discover -s tests -p 'test_publication.py' -v
git ls-files --cached --others --exclude-standard
git ls-files -ci --exclude-standard
```

Review the proposed list and any already tracked private paths. Do not change the index or create a remote merely because preparation checks pass.

When the founder explicitly requests local publication preparation, `tools/prepare-public-source.py` can copy only the checked inventory to a new local directory, recheck it and optionally produce a deterministic archive. It creates no commit or upload; `--git` only initializes an empty local repository. Explicit local preparation may create review copies and initial local commits while preserving the development index; no remote or upload is implied.

## Release material

Distribute exact installers with complete corresponding project/native source, build recipes, notices, hashes and reviewed validation. Keep raw private QA data local. The [current Beta receipt](release-validation-20261128.md) identifies the tested installer bytes; later documentation updates do not change or recertify them.

Historical reports retain actual artifact versions and hashes. Dated pending statements describe their earlier stage; current status is stated separately.

Agent instruction files remain in local working directories after being removed from the public index. Ignore rules, export-ignore attributes and the independent name-based source guard prevent future publication, including accidentally force-added copies. This policy applies to current source and future exports; earlier commits, published release tags and existing release archives retain their historical contents.
