// SPDX-License-Identifier: MIT
// Prints image, memory-block, symbol, and function-boundary facts for addresses.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Symbol;

public class ProgramMapDossier extends GhidraScript {
    @Override
    public void run() throws Exception {
        println("PROGRAM name=" + currentProgram.getName()
                + " image_base=" + currentProgram.getImageBase()
                + " min=" + currentProgram.getMinAddress()
                + " max=" + currentProgram.getMaxAddress());
        for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
            println("BLOCK name=" + block.getName()
                    + " start=" + block.getStart()
                    + " end=" + block.getEnd()
                    + " size=" + block.getSize()
                    + " initialized=" + block.isInitialized());
        }

        String[] args = getScriptArgs();
        for (String arg : args) {
            Address address = currentProgram.getAddressFactory()
                    .getDefaultAddressSpace().getAddress(arg);
            MemoryBlock block = currentProgram.getMemory().getBlock(address);
            Symbol symbol = currentProgram.getSymbolTable().getPrimarySymbol(address);
            Function exact = currentProgram.getFunctionManager().getFunctionAt(address);
            Function containing = exact == null
                    ? currentProgram.getFunctionManager().getFunctionContaining(address)
                    : exact;
            println("QUERY address=" + address
                    + " block=" + (block == null ? "<none>" : block.getName())
                    + " symbol=" + (symbol == null ? "<none>" : symbol.getName())
                    + " function=" + (containing == null ? "<none>" : containing.getName())
                    + " entry=" + (containing == null ? "<none>" : containing.getEntryPoint())
                    + " body=" + (containing == null ? "<none>" : containing.getBody()));
        }
    }
}
