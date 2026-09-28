# The security code wheel as tables

When the ship leaves the Starport, the game asks for the code of a place, an artifact and a race, as printed on the
manual's *Security Access Code Wheel* (see [copy-protection.md](copy-protection.md)). These tables give the same answers.
They are generated from the check itself, `codehash()` in [o1_dock.c](../recon/src/o1_dock.c), not read off the wheel:

```c
n    = (place - artifact) mod 24;              /* place and artifact as numbered below */
code = (n * (n + 1) + (race - 1) * race + 37) mod 307;
```

The typed number is accepted when it equals the code **modulo 307**, so the numbers below (0..306) always work, and so
does any number that differs from them by a multiple of 307 (such as the longer numbers printed on the wheel). The game
reads up to six digits; an empty entry counts as 0.

## How to use it

1. Look up the **place** and the **artifact** in the grid of step 1: the cell is the wheel position `n`.
2. In the table of step 2, take row `n` and the **race**'s column. That is the code.

Example: *Earth*, *Tesseract*, *Uhlek*: step 1 gives n = 18 (row Earth, column Tesseract), step 2 gives **102**.

## Step 1: place and artifact → n

Rows are the places, columns the artifacts (numbered as below).

| # | Artifact |
|---:|---|
| 0 | Dodecahedron |
| 1 | Black Box |
| 2 | Mobius Device |
| 3 | Crystal Orb |
| 4 | Frightening Apparatus |
| 5 | Rod Device |
| 6 | Red Cylinder |
| 7 | Rubber Widget |
| 8 | Throbbing Mass |
| 9 | Surprising Utensil |
| 10 | Wee Green Blobbie |
| 11 | Tesseract |
| 12 | Whining Orb |
| 13 | Bladed Toy |
| 14 | Nice Thing |
| 15 | Ellipsoid |
| 16 | Humming Gizzy |
| 17 | Glowing Disk |
| 18 | Black Egg |
| 19 | Amazing Artifact |
| 20 | Shimmering Ball |
| 21 | Flat Device |
| 22 | Blue Bauble |
| 23 | Crystal Cone |

| Place \ artifact | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 Arth | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 |
| 1 Thoss/Eleran | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 |
| 2 Harrison's Base | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 |
| 3 Sphexi | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 |
| 4 Spewta | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 |
| 5 Earth | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 |
| 6 Mardan 2 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 |
| 7 New Scotland | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 |
| 8 Koann 3 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 |
| 9 Heaven | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 |
| 10 Uhlek Brain World | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 |
| 11 Gaal | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 |
| 12 Akteron | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 |
| 13 Nirvana | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 |
| 14 The Staff | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 |
| 15 The Cross | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 |
| 16 Pythagoras | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 | 17 |
| 17 The 4 Seedlings | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 | 18 |
| 18 The Axe | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 | 19 |
| 19 City Of The Ancients | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 | 20 |
| 20 Mars | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 | 21 |
| 21 Crystal Planet | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 | 22 |
| 22 Elan | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | 23 |
| 23 Votiputox | 23 | 22 | 21 | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |

## Step 2: n and race → code

| n | Velox | Thrynn | Elowan | Mechans | Spemin | Gazurtoid | Uhlek | Minstrels | Mysterions |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 37 | 37 | 39 | 43 | 49 | 57 | 67 | 79 | 93 |
| 1 | 39 | 39 | 41 | 45 | 51 | 59 | 69 | 81 | 95 |
| 2 | 43 | 43 | 45 | 49 | 55 | 63 | 73 | 85 | 99 |
| 3 | 49 | 49 | 51 | 55 | 61 | 69 | 79 | 91 | 105 |
| 4 | 57 | 57 | 59 | 63 | 69 | 77 | 87 | 99 | 113 |
| 5 | 67 | 67 | 69 | 73 | 79 | 87 | 97 | 109 | 123 |
| 6 | 79 | 79 | 81 | 85 | 91 | 99 | 109 | 121 | 135 |
| 7 | 93 | 93 | 95 | 99 | 105 | 113 | 123 | 135 | 149 |
| 8 | 109 | 109 | 111 | 115 | 121 | 129 | 139 | 151 | 165 |
| 9 | 127 | 127 | 129 | 133 | 139 | 147 | 157 | 169 | 183 |
| 10 | 147 | 147 | 149 | 153 | 159 | 167 | 177 | 189 | 203 |
| 11 | 169 | 169 | 171 | 175 | 181 | 189 | 199 | 211 | 225 |
| 12 | 193 | 193 | 195 | 199 | 205 | 213 | 223 | 235 | 249 |
| 13 | 219 | 219 | 221 | 225 | 231 | 239 | 249 | 261 | 275 |
| 14 | 247 | 247 | 249 | 253 | 259 | 267 | 277 | 289 | 303 |
| 15 | 277 | 277 | 279 | 283 | 289 | 297 | 0 | 12 | 26 |
| 16 | 2 | 2 | 4 | 8 | 14 | 22 | 32 | 44 | 58 |
| 17 | 36 | 36 | 38 | 42 | 48 | 56 | 66 | 78 | 92 |
| 18 | 72 | 72 | 74 | 78 | 84 | 92 | 102 | 114 | 128 |
| 19 | 110 | 110 | 112 | 116 | 122 | 130 | 140 | 152 | 166 |
| 20 | 150 | 150 | 152 | 156 | 162 | 170 | 180 | 192 | 206 |
| 21 | 192 | 192 | 194 | 198 | 204 | 212 | 222 | 234 | 248 |
| 22 | 236 | 236 | 238 | 242 | 248 | 256 | 266 | 278 | 292 |
| 23 | 282 | 282 | 284 | 288 | 294 | 302 | 5 | 17 | 31 |

## Notes

* The 216 combinations of n and race give only 141 different codes.
* Velox and Thrynn always have the same code: `(race - 1) * race` is 0 for both (race 0 and 1).
* The code is 0 for n = 15 and Uhlek, so there an empty entry is accepted.
* Everything else about the check (the second chance after "Are you sure?", the police alert after a wrong code) is in
  [copy-protection.md](copy-protection.md).
