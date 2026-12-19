# Josefine – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Bastian kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
Navigation er bygget (branch `menu`): hovedmenu, levels, settings, controls, pause og sejrsskærm. Næste: vælge art style.

## Mit ansvar
- **Bjerget/banen:** afsatser og klipper at klatre på (`src/level.cpp` / `src/level.h`)
- **Kameraet:** følger spillerne op ad bjerget
- **Mål og checkpoints:** toppen, flag undervejs og hvad der sker, når man falder

## Filer jeg arbejder i
- `src/level.cpp`, `src/level.h`, `src/mountain.cpp`, `src/mountain.h`, `levels/level1.txt`, `tests/`
- `src/main.cpp`: kun små ændringer for at koble bjerget og kameraet på. Aftales med Bastian først.

## Beslutninger
- **Grafik:** simple farvede former nu, pixel art senere. Bjerget bygges i et gitter af tiles, så former kan skiftes ud med pixel art uden at bygge om.
- **Bane i tekstfil:** `levels/level1.txt`, `#` = klippe, `.` = luft, `S` start, `C` checkpoint, `G` mål. Rettes uden at bygge spillet om (`L` genindlæser).
- **Ingen usynlige vægge:** uden for banen og i kløfterne er der afgrund.
- **Spillets sprog:** al tekst i spillet er på engelsk.
- **Navigation:** Main menu (Levels, Settings, Controls, Quit game) → Levels → spil. `Esc`/`P` pauser (Resume, Restart from checkpoint, Restart level, Controls, Level select, Main menu). Esc lukker ikke længere spillet. Ved målet: Next level / Play again / Level select. Al kode i `src/app.*`; `main.cpp` åbner kun vinduet.
- **Settings:** Show timer og Show controls in game (On/Off). Gemmes ikke endnu, når spillet lukkes.
- **Banemenu:** spillet starter i en menu, der viser alle `.txt`-filer i `levels/`. `levelN.txt` vises som **Level N** (sorteret efter nummer), alle andre filer som **Test level: navn** nederst. `M` i spillet går tilbage til menuen. Musen virker også: klik på en bane for at spille.
- **Retning:** bjerget går mod højre og opad. Kameraet følger med begge veje.
- **Fald:** falder man inde i banen, lander man bare, hvor man lander, og fortsætter. Kun hvis man falder ud af banen (ned i en kløft eller ud over kanten, 8 felter under bunden), starter man fra sidste checkpoint.
- **Design:** `docs/superpowers/specs/2026-12-19-bjerg-og-kamera-design.md`
- **Klatring:** lidt af det hele. Man kravler op ad klippevægge, men der er også platforme at hoppe på (aftalt med Bastian). Kravlemekanikken hører til spillerne, altså Bastians del.

## Idéer (ikke besluttet)
- **Art style:** pixel art. Proportioner med stort hoved og lille krop (inspo-billede 2), bløde farver uden sorte kanter (inspo 1), enkle bjerg-tiles med top/klippe/kanter (inspo 4, men meget enklere). Sprite-størrelse er ikke besluttet (20×20 ×2 eller 16×16 ×3).
- **Karaktervalg:** man vælger mellem flere karakterer, som hver har en egenskab.
- **To af karaktererne er baseret på Josefine og Bastian.**

## Næste skridt
- [ ] Spille `levels/level1.txt` igennem og rette svære/umulige hop
- [ ] Aftale med Bastian, at bjerget kobles på `main.cpp`, som det er gjort på `bjerg` (se "Til Bastian")
- [ ] Merge `bjerg` ind i `dev`, når Bastian er med på det
- [ ] Lave ruter, hvor man skal kravle, når Bastians kravling er klar

## Til Bastian
- Bjerget skal kobles på `main.cpp` nogle få steder. Se listen under "Sammenkobling med Bastians kode" i designet. Er du ok med den?
- Kæden er en lige linje, der går igennem klippehjørner. Skal den rigtigt bøje om klipperne, når én hænger ud over en kant? Det er din del.
- Bjerget giver dig `wallLeft`/`wallRight` for hver spiller, som du kan bruge til kravling.

## Log
### 2026-12-19
- Fald: ikke længere tilbage til checkpoint efter 8 felters fald. Kun når man falder ud af bunden af banen (`FALL_OUT_DEPTH`).
- Navigation (`src/app.*`): hovedmenu, Settings, Controls-skærm med alle taster, pause-menu, sejrsskærm med Next level. Musepilen er mindre og skjult under spillet. 79 tests.
- Pixel-art-musepil (`src/cursor.*`): den almindelige musepil er skjult, og en lille pil tegnes i stedet, i både menu og spil. Formen er et tegngitter i `cursor.cpp` og kan rettes direkte der. 59 tests.
- Al tekst i spillet er nu på engelsk (menu, "You made it!", advarsler i terminalen). Dokumenterne er stadig på dansk.
- Mus i banemenuen: peg for at markere, klik for at spille, scrollhjul for at flytte. Listen ruller kun, når markeringen ellers ville forsvinde. 56 tests.
- Banemenu (`src/menu.*`): vælg bane med ↑/↓ eller W/S og Enter, `M` tilbage til menuen. Nye filer i `levels/` dukker selv op. Omdøbte `bjerg1.txt` → `level1.txt`. 50 tests.
- Spillet finder nu banen, også når det åbnes ved at dobbeltklikke i Finder (leder ved siden af programfilen). 43 tests.
- Ny `levels/level1.txt`: 144×40 felter, starter nede til venstre, mål oppe til højre, med kløfter ned i afgrunden, 2 checkpoints og Bastians Kaboomer. Hovedruten kræver kun hop.
- Fjernede de usynlige vægge: uden for banen er der luft (`IsSolidTile`). Det gælder også kæden og Kaboomeren. 42 tests.
- Byggede bjerget på branch `bjerg`: bane fra `levels/level1.txt`, kollision, kamera der følger med op, checkpoints (flag), store fald sender tilbage, mål på toppen med tid. `L` genindlæser banen.
- Rettet efter review: at hænge i kæden under en lavere partner tæller ikke længere som stort fald; mellemrum i enden af banelinjer gør ikke banen bredere (30 tests).
- Koblede bjerget på `src/main.cpp` (kollision, kæden over klippen, reset, kamera, tegning). Tilføjede `make test` (28 tests).
- Besluttede: simple former først, bjerget i et tile-gitter (klar til pixel art senere).
- Testede Bastians prototype på min Mac: bygger og kører med `make run`.
- Lavede de her dokumentationsfiler.
