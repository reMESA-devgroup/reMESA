// SPDX-License-Identifier: MIT
// Finds __assert2 calls and reports nearby x86 stack arguments that point to strings.
import java.util.HashMap;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;

public class AssertNameDossier extends GhidraScript {
    private static final Pattern STACK_MEMORY = Pattern.compile(
            "\\[(?:ESP|RSP)(?: \\+ 0x([0-9a-fA-F]+))?\\]",
            Pattern.CASE_INSENSITIVE);

    @Override
    public void run() throws Exception {
        FunctionIterator functions = currentProgram.getFunctionManager().getFunctions(true);
        int assertCalls = 0;
        int namedCalls = 0;
        while (functions.hasNext()) {
            Function function = functions.next();
            InstructionIterator instructions = currentProgram.getListing()
                    .getInstructions(function.getBody(), true);
            while (instructions.hasNext()) {
                Instruction instruction = instructions.next();
                if (!instruction.getFlowType().isCall() || !targetsAssert2(instruction)) {
                    continue;
                }
                assertCalls++;
                Map<Integer, String> arguments = collectStringArguments(instruction);
                String functionName = arguments.get(8);
                if (functionName != null) {
                    namedCalls++;
                    println("ASSERT_NAME call=" + instruction.getAddress()
                            + " owner=" + function.getName() + "@" + function.getEntryPoint()
                            + " name=" + functionName
                            + " file=" + valueOrUnknown(arguments.get(0))
                            + " expression=" + valueOrUnknown(arguments.get(12)));
                }
            }
        }
        println("ASSERT_NAME_SUMMARY calls=" + assertCalls + " named_calls=" + namedCalls
                + " note=heuristic x86 stack argument scan; not a symbol-table reconstruction");
    }

    private boolean targetsAssert2(Instruction instruction) {
        for (Reference reference : currentProgram.getReferenceManager()
                .getReferencesFrom(instruction.getAddress())) {
            if (!reference.getReferenceType().isCall()) {
                continue;
            }
            Symbol symbol = currentProgram.getSymbolTable()
                    .getPrimarySymbol(reference.getToAddress());
            if (symbol != null && "__assert2".equals(symbol.getName())) {
                return true;
            }
        }
        return false;
    }

    private Map<Integer, String> collectStringArguments(Instruction call) {
        Map<Integer, String> result = new HashMap<Integer, String>();
        Instruction previous = call.getPrevious();
        for (int scanned = 0; previous != null && scanned < 20; scanned++) {
            String text = previous.toString();
            Matcher matcher = STACK_MEMORY.matcher(text);
            if (matcher.find() && text.toUpperCase().startsWith("MOV ")) {
                int offset = matcher.group(1) == null ? 0
                        : Integer.parseInt(matcher.group(1), 16);
                String value = referencedString(previous);
                if (value != null && !result.containsKey(offset)) {
                    result.put(offset, value);
                }
            }
            if (previous.getFlowType().isCall() || previous.getFlowType().isJump()) {
                break;
            }
            previous = previous.getPrevious();
        }
        return result;
    }

    private String referencedString(Instruction instruction) {
        for (Reference reference : currentProgram.getReferenceManager()
                .getReferencesFrom(instruction.getAddress())) {
            if (!reference.getReferenceType().isData()) {
                continue;
            }
            Address target = reference.getToAddress();
            Data data = currentProgram.getListing().getDataAt(target);
            if (data == null) {
                data = currentProgram.getListing().getDataContaining(target);
            }
            if (data != null && data.getValue() instanceof String) {
                return (String) data.getValue();
            }
        }
        return null;
    }

    private String valueOrUnknown(String value) {
        return value == null ? "<unresolved>" : value;
    }
}
