# Bjerget og kameraet – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Et bjerg læst fra en tekstfil, som spillerne kolliderer med, et kamera der følger dem op, checkpoints, store fald, mål og tid.

**Architecture:** Alt bjerg-logik ligger i `src/level.{h,cpp}` (felter, indlæsning, kollision) og `src/mountain.{h,cpp}` (kamera, checkpoints, fald, mål, tid, tegning). Ren logik er adskilt fra raylib-input og -tegning, så den kan testes med et lille test-program (`make test`). `src/main.cpp` (Bastians) får kun de få kald, designet lister.

**Tech Stack:** C++17, raylib 5.5 (submodule `vendor/raylib`), Make, clang på macOS.

**Spec:** `docs/superpowers/specs/2026-12-19-bjerg-og-kamera-design.md`

## Global Constraints
- C++17, bygges med `make` / `make run` fra repo-roden. Alle `src/*.cpp` kommer automatisk med i spillet.
- Felter er `TILE = 40.0f` pixels. Spillere er `SIZE = 40` (midtpunkt i `pos`).
- Fysik i faste skridt `DT = 1/120` (Bastians loop, ændres ikke).
- Banefil: `levels/bjerg1.txt`, tegn `#` klippe, `.` luft, `S` start, `C` checkpoint, `G` mål, `;` = kommentarlinje, ukendt = luft, korte linjer fyldes med luft.
- Uden for banen: siderne og bunden er klippe, over toppen er luft.
- `BIG_FALL = 8` felter (320 px) under sidste sted, man stod.
- Taster: `R` = tilbage til aktivt checkpoint (tiden kører videre). `L` = genindlæs bane (tiden nulstilles). Efter sejr starter `R` en ny runde fra `S` (tiden nulstilles).
- Arbejd på branch `bjerg`, lavet fra `dev`. Ret kun `src/main.cpp` og `Makefile` de steder, opgaverne siger.

## Review Focus
1. **Banefil mangler eller er tom/uden `S`:** spillet må ikke crashe. Det skriver en fejl i terminalen og bruger nødbanen. Testes i Task 1.
2. **Spiller ved banens kant eller under bunden:** må ikke falde ud af verden. Siderne og bunden er faste. Testes i Task 1 og 2.
3. **Spiller hurtigt på vej ind i et hjørne (to akser overlapper):** må ikke blive skubbet igennem klippen eller sidde fast i den. Testes i Task 2.
4. **`L` trykkes, mens banen er ændret til en anden størrelse:** kameraet og checkpoints må ikke pege på noget, der ikke findes længere. `activeCheckpoint` nulstilles. Testes i Task 3.
5. **Den ene spiller hænger i kæden under en kant:** det må ikke tælle som et stort fald. Med kæden på 220 px kan det ikke nå 320 px, men grænsen må aldrig sættes under kædelængden. Testes i Task 3.

---

### Task 1: Banen – indlæsning og "er der klippe her?" + test-opsætning

**Files:**
- Create: `src/level.h`, `src/level.cpp`, `levels/bjerg1.txt`, `tests/test_main.cpp`, `tests/level_test.cpp`
- Modify: `Makefile` (tilføj target `test`), `.gitignore` (tilføj `mountainidiots_tests`)

**Interfaces:**
- Produces:
  - `constexpr float TILE = 40.0f;`
  - `struct Level { int width, height; std::vector<char> tiles; Vector2 start; std::vector<Vector2> checkpoints; Rectangle goal; bool hasGoal; };`
  - `bool ParseLevel(Level& level, const std::string& text);` false hvis der ikke er præcis ét `S`.
  - `bool LoadLevel(Level& level, const char* path);` læser filen og kalder `ParseLevel`. Ved fejl: skriver en fejl med `TraceLog(LOG_WARNING, ...)`, fylder `level` med nødbanen og returnerer false.
  - `bool IsSolidTile(const Level& level, int col, int row);`
  - `bool IsSolidAt(const Level& level, Vector2 point);`

