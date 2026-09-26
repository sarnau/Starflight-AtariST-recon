#!/usr/bin/env python3
"""Generate tools/stubs.csv: the a4-relative call table of STARFLT.AGO.

Two tables live at the start of the data hunk (hunk 1):
  * 314 six-byte `jmp abs.l` stubs (data 0x000..0x75B) -> functions in hunk 0
  * 161 eight-byte overlay entries (data 0x75C..0xC63): `bsr.w ovmgr ; ovnum.b ; off24`
    (patched to `jmp abs.l` once the overlay has been loaded by the overlay manager at code 0x163A)
Everything is called as `jsr (disp)(a4)`, a4 = data base + 0x7FFE.

Column notes
  callers_code / callers_ovl : `jsr d(a4)` sites in hunk 0 / O00-O02.OVL
  addr_taken                 : `pea d(a4)` / `lea d(a4)` (function pointers)
  direct_callers             : pc-relative/absolute calls from hunk 0 (only meaningful for stubs)
  conf  V = decompiled and behaviour checked, O = verified AND matches an Omega module,
        I = inferred from call graph / size / neighbours, G = game code, not analysed
usage: python3 stubs.py [out.csv]
"""
import sys, os, csv, bisect, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agolib as L, funcs

GHIDRA_CODE = 0x20028   # hunk 0 code offset -> Ghidra address

# ---- annotations: stub index -> (category, name, conf, role) -----------------
A = {}
def a(k, cat, name, conf, role): A[k] = (cat, name, conf, role)

