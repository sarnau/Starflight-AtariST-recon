# Ghidra project changes (STARFLT.AGO)

> Research note of 25–26 September, written before the reconstruction. Superseded: the Ghidra project is now brought up
> to date from the relink's symbols and the C sources by `recon/tools/ghidra_sync.py`, which replaces the names, types
> and overlays recorded here. Where this note and docs/ disagree, docs/ is right.

Applied through the GhidraMCP plugin on 2026-09-25/26. Nothing is saved to disk until the project is saved in Ghidra (File → Save).

| Step | Count | Record |
|---|---:|---|
| Existing functions renamed (all `FUN_*` / `FORTH_*` / `AGO_Init` / `forth_*`) | 682 | `renames.csv` (old name, new name, confidence; in the git history) |
| Functions created (resident code Ghidra had not found; mostly targets reached only through function pointers or `jsr -N(a4)` stubs) | 181 | `created_functions.csv` (address, name, analyst size, Ghidra body size; in the git history) |
| **Resident code functions now in the project** | **863** | all names equal `tools/functions.csv` (checked) |

* Source of names: `tools/functions.csv` (confidence high / med / low per row; low names describe what the code does but are guesses).
* 179 functions were created directly. Two needed a fix because Ghidra's auto-analysis had put bogus units over their first bytes:
  `txt_input_number` (`0x31EF6`: a stray `ori.b` decoded from string padding) and `lib_strcmp` (`0x3B0B8`: a 12-byte string created at
  `0x3B0B0` over the last instructions of `lib_strcat` and the `link` of `lib_strcmp`). The script `FixOverlappedFunctionStarts`
  (saved in `~/ghidra_scripts/`) cleared those units, re-disassembled, created the functions; `lib_strcat` was then deleted and
  recreated so its body includes its tail (34 bytes).
* Body sizes were compared for the 178 functions created in the bulk pass (the other 3 were created one by one): 161 agree with the analyst's sizes. 15 are 2–86 bytes smaller in Ghidra because the
  analyst's size runs to the next function and so includes inline string data after the `rts` (Lattice puts strings in the code stream).
  2 are larger because Ghidra correctly follows a branch into a continuation block that `functions.csv` lists as a `fragment` row
  (`creature_record_add_tail`, `dlg_type_label_tail`).
* **Not in the project:** the 833 overlay functions (`O00`, `O01`, `O02`). The overlays are not memory blocks of `STARFLT.AGO`, so
  they can only be named in `tools/functions.csv`. Loading them needs a separate Ghidra program per overlay (raw 68000 binary
  at any base, e.g. `0x80000`, language 68000:BE:32) or extra overlay blocks; not done.
* Calls through the a4 stub table still decompile as `(**(code **)(unaff_A4 + -0x7bc6))(…)` because Ghidra does not know `A4`.
  The stub names are in `tools/stubs.csv`; setting a register value for `A4` at function entries (`data_base + 0x7FFE`) and
  labelling the data-hunk stub table would resolve them; not done.