- [ ] **Step 1:** Opret branch: `git switch -c bjerg dev`.
- [ ] **Step 2: Test-opsætning.** `tests/test_main.cpp` har en lille `CHECK(cond)`-makro, der tæller fejl og printer fil:linje, plus `main()`, som kører alle registrerede tests og returnerer 1 ved fejl. `Makefile` får `test:`, som bygger `tests/*.cpp` + alle `src/*.cpp` undtagen `src/main.cpp` mod `$(RAYLIB_LIB)` til `mountainidiots_tests` og kører det.
- [ ] **Step 3: Skriv de fejlende tests** i `tests/level_test.cpp`:
  - `parse_basic`: `"..G\n#.#\n#S#\n###"` → `width==3`, `height==4`, `IsSolidTile(l,0,1)`, `!IsSolidTile(l,1,1)`, `start == {1*40+20, 2*40+20}`, `hasGoal`, `goal.x == 80 && goal.y == 0`.
  - `parse_ragged_and_comments`: `"; kommentar\n#\n###S"` → `width==4`, `height==2`, `!IsSolidTile(l,3,0)` (fyldt med luft), `!IsSolidTile(l,3,1)` (S er luft).
  - `parse_unknown_is_air`: `"x#\nS#"` → `!IsSolidTile(l,0,0)`.
  - `parse_needs_one_start`: `"###"` → `ParseLevel` returnerer false. `"S.S"` → false.
  - `outside_bounds`: på `"..\nS."`: `IsSolidTile(l,-1,0)`, `IsSolidTile(l,2,0)`, `IsSolidTile(l,0,2)` (under bunden), `!IsSolidTile(l,0,-1)` (over toppen).
  - `solid_at_pixels`: på `".#\nS."`: `IsSolidAt(l,{60,10})`, `!IsSolidAt(l,{10,10})`.
  - `load_missing_file_uses_fallback`: `LoadLevel(l,"findes/ikke.txt")` returnerer false, `l.width > 0` og nødbanen har en `S`, så spillerne har et sted at stå.
  - `checkpoints_in_order`: `"C.\n.C\nS."` → `checkpoints.size()==2`.
- [ ] **Step 4:** Kør `make test`. Forventet: compile-fejl, fordi `level.h` ikke findes.
- [ ] **Step 5:** Implementér `src/level.h`/`src/level.cpp` efter Interfaces. Nødbanen er en lille indbygget streng (et gulv, et par afsatser, `S`, et `G`).
- [ ] **Step 6:** Kør `make test`. Forventet: alle tests PASS, exit 0.
- [ ] **Step 7:** Skriv `levels/bjerg1.txt`: 32 felter bred og ca. 70 høj. Den skal have vægge, man skal kravle op ad, platforme at hoppe mellem (mellemrum, der kræver at den ene trækker den anden), to-tre `C` og et `G` på toppen. Tilføj en test `real_level_parses`: `LoadLevel(l,"levels/bjerg1.txt")` returnerer true og `l.width==32`.
- [ ] **Step 8:** `make test` PASS. Commit: `git add src/level.h src/level.cpp levels tests Makefile .gitignore && git commit -m "Bjerg: indlæs bane fra tekstfil"`.

### Task 2: Kollision mellem spiller og bjerg

**Files:**
- Modify: `src/level.h`, `src/level.cpp`, `tests/level_test.cpp`

**Interfaces:**
- Consumes: `Level`, `IsSolidTile`, `TILE` (Task 1).
- Produces:
  - `struct Contact { bool grounded, wallLeft, wallRight, ceiling; };`
  - `Contact CollideBox(const Level& level, Vector2& pos, Vector2& vel, Vector2 size);`