a(0,  'CRT', 'ago_entry_header', 'V', 'code[0]: bra.w to _start; 0xABCD marker at +4; slots +8 file handle, +12 overlay table, +16 hunk table (filled by LOADAGO)')
a(1,  'CRT', 'crt_start', 'V', 'entry(fh,hunktab,freemem,basepage): _geta4, stores the 4 loader args in a4 globals, saves sp/a6, calls main(0,0), rts to loader')
a(2,  'CRT', 'exit_to_loader', 'V', 'restores sp/a6 saved by crt_start and rts: returns to LOADAGO ("Please re-boot your system")')
a(3,  'OS',  'gemdos', 'O', 'trap #1 wrapper (pops retaddr into a4 slot, preserves d2/a2, trap, restores) - same idiom as Omega _trap')
a(4,  'OS',  'bios', 'O', 'trap #13 wrapper')
a(5,  'OS',  'xbios', 'O', 'trap #14 wrapper')
a(13, 'GAME', 'main', 'V', 'game main(): sysinit, then the overlay-module dispatch loop (calls OV entries, then ovunload)')
# --- toolkit: init / error / input / timing
a(180, 'TOOLKIT', 'sysinit', 'V', 'vidinit (stack move + screen), sound init, mouse init, timer init, kbd init')
a(181, 'TOOLKIT', 'systerm', 'V', 'reverses sysinit: restores screen/palette, mouse vector, VBL slot')
a(182, 'TOOLKIT', 'input_pending', 'V', 'key waiting or mouse click pending')
a(183, 'TOOLKIT', 'flush_input', 'V', 'drain keyboard and mouse click queue')
a(184, 'TOOLKIT', 'idle_wait', 'I', 'small idle helper (calls idle_tick)')
a(185, 'TOOLKIT', 'delay_ticks', 'I', 'timer + idle_tick delay loop')
a(186, 'TOOLKIT', 'delay_ticks2', 'I', 'timer + idle_tick delay loop')
a(187, 'TOOLKIT', 'delay_or_key', 'I', 'timer + sound-slot + idle_tick wait')
a(188, 'TOOLKIT', 'rnd', 'V', 'rnd(n): random in [0,n) using the long mul/div helpers (game LCG state in data)')
a(190, 'TOOLKIT', 'txt_helper190', 'I', 'tiny text helper')
a(192, 'TOOLKIT', 'txt_vprintf', 'V', 'doprnt(fmt,args,putc,parsetab+4 handlers): text-window printf with extra directives')
a(191, 'TOOLKIT', 'txt_setpos', 'V', 'txt_setpos(y,x): scalexy into the text cursor globals')
a(193, 'TOOLKIT', 'txt_printf_at', 'V', 'txt_printf_at(y,x,colour,fmt,...): colour, cursor, txt_vprintf')
a(48, 'TOOLKIT', 'msg_puts', 'I', 'print a formatted string in the message pane')
a(49, 'TOOLKIT', 'msg_printf', 'V', 'msg_printf(fmt,...): sprintf(buf330,"%r",fmt,args) then msg_puts; ~390 call sites')
a(194, 'TOOLKIT', 'Error', 'O', 'Error(fmt,...): message box "Error: %r", wait key, q => Pterm(1) (Omega Error())')
a(195, 'TOOLKIT', 'getline_dialog', 'I', 'large text-entry routine (keys, mouse, cursor)')
a(196, 'TOOLKIT', 'rnd_seed', 'V', 'sets the RNG state from a 15-bit seed')
a(197, 'TOOLKIT', 'rnd_pick', 'I', 'wrapper around rnd')
a(198, 'TOOLKIT', 'fileproc', 'O', 'fileproc(disk letter,name,mode,proc): drive cycling A:/B:, retry/"insert disk" prompt, open->proc(handle)->close; modes 0 read,1 recreate,3 delete,4 create (Omega fileact+fileproc merged)')
a(199, 'TOOLKIT', 'msgwin_set', 'I', 'message-window parameters')
a(200, 'TOOLKIT', 'msgwin_push', 'I', 'push a message-window level (max 4)')
a(201, 'TOOLKIT', 'msgwin_setcolor', 'I', 'set top level field')
a(202, 'TOOLKIT', 'msgwin_pop', 'I', 'pop a message-window level')
a(203, 'TOOLKIT', 'txtmsg', 'I', 'print message id with args (BTX text)')
a(204, 'TOOLKIT', 'txtmsg_wait', 'I', 'like txtmsg after setshow(-1)')
a(205, 'TOOLKIT', 'sndstop', 'V', 'clear the 5 sound slots + snd_mute_all (Omega sndstop)')
a(206, 'TOOLKIT', 'snd_enable', 'V', 'set sound-enabled flag; 0 => mute')
a(207, 'TOOLKIT', 'idle_tick', 'O', 'idle hook: calls idle callback pointer with the 200 Hz clock (Omega idle_tick)')
a(208, 'TOOLKIT', 'MLoad', 'I', 'load a song/music file through fileproc (Insufficient memory in MLoad)')
a(209, 'TOOLKIT', 'music_select', 'V', 'music_select(song): stop old, start new')
a(210, 'TOOLKIT', 'music_start', 'V', 'music_start(song): range check ("Song out of range"), programs the 5 voice slots')
a(211, 'TOOLKIT', 'music_init_load', 'I', 'init + load music')
a(213, 'TOOLKIT', 'DBInit', 'O', 'DBInit(size): alloc tile data buffer, "Out of memory in DBInit"')
a(214, 'TOOLKIT', 'DBaddr', 'O', 'returns the tile data buffer address')
a(215, 'TOOLKIT', 'Tclip', 'O', 'Tclip(y0,x0,y1,x1): sets clip via scrclip')
a(216, 'TOOLKIT', 'Tnoclip', 'O', 'Tnoclip')
a(217, 'TOOLKIT', 'TLoad', 'O', 'TLoad(disk,name,group): add .TLB, fileproc, TDecode (Omega tload/tlbread)')
a(218, 'TOOLKIT', 'Tfree', 'O', 'Tfree(group): marks group slot free')
a(219, 'TOOLKIT', 'Tdim', 'I', 'tile dimension helper (scalexy)')
a(220, 'TOOLKIT', 'Tdraw', 'I', 'big tile blitter (per-plane loops; 860 bytes)')
a(221, 'TOOLKIT', 'Tdraw_mask', 'I', 'masked tile draw')
a(222, 'TOOLKIT', 'Tmouse', 'O', 'Tmouse(group,tile): tile -> mouse cursor form -> moudef (Omega tmouse.c)')
a(223, 'TOOLKIT', 'TPallette', 'O', 'TPallette(group,tile,set,mode): tile 64-byte colour block -> setpal (string "Invalid TPallette call")')
a(224, 'TOOLKIT', 'grp_release', 'V', 'group slot flag := -1')
a(225, 'TOOLKIT', 'grpwrit', 'I', 'write a group to disk (fileproc)')
a(226, 'TOOLKIT', 'group_get_ptr', 'O', 'validates group 0..15 ("Refrencing a non-loaded group") returns its table')
a(227, 'TOOLKIT', 'group_copy', 'I', 'memmove-based group helper')
a(228, 'TOOLKIT', 'grpload', 'O', 'grpload(disk,name,group): strcpy + addext + fileproc')
a(229, 'TOOLKIT', 'grpfree', 'I', 'grpfree(group)')
a(230, 'TOOLKIT', 'group_fetch', 'I', 'group lookup + copy')
a(231, 'TOOLKIT', 'Tlocate', 'I', 'tile lookup within a group (Error on invalid)')
# --- dialog toolkit
a(232, 'TOOLKIT', 'dlginit', 'V', 'clears dialog flags/count')
a(233, 'TOOLKIT', 'dlgnop', 'V', 'empty function (link/unlk/rts)')
a(234, 'TOOLKIT', 'dlgnew', 'O', 'start a dialog: dlgbase=items array, count=0')
a(235, 'TOOLKIT', 'dlgadd', 'O', 'dlgadd(tag,...): variadic builder; tags 1-8 items, 16-22 set flag, 24-30 clear, 32-44 fields; "Too many dialog items"')
a(236, 'TOOLKIT', 'dlgdraw', 'O', 'send DM_DRAW to items')
a(237, 'TOOLKIT', 'dlgrun', 'O', 'dlgrun(arg,idle): event loop over dlgpoll')
a(238, 'TOOLKIT', 'dlgmouse', 'I', 'hit-test the mouse, set pointer shape')
a(239, 'TOOLKIT', 'dlgend', 'O', 'DM_END to all items, leave dialog')
a(240, 'TOOLKIT', 'DLItem', 'O', 'DLItem(idx,msg,a,b): message to one item ("DLItem index %d/%d invalid")')
a(241, 'TOOLKIT', 'dlgeach', 'O', 'dlgeach(first,last,msg,a,b)')
a(242, 'TOOLKIT', 'dlgget', 'O', 'query a dialog item flag/field')
a(243, 'TOOLKIT', 'fillrec_clip', 'I', 'clip rectangle to the clip window then fillrec')
a(244, 'TOOLKIT', 'dlgproc', 'I', 'default item procedure (button/radio/check/text drawing)')
# --- sound / timer / mouse / keyboard
a(245, 'TOOLKIT', 'snd_mute_all', 'O', 'YM regs 8,9,10 := 0')
a(246, 'TOOLKIT', 'sndfrq', 'O', 'sndfrq(chan,freq,vol): 0-2 tone, 3 noise; writes YM regs 0-8..10 via giaccess')
a(247, 'TOOLKIT', 'snd_set_enabled', 'I', 'sound enable flag; off => snd_mute_all')
a(248, 'TOOLKIT', 'timrd', 'O', '(hz200 - start)*3>>3 elapsed ticks since timinit')
a(249, 'TOOLKIT', 'mouse_restore', 'I', 'undraw software cursor (draw count--, restore save-under)')
a(250, 'TOOLKIT', 'mouse_show', 'V', 'draw software cursor at current position')
a(251, 'TOOLKIT', 'mouschk', 'O', 'mouschk(mask,&y,&x): poll click event (left=1,right=2), returns 0/1/2')
a(252, 'TOOLKIT', 'mouse_release', 'I', 'button release event position')
a(253, 'TOOLKIT', 'mouse_pos', 'V', 'mouse_pos(&y,&x) scaled to logical units')
a(254, 'TOOLKIT', 'mouflag', 'O', 'true if either click flag unconsumed')
a(255, 'TOOLKIT', 'moudef', 'O', 'install cursor definition (compare, memmove, redraw)')
a(256, 'TOOLKIT', 'mouse_default_shape', 'I', 'select built-in cursor')
a(257, 'TOOLKIT', 'kbd_stat', 'O', 'Bconstat(2) via bios')
a(258, 'TOOLKIT', 'keyget', 'O', 'Bconin(2) folded to K_ codes (F1-F10=0x110+, cursor 0x102/104/106/108, keypad, DEL=0x10a)')
a(259, 'TOOLKIT', 'scalexy', 'O', 'logical -> pixel (<1000 px; 2000/4000/6000 cell bases; +8000 half cells)')
a(260, 'TOOLKIT', 'unscalexy', 'I', 'pixel delta -> cell units')
a(261, 'TOOLKIT', 'scalewh', 'I', 'logical width/height -> pixels')
a(262, 'TOOLKIT', 'bell', 'V', 'Crawio(7) console bell')
a(263, 'TOOLKIT', 'scrclip', 'O', 'set clip rectangle (clamped to screen)')
a(264, 'TOOLKIT', 'scrnoclip', 'O', 'clip = whole screen')
a(265, 'TOOLKIT', 'scrsvclip', 'O', 'save clip rectangle')
a(266, 'TOOLKIT', 'scrrsclip', 'O', 'restore clip rectangle')
a(267, 'TOOLKIT', 'fileproc_ext', 'I', 'strcpy + addext + fileproc(disk,name,mode 0,callback)')
a(268, 'TOOLKIT', 'fillrec', 'O', 'fillrec(y0,x0,y1,x1,colour): per-plane masked rectangle fill (fllmask/flrmask edge tables, mouse-hide around it)')
a(269, 'TOOLKIT', 'scrscroll', 'I', 'copy/scroll a screen region + refill exposed bars')
a(270, 'TOOLKIT', 'scrflipcopy', 'I', 'scrflip then scrcopy')
a(271, 'TOOLKIT', 'scrflip', 'O', 'page flip: hide cursor, Setscreen(other,other,-1), swap draw/show pointers, Vsync, redraw cursor')
a(272, 'TOOLKIT', 'scrcopy', 'O', 'copy visible page onto hidden page (800 x 40-byte movem blocks)')
a(273, 'TOOLKIT', 'scrdiss', 'O', 'dissolve transition using asm dissolv (pixel fizzle, 65536-step LCG order)')
a(274, 'TOOLKIT', 'setshow', 'O', 'select which page is drawn to (swap draw/alt pointers)')
a(275, 'TOOLKIT', 'getshow', 'O', 'current scrshow flag')
a(276, 'TOOLKIT', 'scrhigh', 'O', 'screen height 200/400')
a(277, 'TOOLKIT', 'scrwide', 'O', 'screen width 320/640')
a(278, 'TOOLKIT', 'plane_max', 'I', 'returns 3')
a(279, 'TOOLKIT', 'numplan', 'O', '4 (low res colour), 1 (mono), 2 (medium: never reached)')
a(280, 'OS',      'drvavail', 'O', 'drvavail(n): Drvmap() bit test; drive B needs _nflops>=2 (Supexec reads $4A6)')
a(281, 'LIB', 'atoi', 'V', 'decimal string -> int (accumulates negatively)')
a(282, 'LIB', 'memmove_src2dest', 'O', 'memmove(src,dst,n) - overlap safe, byte loop (Omega name)')
a(283, 'LIB', 'memset_n', 'V', 'memset(dst,n,byte)')
a(284, 'LIB', 'strnchr_idx', 'V', 'index of byte in first n bytes')
a(285, 'LIB', 'abs16', 'V', 'abs')
a(286, 'LIB', 'max16', 'V', 'max')
a(287, 'LIB', 'min16', 'V', 'min')
a(288, 'LIB', 'sprintf', 'O', 'sprintf(buf,fmt,...) via doprnt with a store-char callback')
a(289, 'LIB', 'strcat', 'V', 'strcat')
a(290, 'LIB', 'strcpy', 'V', 'strcpy')
a(291, 'LIB', 'strlen', 'V', 'strlen')
a(292, 'LIB', 'strchr', 'V', 'strchr (returns pointer to terminator if absent)')
a(293, 'LIB', 'Fsize', 'O', 'file length via Fseek(cur/end/restore)')
a(294, 'LIB', 'addext', 'O', 'addext(path,ext,force)')
a(295, 'OS',  'Pterm_exit', 'V', 'exit(rc): rc==0 first returns to loader via exit_to_loader; else Pterm(0x4C,rc)')
a(296, 'OS',  'Fopen', 'O', 'Fopen(name,mode): copy, upper-case, GEMDOS 0x3D')
a(297, 'OS',  'Fcreate', 'O', 'GEMDOS 0x3C')
a(298, 'OS',  'Fread', 'O', 'GEMDOS 0x3F (handle,buf,count)')
a(299, 'OS',  'Fwrite', 'O', 'GEMDOS 0x40')
a(300, 'OS',  'Fclose', 'O', 'GEMDOS 0x3E')
a(301, 'OS',  'Fdelete', 'O', 'GEMDOS 0x41')
a(302, 'OS',  'Fseek', 'O', 'GEMDOS 0x42 (handle,offset,mode)')
a(303, 'CRT', 'alloc', 'O', 'bump allocator: top starts at freemem, refuses when > (a5-2040) i.e. within 2 KB of the stack; no free')
a(304, 'LIB', 'doprnt', 'O', 'Origin printf engine: %c %d %u %x %o %s %l[dux] %w %z %r %g plus in-place arithmetic (%+ %- %* %/ %# %& %| %^ %~ %< %> %\\) and %N(..%) repeat / %[..%;..%] select')
a(305, 'LIB', 'isalpha', 'V', 'isupper||islower')
a(306, 'LIB', 'isdigit', 'V', "'0'..'9'")
a(307, 'LIB', 'tolower', 'V', 'tolower')
a(308, 'LIB', 'toupper', 'V', 'toupper')
a(309, 'LIB', 'streqi', 'V', 'case-insensitive string equality (1/0)')
a(310, 'CRT', '_lmul', 'V', 'Lattice-style 32x32 multiply d0=d0*d1 (helper, Lattice name likely __CXM33)')
a(311, 'CRT', '_ldiv', 'V', 'signed 32/32 divide d0/d1 -> d0 (likely __CXD33)')
a(312, 'CRT', '_lrem', 'V', 'signed 32-bit remainder')
a(313, 'CRT', '_uldiv', 'V', 'unsigned 32-bit divide')

