// SPDX-License-Identifier: MIT
// Prints one locally decompiled function for ephemeral analysis; does not edit the program.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompilerDump extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] scriptArgs = getScriptArgs();
        if (scriptArgs.length != 1) {
            throw new IllegalArgumentException("usage: DecompilerDump <ghidra-address>");
        }

        Address address = currentProgram.getAddressFactory()
                .getDefaultAddressSpace().getAddress(scriptArgs[0]);
        Function function = currentProgram.getFunctionManager().getFunctionAt(address);
        if (function == null) {
            function = currentProgram.getFunctionManager().getFunctionContaining(address);
        }
        if (function == null) {
            throw new IllegalStateException("no function at " + address);
        }

        DecompInterface decompiler = new DecompInterface();
        try {
            if (!decompiler.openProgram(currentProgram)) {
                throw new IllegalStateException("decompiler openProgram failed");
            }
            DecompileResults result = decompiler.decompileFunction(function, 120, monitor);
            if (result == null || !result.decompileCompleted() || result.getDecompiledFunction() == null) {
                throw new IllegalStateException("decompilation failed for " + function.getName());
            }
            println("DECOMPILER_TEXT name=" + function.getName() +
                    " entry=" + function.getEntryPoint());
            println(result.getDecompiledFunction().getC());
        }
        finally {
            decompiler.dispose();
        }
    }
}
