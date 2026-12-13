// SPDX-License-Identifier: MIT
// Separates statically referenced direct and computed callers of a function entry.
import java.util.TreeSet;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.Symbol;

public class CallersDossier extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] scriptArgs = getScriptArgs();
        if (scriptArgs.length == 0) {
            throw new IllegalArgumentException("usage: CallersDossier <ghidra-address> [address ...]");
        }

        for (String scriptArg : scriptArgs) {
            dumpCallers(scriptArg);
        }
    }

    private void dumpCallers(String scriptArg) throws Exception {
        Address requested = currentProgram.getAddressFactory()
                .getDefaultAddressSpace().getAddress(scriptArg);
        Function targetFunction = currentProgram.getFunctionManager().getFunctionAt(requested);
        if (targetFunction == null) {
            targetFunction = currentProgram.getFunctionManager().getFunctionContaining(requested);
        }
        Address target = targetFunction == null ? requested : targetFunction.getEntryPoint();
        Symbol targetSymbol = currentProgram.getSymbolTable().getPrimarySymbol(target);

        TreeSet<String> directCallers = new TreeSet<String>();
        TreeSet<String> computedCallers = new TreeSet<String>();
        ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(target);
        while (refs.hasNext()) {
            Reference ref = refs.next();
            RefType type = ref.getReferenceType();
            if (!type.isCall()) {
                continue;
            }
            Address from = ref.getFromAddress();
            Function caller = currentProgram.getFunctionManager().getFunctionContaining(from);
            String callerText = from + " " + type + " " +
                    (caller == null ? "<no-function>" : caller.getEntryPoint() + " " + caller.getName());
            if (type.isComputed()) {
                computedCallers.add(callerText);
            } else {
                directCallers.add(callerText);
            }
        }

        println("CALLERS_DOSSIER target=" + target + " name=" +
                (targetSymbol == null ? "<unnamed>" : targetSymbol.getName()) +
                " direct_callers=" + directCallers.size() +
                " computed_call_refs=" + computedCallers.size());
        for (String caller : directCallers) {
            println("DIRECT_CALL_SITE " + caller);
        }
        for (String caller : computedCallers) {
            println("COMPUTED_CALL_REF " + caller);
        }
        println("LIMIT computed-call references are static candidate targets; runtime dispatch is not established");
    }
}
