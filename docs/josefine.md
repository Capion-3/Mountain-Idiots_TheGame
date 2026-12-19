# Josefine – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Bastian kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
Art style: første prøve på pixel art ligger i `art/` (4 karakterer med personlighed, Kaboomer, kålplante, jump pad, bjerg-tiles). Venter på, at vi to siger ja/nej til retningen. Navigation og fald-ændring ligger klar på branch `menu`, men er ikke merget ind i `main`.

## Mit ansvar
- **Bjerget/banen:** baner i tekstfiler, kollision med klippen (`src/level.*`)
- **Kameraet, checkpoints, mål, tid og fald** (`src/mountain.*`)
- **Navigation:** hovedmenu, banevalg, settings, controls, pause og sejrsskærm (`src/app.*`, `src/menu.*`)
- **Musepil** i pixel art (`src/cursor.*`)
- **Grafik / art style** (`art/`)

## Filer jeg arbejder i
- `src/level.*`, `src/mountain.*`, `src/app.*`, `src/menu.*`, `src/cursor.*`
- `levels/`, `tests/` (undtagen `physics_test.cpp`), `art/`
- Små ændringer i Bastians filer, kun hvor det var nødvendigt: `src/main.cpp` (åbner nu kun vinduet og kører `App`), `src/game.*` (flaget `showControls` og "Esc pause / M levels" i styringsteksten)

## Beslutninger
- **Spillets sprog:** al tekst i spillet er på engelsk. Dokumenterne er på dansk.
- **Banefiler:** `levels/levelN.txt` vises som **Level N** i menuen (sorteret efter nummer). Alle andre `.txt`-filer i `levels/` er testbaner og vises som **Test level: navn**. Nye filer dukker selv op.
- **Banetegn:** `#` klippe, `.` luft, `S` start, `C` checkpoint, `G` mål (+ Bastians `K` Kaboomer, `P` kålplante, `J` jump pad). `L` genindlæser banen, mens man spiller.
- **Retning:** bjergene går mod højre og opad. Kameraet følger med begge veje.
- **Ingen usynlige vægge:** uden for banen og i kløfterne er der afgrund.
- **Fald:** falder man inde i banen, lander man bare, hvor man lander, og fortsætter. Kun hvis man falder ud af banen (ned i en kløft eller ud over kanten, 8 felter under bunden), starter man fra sidste checkpoint.
- **Navigation:** Main menu (Levels, Settings, Controls, Quit game) → Levels → spil. `Esc`/`P` pauser (Resume, Restart from checkpoint, Restart level, Controls, Level select, Main menu). Esc lukker ikke spillet. Ved målet: Next level / Play again / Level select. `M` går direkte til banevalget. Mus og tastatur virker i alle menuer.
- **Settings:** Show timer og Show controls in game (On/Off). Gemmes ikke, når spillet lukkes (endnu).
- **Musepil:** pixel art, vises kun i menuerne, skjult under spillet.
- **Klatring:** man kravler op ad klippevægge, men der er også platforme at hoppe på. Kravlingen er Bastians del.
- **Grafikstørrelse:** felter og spillere er 40×40 på skærmen. Pixel art tegnes i 20×20 (figurer 20×24, så hovedet stikker op) og vises 2×.

