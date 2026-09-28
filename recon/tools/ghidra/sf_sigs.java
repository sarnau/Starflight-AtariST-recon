// ghidra_sync.py step "sigs": function signatures with the Aztec argument storage, varargs, the default convention.
// A BYTE / WORD argument takes a stack word (a BYTE sits in its low byte), a LONG / pointer a long; the first one is at
// SP+4 on entry; the result comes back in D0 / D0w / D0b.  Reads @DIR@sigs.tsv (address name return params varargs).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.nio.file.*;
import java.util.*;

public class sf_sigs extends GhidraScript {
  static final String DIR = "@DIR@";
  DataTypeManager dtm;
  CategoryPath CAT = new CategoryPath("/Starflight");

  DataType type(String spec) {
    String[] p = spec.split("\\|", -1);
    int ptr = Integer.parseInt(p[1]);
    String b = p[0].startsWith("struct ") ? p[0].substring(7) : p[0];
    DataType t = b.equals("VOID") ? VoidDataType.dataType : dtm.getDataType(CAT, b);
    if (t == null) t = Undefined1DataType.dataType;
    for (int i = 0; i < ptr; i++) t = new PointerDataType(t, 4, dtm);
    return t;
  }

  public void run() throws Exception {
    dtm = currentProgram.getDataTypeManager();
    Register d0 = currentProgram.getRegister("D0"), d0w = currentProgram.getRegister("D0w"), d0b = currentProgram.getRegister("D0b");
    String cc = currentProgram.getCompilerSpec().getDefaultCallingConvention().getName();
    int n = 0, nerr = 0;
    for (String l : Files.readAllLines(Paths.get(DIR + "sigs.tsv"))) {
      String[] p = l.split("\t", -1);
      Function f = getFunctionAt(toAddr(Long.parseLong(p[0], 16)));
      if (f == null || f.isThunk()) continue;
      try {
        DataType rt = type(p[2]);
        Variable ret = rt instanceof VoidDataType
          ? new ReturnParameterImpl(VoidDataType.dataType, VariableStorage.VOID_STORAGE, currentProgram)
          : new ReturnParameterImpl(rt, new VariableStorage(currentProgram, rt.getLength() == 1 ? d0b : rt.getLength() == 2 ? d0w : d0), currentProgram);
        boolean va = p[4].equals("1");
        List<Variable> ps = new ArrayList<>();
        int off = 4;
        String[] params = p[3].isEmpty() ? new String[0] : p[3].split(";");
        for (int i = 0; i < params.length; i++) {
          String[] nv = params[i].split(":", 2);
          if (va && i == params.length - 1 && nv[0].equals("args")) break;   // the first of the variable arguments
          DataType t = type(nv[1]);
          ps.add(new ParameterImpl(nv[0], t, new VariableStorage(currentProgram, off + (t.getLength() == 1 ? 1 : 0), t.getLength()), currentProgram));
          off += t.getLength() <= 2 ? 2 : 4;
        }
        f.updateFunction(cc, ret, ps, Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED);
        f.setVarArgs(va);
        n++;
      } catch (Exception e) { if (nerr++ < 40) println("ERR " + p[1] + ": " + e.getMessage()); }
    }
    println("signatures=" + n + " errors=" + nerr);
  }
}
