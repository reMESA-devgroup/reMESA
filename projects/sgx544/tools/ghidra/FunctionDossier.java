// SPDX-License-Identifier: MIT
// Emits only a compact structural summary; no decompiled source is exported.
import java.util.TreeSet;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.Symbol;

public class FunctionDossier extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] scriptArgs = getScriptArgs();
        if (scriptArgs.length != 1) {
            throw new IllegalArgumentException("usage: FunctionDossier <ghidra-address>");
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

        int instructionCount = 0;
        int directCallCount = 0;
        int computedCallRefCount = 0;
        TreeSet<String> directTargets = new TreeSet<String>();
        TreeSet<String> computedTargets = new TreeSet<String>();
        InstructionIterator instructions = currentProgram.getListing()
                .getInstructions(function.getBody(), true);
        while (instructions.hasNext()) {
            Instruction instruction = instructions.next();
            instructionCount++;
            for (Reference reference : currentProgram.getReferenceManager()
                    .getReferencesFrom(instruction.getAddress())) {
                RefType type = reference.getReferenceType();
                if (type.isCall()) {
                    boolean computed = type.isComputed();
                    if (computed) {
                        computedCallRefCount++;
                    } else {
                        directCallCount++;
                    }
                    Symbol symbol = currentProgram.getSymbolTable()
                            .getPrimarySymbol(reference.getToAddress());
                    String target = reference.getToAddress() + " " +
                            (symbol == null ? "<unnamed>" : symbol.getName());
                    if (computed) {
                        computedTargets.add(target);
                    } else {
                        directTargets.add(target);
                    }
                }
            }
        }

        println("FUNCTION_DOSSIER name=" + function.getName() +
                " entry=" + function.getEntryPoint() +
                " instructions=" + instructionCount +
                " direct_calls=" + directCallCount +
                " unique_direct_targets=" + directTargets.size() +
                " computed_call_refs=" + computedCallRefCount +
                " unique_computed_targets=" + computedTargets.size());
        for (String target : directTargets) {
            println("CALL_TARGET " + target);
        }
        for (String target : computedTargets) {
            println("COMPUTED_CALL_CANDIDATE " + target);
        }
        println("LIMIT computed-call references are static candidate targets; runtime dispatch is not established");
    }
}
