// ghidra_sync.py step "types": the typedefs, the structs (Aztec layout: words aligned to 2) and the enums in /Starflight.
// Reads @DIR@types.tsv (S name size / F struct offset type field comment / E enum size / V enum name value).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import java.nio.file.*;
import java.util.*;

public class sf_types extends GhidraScript {
  static final String DIR = "@DIR@";
  DataTypeManager dtm;
  CategoryPath CAT = new CategoryPath("/Starflight"), ECAT = new CategoryPath("/Starflight/enums");
  int nerr = 0;

  DataType prim(String b) {
    if (b.startsWith("struct ")) b = b.substring(7);
    DataType t = dtm.getDataType(CAT, b);
    return t != null ? t : Undefined1DataType.dataType;
  }

  DataType type(String spec) {
    String[] p = spec.split("\\|", -1);
    int ptr = Integer.parseInt(p[1]);
    DataType t = p[0].equals("VOID") ? VoidDataType.dataType : prim(p[0]);
    for (int i = 0; i < ptr; i++) t = new PointerDataType(t, 4, dtm);
    if (p.length > 2 && !p[2].isEmpty()) {
      String[] ds = p[2].split(",");
      for (int i = ds.length - 1; i >= 0; i--) t = new ArrayDataType(t, Integer.parseInt(ds[i]), t.getLength(), dtm);
    }
    return t;
  }

  public void run() throws Exception {
    dtm = currentProgram.getDataTypeManager();
    Object[][] td = { {"BYTE", SignedByteDataType.dataType}, {"UBYTE", ByteDataType.dataType}, {"BOOLEAN", SignedByteDataType.dataType},
      {"WORD", SignedWordDataType.dataType}, {"UWORD", WordDataType.dataType}, {"LONG", SignedDWordDataType.dataType},
      {"ULONG", DWordDataType.dataType} };
    for (Object[] o : td)
      dtm.addDataType(new TypedefDataType(CAT, (String) o[0], (DataType) o[1], dtm), DataTypeConflictHandler.REPLACE_HANDLER);
    List<String> lines = Files.readAllLines(Paths.get(DIR + "types.tsv"));
    int ns = 0, ne = 0;
    // pass 1: every struct with its size, so that fields can refer to any of them
    for (String l : lines) {
      String[] p = l.split("\t", -1);
      if (p[0].equals("S")) {
        dtm.addDataType(new StructureDataType(CAT, p[1], Integer.parseInt(p[2]), dtm), DataTypeConflictHandler.REPLACE_HANDLER);
        ns++;
      }
    }
    Map<String, EnumDataType> enums = new LinkedHashMap<>();
    for (String l : lines) {
      String[] p = l.split("\t", -1);
      try {
        if (p[0].equals("F")) {
          Structure s = (Structure) dtm.getDataType(CAT, p[1]);
          DataType t = type(p[3]);
          s.replaceAtOffset(Integer.parseInt(p[2]), t, t.getLength(), p[4], p[5].isEmpty() ? null : p[5]);
        } else if (p[0].equals("E")) {
          enums.put(p[1], new EnumDataType(ECAT, p[1], Integer.parseInt(p[2]), dtm));
        } else if (p[0].equals("V")) {
          enums.get(p[1]).add(p[2], Long.parseLong(p[3]));
        }
      } catch (Exception e) { if (nerr++ < 40) println("ERR " + l + ": " + e.getMessage()); }
    }
    for (EnumDataType e : enums.values()) {
      dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
      // a byte-sized twin for BYTE variables and fields
      EnumDataType b = new EnumDataType(ECAT, e.getName() + "_B", 1, dtm);
      for (String n : e.getNames()) { long v = e.getValue(n); if (v >= -128 && v <= 255) b.add(n, v & 0xff); }
      dtm.addDataType(b, DataTypeConflictHandler.REPLACE_HANDLER);
      ne++;
    }
    println("structs=" + ns + " enums=" + ne + " errors=" + nerr);
  }
}