def main(out):
    info, img, ov = L.load()
    c, d = img[0], img[1]
    st = L.stub_table(d); oe = L.overlay_entries(d)
    starts = funcs.function_starts(c, st)
    # xrefs
    def count_refs(word):
        cnt = collections.Counter()
        for nm, buf in [('code', c), ('ov0', ov[0]), ('ov1', ov[1]), ('ov2', ov[2])]:
            for o in range(0, len(buf) - 3, 2):
                if L.u16(buf, o) == word:
                    cnt[(nm, L.s16(buf, o + 2))] += 1
        return cnt
    jsr, pea, lea = count_refs(0x4EAC), count_refs(0x486C), count_refs(0x41EC)
    def sumk(cn, disp, resident):
        return sum(v for (nm, dd), v in cn.items() if dd == disp and ((nm == 'code') == resident))
    def direct(t):
        r = 0
        for o in range(0, len(c) - 5, 2):
            w = L.u16(c, o)
            if (w == 0x4EBA and o + 2 + L.s16(c, o + 2) == t) or (w == 0x4EB9 and L.u32(c, o + 2) == t + L.CODE) \
               or (w == 0x6100 and o + 2 + L.s16(c, o + 2) == t) or (w == 0x487A and o + 2 + L.s16(c, o + 2) == t):
                r += 1
        return r
    rows = []
    for s in st:
        off = s['target'] - L.CODE
        i = bisect.bisect_left(starts, off)
        size = (starts[i + 1] if i + 1 < len(starts) else len(c)) - off
        cat, name, conf, role = A.get(s['k'], ('GAME', 'game_%05x' % off, 'G', 'game/unclassified code'))
        rows.append(dict(kind='stub', idx=s['k'], data_off='0x%04X' % s['off'], a4_disp=s['disp'],
                         target='hunk0+0x%05X' % off, ghidra='0x%X' % (off + GHIDRA_CODE), size=size,
                         callers_code=sumk(jsr, s['disp'], True), callers_ovl=sumk(jsr, s['disp'], False),
                         addr_taken=sumk(pea, s['disp'], True) + sumk(pea, s['disp'], False) + sumk(lea, s['disp'], True) + sumk(lea, s['disp'], False),
                         direct_callers=direct(off), category=cat, name=name, conf=conf, role=role))
    # overlay entries
    per_ov = collections.defaultdict(list)
    for e in oe: per_ov[e['ovnum']].append(e['ovoff'])
    for e in oe:
        n = e['ovnum'] - 1
        buf = ov[n]
        fstarts = sorted(set(L.link_starts(buf)) | set(per_ov[e['ovnum']]))
        i = bisect.bisect_left(fstarts, e['ovoff'])
        size = (fstarts[i + 1] if i + 1 < len(fstarts) else len(buf)) - e['ovoff']
        rows.append(dict(kind='overlay', idx='O%02d_%03d' % (n, e['i']), data_off='0x%04X' % e['off'], a4_disp=e['disp'],
                         target='O%02d.OVL+0x%05X' % (n, e['ovoff']), ghidra='', size=size,
                         callers_code=sumk(jsr, e['disp'], True), callers_ovl=sumk(jsr, e['disp'], False),
                         addr_taken=sumk(pea, e['disp'], True) + sumk(pea, e['disp'], False) + sumk(lea, e['disp'], True) + sumk(lea, e['disp'], False),
                         direct_callers=0, category='GAME', name='ov%d_%05x' % (n, e['ovoff']), conf='G',
                         role='overlay function (O%02d.OVL); game code, not analysed here' % n))
    cols = ['kind', 'idx', 'data_off', 'a4_disp', 'target', 'ghidra', 'size', 'callers_code', 'callers_ovl',
            'addr_taken', 'direct_callers', 'category', 'name', 'conf', 'role']
    with open(out, 'w', newline='') as f:
        w = csv.DictWriter(f, cols); w.writeheader(); w.writerows(rows)
    print('wrote', out, len(rows), 'rows')

if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'stubs.csv'))
