# Tegn en figur til Mountain Idiots (på iPad)

Filerne her:

| Fil | Til |
|---|---|
| `palette.png` | Vores farver. Hver række er én figur eller ting, mørk til lys. Tag farver med pipetten. |
| `figure_template.png` | Skabelon 20×24. Svage felter viser hoved, krop, ben og fødder. Læg den som nederste lag. |
| `figure_template_10x.png` | Samme skabelon i stor størrelse, så du kan se felterne. |
| `example_rudy.png` / `example_rudy_10x.png` | Rudy i rigtig størrelse og forstørret med gitter. Kig på ham pixel for pixel. |

## Før du går i gang (Pixquare)
1. Nyt lærred: **20 × 24 pixels**, gennemsigtig baggrund.
2. Importér `figure_template.png` som nederste lag, sæt det til lav synlighed, og tegn i et nyt lag ovenpå.
3. Importér `palette.png` som et billede ved siden af, så du kan tage farver med pipetten.
4. Brug **blyant / 1 pixel**, slå al udglatning og blødhed fra.

## Trin for trin (sådan er Rudy lavet)
1. **Silhuet først.** Tegn hele figuren i én mellemfarve. Hovedet er stort (ca. halvdelen af højden): det er det, der gør dem søde og "idiot-agtige". Kig på den lille udgave: kan man se, hvad det er, bare ud fra formen? Så er silhuetten god.
2. **Kant.** Tegn en kant hele vejen rundt i en **mørk udgave af farven indenfor** (mørkerød om en rød jakke, mørkebrun om hår). Aldrig helt sort: det er vores stil.
3. **Flade farver.** Fyld huen, ansigt, jakke, bukser og støvler med hver sin farve fra paletten. Højst 3-4 farver pr. ting.
4. **Lys og skygge.** Lyset kommer **oppe fra venstre**. Hver flade får én lysere tone (oppe til venstre) og én mørkere (nede til højre). Ikke flere - flade felter, ingen bløde overgange.
5. **Ansigt.** Øjne er **1 pixel bred og 2 høj** med en hvid pixel ved siden af. En lyserød kind-pixel på hver side. Munden er 1-2 pixels.
6. **Detaljer, der fortæller hvem det er.** Én eller to ting: et skæg, en hat, briller, en rygsæk. Hellere én tydelig ting end mange små.
7. **Fødderne står på bunden** (række 22-23). Hele figuren skal stå på den nederste linje.

## Gode regler for pixel art i spil
- **Læsbar i lille størrelse.** Zoom ud til 1x ofte. Figuren skal kunne kendes på en bane fuld af sne og sten.
- **Ingen "trappetrin" der hakker.** En skrå linje skal have jævne trin (1-1-1 eller 2-2-2), ikke 1-3-1.
- **Ingen enlige pixels**, der står alene uden grund - de ligner støj.
- **Få farver.** Brug paletten. Det er det, der gør, at alt passer sammen.
- **Kontrast til baggrunden.** Spilleren skal skille sig ud fra himmel og klippe (stærke farver på jakken).
- **Hele pixels.** Gem altid i 1x. Spillet forstørrer selv 2x.

## Animation (når den første tegning er færdig)
Spillet bruger 6 billeder pr. figur, alle 20×24:

| Navn | Hvad |
|---|---|
| `idle` | står stille (den du lige har tegnet) |
| `blink` | som idle, med lukkede øjne (en vandret streg) |
| `step_a` | går: hele kroppen 1 pixel ned, benene fra hinanden |
| `step_b` | går: det ene ben løftet 1 pixel |
| `jump` | hopper: armene op, benene trukket 1 pixel op |
| `fall` | falder: benene spredt, øjnene store |

Tip: kopiér `idle` og ret kun de få pixels, der skal flytte sig. Start med `idle` - jeg kan hjælpe med de andre.

## Sådan får Claude tegningen
1. Eksportér som **PNG i 1x** (20 × 24), gennemsigtig baggrund.
2. Navngiv den: `<navn>_idle.png`, fx `gary_idle.png`.
3. AirDrop den til Mac'en eller læg den i iCloud Drive, og fortæl Claude, hvor den ligger, og hvem det er.
4. Claude lægger den i `assets/characters/<navn>/`, sætter den i spillet og viser et skærmbillede.

Kit'et laves igen med `python3 art/kit.py`.
