# SGX544 Workbench r244

r244 adds a host-side USP container inspector. The work separates an
observed P5200 UniFlex output envelope from the record layout consumed
by Onda's rev. 115 GLESv2 library. See [the format notes](USP-FORMAT.md)
for the artifact identities, offsets, counted regions and revision boundaries.

- `sgx544-inspect usp FILE` checks the envelope and record 1.
- Tags 2–7 are framed but remain opaque; a valid container that includes
  them is reported as `PARTIAL`.
- The synthetic API and CLI fixtures cover counted regions, later-record
  boundaries, truncated inputs and partial output.
- The evidence manifest records what the analysis actually shows. It does
  not turn the observed CPU-side format into a GPU command or shader ABI.

The package author reports 22 Release CTest cases. No compiler-produced USP
capture or physical draw is included in that evidence. The full SGX544
upload and submission path is still unverified.
