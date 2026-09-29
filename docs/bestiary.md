# Bestiary: the life of six planets

The species on this page were made by the game itself. [`recon/tools/planet_survey.py`](../recon/tools/planet_survey.py)
`life` runs the shipped program in a 68000 emulator ([`sfemu.py`](../recon/tools/sfemu.py)) and does what a fresh
landing does:

1. It clears the creature database (`creature_db_init`).
2. It generates the planet's ecology and species (`planet_scan_init`).
3. It fills in every species as the game does when that species' first creature spawns
   (`creature_species_instantiate`).
4. It asks the game for the species' LIFE SUMMARY line (`creature_print_life_summary`) and its Look text
   (`creature_describe_species`).

How the generator works is described in [planets-and-surface.md](planets-and-surface.md) §9. The full data of all 335
species of the six planets is in [data/species.csv](data/species.csv).

```bash
python3 recon/tools/planet_survey.py life
```

## What is fixed and what is rolled on each landing

A species comes from two random generators, and the difference matters:

**Fixed for each planet.** `planet_scan_init` reseeds the planet's own sequence (`rand2`) from `pl_seed`. Everything it
decides is therefore the same in every game:

* the ecology: zones, niches and the number of species;
* each species' zone, niche and size class;
* the colour range;
* the body shape and covering;
* the head part, weapon organ, flight organ, limbs and their counts;
* the locomotion.

The species list of a latitude always has the same entries.

**Rolled again on every landing.** The rest is filled in only when the first creature of a species spawns, by the
functions of `creature_generate_all_fields` ([o2_crt_life.c](../recon/src/o2_crt_life.c)). They use the shared `rand()`,
which the game seeds from the hardware (`rseed = Random()`, [sysinit.c](../recon/src/sysinit.c)):

* aggression, hit points and stamina;
* height, intelligence and body build;
* the colour words and the size words;
* the icon.

Landing always starts from cleared records (`creature_species_record_clear` resets `sp_generated`), so these values
differ between landings and between games. The Look text also varies each time it is read: it adds a build word 40 %
of the time, and now and then a slang adjective.

The numbers below come from one run with `rand()` seeded to 1. The species themselves are the game's; only the
aggression, hit points, stamina, intelligence, height and colours are one possible roll. The size class limits the
height and the niche limits the aggression and intelligence (see the table in §9.2), so the ranges hold in every game.

## Reading the tables

* **#** is the species number (`ao_kind`). Species of one group share shape and covering. A species with
  **variants** is followed by copies that share its parts but roll their own numbers and colours; the table lists
  the base species, and the CSV lists all of them.
* **Zone** 0 is the band at the equator; odd zones lie north and even zones south, each one colder
  (`planet_lat_zone`).
* **Size** is the size class 1..8. **Int.** and **Aggr.** are the INTELLIGENCE and AGGRESSION ANALOG values of the
  scan (0..99). From aggression 46 up, a creature attacks the terrain vehicle's crew (§9.4).
* **LIFE SUMMARY** is the line the game prints for the species, word for word, including its grammar (see below).

## The creature icons

![The creature icons](images/creature-icons.png)

A walking creature is drawn with its species' icon (`sp_icon`, tiles 0..16 of `ICONS.TLB`) by `planet_draw_objects`
([o2_planet_draw.c](../recon/src/o2_planet_draw.c)). Flying, floating and dead creatures get the common icons 17, 18 and
19 instead. `creature_gen_icon` ([o2_cg_gen.c](../recon/src/o2_cg_gen.c)) picks the icon from the shape:

* 0..5: bilateral plants, by size and a coin toss;
* 6..11: bilateral animals: 6 or 7 without limbs, 8..11 by the number of limbs;
* 12..14: radial and spherical, by the number of limbs (none, one, more);
* 15 and 16: amorphous and irregular, 16 when they have limbs.

The sheet shows them in the liquid planets' palette. The game draws them in the palette of the planet being visited.

## Arth

