// ghidra_sync.py step "calls": every jsr / jmp (d16,A4) gets an override reference to A4 + d16 (a jump table entry or an
// overlay stub), so the decompiler shows a direct call.  A4 = the DATA block's start + 0x7FFE.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;

public class sf_calls extends GhidraScript {
  public void run() throws Exception {
    Memory mem = currentProgram.getMemory();
    long a4 = mem.getBlock("DATA").getStart().getOffset() + 0x7FFEL;
    ReferenceManager rm = currentProgram.getReferenceManager();
    int calls = 0, jumps = 0;
    for (String bn : new String[] { "AGO_BASE", "DATA", "O0", "O1", "O2" }) {
      MemoryBlock b = mem.getBlock(bn);
      if (b == null) continue;
      InstructionIterator it = currentProgram.getListing().getInstructions(new AddressSet(b.getStart(), b.getEnd()), true);
      while (it.hasNext()) {
        Instruction in = it.next();
        byte[] by = in.getBytes();
        if (by.length < 4) continue;
        int op = ((by[0] & 0xff) << 8) | (by[1] & 0xff);
        if (op != 0x4EAC && op != 0x4EEC) continue;
        Address to = toAddr(a4 + (short) (((by[2] & 0xff) << 8) | (by[3] & 0xff)));
        for (Reference r : rm.getReferencesFrom(in.getAddress()))
          if (r.getReferenceType().isOverride() || r.getReferenceType().isCall() || r.getReferenceType().isJump()) rm.delete(r);
        rm.addMemoryReference(in.getAddress(), to, op == 0x4EAC ? RefType.CALL_OVERRIDE_UNCONDITIONAL : RefType.JUMP_OVERRIDE_UNCONDITIONAL, SourceType.USER_DEFINED, 0);
        if (op == 0x4EAC) calls++; else jumps++;
      }
    }
    println("call overrides=" + calls + " jump overrides=" + jumps);
  }
}
