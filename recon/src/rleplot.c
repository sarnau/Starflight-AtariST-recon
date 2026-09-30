/*
 * rleplot.c - the clipped compiled-shape blitter (MicroMagic ST toolkit; Omega's rleplot.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19DB4..0x1A14A.
 *
 *   C:19DB4  rleplot   rleplot(skip, rows, left, wide, mp, sp): draw a two-stream (opcode stream mp, pixel
 *                      stream sp) compiled shape through drwbyte(), clipped on all sides
 *
 * Opcode: low six bits = run length n, top two bits: 0xC0 n literal bytes from sp, 0x80 one byte from sp
 * repeated n times, 0x40 n masked bytes (mask inline in mp, pixels from sp), 0x00 n transparent bytes,
 * 0x00 alone = end of row.  Each row is walked three times (left clip, draw, run out to the terminator).
 * dp steps plane 0 of the interleaved screen: +1, and at each even address nplanes*2-2 more.
 * Same text as Omega; here n is a frame variable and save a LONG (row start) in the frame.
 */
#include "sf.h"
#include "gfx.h"

/* an opcode of the shape stream (mp) */
#define RL_SP		0x80	/* the pixels come from the pixel stream sp */
#define RL_EACH		0x40	/* each of the run's bytes has its own: literal bytes (with RL_SP) or masked bytes, the mask
				   inline in mp; without it one byte repeats (with RL_SP) or the run is transparent */
#define RL_COUNT	0x3f	/* the run length n; 0 without RL_SP / RL_EACH ends the row */

VOID rleplot(skip, rows, left, wide, mp, sp)
WORD skip;
WORD rows;
WORD left;
WORD wide;
register BYTE *mp;
register BYTE *sp;
{
	register BYTE *dp;
	register BYTE c;
	register BYTE b;
	register WORD w;
	BYTE *save;
	WORD n;

	while (--skip >= 0)
	{
		while ((BYTE) -1)
		{
			c = *mp++;
			if (c & RL_SP)
			{
				if (c & RL_EACH)
					sp += c & RL_COUNT;
				else
					sp++;
			}
			else
			{
				if (c & RL_EACH)
				{
					c &= RL_COUNT;
					mp += c;
					sp += c;
				}
				else if (!c)
					break;
			}
		}
	}
	dp = drwbyte();
	while (--rows >= 0)
	{
		save = dp;
		w = left;
		while ((BYTE) -1)
		{
			c = *mp++;
			n = c & RL_COUNT;
			if (c & RL_SP)
			{
				if (c & RL_EACH)
				{
					if (n > w)
					{
						sp += w;
						n -= w;
						break;
					}
					else
					{
						sp += n;
						w -= n;
					}
				}
				else
				{
					if (n > w)
					{
						n -= w;
						break;
					}
					else
					{
						sp++;
						w -= n;
					}
				}
			}
			else
			{
				if (c & RL_EACH)
				{
					if (n > w)
					{
						n -= w;
						mp += w;
						sp += w;
						break;
					}
					else
					{
						w -= n;
						mp += n;
						sp += n;
					}
				}
				else
				{
					if (!n)
						break;
					if (n > w)
					{
						n -= w;
						break;
					}
					else
						w -= n;
				}
			}
		}
		w = wide;
		while ((BYTE) -1)
		{
			if (c & RL_SP)
			{
				if (c & RL_EACH)
				{
					if (n > w)
					{
						n -= w;
						while (--w >= 0)
						{
							*dp++ = *sp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						sp += n;
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							*dp++ = *sp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
				else
				{
					b = *sp++;
					if (n > w)
					{
						while (--w >= 0)
						{
							*dp++ = b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							*dp++ = b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
			}
			else
			{
				if (c & RL_EACH)
				{
					if (n > w)
					{
						n -= w;
						while (--w >= 0)
						{
							b = *mp++;
							*dp++ = *dp & ~b | *sp++ & b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
						sp += n;
						mp += n;
						break;
					}
					else
					{
						w -= n;
						while (--n >= 0)
						{
							b = *mp++;
							*dp++ = *dp & ~b | *sp++ & b;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
				else
				{
					if (!n)
					{
						mp--;
						break;
					}
					if (n > w)
						break;
					else
					{
						w -= n;
						while (--n >= 0)
						{
							dp++;
							if (!((LONG)dp & 1))
								dp += nplanes + nplanes - 2;
						}
					}
				}
			}
			c = *mp++;
			n = c & RL_COUNT;
		}
		while ((BYTE) -1)
		{
			c = *mp++;
			if (c & RL_SP)
			{
				if (c & RL_EACH)
					sp += c & RL_COUNT;
				else
					sp++;
			}
			else
			{
				if (c & RL_EACH)
				{
					c &= RL_COUNT;
					mp += c;
					sp += c;
				}
				else if (!c)
					break;
			}
		}
		dp = save + ((LONG) linewds + linewds);
	}
}