- [ ] **Step 1: Skriv de fejlende tests** (bane `"....\n....\nS...\n####"`, boks 40×40):
  - `lands_on_floor`: pos `{60, 125}` (5 px ned i gulvet ved y=120), vel `{0,300}` → `pos.y == 100`, `vel.y == 0`, `grounded`.
  - `stops_at_wall`: bane `"..#\nS.#\n###"`, pos `{65,60}` (5 px ind i væggen ved x=80), vel `{200,0}` → `pos.x == 60`, `vel.x == 0`, `wallRight`, `!wallLeft`.
  - `touching_wall_without_pushing`: samme bane, pos `{59.5,60}`, vel `{0,0}` → `wallRight` (inden for 1 px), `pos.x == 59.5`.
  - `hits_ceiling`: bane `"###\nS..\n###"`, pos `{60,75}` (5 px op i loftet), vel `{0,-300}` → `pos.y == 80`, `vel.y == 0`, `ceiling`.
  - `corner_not_tunneling`: bane `"....\nS...\n.###"`, pos `{82,85}`, vel `{300,300}` (falder skråt ind i hjørnet af `#` ved (2,2)) → efter kaldet overlapper boksen ingen klippe (tjek de fire hjørner minus 0.01 med `IsSolidAt`) og `grounded`.
  - `edge_of_world`: bane `"S."`, pos `{10,20}`, vel `{-100,0}` → `pos.x == 20` (venstre kant er fast), `wallLeft`.
- [ ] **Step 2:** `make test`. Forventet: FAIL (`CollideBox` er ikke defineret).
- [ ] **Step 3:** Implementér `CollideBox`. Gå igennem de felter, boksen overlapper, og skub ud langs den akse, hvor overlappet er mindst. Gentag indtil intet overlap (højst 4 runder). Nulstil kun den hastighedskomponent, der peger ind i klippen. Tjek bagefter kontakt med 1 px margin på alle fire sider (`IsSolidAt` på punkter langs siden).
- [ ] **Step 4:** `make test` PASS. Commit: `git commit -am "Bjerg: kollision for spillere"`.

### Task 3: Mountain – kamera, checkpoints, fald, mål, tid

**Files:**
- Create: `src/mountain.h`, `src/mountain.cpp`, `tests/mountain_test.cpp`

**Interfaces:**
- Consumes: `Level`, `LoadLevel`, `ParseLevel`, `TILE` (Task 1).
- Produces:
  - `constexpr float BIG_FALL = 8 * TILE;`
  - `struct PlayerView { Vector2 pos; bool grounded; };`
  - `struct Mountain { Level level; std::string path; Camera2D cam; int activeCheckpoint; float time; bool won; float lastGroundY[2]; };` (`activeCheckpoint == -1` betyder `S`)
  - `void InitMountain(Mountain& m, const char* path, int screenW, int screenH);`
  - `bool StepMountain(Mountain& m, PlayerView p1, PlayerView p2, float frameTime, bool resetPressed, bool reloadPressed);` ren logik, true = spillerne skal sættes til `RespawnPoint`.
  - `bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime);` læser `IsKeyPressed(KEY_R)` / `KEY_L` og kalder `StepMountain`.
  - `Vector2 RespawnPoint(const Mountain& m);`

- [ ] **Step 1: Skriv de fejlende tests** (byg `Mountain` med `ParseLevel` direkte, ingen vindue):
  - `checkpoint_activates`: spiller 1 inde i `C`-feltet → `activeCheckpoint == 0`, og `RespawnPoint` er det felts midtpunkt.
  - `reset_keeps_time`: `time = 5`, `resetPressed` → returnerer true, `time >= 5`.
  - `big_fall_respawns`: begge står på y=1000 (grounded), så spiller 2 ved y=1000+321 og ikke grounded → returnerer true. Ved y=1000+319 → false.
  - `hanging_is_not_big_fall`: spiller 2 hænger 220 px under spiller 1, der står fast → false.
  - `win_needs_both`: kun spiller 1 i `G` → `!won`. Begge → `won`, og `time` står stille i næste skridt.
  - `reset_after_win_starts_over`: `won`, `resetPressed` → `!won`, `time == 0`, `activeCheckpoint == -1`.
  - `reload_resets_checkpoint`: `activeCheckpoint = 1`, `reloadPressed` (med `path` til en testfil med færre checkpoints, skrevet til `/tmp` i testen) → `activeCheckpoint == -1`, `time == 0`, returnerer true.
  - `camera_clamped`: spillerne helt i bunden → kameraet viser aldrig noget under banens bund. Helt i toppen → aldrig over `y = 0`.