69 species in 3 zones, from temperate in the coldest band to searing at the equator; a moss-like carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 2 | omnivore | 4 | 7 | 6.6 m | 70 | 58 | 93 | 62 | crawling | massive lemon yellow radial omnivores with 12 tentacles and a horn. |
| 4 | 2 | herbivore | 4 | 6 | 5.9 m | 58 | 43 | 23 | 41 | crawling | huge green radial herbivores with many tentacles. |
| 8 | 1 | omnivore | 1 | 6 | 4.2 m | 64 | 78 | 97 | 87 | leaping | huge copper-colored radial omnivores with 7 legs and a stinger. |
| 9 | 2 | carnivore | 4 | 6 | 3.5 m | 72 | 69 | 44 | 86 | crawling | huge orange radial carnivores with a tusk. |
| 13 | 1 | carnivore | 1 | 4 | 1.2 m | 55 | 34 | 70 | 55 | jumping | large lavender spider-like carnivores with 7 legs and a poison sac. |
| 14 | 1 | carnivore | 1 | 5 | 2.0 m | 65 | 53 | 68 | 74 | oozing | very large brown bilateral carnivores with 12 pseudopods and a poison sac. |
| 15 | 1 | omnivore | 1 | 6 | 3.2 m | 73 | 76 | 80 | 94 | slithering | huge very blue bilateral omnivores with a tusk. |
| 16 | 1 | herbivore | 1 | 3 | 60 cm | 40 | 30 | 25 | 44 | crawling | big black irregular herbivores with 6 tentacles and a beak. |
| 17 | 1 | carnivore | 1 | 2 | 17 cm | 44 | 23 | 59 | 61 | crawling | small green irregular carnivores with 9 tentacles and an acid sac. |
| 18 | 1 | herbivore | 1 | 6 | 5.1 m | 64 | 49 | 19 | 37 | leaping | huge multi-colored radial herbivores with 10 legs. |
| 19 | 1 | carnivore | 1 | 4 | 1.1 m | 41 | 51 | 61 | 93 | crawling | large copper-colored radial carnivores with a stinger. |
| 20 | 0 | producer | 16 | 7 | 40.1 m | 52 | 47 | 7 | 6 | sessile | massive green fungoid producers with no weapons and no mobility. |
| 36 | 1 | producer | 1 | 5 | 16.3 m | 33 | 31 | 4 | 5 | sessile | very large blue-green fungoid producers with a poison sac. |
| 37 | 1 | omnivorous producer | 1 | 7 | 46.1 m | 67 | 67 | 59 | 40 | sessile | massive black fungoid omnivorous producers with thorns. |
| 38 | 2 | producer | 4 | 6 | 25.4 m | 42 | 39 | 12 | 3 | sessile | huge very blue fungoid producers with a poison sac. |
| 42 | 1 | omnivorous producer | 1 | 4 | 5.8 m | 49 | 28 | 24 | 16 | sessile | large black plant-like omnivorous producers with an acid sac. |
| 43 | 2 | carnivorous producer | 4 | 6 | 25.3 m | 46 | 54 | 60 | 44 | sessile | huge black fungoid carnivorous producers with thorns. |
| 47 | 2 | producer | 4 | 3 | 80 cm | 37 | 41 | 8 | 9 | sessile | big grey fungoid producers with thorns. |
| 51 | 1 | producer | 1 | 2 | 66 cm | 33 | 12 | 12 | 1 | sessile | small purple fungoid producers with an acid sac. |
| 52 | 2 | omnivorous producer | 4 | 2 | 46 cm | 19 | 29 | 26 | 27 | sessile | small grey fungoid omnivorous producers with no weapons and no mobility. |
| 56 | 1 | producer | 1 | 1 | 8 cm | 25 | 20 | 11 | 13 | sessile | tiny very blue plant-like producers with no weapons and no mobility. |
| 57 | 2 | carnivorous producer | 4 | 5 | 8.5 m | 56 | 42 | 44 | 35 | sessile | very large black plant-like carnivorous producers with a poison sac. |
| 61 | 1 | carnivorous producer | 1 | 3 | 1.7 m | 38 | 34 | 53 | 33 | sessile | big purple fungoid carnivorous producers with thorns. |
| 62 | 1 | omnivorous producer | 1 | 1 | 20 cm | 16 | 27 | 59 | 19 | crawling | tiny grey anemone-like omnivorous producers with 12 tentacles. |
| 63 | 2 | carnivorous producer | 4 | 2 | 53 cm | 39 | 22 | 47 | 44 | sessile | small multi-colored fungoid carnivorous producers with no weapons and no mobility. |
| 67 | 1 | carnivorous producer | 1 | 2 | 69 cm | 40 | 22 | 55 | 40 | sessile | small black fungoid carnivorous producers with no weapons and no mobility. |
| 68 | 1 | omnivorous producer | 1 | 6 | 23.1 m | 43 | 65 | 58 | 30 | crawling | huge multi-colored anemone-like omnivorous producers with 10 tentacles and thorns. |

Look texts of species 0, 1 and 2, as the game prints them:

> A massive radial creature.  It has 12 huge delicate yellowish green spiny tentacles, 7 big delicate eye spots, and a very large flat yellowish green sweeping horn.  It appears to be crawling.
> A massive radial creature.  It has 12 very large wide turquoise branched tentacles, 7 large narrow turquoise eye spots, and a huge slender stubby horn.  It appears to be crawling.
> A massive radial creature.  It has 12 tiny willowy muscular tentacles, 7 tiny willowy lavender eye spots, and a huge squat lavender pointed horn.  It appears to be crawling.

## Heaven

