/*
 * items.h - the minerals and the artifacts by number, as names.c's mineralname[] and artname[] name them (the kind of an
 * OBJ_MINERAL / OBJ_ARTIFACT object or cargo record: cargo_add(OBJ_MINERAL, MIN_ENDURIUM, n)).  Artifacts 1 .. 15 are the
 * special ones the game's story uses (placed by the artifact table), 16 .. 50 the ordinary finds.
 */
#ifndef ITEMS_H
#define ITEMS_H

#define MIN_NOTHING		0
#define MIN_ALUMINUM		1
#define MIN_ANTIMONY		2
#define MIN_CHROMIUM		3
#define MIN_COBALT		4
#define MIN_COPPER		5
#define MIN_ENDURIUM		6		/* the fuel */
#define MIN_GOLD		7
#define MIN_IRON		8
#define MIN_LEAD		9
#define MIN_MAGNESIUM		10
#define MIN_MERCURY		11
#define MIN_MOLYBDENUM		12
#define MIN_NICKEL		13
#define MIN_PLATINUM		14
#define MIN_PLUTONIUM		15
#define MIN_PROMETHIUM		16
#define MIN_RODNIUM		17
#define MIN_SILVER		18
#define MIN_TIN			19
#define MIN_TITANIUM		20
#define MIN_TUNGSTEN		21
#define MIN_ZINC		22

#define ART_NOTHING		0
#define ART_CRYSTAL_ORB		1
#define ART_CRYSTAL_CONE	2
#define ART_BLACK_EGG		3
#define ART_WHINING_ORB		4
#define ART_FLAT_DEVICE		5
#define ART_ROD_DEVICE		6
#define ART_TESSERACT		7
#define ART_RING_DEVICE		8
#define ART_HYPERCUBE		9
#define ART_SHIMMERING_BALL	10
#define ART_RED_CYLINDER	11
#define ART_DODECAHEDRON	12
#define ART_CRYSTAL_PEARL	13
#define ART_ELLIPSOID		14
#define ART_BLACK_BOX		15
#define ART_AMAZING_ARTIFACT	16	/* the first ordinary artifact */
#define ART_ARMALCOLITE_RELIC	17
#define ART_BLADED_TOY		18
#define ART_BLUE_BAUBLE		19
#define ART_BUTTONED_BOX	20
#define ART_COMPLEX_MACHINE	21
#define ART_CUTE_DOODAD		22
#define ART_FRIGHTENING_APPARATUS	23
#define ART_GLOWING_DISK	24
#define ART_GOLDEN_GLOBE	25
#define ART_HOT_PYT		26
#define ART_HUMMING_GIZZY	27
#define ART_METAL_BALL		28
#define ART_MOBIUS_DEVICE	29
#define ART_NICE_THING		30
#define ART_OCTAGONAL_LENS	31
#define ART_OVAL_OBJECT		32
#define ART_PLASTIC_THINGAMAJIG	33
#define ART_PRETTY_PICTURE	34
#define ART_PYRAMID_DEVICE	35
#define ART_QUIVERING_LUMP	36
#define ART_RUBBER_WIDGET	37
#define ART_SILVER_GADGET	38
#define ART_SMALL_OBELISK	39
#define ART_SPIRAL_TUBE		40
#define ART_STRANGE_CLOTH	41
#define ART_SURPRISING_UTENSIL	42
#define ART_THROBBING_MASS	43
#define ART_TICKING_SPHERE	44
#define ART_TRANSLUCENT_CUBE	45
#define ART_WEE_GREEN_BLOBBIE	46
#define ART_ADRYNNAS_GOLD	47
#define ART_PINK_TUBEATRON	48
#define ART_MULLIGAN		49
#define ART_RED_HERRING		50
#define ART_TV_DEBRIS		51	/* left where the terrain vehicle was lost */
#define ART_ORDINARY		16	/* the ordinary artifacts start here */

#endif
