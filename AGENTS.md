# Winix Desktop development

Keep this project independently buildable and installable. Runtime code, colors,
templates, configuration and packaging must not depend on another Winix project
or a shared Winix package. Copied code/resources must retain license/provenance.
Do not extract a shared package without a later explicit user instruction.

Update the English development log with changes, reasons, affected files,
reproducible checks and observed limitations. Use date and 24-hour time in
Africa/Tunis. Keep developer diagnostics disabled in release builds.

Preserve native Plasma callbacks and enabled/checked state. Apply appearance only
to this plugin's menus; do not change the application-wide Plasma palette.
Maintain reversible per-user activation and keep generated artifacts in work/.

Keep current product identity and both English description paragraphs consistent
with packaging/org.winix.Desktop.metainfo.xml. Preserve historical package names,
versions and hashes; dated engineering labels are not new public releases.

Before proposing public source, run tools/check-public-source.py and relevant
tests. Keep raw QA, profiles, generated packages/documents, credentials and VM
disks local. Screenshots require visual/privacy review and a matching digest;
the three blank Office template inputs have separate approved source hashes.
Review may prepare a checked inventory, but does not authorize export, staging,
commits, remotes, uploads or host installation.

An explicit owner request to complete local publication preparation authorizes
checked local copies, initial local commits and curated release assets. Preserve
the original checkout/index. It does not authorize remote creation or upload.
