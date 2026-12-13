# Using the Ghidra analysis scripts

The scripts in `tools/ghidra/` collect repeatable evidence from a Ghidra
program: function bodies, direct callers, instruction listings, and references.
They do not modify the analyzed binary or assign meanings to values by
themselves. Record the input file hash and address convention with any result
you use in a technical claim.

## Import a binary into a separate project

Install Ghidra using its official distribution, then set these paths for your
machine:

```sh
GHIDRA_HEADLESS=/path/to/ghidra/support/analyzeHeadless
PROJECT_DIR=/path/to/analysis-projects
INPUT_BINARY=/path/to/authorized/SGX544-binary
```

Create a project and import the input:

```sh
"$GHIDRA_HEADLESS" "$PROJECT_DIR" SGX544-Analysis \
  -import "$INPUT_BINARY"
```

Ghidra projects are local analysis state and are intentionally not included in
this source archive. Keep original projects separate and open them read-only
when you only need to inspect existing analysis.

## Run a report script

After importing the file and allowing Ghidra to analyze it, run one of the
included scripts against the project:

```sh
"$GHIDRA_HEADLESS" "$PROJECT_DIR" SGX544-Analysis \
  -process "$(basename "$INPUT_BINARY")" -noanalysis \
  -scriptPath ./tools/ghidra \
  -postScript FunctionDossier.java 0x264f0 \
  -postScript CallersDossier.java 0x264f0
```

The address is only an example. Use the correct address for the imported
program. ELF virtual addresses and Ghidra addresses can differ; verify the
mapping in the listing before interpreting a report. `FunctionDossier.java`
separates direct calls from computed-call candidates. A computed target is
static evidence, not proof of runtime dispatch.

`DecompilerDump.java` and `InstructionDump.java` can inspect a function in an
existing project. For read-only inspection, add `-readOnly -noanalysis` and
write any temporary report outside the source tree. Do not publish vendor
binaries, proprietary decompiler output, or Ghidra databases with this project.

## Address convention used in the P5200 notes

For the analyzed GLES library, the Ghidra default-space addresses used in the
notes are `ELF VA + 0x10000`. This is specific to that imported program. Other
files, sections, and load bases may use different mappings. The evidence
manifest records the source artifact hashes; the technical notes identify the
coordinate system alongside their addresses.