38 species in 3 zones, from temperate in the coldest band to searing at the equator; no carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 1 | herbivore | 1 | 8 | 11.4 m | 63 | 57 | 25 | 37 | slithering | humongous multi-colored bilateral herbivores with claws. |
| 1 | 1 | carnivore | 1 | 1 | 9 cm | 25 | 29 | 49 | 96 | leaping | tiny white rodent-like carnivores with 4 legs and an acid sac. |
| 2 | 2 | herbivore | 3 | 7 | 9.3 m | 52 | 65 | 25 | 33 | crawling | massive blue bilateral herbivores with an acid sac. |
| 5 | 2 | herbivore | 3 | 5 | 2.0 m | 41 | 47 | 30 | 32 | jumping | very large multi-colored bilateral herbivores with 2 legs and a stinger. |
| 8 | 1 | herbivore | 1 | 3 | 48 cm | 35 | 30 | 31 | 22 | crawling | big blue-green bilateral herbivores with an acid sac. |
| 9 | 2 | herbivore | 3 | 8 | 13.5 m | 59 | 70 | 15 | 42 | moving | humongous reddish orange amorphous herbivores with an acid sac. |
| 12 | 1 | herbivore | 1 | 1 | 4 cm | 34 | 19 | 22 | 37 | leaping | tiny blue bilateral herbivores with 6 legs. |
| 13 | 2 | producer | 3 | 4 | 6.2 m | 41 | 30 | 11 | 0 | sessile | large brownish green fungoid producers with thorns. |
| 16 | 2 | herbivorous producer | 3 | 7 | 42.3 m | 70 | 64 | 9 | 8 | sessile | massive multi-colored fungoid herbivorous producers with a poison sac. |
| 19 | 1 | omnivorous producer | 1 | 7 | 54.3 m | 59 | 54 | 35 | 41 | crawling | massive black fungoid omnivorous producers with 7 tentacles and an acid sac. |
| 20 | 1 | carnivorous producer | 1 | 3 | 2.0 m | 50 | 46 | 22 | 41 | sessile | big very blue fungoid carnivorous producers with no weapons and no mobility. |
| 21 | 1 | producer | 1 | 2 | 68 cm | 32 | 35 | 6 | 1 | sessile | small grey fungoid producers with a poison sac. |
| 22 | 2 | producer | 3 | 2 | 47 cm | 26 | 16 | 5 | 1 | sessile | small blue-green plant-like producers with an acid sac. |
| 25 | 2 | producer | 3 | 6 | 27.6 m | 65 | 45 | 12 | 12 | sessile | huge grey plant-like producers with thorns. |
| 28 | 1 | omnivorous producer | 1 | 2 | 62 cm | 26 | 27 | 44 | 39 | sessile | small yellow fungoid omnivorous producers with a poison sac. |
| 29 | 2 | producer | 3 | 3 | 79 cm | 22 | 45 | 0 | 9 | sessile | big grey fungoid producers with thorns. |
| 32 | 1 | producer | 1 | 4 | 6.2 m | 26 | 36 | 1 | 9 | sessile | large black fungoid producers with an acid sac. |
| 33 | 1 | producer | 1 | 3 | 2.1 m | 35 | 34 | 7 | 1 | sessile | big brownish green plant-like producers with a poison sac. |
| 34 | 2 | herbivorous producer | 3 | 7 | 40.6 m | 57 | 59 | 3 | 8 | sessile | massive lavender fungoid herbivorous producers with a poison sac. |
| 37 | 1 | omnivorous producer | 1 | 2 | 45 cm | 43 | 24 | 35 | 32 | crawling | small grey fungoid omnivorous producers with 2 tentacles and thorns. |

Look texts of species 0, 1 and 2, as the game prints them:

> A humongous bilateral creature, with shiny multi-colored fur.  It has 11 very large flat eye spots, and massive thin lavender claws.  It appears to be slithering.
> A tiny rodent-like creature, with coarse white fur.  It has 4 tiny slender dark violet stubby legs, and a tiny squat light violet acid sac.  It appears to be leaping.
> A massive bilateral creature, with wiry fur.  It has 8 large graceful lavender compound eyes, and a huge thin lavender acid sac.  It appears to be crawling.

## Elan