## Idéer (ikke besluttet)
- **Art style:** pixel art med store hoveder og små kroppe (inspo 2), bløde farver og farvede kanter i stedet for sorte (inspo 1), enkle bjerg-tiles (inspo 4, men meget enklere). Første prøve: `art/preview/` — se især `cast_6x.png`, `props_6x.png` og `scene_2x.png`. Alt tegnes som tegngitre i `art/pixelart.py` (`python3 art/pixelart.py art/preview` laver PNG'erne igen).
- **Karaktervalg:** man vælger karakter før banen, og hver har en egenskab med en bagside:
  - **Anchor** (stor, rolig, kæmpeskæg, søvnige øjne): tung, grebet holder altid, hopper lavt og går langsomt.
  - **Hopper** (lille, hyper, rodet hår, svedbånd, tungen ude): hopper meget højt, men er så let, at den bliver revet med.
  - **Swinger** (show-off, briller i panden, flagrende halstørklæde, stort grin): kan svinge partneren over brede kløfter, men grebet glider.
  - **Yanker** (sur, unibryn, overskæg, hjelm med lygte, reb over skulderen): kan rykke i kæden og kaste partneren op mod sig, også ud over kanter ved et uheld.
  - Andre idéer: Sprinter, Gecko (griber i lofter), Double Jumper, Boomer (tåler Kaboomeren).
- **To af karaktererne er baseret på Josefine og Bastian** (kræver en beskrivelse af hår, briller, tøj og farver).
- **Karaktervalgs-skærm:** mellem Levels og banen; spiller 1 vælger med A/D, spiller 2 med ←/→, banen starter, når begge er klar. Skærmen er min del, egenskaberne er Bastians.

## Næste skridt
- [ ] Sige ja/nej til art style-prøven og rette det, der ikke rammer
- [ ] Merge `menu` ind i `main` (se "Til Bastian" om konflikter)
- [ ] Sætte Bastians `P` (kålplanter) og `J` (jump pads) ind i `levels/level1.txt`
- [ ] Spille `levels/level1.txt` igennem og rette hop og kløfter
- [ ] Gemme settings, når spillet lukkes
- [ ] Karaktervalgs-skærm (når vi har besluttet karaktererne)
- [ ] Ruter, hvor man skal kravle, når Bastians kravling er klar

## Til Bastian
- **Mine branches er ikke i `main` endnu:** `bjerg-hoejre` (ingen usynlige vægge, ny bane mod højre) og `menu` (bygger videre på `bjerg-hoejre`: menuer, pause, fald-ændring, musepil). `menu` indeholder det hele, så det er den, der skal merges.
- **Forventede konflikter:**
  - `levels/bjerg1.txt` er omdøbt til `levels/level1.txt` og er en helt ny, bredere bane. Dine `K`/`P`/`J` skal sættes ind i den nye bane.
  - `src/main.cpp` åbner nu kun vinduet og kører `App` (`src/app.*`), som styrer menuer og kalder `InitGame`/`UpdateGame`/`DrawGame`.
  - `src/game.*`: nyt flag `showControls` og ny styringstekst.
- **Fald er ændret:** man bliver kun sendt tilbage, når man falder ud af bunden af banen (`FALL_OUT_DEPTH` i `mountain.h`). "Greb tæller som at stå" bruges derfor ikke længere til fald, men det skader ikke.
- **Esc pauser nu** i stedet for at lukke vinduet (`SetExitKey(KEY_NULL)` i `main.cpp`).
- **Grafik:** se `art/preview/props_6x.png` — jeg har tegnet Kaboomeren, som du har beskrevet den (firkant på to ben, ét øje, surt øjenbryn), kålplanten og en 3-felts jump pad. Sig til, hvis noget ikke passer til, hvordan de opfører sig.

## Log
### 2026-12-19
- Art style-prøve (`art/`): 4 karakterer med personlighed (Anchor, Hopper, Swinger, Yanker), to generiske idioter (rød/blå) med stå/gå/hop, Kaboomer rolig/sur, kålplante, jump pad, flag og 8 bjerg-tiles (sne, kanter, klippe i 3 varianter) og en testscene med bjerge i baggrunden.
- Fald: ikke længere tilbage til checkpoint efter 8 felters fald. Kun når man falder ud af bunden af banen (`FALL_OUT_DEPTH`). 78 tests.
- Navigation (`src/app.*`): hovedmenu, Settings, Controls-skærm med alle taster, pause-menu, sejrsskærm med Next level. Musepilen er mindre og skjult under spillet. 79 tests.
- Pixel-art-musepil (`src/cursor.*`). Formen er et tegngitter i `cursor.cpp`.
- Al tekst i spillet er nu på engelsk.
- Mus i banemenuen: peg for at markere, klik for at spille, scrollhjul for at flytte.
- Banemenu (`src/menu.*`): nye filer i `levels/` dukker selv op. Omdøbte `bjerg1.txt` → `level1.txt`.
- Spillet finder banen, også når det åbnes ved at dobbeltklikke i Finder.
- Ny `levels/level1.txt`: 144×40 felter, starter nede til venstre, mål oppe til højre, kløfter ned i afgrunden, 2 checkpoints.
- Fjernede de usynlige vægge: uden for banen er der luft (`IsSolidTile`). Gælder også kæden og Kaboomeren.
- Byggede bjerget på branch `bjerg`: bane fra tekstfil, kollision, kamera, checkpoints, mål med tid. Rettet efter review. Merget ind i `dev` af Bastian.
- Testede Bastians prototype og lavede de her dokumentationsfiler.