- [ ] **Step 2:** `make test`. Forventet: FAIL.
- [ ] **Step 3:** Implementér. Kamera: `target` følger midtpunktet mellem spillerne med `t = 1 - exp(-5 * frameTime)`. `offset = {screenW/2, screenH*0.6}`, så spillerne ligger lidt under midten. Clamp `target.y`, så skærmen holdes inden for banens højde. `target.x` er banens midte, når den er højst skærmbred. `lastGroundY[i]` opdateres, når spiller i er grounded. Efter respawn sættes det til respawn-punktets y.
- [ ] **Step 4:** `make test` PASS. Commit: `git add src/mountain.* tests/mountain_test.cpp && git commit -m "Bjerg: kamera, checkpoints, fald, mål og tid"`.

### Task 4: Tegning og sammenkobling med `main.cpp`

**Files:**
- Modify: `src/level.h`/`.cpp` (`DrawLevel`), `src/mountain.h`/`.cpp` (`DrawMountainWorld`, `DrawMountainHud`), `src/main.cpp`
- Update: `docs/josefine.md`

**Interfaces:**
- Consumes: alt ovenfor.
- Produces: `void DrawMountainWorld(const Mountain& m);` (inde i `BeginMode2D`), `void DrawMountainHud(const Mountain& m, int screenW, int screenH);`

- [ ] **Step 1:** `DrawLevel` tegner kun felter inden for kameraets synlige område (`GetScreenToWorld2D` af skærmens hjørner). Klippe er `{110,100,90}` som Bastians gulv, med en 8 px stribe `{240,245,250}` på felter med luft ovenover. Flag: en pind og en trekant. Checkpoint er grå, eller grøn når den er aktiv. Målet er gult. HUD: tiden som `mm:ss.t` øverst til højre. Ved sejr står "I klarede det!", tiden og "R: spil igen" midt på skærmen.
- [ ] **Step 2:** Koble på i `src/main.cpp` præcis som designet beskriver under "Sammenkobling med Bastians kode":
  - `Player` får feltet `Contact contact;`.
  - `CollideWithWorld(p)` → `p.contact = CollideBox(mountain.level, p.pos, p.vel, {SIZE, SIZE}); p.grounded = p.contact.grounded;`.
  - `UpdateChain`: `GROUND_Y`-linjen erstattes af at skubbe led ud af klippe. Hvis `IsSolidAt(level, pt)`, så flyt punktet op til toppen af feltet.
  - `ResetGame` tager `Vector2 spawn` og placerer spillerne ±40 px vandret fra det.
  - Den gamle `R`-håndtering erstattes af `if (UpdateMountain(...)) ResetGame(..., RespawnPoint(mountain));` én gang pr. frame efter fysikken.
  - Tegning: `BeginMode2D(mountain.cam)`, `DrawMountainWorld`, kæde og spillere, `EndMode2D()`, `DrawMountainHud`, styringstekst. Gulvtegningen og `GROUND_Y` fjernes.
  - Styringsteksten får `L: genindlæs bane`.
- [ ] **Step 3:** `make test` PASS og `make` uden warnings fra `src/`.
- [ ] **Step 4: Manuel test** med `make run`: spillerne står på bunden af `bjerg1.txt`, kan hoppe op ad afsatser, kameraet følger med, checkpoint-flaget bliver grønt, R sender tilbage, et stort fald sender tilbage, og ret `bjerg1.txt` + `L` viser ændringen. Hvis der ikke er en skærm at teste på: start spillet i 4 sekunder og tjek, at der ikke er `WARNING`/`ERROR` i loggen.
- [ ] **Step 5:** Opdatér `docs/josefine.md` ("Lige nu", "Næste skridt", "Log"). Commit: `git add -A src docs && git commit -m "Bjerg: tegning og sammenkobling med main"`.
