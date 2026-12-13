// SPDX-License-Identifier: MIT
// Reports code references to selected string/data addresses in an existing program.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.symbol.Symbol;

public class StringReferenceDossier extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length == 0) {
            throw new IllegalArgumentException(
                    "usage: StringReferenceDossier <address> [address ...]");
        }

        for (String argument : args) {
            Address target = currentProgram.getAddressFactory()
                    .getDefaultAddressSpace().getAddress(argument);
            Data data = currentProgram.getListing().getDataAt(target);
            String value = data == null ? "<no-defined-data>" : String.valueOf(data.getValue());
            println("STRING_REF_TARGET address=" + target + " value=" + value);

            ReferenceIterator references = currentProgram.getReferenceManager()
                    .getReferencesTo(target);
            int count = 0;
            while (references.hasNext()) {
                Reference reference = references.next();
                Function function = currentProgram.getFunctionManager()
                        .getFunctionContaining(reference.getFromAddress());
                Instruction instruction = currentProgram.getListing()
                        .getInstructionAt(reference.getFromAddress());
                Symbol symbol = currentProgram.getSymbolTable()
                        .getPrimarySymbol(reference.getFromAddress());
                println("STRING_REF from=" + reference.getFromAddress()
                        + " function=" + (function == null ? "<unknown>"
                                : function.getName() + "@" + function.getEntryPoint())
                        + " instruction=" + (instruction == null ? "<unknown>"
                                : instruction.toString())
                        + " source_symbol=" + (symbol == null ? "<none>"
                                : symbol.getName())
                        + " type=" + reference.getReferenceType());
                count++;
            }
            println("STRING_REF_COUNT address=" + target + " count=" + count);
        }
    }
}
