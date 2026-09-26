#include "sf.h"
extern WORD *cargo_cursor, *cargo_end;
BYTE f1(type,item)
BYTE type,item;
{
	if (cargo_cursor < cargo_end && *(BYTE *) cargo_cursor == type && *((BYTE *) cargo_cursor + 1) > item)
		return 0;
	return -1;
}
BYTE f2(type,item)
BYTE type,item;
{
	return cargo_cursor < cargo_end && *(BYTE *) cargo_cursor == type && *((BYTE *) cargo_cursor + 1) <= item ? -1 : 0;
}
BYTE f3(type,item)
BYTE type,item;
{
	if (!(cargo_cursor < cargo_end && *(BYTE *) cargo_cursor == type && *((BYTE *) cargo_cursor + 1) <= item))
		return 0;
	return -1;
}
