// ghidra_sync.py step "enums": enum types on the globals, struct fields, parameters and results that the C code uses only
// with one enum's constants.  Reads @DIR@enumuse.tsv (G global enum size / F struct offset field enum size /
// P function index enum size / R function enum size); a 1-byte use takes the enum's _B twin.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.nio.file.*;
import java.util.*;

public class sf_enums extends GhidraScript {
  static final String DIR = "@DIR@";

  public void run() throws Exception {
    DataTypeManager dtm = currentProgram.getDataTypeManager();
    CategoryPath CAT = new CategoryPath("/Starflight"), ECAT = new CategoryPath("/Starflight/enums");
    int ng = 0, nf = 0, np = 0, nr = 0, nerr = 0;
    for (String l : Files.readAllLines(Paths.get(DIR + "enumuse.tsv"))) {
      String[] p = l.split("\t");
      try {
        String size = p[p.length - 1];
        String en = p[0].equals("F") ? p[4] : p[0].equals("P") ? p[3] : p[2];
        DataType e = dtm.getDataType(ECAT, size.equals("1") ? en + "_B" : en);
        if (e == null) continue;
        if (p[0].equals("G")) {
          for (Symbol s : currentProgram.getSymbolTable().getGlobalSymbols(p[1])) {
            Address ad = s.getAddress();
            Data d = getDataAt(ad);
            if (d == null || d.getLength() != e.getLength()) continue;
            clearListing(ad, ad.add(e.getLength() - 1));
            createData(ad, e); ng++;
          }
        } else if (p[0].equals("F")) {
          Structure s = (Structure) dtm.getDataType(CAT, p[1]);
          DataTypeComponent c = s.getComponentAt(Integer.parseInt(p[2]));
          if (c == null || c.getLength() != e.getLength()) continue;
          s.replaceAtOffset(c.getOffset(), e, e.getLength(), c.getFieldName(), c.getComment());
          nf++;
        } else {
          for (Function f : getGlobalFunctions(p[1])) {
            if (f.isThunk()) continue;
            if (p[0].equals("P")) {
              int i = Integer.parseInt(p[2]);
              if (i < f.getParameterCount() && f.getParameter(i).getLength() == e.getLength()) {
                f.getParameter(i).setDataType(e, SourceType.USER_DEFINED); np++;
              }
            } else if (f.getReturn().getLength() == e.getLength()) {
              f.setReturnType(e, SourceType.USER_DEFINED); nr++;
            }
          }
        }
      } catch (Exception x) { if (nerr++ < 40) println("ERR " + l + ": " + x.getMessage()); }
    }
    println("enum globals=" + ng + " fields=" + nf + " parameters=" + np + " results=" + nr + " errors=" + nerr);
  }
}
