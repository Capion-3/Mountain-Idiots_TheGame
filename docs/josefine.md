# Josefine – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Bastian kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
Planlægger bjerget og kameraet. Der er ikke skrevet kode endnu.

## Mit ansvar
- **Bjerget/banen:** afsatser og klipper at klatre på (`src/level.cpp` / `src/level.h`)
- **Kameraet:** følger spillerne op ad bjerget
- **Mål og checkpoints:** toppen, flag undervejs og hvad der sker, når man falder

## Filer jeg arbejder i
- `src/level.cpp`, `src/level.h` (nye)
- `src/main.cpp`: kun små ændringer for at koble bjerget og kameraet på. Aftales med Bastian først.

## Beslutninger
- **Grafik:** simple farvede former nu, pixel art senere. Bjerget bygges i et gitter af tiles, så former kan skiftes ud med pixel art uden at bygge om.
- **Bane i tekstfil:** `levels/bjerg1.txt`, `#` = klippe, `.` = luft, `S` start, `C` checkpoint, `G` mål. Rettes uden at bygge spillet om (`L` genindlæser).
- **Fald:** små fald koster bare højde. Store fald (over 8 felter) sender begge tilbage til sidste checkpoint.
- **Design:** `docs/superpowers/specs/2026-12-19-bjerg-og-kamera-design.md`
- **Klatring:** lidt af det hele. Man kravler op ad klippevægge, men der er også platforme at hoppe på (aftalt med Bastian). Kravlemekanikken hører til spillerne, altså Bastians del.

## Næste skridt
- [ ] Aftale med Bastian, hvordan spillerne støder ind i bjerget (`CollideWithWorld`)
- [ ] Første bane: en liste af rektangler
- [ ] Kamera, der følger midtpunktet mellem spillerne

## Til Bastian
- Bjerget skal kobles på `main.cpp` nogle få steder. Se listen under "Sammenkobling med Bastians kode" i designet. Er du ok med den?
- Kæden er en lige linje, der går igennem klippehjørner. Skal den rigtigt bøje om klipperne, når én hænger ud over en kant? Det er din del.
- Bjerget giver dig `wallLeft`/`wallRight` for hver spiller, som du kan bruge til kravling.

## Log
### 2026-12-19
- Besluttede: simple former først, bjerget i et tile-gitter (klar til pixel art senere).
- Testede Bastians prototype på min Mac: bygger og kører med `make run`.
- Lavede de her dokumentationsfiler.
