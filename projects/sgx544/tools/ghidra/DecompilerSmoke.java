// SPDX-License-Identifier: MIT
// Offline smoke test for the locally built Ghidra decompiler.
// Prints status only; it does not export or persist decompiled text.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompilerSmoke extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] scriptArgs = getScriptArgs();
        if (scriptArgs.length != 1) {
            throw new IllegalArgumentException("usage: DecompilerSmoke <address>");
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
            DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
            boolean completed = result != null && result.decompileCompleted();
            boolean hasFunction = completed && result.getDecompiledFunction() != null;
            println("DECOMPILER_SMOKE function=" + function.getName() +
                    " address=" + function.getEntryPoint() +
                    " completed=" + completed +
                    " result=" + hasFunction);
            if (!hasFunction) {
                throw new IllegalStateException("native decompilation did not complete");
            }
        }
        finally {
            decompiler.dispose();
        }
    }
}
