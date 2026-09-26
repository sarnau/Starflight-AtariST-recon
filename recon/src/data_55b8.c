/*
 * data_55b8.c - initialised data D:55B8..5CE1, between two source files of the original (unit O1, in front of o1_dock_code).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

/* D:55B8 2 bytes - length of the last line */
WORD cm_d55b8 = 0;

/* D:55BA 16 bytes - mood table: alien strength numerator */
WORD cm_tbl_a[8] = { 2, 3, 3, 1, 1, 1, 5, 2 };

/* D:55CA 16 bytes - mood table: divisor (see cm_pct_calc) */
WORD cm_tbl_b[8] = { 1, 2, 2, 1, 1, 2, 2, 1 };

/* D:55DA 213 bytes - officer announcement texts */
BYTE *cm_ann_txt[] = {
	"raised their shields.",
	"lowered their shields.",
	"armed their weapons.",
	"dis-armed their weapons.",
	"I'm picking up an alien distress call.",
	"more alien ships have warped in.",
	" we're being scanned."
};

/* D:56AF 10 bytes - announcement prefix string */
BYTE cm_ann_pre[] = "Captain, ";

/* D:56B9 9 bytes - second prefix (events 1..4) */
BYTE cm_ann_pre2[] = "they've ";

/* D:56C2 2 bytes - announcement suffix */
BYTE cm_ann_post[2] = { 10, 0 };

/* D:56C4 1 bytes - attitude byte last displayed */
BYTE cm_att_shown = 0;

/* D:56C5 26 bytes - Error format: no phrases for subject %d */
BYTE cm_err_none[] = "no phrases for subject %d";

/* D:56DF 31 bytes - Error text: no phrase table */
BYTE cm_err_tab[] = "no phrases for this originator";

/* D:56FE 8 bytes - the seven escape characters of a phrase text */
BYTE cm_esc[] = "*&%+/()";

/* D:5706 66 bytes - names of the topics 7/8/10/11 (4 pointers) */
BYTE *cm_topic_names[] = {
	"your race",
	"other races",
	"the Old Empire",
	"the Ancients"
};

/* D:5748 5 bytes - string (prefix of the ship name escape) */
BYTE cm_s5748[] = "ISS ";

/* D:574D 3 bytes - string appended to every phrase text */
BYTE cm_s574d[3] = { 10, 0, 0 };

/* D:5750 1 bytes - toggles 0/1 at every local-view redraw (star blink) */
BYTE hy_blink = 0;

/* D:5751 3 bytes - set to -1 at every ship move */
BYTE hy_d5751[3] = { 0, 0, 0 };

/* D:5754 2 bytes */
BYTE zoomsize[2] = { 0, 2 };

/* D:5756 2 bytes */
BYTE zoomstep[2] = { 0, 0 };

/* D:5758 4 bytes */
BYTE zoomalt[4] = { 255, 247, 0, 0 };

/* D:575C 81 bytes - 9x9 projected corner table of a surface patch */
BYTE land_tab9[81] = { 0, 25, 74, 119, 159, 193, 217, 233, 238, 0, 24, 73, 118, 158, 192, 217, 232, 238, 0, 22, 69, 112, 150, 183, 206, 221, 227, 0, 19, 61, 100, 134, 164, 185, 198, 204, 0, 15, 51, 84, 113, 138, 156, 167, 172, 0, 11, 40, 67, 90, 110, 124, 133, 136, 0, 7, 28, 46, 63, 76, 86, 92, 95, 0, 4, 15, 27, 36, 44, 49, 53, 55, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:57AD 9 bytes - 9 projected row positions of a patch */
BYTE land_row9[9] = { 0, 20, 58, 94, 125, 151, 171, 183, 187 };

/* D:57B6 36 bytes */
BYTE zoomtab[36] = { 0, 21, 0, 19, 0, 17, 0, 15, 0, 13, 0, 11, 0, 10, 0, 9, 0, 8, 0, 7, 0, 6, 0, 5, 0, 4, 0, 3, 0, 2, 0, 1, 0, 1, 0, 1 };

/* D:57DA 364 bytes - sine of 0..90 degrees * 512 (LONG, 91 entries) */
LONG sintab[91] = { 0, 4, 9, 13, 18, 22, 27, 31, 36, 40, 44, 49, 53, 58, 62, 66, 71, 75, 79, 83, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 139, 143, 147, 150, 154, 158, 161, 165, 168, 171, 175, 178, 181, 184, 187, 190, 193, 196, 199, 202, 204, 207, 210, 212, 215, 217, 219, 222, 224, 226, 228, 230, 232, 234, 236, 237, 239, 241, 242, 243, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255, 256, 256, 256, 256 };

/* D:5946 2 bytes */
BYTE acreflag[2] = { 0, 0 };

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

/* D:5C6B 1 bytes */
BYTE data_5c6b = 0;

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
