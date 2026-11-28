# License map

The canonical AppStream identity declares the combined plugin **GPL-3.0-only**, reflecting its bundled GPL-3.0 artwork. Existing component grants and notices remain intact.

| Component | Retained terms and notices |
| --- | --- |
| Core, original integration and most adapted implementation | GPL-2.0-or-later; [LICENSE](../LICENSE) and source notices |
| Bundled Win11/Office menu and desktop artwork | GPL-3.0; [COPYING](../resources/icons/COPYING.GPL-3.0), [AUTHORS](../resources/icons/AUTHORS.Win11), [asset provenance](../resources/icons/provenance.json) |
| Adapted new-file menu | Original LGPL-2.0-only OR LGPL-3.0-only notices; [bundled LGPL-3.0](../resources/licenses/LGPL-3.0) |
| Adapted private utility header | Original LGPL-2.0-or-later notice |
| Adapted environment runner and product metadata utility | GPL-3.0-or-later as marked in source |
| Test-only Wayland fake-input protocol | LGPL-2.1-or-later; [protocol license](../tests/protocols/LICENSE.LGPL-2.1) |

The blank Office templates and their exact input hashes, copied implementation origins and native integration references are documented in [provenance](provenance.md). Screenshots are founder-supplied examples; the wallpaper and overall desktop customization are not bundled runtime assets.

Distribute complete corresponding source, build recipes and retained notices with binary releases. Do not remove third-party authorship or rewrite historical artifact identities.