62 species in 3 zones, from arctic in the coldest band to tropical at the equator; a gelatinous carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 1 | omnivore | 2 | 6 | 4.6 m | 65 | 72 | 92 | 53 | oozing | huge yellow spherical omnivores with 6 pseudopods and claws. |
| 2 | 1 | herbivore | 2 | 8 | 10.5 m | 65 | 79 | 19 | 41 | rolling | humongous black spherical herbivores with no weapons and no mobility. |
| 4 | 2 | herbivore | 1 | 2 | 29 cm | 29 | 42 | 13 | 26 | rolling | small very blue spherical herbivores with no weapons and no mobility. |
| 5 | 0 | herbivore | 3 | 6 | 3.0 m | 65 | 56 | 31 | 29 | rolling | huge green spherical herbivores with teeth. |
| 8 | 2 | carnivore | 1 | 8 | 11.2 m | 59 | 80 | 42 | 49 | creeping | humongous yellowish green spherical carnivores with a pincer. |
| 9 | 1 | herbivore | 2 | 6 | 3.7 m | 41 | 65 | 13 | 22 | creeping | huge lavender spherical herbivores with teeth. |
| 11 | 2 | herbivore | 1 | 6 | 5.3 m | 58 | 40 | 27 | 21 | oozing | huge blue-green spherical herbivores with 8 pseudopods and a horn. |
| 12 | 1 | herbivore | 2 | 3 | 51 cm | 25 | 43 | 22 | 32 | moving flying | big yellowish green amorphous herbivores with 4 wings and a stinger. |
| 14 | 2 | omnivore | 1 | 4 | 1.7 m | 43 | 60 | 91 | 78 | moving | large brownish green radial omnivores with a beak. |
| 15 | 1 | omnivore | 2 | 8 | 11.6 m | 64 | 69 | 88 | 67 | moving | humongous lavender radial omnivores with no weapons and no mobility. |
| 17 | 1 | carnivore | 2 | 8 | 11.7 m | 73 | 72 | 50 | 73 | mobile | humongous white bilateral carnivores with 10 legs and an acid sac. |
| 19 | 2 | omnivore | 1 | 4 | 1.3 m | 56 | 45 | 99 | 92 | mobile | large lavender bilateral omnivores with a pseudopods. |
| 20 | 2 | omnivore | 1 | 7 | 9.6 m | 71 | 70 | 85 | 83 | mobile | massive blue-green bilateral omnivores with 8 legs and a horn. |
| 21 | 2 | herbivore | 1 | 1 | 9 cm | 37 | 34 | 14 | 36 | slithering | tiny orange bilateral herbivores with an acid sac. |
| 22 | 2 | omnivore | 1 | 3 | 78 cm | 47 | 49 | 88 | 51 | mobile | big yellowish orange bilateral omnivores with 8 legs and quills. |
| 23 | 2 | omnivore | 1 | 7 | 6.7 m | 68 | 71 | 77 | 69 | mobile | massive brown bilateral omnivores with 10 legs and a pincer. |
| 24 | 2 | herbivore | 1 | 1 | 3 cm | 15 | 34 | 16 | 43 | slithering | tiny very blue bilateral herbivores with no weapons and no mobility. |
| 25 | 1 | herbivore | 2 | 1 | 7 cm | 34 | 19 | 19 | 37 | mobile | tiny lavender bilateral herbivores with a legs and a mandible. |
| 27 | 1 | omnivore | 2 | 4 | 1.1 m | 59 | 65 | 88 | 80 | mobile | large yellow bilateral omnivores with 12 legs and an acid sac. |
| 29 | 1 | omnivore | 2 | 8 | 11.6 m | 70 | 84 | 88 | 95 | creeping | humongous violet radial omnivores with many cilia and a tusk. |
| 31 | 0 | producer | 3 | 3 | 82 cm | 35 | 43 | 9 | 8 | sessile | big white fungoid producers with an acid sac. |
| 34 | 2 | producer | 1 | 1 | 20 cm | 30 | 12 | 7 | 1 | crawling | tiny multi-colored fungoid producers with 12 tentacles and a poison sac. |
| 35 | 1 | omnivorous producer | 2 | 2 | 53 cm | 23 | 42 | 58 | 26 | crawling | small purple fungoid omnivorous producers with a tentacles and thorns. |
| 37 | 0 | producer | 3 | 6 | 29.6 m | 48 | 59 | 5 | 5 | sessile | huge very blue fungoid producers with thorns. |
| 40 | 2 | producer | 1 | 3 | 1.9 m | 32 | 43 | 4 | 14 | sessile | big grey fungoid producers with thorns. |
| 41 | 2 | omnivorous producer | 1 | 5 | 16.1 m | 49 | 51 | 26 | 39 | sessile | very large turquoise plant-like omnivorous producers with thorns. |
| 42 | 2 | carnivorous producer | 1 | 4 | 6.0 m | 55 | 51 | 44 | 37 | sessile | large blue fungoid carnivorous producers with thorns. |
| 43 | 1 | producer | 2 | 3 | 89 cm | 26 | 26 | 9 | 15 | sessile | big black fungoid producers with thorns. |
| 45 | 2 | producer | 1 | 8 | 84.2 m | 64 | 76 | 2 | 14 | sessile | humongous black fungoid producers with thorns. |
| 46 | 2 | producer | 1 | 6 | 30.7 m | 55 | 51 | 10 | 8 | sessile | huge grey fungoid producers with no weapons and no mobility. |
| 47 | 1 | carnivorous producer | 2 | 5 | 9.5 m | 45 | 37 | 40 | 36 | sessile | very large grey fungoid carnivorous producers with no weapons and no mobility. |
| 49 | 1 | producer | 2 | 1 | 18 cm | 8 | 10 | 11 | 11 | sessile | tiny multi-colored fungoid producers with an acid sac. |
| 51 | 1 | omnivorous producer | 2 | 1 | 14 cm | 37 | 37 | 50 | 36 | sessile | tiny blue plant-like omnivorous producers with no weapons and no mobility. |
| 53 | 2 | omnivorous producer | 1 | 7 | 43.3 m | 74 | 53 | 24 | 39 | sessile | massive grey plant-like omnivorous producers with an acid sac. |
| 54 | 2 | omnivorous producer | 1 | 4 | 4.4 m | 55 | 35 | 59 | 23 | crawling | large lime green fungoid omnivorous producers with 2 tentacles. |
| 55 | 1 | carnivorous producer | 2 | 3 | 1.6 m | 29 | 35 | 55 | 34 | sessile | big multi-colored fungoid carnivorous producers with a poison sac. |
| 57 | 2 | omnivorous producer | 1 | 8 | 71.6 m | 68 | 70 | 40 | 27 | crawling | humongous turquoise fungoid omnivorous producers with 12 tentacles and thorns. |
| 58 | 1 | producer | 2 | 8 | 76.9 m | 67 | 72 | 1 | 5 | sessile | humongous very blue plant-like producers with an acid sac. |
| 60 | 1 | producer | 2 | 8 | 85.1 m | 58 | 55 | 7 | 7 | sessile | humongous white fungoid producers with a poison sac. |

