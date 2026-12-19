# Design: Bjerget og kameraet (Josefines del)

Dato: 2026-12-19 · Ejer: Josefine · Spillerne og kæden ejes af Bastian (`docs/bastian.md`)

## Hvad og hvorfor
Mountain Idiots er et lokalt co-op-spil for to spillere på samme computer. Spillerne er bundet sammen med en kæde og skal klatre op ad et bjerg. Bastians prototype (branch `dev`, `src/main.cpp`) har to spillere og en kæde, men verden er bare et fladt gulv på én skærm. Denne del giver spillet noget at klatre på og et kamera, der følger med op.

Spillet skal være hurtigt at lave. Det sjove er kæden: den ene klamrer sig fast, mens den anden dingler nedenunder.

## Mål
- Et bjerg, der læses fra en tekstfil, så banen kan rettes uden at bygge spillet om.
- Spillerne kan stå på klippe og kan ikke gå igennem den.
- Bjerget kan fortælle Bastians kode, om der er klippe lige ved siden af en spiller, så han kan bygge kravling.
- Et kamera, der følger spillerne op ad bjerget.
- Checkpoints og et mål på toppen med en tid.

## Ikke-mål (nu)
- Pixel art. Der bruges simple farvede former, men alt er lagt i et gitter, så felterne senere kan tegnes som tiles.
- Flere baner, menuer, lyd, en baneeditor.
- Kravlemekanikken selv. Den er Bastians.

## Anti-mål (ville være et nederlag, selv om det virker)
- At det tager lang tid at lave, eller at banen er besværlig at rette.
- At Josefine og Bastian retter i de samme linjer kode, så de får merge-konflikter.

## Begrænsninger
- C++17 og raylib 5.5 (submodule i `vendor/raylib`), bygges med `make run` fra repo-roden. Begge kører Mac.
- Fysikken kører i faste skridt (`DT = 1/120`) med `UpdatePlayer` → kæde-constraint → kollision, 4 iterationer pr. skridt (`src/main.cpp`).
- Spillerne er firkanter på 40×40 pixels (`SIZE`), og `pos` er midtpunktet.
- `Makefile` compiler alle `src/*.cpp`, så nye filer kommer automatisk med.

## Tilgange
**Hvor banen gemmes:**
1. Skrevet direkte i koden: simplest, men spillet skal bygges om ved hver ændring.
2. **Tekstfil, der læses ved start (valgt af Josefine).** Banen rettes i en teksteditor, og spillet genstartes uden at bygge om. Lidt mere kode.
3. En baneeditor som Tiled: for meget til et hurtigt spil.

**Hvordan bjerget er bygget:**
1. Frit placerede rektangler: fleksibelt, men svært at skifte til pixel art senere.
2. **Et gitter af felter (valgt af Josefine).** Passer til pixel art senere og er nemt at skrive som tekst.

## Hvordan det bygges

### Filer
- `src/level.h`, `src/level.cpp`: nye, Josefines.
- `levels/bjerg1.txt`: den første bane.
- `src/main.cpp`: kun de små ændringer, der skal til for at koble bjerget på (se "Sammenkobling med Bastians kode").
- Arbejdet laves på en ny branch `bjerg`, lavet ud fra `dev`.

### Baneformatet
Hvert tegn er ét felt på 40×40 pixels. Linje 1 er toppen af bjerget.

| Tegn | Betyder |
|------|---------|
| `#` | Klippe: fast, man kan stå på den og kravle på den |
| `.` | Luft |
| `S` | Start: spillerne begynder her (luft) |
| `C` | Checkpoint (luft, vises som et flag) |
| `G` | Mål (luft, vises som et flag på toppen) |

- Linjer må være forskellig længde. Manglende felter er luft. Banens bredde er den længste linje.
- Ukendte tegn behandles som luft.
- Linjer, der starter med `;`, er kommentarer og springes over.
- Der skal være præcis ét `S`. Mangler det, eller kan filen ikke åbnes, skriver spillet en tydelig fejl i terminalen og bruger en lille indbygget nødbane, så det ikke crasher.
- Banens kanter til venstre, højre og i bunden opfører sig som klippe, så man ikke falder ud af verden. Over toppen er der luft.
- Den første bane er 32 felter bred (1280 px = skærmens bredde), så kameraet kun skal bevæge sig op og ned. Højden er omkring 60–100 felter.

### Bjergets kode (`level.h`)
```cpp
constexpr float TILE = 40.0f;

struct Level {
    int width = 0, height = 0;        // i felter
    std::vector<char> tiles;          // width*height, '#' eller '.'
    Vector2 start;                    // midtpunkt af S-feltet, i pixels
    std::vector<Vector2> checkpoints; // midtpunkter af C-felter
    Rectangle goal;                   // G-feltet i pixels
};

bool LoadLevel(Level& level, const char* path);   // false = fejl (nødbane bruges)
bool IsSolidTile(const Level& level, int col, int row);  // uden for banen: true i siderne/bunden, false over toppen
bool IsSolidAt(const Level& level, Vector2 point);       // i pixels

struct Contact { bool grounded, wallLeft, wallRight, ceiling; };
// Skubber en firkant (midtpunkt + størrelse) ud af klippen og nulstiller hastigheden ind mod klippen.
Contact CollideBox(const Level& level, Vector2& pos, Vector2& vel, Vector2 size);

void DrawLevel(const Level& level, const Camera2D& cam);  // tegner kun synlige felter
```
- `CollideBox` skubber ud langs den akse, hvor overlappet er mindst, felt for felt. Den rapporterer kontakt på hver side. "Rører væggen" betyder, at der er klippe inden for 1 pixel ved siden af firkanten, så Bastian kan bruge `wallLeft`/`wallRight` til kravling, selv når spilleren ikke trykker ind i væggen.
- Tegning: klippe er gråbrun. Klippefelter med luft ovenover får en hvid stribe sne på toppen, ligesom gulvet i prototypen. Checkpoints er flag, der skifter farve, når de er nået.

