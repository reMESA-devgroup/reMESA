// SPDX-License-Identifier: MIT
// Prints decompiler output for multiple functions from one read-only headless run.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompilerDossier extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length == 0) {
            throw new IllegalArgumentException("usage: DecompilerDossier <address> [address ...]");
        }

        DecompInterface decompiler = new DecompInterface();
        try {
            if (!decompiler.openProgram(currentProgram)) {
                throw new IllegalStateException("decompiler openProgram failed");
            }
            for (String arg : args) {
                Address address = currentProgram.getAddressFactory()
                        .getDefaultAddressSpace().getAddress(arg);
                Function function = currentProgram.getFunctionManager().getFunctionAt(address);
                if (function == null) {
                    function = currentProgram.getFunctionManager().getFunctionContaining(address);
                }
                if (function == null) {
                    println("DOSSIER address=" + address + " status=no-function");
                    continue;
                }

                DecompileResults result = decompiler.decompileFunction(function, 120, monitor);
                if (result == null || !result.decompileCompleted() ||
                        result.getDecompiledFunction() == null) {
                    println("DOSSIER address=" + address + " function=" +
                            function.getName() + " status=decompile-failed");
                    continue;
                }
                println("DOSSIER address=" + address + " function=" +
                        function.getName() + " entry=" + function.getEntryPoint());
                println(result.getDecompiledFunction().getC());
            }
        }
        finally {
            decompiler.dispose();
        }
    }
}