Look texts of species 0, 1 and 2, as the game prints them:

> A huge narrow spherical creature.  It has 6 large flat bright blue pseudopods, 8 very large flat bright blue protrusions, and big delicate blinding blue claws.  It appears to be oozing.
> A huge thin spherical creature.  It has 6 very large flattened pseudopods, 8 big graceful protrusions, and very large thin turquoise claws.  It appears to be oozing.
> A humongous spherical creature.  It has small elongated eyes.  It appears to be rolling.

## Sphexi

60 species in 3 zones, from temperate in the coldest band to searing at the equator; a gelatinous carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 1 | omnivore | 1 | 2 | 29 cm | 31 | 29 | 99 | 80 | moving | small purple radial omnivores with teeth. |
| 1 | 0 | herbivore | 3 | 5 | 2.7 m | 47 | 59 | 19 | 42 | moving | very large white radial herbivores with an acid sac. |
| 4 | 0 | herbivore | 3 | 1 | 10 cm | 36 | 22 | 15 | 25 | moving | tiny violet radial herbivores with no weapons and no mobility. |
| 7 | 1 | herbivore | 1 | 2 | 24 cm | 28 | 40 | 13 | 25 | moving | small brownish green radial herbivores with no weapons and no mobility. |
| 8 | 2 | herbivore | 1 | 4 | 96 cm | 35 | 41 | 30 | 32 | moving | large turquoise radial herbivores with an acid sac. |
| 9 | 2 | carnivore | 1 | 6 | 3.9 m | 71 | 57 | 37 | 67 | moving | huge grey radial carnivores with an acid sac. |
| 10 | 0 | herbivore | 3 | 1 | 2 cm | 14 | 33 | 23 | 38 | mobile | tiny brownish green radial herbivores with 9 legs and teeth. |
| 13 | 0 | herbivore | 3 | 6 | 4.2 m | 68 | 45 | 18 | 32 | moving | huge yellowish green radial herbivores with no weapons and no mobility. |
| 16 | 2 | carnivore | 1 | 4 | 1.3 m | 46 | 49 | 45 | 89 | creeping | large brownish green irregular carnivores with many cilia and quills. |
| 17 | 1 | omnivore | 1 | 1 | 7 cm | 38 | 40 | 98 | 57 | moving | tiny grey radial omnivores with an acid sac. |
| 18 | 1 | herbivore | 1 | 4 | 1.2 m | 57 | 52 | 16 | 37 | mobile | large white radial herbivores with many legs and a mandible. |
| 19 | 1 | carnivore | 1 | 6 | 3.1 m | 67 | 73 | 37 | 64 | moving | huge white radial carnivores with a mandible. |
| 20 | 1 | herbivore | 1 | 6 | 4.5 m | 51 | 57 | 31 | 31 | moving | huge beige radial herbivores with an acid sac. |
| 21 | 1 | herbivore | 1 | 3 | 65 cm | 30 | 43 | 15 | 25 | slithering | big pink reptilian herbivores with a beak. |
| 22 | 1 | herbivore | 1 | 6 | 4.2 m | 62 | 40 | 29 | 21 | mobile | huge lavender dinosaur-like herbivores with 8 legs and a stinger. |
| 23 | 2 | omnivore | 1 | 1 | 1 cm | 22 | 28 | 94 | 66 | mobile | tiny brownish green bilateral omnivores with 4 legs and quills. |
| 24 | 2 | carnivore | 1 | 2 | 15 cm | 51 | 28 | 44 | 88 | slithering | small yellow bilateral carnivores with no weapons and no mobility. |
| 25 | 2 | carnivore | 1 | 4 | 1.8 m | 53 | 55 | 56 | 51 | mobile | large brownish green dinosaur-like carnivores with 4 legs. |
| 26 | 2 | herbivore | 1 | 6 | 4.6 m | 53 | 43 | 21 | 18 | slithering | huge lemon yellow dinosaur-like herbivores with no weapons and no mobility. |
| 27 | 2 | herbivore | 1 | 3 | 65 cm | 38 | 34 | 30 | 24 | leaping | big beige slug-like herbivores with many legs and quills. |
| 28 | 2 | omnivore | 1 | 5 | 2.8 m | 59 | 49 | 76 | 59 | moving | very large blue irregular omnivores with a tusk. |
| 29 | 2 | omnivore | 1 | 5 | 2.3 m | 64 | 42 | 83 | 61 | mobile | very large black bilateral omnivores with 10 legs and a horn. |
| 30 | 2 | omnivore | 1 | 3 | 53 cm | 28 | 40 | 84 | 61 | mobile | big brown bilateral omnivores with 6 pseudopods and quills. |
| 31 | 0 | herbivorous producer | 3 | 1 | 20 cm | 12 | 19 | 3 | 9 | crawling | tiny very blue fungoid herbivorous producers with a tentacles. |
| 34 | 1 | carnivorous producer | 1 | 1 | 9 cm | 34 | 37 | 35 | 32 | sessile | tiny multi-colored fungoid carnivorous producers with no weapons and no mobility. |
| 35 | 0 | herbivorous producer | 3 | 6 | 26.6 m | 40 | 59 | 24 | 13 | sessile | huge turquoise fungoid herbivorous producers with an acid sac. |
| 38 | 0 | herbivorous producer | 3 | 2 | 64 cm | 27 | 30 | 14 | 9 | sessile | small lime green plant-like herbivorous producers with thorns. |
| 41 | 1 | producer | 1 | 1 | 4 cm | 24 | 21 | 8 | 5 | sessile | tiny black fungoid producers with no weapons and no mobility. |
| 42 | 0 | producer | 3 | 4 | 4.6 m | 51 | 32 | 4 | 8 | sessile | large black fungoid producers with an acid sac. |
| 45 | 0 | herbivorous producer | 3 | 6 | 26.5 m | 57 | 55 | 9 | 9 | sessile | huge white plant-like herbivorous producers with an acid sac. |
| 48 | 1 | producer | 1 | 7 | 56.4 m | 52 | 55 | 9 | 13 | sessile | massive black fungoid producers with thorns. |
| 49 | 0 | herbivorous producer | 3 | 5 | 14.5 m | 58 | 55 | 11 | 15 | sessile | very large blue fungoid herbivorous producers with a poison sac. |
| 52 | 1 | producer | 1 | 2 | 28 cm | 20 | 17 | 0 | 15 | sessile | small very blue fungoid producers with thorns. |
| 53 | 2 | omnivorous producer | 1 | 7 | 53.0 m | 51 | 59 | 59 | 38 | sessile | massive grey fungoid omnivorous producers with no weapons and no mobility. |
| 54 | 1 | omnivorous producer | 1 | 6 | 30.4 m | 50 | 51 | 52 | 27 | sessile | huge multi-colored fungoid omnivorous producers with an acid sac. |
| 55 | 2 | producer | 1 | 5 | 14.7 m | 56 | 56 | 9 | 10 | sessile | very large black fungoid producers with thorns. |
| 56 | 1 | omnivorous producer | 1 | 7 | 44.5 m | 60 | 73 | 24 | 33 | sessile | massive grey fungoid omnivorous producers with a poison sac. |
| 57 | 2 | carnivorous producer | 1 | 7 | 40.6 m | 55 | 50 | 30 | 34 | sessile | massive grey fungoid carnivorous producers with an acid sac. |
| 58 | 2 | omnivorous producer | 1 | 5 | 12.4 m | 53 | 55 | 22 | 45 | crawling | very large lime green plant-like omnivorous producers with a tentacles and an acid sac. |
| 59 | 2 | producer | 1 | 2 | 63 cm | 29 | 29 | 7 | 6 | sessile | small violet fungoid producers with thorns. |