### Kameraet
- raylib `Camera2D`. Målet er midtpunktet mellem de to spillere.
- Kameraet glider blødt efter målet (det lukker fx 5 × dt af afstanden pr. frame), så det ikke rykker.
- Lodret holdes det inden for banen: aldrig under bunden og aldrig over toppen. Vandret står det stille, når banen er skærmbred.
- Spillerne lægges en smule under midten af skærmen, så man ser mere af det, der er over én end under.

### Checkpoints, mål og tid
- Rører en af spillerne et checkpoint, bliver det det aktive startpunkt.
- **Fald (besluttet af Josefine, A + B):** et lille fald koster bare højde. Man lander på en lavere afsats og klatrer op igen. Et **stort fald** sender begge spillere automatisk tilbage til det aktive checkpoint (eller `S`).
  - *(Claudes valg)* Et fald er "stort", når en spiller er faldet mere end `BIG_FALL = 8` felter (320 px) under det sted, hvor vedkommende sidst stod på klippe (`grounded`). Det tjekkes, mens spilleren falder, så man ikke skal vente på landingen. Hvis den ene spiller hænger i kæden under den anden, er det ikke et stort fald, fordi kæden holder vedkommende tæt på. Grænsen er en konstant, der kan justeres ved at spille.
  - Det kræver, at `UpdateMountain` får at vide, om hver spiller står på klippe. Den får `grounded` for begge spillere med i kaldet.
- `R` sætter begge spillere tilbage til det aktive checkpoint (eller `S`) med kæden rettet ud.
- Når begge spillere rører målet, vises "I klarede det!" og tiden. `R` starter derefter forfra fra `S`.
- Tiden står i et hjørne, mens man spiller. *(Claudes valg)* Tiden kører videre, når man trykker `R` for at gå tilbage til et checkpoint. Ellers kunne man snyde ved at trykke R. Den nulstilles kun ved en ny runde (efter sejr) og ved `L`, som er et værktøj til at rette banen.
- `L` genindlæser banefilen, mens spillet kører, så man kan rette i banen og se resultatet med det samme. Spillerne sættes til start.

### Sammenkobling med Bastians kode (`src/main.cpp`)
*(Claudes valg)* Al bjergets tilstand (kamera, aktivt checkpoint, tid, "I klarede det!", tasterne `R` og `L`) samles i Josefines filer i en `Mountain`-struktur, så `main.cpp` kun får nogle få kald:
```cpp
struct Mountain { Level level; Camera2D cam; int activeCheckpoint; float time; bool won; };
void InitMountain(Mountain& m, const char* path);
// Opdaterer kamera, checkpoints, mål, tid og fald. Returnerer true, hvis spillerne skal sættes til start/checkpoint (R, L, stort fald eller efter sejr).
bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime);
Vector2 RespawnPoint(const Mountain& m);   // aktivt checkpoint eller S
void DrawMountainWorld(const Mountain& m); // felter + flag, kaldes inde i BeginMode2D
void DrawMountainHud(const Mountain& m);   // tid og "I klarede det!", kaldes udenfor
```
Det her er stederne i `main.cpp`, der skal ændres. **Listen skal aftales med Bastian, før det merges.**
0. `main()` kalder `InitMountain` ved start, `UpdateMountain` én gang pr. frame (i stedet for den nuværende `R`-håndtering) og de to tegnefunktioner.
1. `CollideWithWorld(p)` erstattes af `CollideBox(level, p.pos, p.vel, {SIZE, SIZE})`, og `p.grounded` sættes ud fra resultatet. Resultatet (`Contact`) gemmes på spilleren, så hans kravlekode kan bruge `wallLeft`/`wallRight`.
2. Kædens tegnede led holdes i dag over gulvet med `GROUND_Y` (`UpdateChain`). Det skiftes til at skubbe leddene ud af klippe med `IsSolidAt`. Ellers hænger kæden igennem bjerget. *(Claudes valg)* Kun det tegnede bliver ændret. Selve kæden forbliver en lige linje, der går igennem klippehjørner. Når én hænger ud over en kant, kan den tegnede kæde se stram ud eller ryste lidt. Om kæden rigtigt skal bøje om klippehjørner, er en beslutning om kædemekanikken og dermed Bastians. Det er noteret som et spørgsmål til ham.
3. `ResetGame` bruger `level.start` / aktivt checkpoint i stedet for den faste position på gulvet.
4. Tegning sker inde i `BeginMode2D(camera)` … `EndMode2D()`. Teksten (tid, styring) tegnes udenfor.
5. `GROUND_Y` og skærmkant-kollisionen bruges ikke længere.

## Overladt til den, der bygger
- Præcis farvepalet, kameraets blødhed og hvor langt under midten spillerne ligger. Det justeres ved at spille.
- Hvordan den første bane ser ud, så længe den har både vægge at kravle på og platforme at hoppe mellem, et par checkpoints og et mål.
- Nødbanens udseende.
