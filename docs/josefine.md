# Josefine – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Bastian kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
Første version af bjerget er bygget på branch `bjerg` og klar til at blive prøvet. Næste: spille det igennem og rette banen.

## Mit ansvar
- **Bjerget/banen:** afsatser og klipper at klatre på (`src/level.cpp` / `src/level.h`)
- **Kameraet:** følger spillerne op ad bjerget
- **Mål og checkpoints:** toppen, flag undervejs og hvad der sker, når man falder

## Filer jeg arbejder i
- `src/level.cpp`, `src/level.h`, `src/mountain.cpp`, `src/mountain.h`, `levels/bjerg1.txt`, `tests/`
- `src/main.cpp`: kun små ændringer for at koble bjerget og kameraet på. Aftales med Bastian først.

## Beslutninger
- **Grafik:** simple farvede former nu, pixel art senere. Bjerget bygges i et gitter af tiles, så former kan skiftes ud med pixel art uden at bygge om.
- **Bane i tekstfil:** `levels/bjerg1.txt`, `#` = klippe, `.` = luft, `S` start, `C` checkpoint, `G` mål. Rettes uden at bygge spillet om (`L` genindlæser).
- **Fald:** små fald koster bare højde. Store fald (over 8 felter) sender begge tilbage til sidste checkpoint.
- **Design:** `docs/superpowers/specs/2026-12-19-bjerg-og-kamera-design.md`
- **Klatring:** lidt af det hele. Man kravler op ad klippevægge, men der er også platforme at hoppe på (aftalt med Bastian). Kravlemekanikken hører til spillerne, altså Bastians del.

## Næste skridt
- [ ] Spille `levels/bjerg1.txt` igennem og rette svære/umulige hop
- [ ] Aftale med Bastian, at bjerget kobles på `main.cpp`, som det er gjort på `bjerg` (se "Til Bastian")
- [ ] Merge `bjerg` ind i `dev`, når Bastian er med på det
- [ ] Lave ruter, hvor man skal kravle, når Bastians kravling er klar

## Til Bastian
- Bjerget skal kobles på `main.cpp` nogle få steder. Se listen under "Sammenkobling med Bastians kode" i designet. Er du ok med den?
- Kæden er en lige linje, der går igennem klippehjørner. Skal den rigtigt bøje om klipperne, når én hænger ud over en kant? Det er din del.
- Bjerget giver dig `wallLeft`/`wallRight` for hver spiller, som du kan bruge til kravling.

## Log
### 2026-12-19
- Byggede bjerget på branch `bjerg`: bane fra `levels/bjerg1.txt`, kollision, kamera der følger med op, checkpoints (flag), store fald sender tilbage, mål på toppen med tid. `L` genindlæser banen.
- Rettet efter review: at hænge i kæden under en lavere partner tæller ikke længere som stort fald; mellemrum i enden af banelinjer gør ikke banen bredere (30 tests).
- Koblede bjerget på `src/main.cpp` (kollision, kæden over klippen, reset, kamera, tegning). Tilføjede `make test` (28 tests).
- Besluttede: simple former først, bjerget i et tile-gitter (klar til pixel art senere).
- Testede Bastians prototype på min Mac: bygger og kører med `make run`.
- Lavede de her dokumentationsfiler.
