/*
 * data_54bc.c - initialised data D:54BC..5580, between two source files of the original (unit O1, in front of o1_comm_phrases).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

/* D:54BC 4 bytes - name of the loaded text file */
BYTE comm_text[4] = { 0, 0, 0, 0 };

/* D:54C0 192 bytes - names of the BTX text files by originator (initialised) */
BYTE *comm_names[] = {
	"ELOWAN",
	"GAZRTOID",
	"MECHAN",
	"GAZRTOID",
	"MINSTREL",
	"SPEMIN",
	"THRYNN",
	"VELOX",
	"",
	"GAZRTOID",
	"MINSTREL",
	"",
	"",
	"",
	"",
	"COMMOFF",
	"",
	"",
	"GAZRTOID",
	"GAZRTOID"
};
