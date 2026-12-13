// SPDX-License-Identifier: MIT
// Prints instructions and direct references for one existing function.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;

public class InstructionDump extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) {
            throw new IllegalArgumentException("usage: InstructionDump <ghidra-address>");
        }
        Address address = currentProgram.getAddressFactory()
                .getDefaultAddressSpace().getAddress(args[0]);
        Function function = currentProgram.getFunctionManager().getFunctionAt(address);
        if (function == null) {
            function = currentProgram.getFunctionManager().getFunctionContaining(address);
        }
        if (function == null) {
            throw new IllegalStateException("no function at " + address);
        }

        println("INSTRUCTION_DUMP name=" + function.getName() +
                " entry=" + function.getEntryPoint());
        InstructionIterator instructions = currentProgram.getListing()
                .getInstructions(function.getBody(), true);
        while (instructions.hasNext()) {
            Instruction instruction = instructions.next();
            StringBuilder line = new StringBuilder();
            line.append(instruction.getAddress()).append("  ")
                    .append(instruction.toString());
            for (Reference reference : currentProgram.getReferenceManager()
                    .getReferencesFrom(instruction.getAddress())) {
                Symbol symbol = currentProgram.getSymbolTable()
                        .getPrimarySymbol(reference.getToAddress());
                line.append("  -> ").append(reference.getToAddress());
                if (symbol != null) {
                    line.append(" ").append(symbol.getName());
                }
                line.append(" [").append(reference.getReferenceType()).append("]");
            }
            println(line.toString());
        }
    }
}
