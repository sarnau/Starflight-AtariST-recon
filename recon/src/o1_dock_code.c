/*
 * o1_dock_code.c - the security code of the launch procedure (the copy protection: a code-sheet lookup).
 *
 * Original: O01.OVL hunk 3, O1:0xDD56..0xE072 (796 bytes, six functions).  Worker w17.  Compiled with +S: the string
 * literals are in the data hunk (D:5CE1..D:5D6E), pooled per source file in order of use.
 *
 * A random place (0..23), artifact (0..23) and race (0..8) are shown from the tables and the player has to type the code
 * printed on the code sheet: ((c-1)*c + n*(n+1) + 0x25) mod 0x133 with n = (a-b) mod 24.
 *
 *   O1:0DD56  parsecode   decimal string to number, -1 if there is a non-digit          (Ghidra: dock_parse_code)
 *   O1:0DDDE  codereq     print " Security Code for:" and the three names              (dock_print_code_request)
 *   O1:0DE3E  codeconf    "Verifying", "Code Entered:", "Confirm?" -> yes/no            (dock_confirm_code)
 *   O1:0DE9C  readcode    read the code number until it is numeric and confirmed        (dock_read_code)
 *   O1:0DF40  codehash    the expected code for three indices                           (dock_code_hash)
 *   O1:0DFAA  seccheck    ask twice at most; -1 if the code is right                    (dock_security_check)
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:5948 442 bytes */
BYTE *artiname[] = {
	" Dodecahedron",
	" Black Box",
	" Mobius Device",
	" Crystal Orb",
	" Frightening Apparatus",
	" Rod Device",
	" Red Cylinder",
	" Rubber Widget",
	" Throbbing Mass",
	" Surprising Utensil",
	" Wee Green Blobbie",
	" Tesseract",
	" Whining Orb",
	" Bladed Toy",
	" Nice Thing",
	" Ellipsoid",
	" Humming Gizzy",
	" Glowing Disk",
	" Black Egg",
	" Amazing Artifact",
	" Shimmering Ball",
	" Flat Device",
	" Blue Bauble",
	" Crystal Cone"
};

/* D:5B02 361 bytes */
BYTE *placename[] = {
	" Arth",
	" Thoss/Eleran",
	" Harrison's Base",
	" Sphexi",
	" Spewta",
	" Earth",
	" Mardan 2",
	" New Scotland",
	" Koann 3",
	" Heaven",
	" Uhlek Brain World",
	" Gaal",
	" Akteron",
	" Nirvana",
	" The Staff",
	" The Cross",
	" Pythagoras",
	" The 4 Seedlings",
	" The Axe",
	" City Of The Ancients",
	" Mars",
	" Crystal Planet",
	" Elan",
	" Votiputox"
};

/* data moved here from the data-only modules of the relink */
/* D:5C6C 117 bytes */
BYTE *racename_5C6C[] = {
	" Velox",
	" Thrynn",
	" Elowan",
	" Mechans",
	" Spemin",
	" Gazurtoid",
	" Uhlek",
	" Minstrels",
	" Mysterions"
};

extern BYTE *placename[];		/* D:5B02 */
extern BYTE *artiname[];		/* D:5948 */
extern BYTE *racename[];		/* D:5C6C */

extern VOID tw_printf(), tw_reset_line_count(), tw_clear(), kbtime(), tw_input();
extern BYTE confirm();
extern WORD rand();

LONG parsecode(s)
BYTE *s;
{
	BYTE c;
	BYTE *p;
	BYTE *end;
	LONG v;

	for (end = s; *end; end++)
		;
	v = 0;
	for (p = s; p < end;) {
		c = *p++;
		if (c >= '0' && c <= '9' && c < ':')
			v = c + v * 10 - '0';
		else {
			v = -1;
			break;
		}
	}
	return v;
}

VOID codereq(a, b, c)
WORD a, b, c;
{
	tw_reset_line_count();
	tw_printf(" Security Code for:\n");
	tw_printf("%s\n", placename[a]);
	tw_printf("%s\n", artiname[b]);
	tw_printf("%s\n", racename[c]);
}

BYTE codeconf(a, b, c, code)
WORD a, b, c;
LONG code;
{
	tw_printf("\nVerifying");
	codereq(a, b, c);
	tw_reset_line_count();
	tw_printf("\n");
	tw_printf("Code Entered:  %l", code);
	tw_reset_line_count();
	if (!confirm("  Confirm?")) {
		tw_clear();
		tw_printf("Re-Enter");
		return 0;
	}
	return -1;
}

BYTE readcode(a, b, c, out)
WORD a, b, c;
LONG *out;
{
	BYTE buf[7];
	BYTE bad;

	tw_printf("\n");
	tw_printf("Request");
	do {
		do {
			codereq(a, b, c);
			tw_reset_line_count();
			tw_printf("\n");
			tw_input("Code:", buf, 6);
			*out = parsecode(buf);
			if (*out < 0) {
				tw_printf("Please Use Numbers Only.\n");
				kbtime(5);
				bad = -1;
			} else
				bad = 0;
		} while (bad);
	} while (!codeconf(a, b, c, *out));
}

LONG codehash(a, b, c)
WORD a, b, c;
{
	WORD n, t;

	if (a < b)
		n = a - b + 24;
	else
		n = a - b;
	t = n;
	t++;
	t = t * n;
	n = (c - 1) * c + t;
	return (n + 0x25) % 0x133;
}

BYTE seccheck()
{
	WORD a, b, c;
	LONG v;

	a = rand(24);
	b = rand(24);
	c = rand(9);
	readcode(a, b, c, &v);
	v = v % 0x133;
	if (codehash(a, b, c) != v) {
		if (!confirm("Are you sure?")) {
			readcode(a, b, c, &v);
			v = v % 0x133;
			if (codehash(a, b, c) != v)
				return 0;
			else
				return -1;
		} else
			return 0;
	} else
		return -1;
}
