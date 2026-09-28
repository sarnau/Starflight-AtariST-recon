// ghidra_sync.py step "load": memory blocks, relocations, A4, symbols, the globals' types, the jump table and overlay stubs.
// Reads @DIR@blocks.tsv, data.bin, o0..o2.bin, codepatch.tsv, syms.tsv, dtypes.tsv, thunks.tsv.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.math.BigInteger;
import java.nio.file.*;
import java.util.*;

public class sf_load extends GhidraScript {
  static final String DIR = "@DIR@";
  DataTypeManager dtm;
  CategoryPath CAT = new CategoryPath("/Starflight");
  int nerr = 0;
  void err(String s) { if (nerr++ < 60) println("ERR " + s); }
  long hex(String s) { return Long.parseLong(s, 16); }

  DataType type(String spec) {
    String[] p = spec.split("\\|", -1);
    int ptr = Integer.parseInt(p[1]);
    String b = p[0].startsWith("struct ") ? p[0].substring(7) : p[0];
    DataType t = b.equals("VOID") ? VoidDataType.dataType : dtm.getDataType(CAT, b);
    if (t == null) t = Undefined1DataType.dataType;
    for (int i = 0; i < ptr; i++) t = new PointerDataType(t, 4, dtm);
    if (p.length > 2 && !p[2].isEmpty()) {
      String[] ds = p[2].split(",");
      for (int i = ds.length - 1; i >= 0; i--) t = new ArrayDataType(t, Integer.parseInt(ds[i]), t.getLength(), dtm);
    }
    return t;
  }

  Function func(Address ad, String name) {
    try {
      if (getInstructionAt(ad) == null) disassemble(ad);
      Function f = getFunctionAt(ad);
      if (f == null) f = createFunction(ad, name);
      if (f != null && name != null && !f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
      return f;
    } catch (Exception e) { err("function " + name + " at " + ad + ": " + e.getMessage()); return null; }
  }

  public void run() throws Exception {
    dtm = currentProgram.getDataTypeManager();
    Memory mem = currentProgram.getMemory();
    Register a4 = currentProgram.getRegister("A4");
    long db = 0, codesz = 0;
    // 1. the DATA block and the overlays
    for (String l : Files.readAllLines(Paths.get(DIR + "blocks.tsv"))) {
      String[] p = l.split("\t");
      long start = hex(p[1]);
      if (p[0].equals("DATA")) { db = start; codesz = hex(p[3]); }
      if (mem.getBlock(p[0]) == null) {
        byte[] bytes = Files.readAllBytes(Paths.get(DIR + (p[0].equals("DATA") ? "data.bin" : p[0].toLowerCase() + ".bin")));
        MemoryBlock b = mem.createInitializedBlock(p[0], toAddr(start), new ByteArrayInputStream(bytes), bytes.length, monitor, false);
        b.setRead(true); b.setWrite(p[0].equals("DATA")); b.setExecute(true);
      }
      // 2. A4 = D:7FFE wherever code runs
      MemoryBlock b = mem.getBlock(p[0]);
      currentProgram.getProgramContext().setValue(a4, b.getStart(), b.getEnd(), BigInteger.valueOf(db + 0x7FFEL));
    }
    currentProgram.getProgramContext().setValue(a4, toAddr(0x20028L), toAddr(0x20028L + codesz - 1), BigInteger.valueOf(db + 0x7FFEL));
    // 3. the root code's own relocations (the entry point and the overlay manager)
    for (String l : Files.readAllLines(Paths.get(DIR + "codepatch.tsv"))) {
      String[] p = l.split("\t");
      Address ad = toAddr(hex(p[0]));
      if ((mem.getInt(ad) & 0xffffffffL) != hex(p[1])) { clearListing(ad, ad.add(3)); setInt(ad, (int) hex(p[1])); disassemble(ad); }
    }
    // 4. symbols: root functions renamed, overlay functions created, labels on the rest and on the globals
    int nf = 0, nl = 0;
    SymbolTable st = currentProgram.getSymbolTable();
    for (String l : Files.readAllLines(Paths.get(DIR + "syms.tsv"))) {
      String[] p = l.split("\t");
      Address ad = toAddr(hex(p[1]));
      try {
        if (p[0].equals("code") && (getFunctionAt(ad) != null || mem.getBlock(ad).getName().startsWith("O"))) {
          if (func(ad, p[2]) != null) nf++;
        } else {
          Symbol s = getSymbolAt(ad);
          if (s == null || !s.getName().equals(p[2])) { createLabel(ad, p[2], true, SourceType.USER_DEFINED); nl++; }
        }
      } catch (Exception e) { err("symbol " + p[2] + ": " + e.getMessage()); }
    }
    // 5. the globals' types
    int nt = 0;
    for (String l : Files.readAllLines(Paths.get(DIR + "dtypes.tsv"))) {
      String[] p = l.split("\t");
      Address ad = toAddr(hex(p[0]));
      try {
        DataType t = type(p[1]);
        Data d = getDataAt(ad);
        if (d != null && d.getDataType().isEquivalent(t)) continue;
        clearListing(ad, ad.add(t.getLength() - 1));
        createData(ad, t); nt++;
      } catch (Exception e) { err("type " + p[2] + ": " + e.getMessage()); }
    }
    // 6. the trampoline, the jump table (jmp abs.l) and the overlay call stubs (bsr trampoline; overlay; offset)
    int nj = 0, ns = 0;
    for (String l : Files.readAllLines(Paths.get(DIR + "thunks.tsv"))) {
      String[] p = l.split("\t");
      Address ad = toAddr(hex(p[1]));
      try {
        if (p[0].equals("T")) { func(ad, null); continue; }
        if (p[0].equals("J")) {
          if (getFunctionAt(ad) == null) { clearListing(ad, ad.add(5)); disassemble(ad); createFunction(ad, null); }
          nj++;
        } else {
          Function target = func(toAddr(hex(p[2])), null);
          Function f = getFunctionAt(ad);
          if (f == null) {
            clearListing(ad, ad.add(7)); disassemble(ad);
            f = currentProgram.getFunctionManager().createFunction(null, ad, new AddressSet(ad, ad.add(7)), SourceType.USER_DEFINED);
          }
          if (target != null && f.getThunkedFunction(false) != target) f.setThunkedFunction(target);
          ns++;
        }
      } catch (Exception e) { err("thunk " + l + ": " + e.getMessage()); }
    }
    println("functions=" + nf + " new labels=" + nl + " typed globals=" + nt + " jump table=" + nj + " overlay stubs=" + ns + " errors=" + nerr);
  }
}
