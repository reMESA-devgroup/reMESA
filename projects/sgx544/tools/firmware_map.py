#!/usr/bin/env python3
"""Locate constant-source device initialization copies in the P5200 build."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

path = Path(sys.argv[1]).resolve()
blob = path.read_bytes()
digest = hashlib.sha256(blob).hexdigest()
if digest != "e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78":
    sys.exit("Expected P5200 1.12.2701748 libsrv_init")
def run(*args):
    return subprocess.check_output([*args, str(path)], text=True)

copies = {int(x,16)-1 for x in re.findall(
    r"^([0-9a-f]+).*R_386_PC32.* PVRSRVMemCopy$", run("readelf","-Wr"), re.M)}
args = {}
rows = []
for line in run("i686-linux-gnu-objdump","-dw","--no-show-raw-insn", "-j",".text").splitlines():
    match = re.match(r"\s*([a-f0-9]+):\s+(\w+)\s*(.*)",line)
    if not match:
        continue
    addr, op, operand = match.groups()
    addr = int(addr,16)
    store = re.fullmatch(r"(.+),0x([48])\(%esp\)",operand)
    if store:
        value, key = store.groups()
        args[key] = int(value[1:],16) if value.startswith("$0x") else None
    if op == "call" and addr in copies and args.get("4") and args.get("8"):
        va, n = args["4"], args["8"]
        if 0x4a20 <= va and va+n <= 0x203f9:
            pos = va
        elif 0x22020 <= va and va+n <= 0x222c0:
            pos = va-0x1000
        else:
            continue
        rows.append(dict(call=hex(addr),va=hex(va),file=hex(pos),size=n,
                         sha256=hashlib.sha256(blob[pos:pos+n]).hexdigest()))
    if op.startswith(("j","call","ret")):
        args.clear()

# These ranges are linked to explicit USE-program loader paths by their copy
# addresses/sizes and surrounding diagnostic strings. Loader labels are kept
# separate from claims about instruction encoding or runtime behavior.
program_specs = [
    {
        "call": "0x19e3",
        "va": "0x8aa0",
        "size": 0x17818,
        "loader": "SetupuKernel",
        "loader_label": "SGX ukernel",
        "program_class": "USE program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x1c05",
        "va": "0x57a0",
        "size": 0x2d80,
        "loader": "LoadSlaveuKernel",
        "loader_label": "slave uKernel",
        "program_class": "USE program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x20ee",
        "va": "0x8580",
        "size": 0x120,
        "loader": "LoadCtxSwitchStateTermProgram",
        "loader_label": "context-switch state termination USE program",
        "program_class": "USE program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x23f8",
        "va": "0x86c0",
        "size": 0x78,
        "loader": "LoadTAStateRestoreProgram",
        "loader_label": "TA state restore USE program",
        "program_class": "USE program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x264d",
        "va": "0x876c",
        "size": 0x10,
        "loader": "LoadSARestoreProgram",
        "loader_label": "secondary-attribute restore USE program",
        "program_class": "USE program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
]
programs = []
for spec in program_specs:
    match = [row for row in rows
             if row["call"] == spec["call"] and row["va"] == spec["va"]
             and row["size"] == spec["size"]]
    if len(match) != 1:
        sys.exit("Expected exactly one hash-verified loader copy for " + spec["loader"])
    programs.append(dict(spec, file=match[0]["file"],
                         sha256=match[0]["sha256"], section=".rodata",
                         isa="unknown", execution="not observed"))

pds_specs = [
    {
        "call": "0x1d5c",
        "va": "0x8520",
        "size": 0x44,
        "loader": "LoadSlaveuKernel",
        "loader_label": "slave uKernel PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x1e2e",
        "va": "0x8a1c",
        "size": 0x18,
        "loader": "LoaduKernelPDSInitPrograms",
        "loader_label": "PDS primary program 1 for uKernel initialization",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x1efc",
        "va": "0x8a40",
        "size": 0x38,
        "loader": "LoaduKernelPDSInitPrograms",
        "loader_label": "PDS secondary program for uKernel initialization",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x1fd5",
        "va": "0x8a78",
        "size": 0x18,
        "loader": "LoaduKernelPDSInitPrograms",
        "loader_label": "PDS primary program 2 for uKernel initialization",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x2274",
        "va": "0x86a0",
        "size": 0x18,
        "loader": "LoadCtxSwitchStateTermProgram",
        "loader_label": "context-switch state termination PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x24b7",
        "va": "0x8740",
        "size": 0x2c,
        "loader": "LoadTAStateRestoreProgram",
        "loader_label": "TA state restore PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x270c",
        "va": "0x8780",
        "size": 0xac,
        "loader": "LoadSARestoreProgram",
        "loader_label": "secondary-attribute restore PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x286d",
        "va": "0x8840",
        "size": 0x134,
        "loader": "LoaduKernelPrograms",
        "loader_label": "EDM other-events PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
    {
        "call": "0x2b56",
        "va": "0x8980",
        "size": 0x9c,
        "loader": "LoaduKernelPrograms",
        "loader_label": "uKernel loopback-events PDS program",
        "program_class": "PDS program (loader diagnostic)",
        "confidence": "confirmed static copy and loader association",
    },
]
pds_programs = []
for spec in pds_specs:
    match = [row for row in rows
             if row["call"] == spec["call"] and row["va"] == spec["va"]
             and row["size"] == spec["size"]]
    if len(match) != 1:
        sys.exit("Expected exactly one hash-verified PDS copy for " + spec["loader_label"])
    pds_programs.append(dict(spec, file=match[0]["file"],
                             sha256=match[0]["sha256"], section=".rodata",
                             isa="PDS semantics unknown", execution="not observed"))

print(json.dumps(dict(source=digest, use_programs=programs,
                      pds_programs=pds_programs,
                      candidates=rows),indent=2))