Look texts of species 0, 1 and 2, as the game prints them:

> A small radial creature, with a crystalline exoskeleton.  It has edifying tiny thin dark purple teeth.  It appears to be moving.
> A very large slender radial creature, with a crystalline exoskeleton.  It has a tiny slender black acid sac.  It appears to be moving.
> A very large spindly radial creature, with a crystalline exoskeleton.  It has a big graceful acid sac.  It appears to be moving.

## The Uhlek Brain World

42 species in 3 zones, from subfreezing in the coldest band to temperate at the equator; a grass-like carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 0 | herbivore | 1 | 1 | 6 cm | 12 | 23 | 22 | 33 | mobile | tiny grey spherical herbivores with 6 pseudopods and a stinger. |
| 1 | 0 | omnivore | 1 | 2 | 35 cm | 25 | 42 | 88 | 58 | rolling | small brownish green spherical omnivores with teeth. |
| 2 | 0 | omnivore | 1 | 2 | 30 cm | 46 | 32 | 94 | 61 | rolling | small violet spherical omnivores with an acid sac. |
| 3 | 0 | carnivore | 1 | 4 | 1.5 m | 51 | 54 | 61 | 55 | rolling | large lavender spherical carnivores with a tusk. |
| 4 | 0 | herbivore | 1 | 3 | 55 cm | 29 | 47 | 31 | 17 | mobile | big multi-colored bilateral herbivores with 2 legs and a pincer. |
| 5 | 0 | omnivore | 1 | 3 | 59 cm | 51 | 51 | 89 | 76 | slithering | big yellowish orange bilateral omnivores with quills. |
| 6 | 0 | carnivore | 1 | 3 | 57 cm | 34 | 53 | 46 | 47 | mobile | big turquoise bilateral carnivores with 7 pseudopods and quills. |
| 7 | 0 | carnivore | 1 | 4 | 99 cm | 64 | 44 | 44 | 96 | mobile | large blue-green bilateral carnivores with 2 legs and a poison sac. |
| 8 | 0 | omnivore | 1 | 1 | 6 cm | 31 | 32 | 76 | 50 | slithering | tiny white bilateral omnivores with no weapons and no mobility. |
| 9 | 0 | omnivore | 1 | 4 | 1.4 m | 52 | 36 | 93 | 49 | mobile | large black bilateral omnivores with a legs. |
| 10 | 1 | producer | 13 | 1 | 5 cm | 30 | 13 | 10 | 2 | sessile | tiny grey plant-like producers with an acid sac. |
| 23 | 0 | omnivorous producer | 1 | 4 | 2.9 m | 48 | 44 | 54 | 26 | sessile | large white fungoid omnivorous producers with no weapons and no mobility. |
| 24 | 0 | omnivorous producer | 1 | 3 | 83 cm | 42 | 22 | 44 | 17 | sessile | big blue-green fungoid omnivorous producers with thorns. |
| 25 | 1 | producer | 13 | 3 | 1.2 m | 26 | 43 | 8 | 4 | sessile | big very blue fungoid producers with no weapons and no mobility. |
| 38 | 0 | omnivorous producer | 1 | 2 | 49 cm | 20 | 34 | 24 | 35 | sessile | small black fungoid omnivorous producers with an acid sac. |
| 39 | 0 | producer | 1 | 3 | 1.6 m | 24 | 38 | 8 | 2 | sessile | big multi-colored fungoid producers with an acid sac. |
| 40 | 0 | carnivorous producer | 1 | 2 | 49 cm | 42 | 31 | 25 | 36 | sessile | small violet fungoid carnivorous producers with a poison sac. |
| 41 | 0 | producer | 1 | 2 | 49 cm | 32 | 16 | 4 | 6 | sessile | small white fungoid producers with thorns. |

