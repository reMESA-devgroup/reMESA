# Import provenance

The SGX544 files in this directory are copied from the independent repository
https://github.com/reMESA-devgroup/SGX544-reMESA at commit
`a3398a5a2ccc03b7778932219ccb2ea71aa950cc`. Its Git history remains available
at that URL; this import does not embed or merge that history. Its MIT license
and attribution are retained here. The separately available local research
file `docs/HARDWARE_TESTING.md` was added because the upstream README links to
it but the referenced commit does not contain it; source:
`/home/gama/sgx544/sgx544docs/HARDWARE_TESTING.md`.

## r235 workbench

This update comes from the supplied `sgx544-open-source-r235.zip`
(SHA-256 `75b7754a82f3e089c9b576cfd9d53a216fa7ef8cd853578c5b9b3f4cf5318868`).
It adds the host tools, tests and notes without replacing the earlier research
records or removing their credits. The [evidence manifest](docs/EVIDENCE-MANIFEST.json)
identifies the external files used in the analysis. None of those binaries,
debug files or Ghidra databases are part of the import. AI helped edit the
documentation for this update.

## r244 workbench

Imported from the supplied `sgx544-open-source-r244.zip` (243,115 bytes;
SHA-256 `1b43571ff92423d7193f49ae39b7abc44a4490d337056f7b4f8b5094d3aff2f2`).
Only source, documentation and text fixtures were imported. No vendor
binary, firmware, DWARF object or Ghidra database was committed. The
existing license, notices and earlier research files were retained.
AI assisted the English documentation and import validation.