Look texts of species 0, 1 and 2, as the game prints them:

> A tiny spherical creature.  It has 6 tiny squat pseudopods, 3 tiny squat grey feelers, and a tiny flat grey stinger.  It appears to be mobile.
> A small thin spherical creature.  It has tiny delicate blue-green teeth.  It appears to be rolling.
> A small spherical creature.  It has a tiny slender bright violet acid sac.  It appears to be rolling.

## Koann 3

64 species in 3 zones, from arctic in the coldest band to tropical at the equator; a lichen-like carpet lifeform at the landing latitude used here (the equator).

| # | Zone | Niche | Variants | Size | Height | Hit points | Stamina | Int. | Aggr. | Movement | LIFE SUMMARY |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 0 | herbivore | 1 | 5 | 2.0 m | 52 | 40 | 27 | 25 | slithering | very large black bilateral herbivores with a stinger. |
| 1 | 0 | herbivore | 1 | 3 | 71 cm | 35 | 47 | 19 | 42 | slithering floating | big yellowish orange bilateral herbivores with 2 float sacs and a stinger. |
| 2 | 0 | herbivore | 1 | 3 | 65 cm | 39 | 28 | 27 | 30 | mobile | big white bilateral herbivores with 2 legs and an acid sac. |
| 3 | 0 | herbivore | 1 | 4 | 1.4 m | 46 | 54 | 29 | 44 | mobile | large orange bilateral herbivores with 8 legs and an acid sac. |
| 4 | 0 | omnivore | 1 | 1 | 8 cm | 35 | 40 | 88 | 83 | slithering | tiny blue-green bilateral omnivores with 4 wings and an acid sac. |
| 5 | 0 | carnivore | 1 | 4 | 1.6 m | 47 | 61 | 33 | 64 | mobile | large white bilateral carnivores with 11 legs and a mandible. |
| 6 | 0 | carnivore | 1 | 4 | 1.5 m | 55 | 67 | 56 | 97 | mobile | large grey bilateral carnivores with 8 legs and a beak. |
| 7 | 0 | omnivore | 1 | 3 | 54 cm | 46 | 39 | 96 | 55 | mobile | big yellowish green bilateral omnivores with a legs and 2 wings. |
| 8 | 0 | omnivore | 1 | 3 | 39 cm | 42 | 49 | 93 | 61 | rolling | big lavender spherical omnivores with a tusk. |
| 9 | 0 | carnivore | 1 | 1 | 3 cm | 38 | 22 | 66 | 53 | mobile | tiny turquoise spherical carnivores with 9 pseudopods, 4 wings, and a beak. |
| 10 | 0 | carnivore | 1 | 5 | 1.9 m | 67 | 45 | 73 | 60 | mobile | very large lavender bilateral carnivores with 8 legs and an acid sac. |
| 11 | 0 | omnivore | 1 | 1 | 4 cm | 26 | 33 | 84 | 97 | slithering | tiny grey bilateral omnivores with a tusk. |
| 12 | 2 | producer | 5 | 7 | 37.5 m | 49 | 63 | 10 | 14 | sessile | massive very blue fungoid producers with an acid sac. |
| 17 | 0 | omnivorous producer | 1 | 7 | 45.5 m | 52 | 56 | 41 | 28 | sessile | massive yellowish green plant-like omnivorous producers with an acid sac. |
| 18 | 2 | producer | 5 | 4 | 4.7 m | 27 | 44 | 6 | 0 | sessile | large blue fungoid producers with a poison sac. |
| 23 | 1 | producer | 8 | 2 | 34 cm | 35 | 14 | 7 | 4 | sessile | small grey fungoid producers with no weapons and no mobility. |
| 31 | 0 | omnivorous producer | 1 | 3 | 97 cm | 38 | 40 | 37 | 34 | sessile | big grey plant-like omnivorous producers with a poison sac. |
| 32 | 1 | producer | 8 | 6 | 25.1 m | 48 | 52 | 4 | 11 | sessile | huge blue-green fungoid producers with an acid sac. |
| 40 | 1 | producer | 8 | 2 | 49 cm | 29 | 24 | 4 | 10 | crawling floating | small turquoise balloon-like producers with 8 tentacles, a float sac, and an acid sac. |
| 48 | 1 | producer | 8 | 5 | 15.9 m | 57 | 44 | 8 | 9 | sessile | very large very blue fungoid producers with thorns. |
| 56 | 0 | producer | 1 | 5 | 15.4 m | 51 | 34 | 7 | 12 | sessile | very large green fungoid producers with a poison sac. |
| 57 | 0 | omnivorous producer | 1 | 6 | 21.6 m | 68 | 47 | 31 | 39 | sessile | huge blue plant-like omnivorous producers with no weapons and no mobility. |
| 58 | 0 | carnivorous producer | 1 | 7 | 58.0 m | 75 | 60 | 43 | 35 | sessile | massive blue fungoid carnivorous producers with an acid sac. |
| 59 | 0 | carnivorous producer | 1 | 3 | 2.1 m | 48 | 41 | 39 | 40 | sessile | big black fungoid carnivorous producers with no weapons and no mobility. |
| 60 | 0 | producer | 1 | 5 | 16.2 m | 32 | 59 | 8 | 15 | sessile | very large black fungoid producers with thorns. |
| 61 | 0 | producer | 1 | 6 | 27.7 m | 38 | 50 | 2 | 10 | sessile | huge black fungoid producers with thorns. |
| 62 | 0 | carnivorous producer | 1 | 1 | 16 cm | 30 | 15 | 21 | 40 | crawling | tiny blue fungoid carnivorous producers with 6 tentacles and an acid sac. |
| 63 | 0 | producer | 1 | 6 | 19.9 m | 37 | 47 | 5 | 3 | sessile | huge yellowish green fungoid producers with thorns. |

Look texts of species 0, 1 and 2, as the game prints them:

> A very large elongated bilateral creature.  It has 13 large slender white mouths, and a tiny thin white stinger.  It appears to be slithering.
> A big bilateral creature.  It has 2 tiny yellowish green irregularly-shaped float sacs, and a small slender yellowish green stinger.  It appears to be slithering.
> A big delicate bilateral creature.  It has 2 tiny delicate white legs, and a tiny graceful white acid sac.  It appears to be mobile.

## A grammar bug: "with a legs"

Some summary lines read "with a legs", "with a tentacles" or "with a pseudopods". This is an original bug of
`desc_append_plural_s` ([o2_desc_words.c](../recon/src/o2_desc_words.c)):

* To make a part word plural, it appends the "s" to the word itself, with `strcat(w, "s")`.
* The words are the shared strings of the creature generator's tables in the data segment. The first plural use of
  " pseudopod" therefore turns that string into " pseudopods" for the rest of the session.
* From then on, a species with exactly one of that part reads "a pseudopods".

The emulator shows this directly: the first summary that mentions six pseudopods changes the shared word, and the next
species with a single pseudopod is summarised with "a pseudopods". Only restarting the program restores the words.
