# Josefine – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Bastian kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
Idiot Expeditions er bygget (branch `expeditions`): Base Camp, jobtavle, butik, crew, Payday, gemning og træ/pergament-UI. Næste: spille det igennem sammen og justere priser og løn.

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
- **Banetegn:** `#` klippe, `.` luft, `S` start, `C` checkpoint, `G` mål (+ Bastians `K` Kaboomer, `P` kålplante, `J` jump pad). Pynt, som man går igennem: `T` grantræ, `b` busk, `o` kampesten, `>` skilt, `m` snemand, `g` bjerggede.
- **Forhindringer:** `^` pigge og `v` istapper (rører man dem: tilbage til checkpoint; kun den tegnede halvdel af feltet er farlig), `%` smuldrende klippe (ryster 0,7 s, når nogen står på den, forsvinder, kommer igen efter 4 s, når feltet er tomt, og ved respawn), `~` is (glat at gå på, kan ikke gribes eller kravles på), `*` ædelsten (tælles i hjørnet og på sejrsskærmen). `@theme day|dusk|night` øverst i banefilen styrer himlen (nat har stjerner).
- **Banerne:** Level 1 (bjerget), Level 2 The Crumbling Ridge (dag: smuldrende broer, første klatrevægge, Kaboomere), Level 3 Icicle Gully (dusk: pigge, istapper, jump pad-skakt, lang klatrevæg med hvilehylde), Level 4 Frozen Summit (nat: isvæg, glatte istrin, alt kombineret). `tests/levels_test.cpp` tjekker, at alle `levelN.txt` kan gennemføres (grov model: hop 3 op/4 til siden, klatring ≤10 på ikke-is, pad ≤8). `L` genindlæser banen, mens man spiller.
- **Retning:** bjergene går mod højre og opad. Kameraet følger med begge veje.
- **Ingen usynlige vægge:** uden for banen og i kløfterne er der afgrund.
- **Fald:** falder man inde i banen, lander man bare, hvor man lander, og fortsætter. Kun hvis man falder ud af banen (ned i en kløft eller ud over kanten, 8 felter under bunden), starter man fra sidste checkpoint.
- **Navigation:** Main menu (Levels, Settings, Controls, Quit game) → Levels → spil. `Esc`/`P` pauser (Resume, Restart from checkpoint, Restart level, Controls, Level select, Main menu). Esc lukker ikke spillet. Ved målet: Next level / Play again / Level select. `M` går direkte til banevalget. Mus og tastatur virker i alle menuer.
- **Settings:** Show timer (standard: Off — tiden vises på Payday som mm:ss) og Show controls in game (On/Off). Gemmes ikke, når spillet lukkes (endnu).
- **Musepil:** pixel art, vises kun i menuerne, skjult under spillet.
- **Klatring:** man kravler op ad klippevægge, men der er også platforme at hoppe på. Kravlingen er Bastians del.
- **Idiot Expeditions (spil-loop):** to idioter driver verdens dårligste bjergføringsfirma. Main menu → Expeditions → Base Camp (Next job, Job board, Shop, Crew). Hver `levelN.txt` er et job (`@job`, `@client`, `@pay`, `@par`, `@stars` i banefilen). Payday tæller op: topløn + 25 pr. ædelsten + tidsmedalje (guld ≤ par +100, sølv ≤ 1,5×par +50) + sikkerhedsbonus (60 − 15 pr. fald) + heldig hjelm. 3 stjerner pr. job: toppen, alle ædelsten, guldtid. Job låses op med stjerner. Genspil uden ny stjerne betaler 25 %. Butik (fælles udstyr, 3 niveauer): klatrehandsker (udholdenhed), pigsko (is), springstøvler (hop), kålrygsæk (start-prutter), heldig hjelm (+løn). Crew: Big Bjorn 300, Zippy 400, Ace 500, Grumbo 600 (kun udseende). Gemmes i `savegame.txt` ved spillet (ignoreres af git). Free play = det gamle banevalg uden penge. Plan: `docs/superpowers/plans/2026-12-20-idiot-expeditions.md`, research: `docs/research-idiot-expeditions.md`.
- **Baggrund (alle baner og menuer):** vores egne parallax-lag i `assets/backgrounds/mountains/` (3 fjerne bjerge, 2 nære bjerge, 1 granskov), tegnet af `art/backgrounds.py`, kan redigeres i LibreSprite (`art/source/background_mountains_*.ase`). Farves efter banens tema. Menuerne bruger samme baggrund (dag), der glider langsomt. En bane kan vælge andre lag med `@background <mappe> [lag]`.
- **UI-stil:** knapper er træplanker (valgt = lysere med guldkant), paneler er pergament i træramme (9-slice, `Draw9Slice`). Inspiration: træ-/pergament-UI fra Josefines billeder; vi tegner vores egne.
- **Grafik i spillet:** PNG'er i `assets/` sorteret i emnemapper (`characters/<navn>/`, `enemies/kaboomer/`, `tiles/`, `items/`, `decor/`, `effects/`, `ui/`, `backgrounds/`, `packs/`) — se `assets/README.md`; mappen for hver tegning bestemmes i `art/asset_paths.py`. Lavet lavet af `python3 art/pixelart.py art/preview assets`. `src/sprites.*` indlæser dem og vælger tile ud fra naboerne (sne på toppen, kanter, klippe med sten/revner, aldrig to sten ved siden af hinanden). Mangler `assets/`, tegnes de gamle former. Jump padden har stadig Bastians tegning (den er animeret).
- **Karaktervalg:** efter man har valgt bane: "Choose your idiot". Spiller 1 vælger med A/D og W = klar, spiller 2 med ←/→ og ↑ = klar, eller klik på pilene og Ready. Banen starter, når begge er klar (eller Enter). Man kan ikke vælge samme karakter. Valget huskes til Next level / Play again. Kun udseende. Evner er gemt til senere, så figurerne får navne efter personlighed i stedet: Rudy (rød), Bo (blå), Big Bjorn (skæg, søvnig), Zippy (lille, hyper), Ace (show-off) og Grumbo (gnaven).
- **Grafikstørrelse:** felter og spillere er 40×40 på skærmen. Pixel art tegnes i 20×20 (figurer 20×24, så hovedet stikker op) og vises 2×.

## Idéer (ikke besluttet)
- **Gemte spil-loop-idéer (fra 2026-12-20):**
  - *B. Influencere:* klatr for likes; stunts (sving over kløft, prut-hop, redning i sidste sekund) giver flere likes. Kunne blive "stunt-bonus" på Payday senere.
  - *C. Yeti-jægere:* en yeti er altid ét bjerg foran; hver top giver et spor og penge fra et tvivlsomt museum. Kunne blive en historie, der binder jobbene sammen (Level 4's "Yeti Watch Club" er et nik).
  - *Fra A, ikke bygget endnu:* skrøbelig last (bær en kasse mellem jer — kræver fysik hos Bastian), hardcore-tur uden checkpoints for dobbelt løn, ugens opgave med en ekstra regel, pynt af hytten med købte ting, evner til crew-figurerne.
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
- [ ] Spille Idiot Expeditions igennem og justere løn, priser og stjernekrav
- [ ] Lyd: kasse-lyd på Payday, køb i butikken
- [ ] Spille level 2–4 igennem og justere afstande (nåbarhedstesten er grov og tæller ikke hovedhøjde med)
- [ ] Planker (`plank.png`) er tegnet, men bruges ikke endnu
- [ ] Greb vises stadig som en hvid firkant om spilleren — kunne være pænere med sprites
- [ ] Sige ja/nej til art style-prøven og rette det, der ikke rammer
- [ ] Spille `levels/level1.txt` igennem og rette hop og kløfter
- [ ] Gemme settings, når spillet lukkes
- [ ] Ruter, hvor man skal kravle, når Bastians kravling er klar

## Til Bastian
- **Nyt tema `storm`** (job 8): `DrawStormSnow` tegnes i `game.cpp` lige efter `EndMode2D()` (kun i storm). Mågeruter og yetien er med i den bane, så den er en god test af dine ting sammen.
- **Afsatsernes toppe (`DrawFloorTops`):** som du foreslog, tegnes de nu med pixel art (`tiles/floor_snow|ice|cave`, 20x28 ved 2x = dine 56 px). Din gradient er fallback uden grafik. Hvis du ændrer `DEPTH`, så sig til, så tegner jeg fladerne i den nye højde.
- **Grottens lys:** `CaveLights` tager nu en liste med alle spillere; `game.cpp` sender alle `view[i]` med.
- **Lasten** tegnes efter spillerne i din rækkefølge, så den kan ligge foran P1. Hvis du har et bedre sted i din sortering (lige før P1), så flyt gerne `DrawCarriedCargo` dertil.
- **`game.cpp`:** efter `EndMode2D()` tegnes grottens mørke (`DrawCaveDarkness`), kun når banen har `@theme cave`. Ellers intet ændret hos dig. Testbanen har nu også `c` og `i`.
- **`game.cpp`:** én ny linje før `DrawPlayer(g.p1)`: `DrawCarriedCargo(...)` tegner jobbets last på P1's ryg (bare grafik, ingen fysik). Rigtig last du kan tabe/ødelægge er stadig din idé til senere, hvis du har lyst.
- **Dine figurer har fået pixel art** (yeti, ulv, måge, prutbombe, bue, pisk, pil): i `DrawYetis`, `DrawWolves`, `DrawGulls` og `DrawItems` står der nu en `if (Sprites().loaded)`-gren øverst; dine former er fallback. Logikken er urørt.
- **`@yeti off`** er lavet (som du foreslog): `UpdateYetis` springer tilfældige yetier over, når banen har linjen. Job 1 og 2 har den. Debug-tasten Y virker stadig.
- **Testbanen `levels/playground.txt`** ("Test: playground" i Free play) har en station til alle dine ting (og mine). Når du laver et nyt banetegn: sæt det ind i `tools/make_playground.py` og kør den, ellers fejler `playground_has_every_thing_and_is_not_a_job`. Din test `yeti_finds_ground_even_past_a_chasm_at_the_screen_edge` bruger nu playground.txt. I akt 2 (job 5–8) får hver af dine ting sit eget job, se `docs/historie-og-jobs.md`.
- **Flaky test:** `host_and_join_from_the_menus_and_play_together` (og nogle gange `messages_get_through_a_localhost_connection`) fejler tit hos mig, også på koden fra før mine ændringer: 60 frames er for kort tid til at forbindelsen kommer op på en travl maskine. Måske vent på `connected` med et højere loft eller rigtig tid, som du gør med farvel-beskeden?
- **Kør `make screens` og kig på `screens/_all.png`** efter du har ændret menuer, HUD eller tekst, så vi begge kan se at UI'et stadig hænger sammen (intet overlapper, ens knapper, pixel-skrift).
- **Svar: ja, pisken og pilene må gerne sidde fast i is.** Lad det være som det er.
- **Jeg har merget `main` ind i `expeditions`** og løst konflikterne: i `player.cpp` bruger reset nu `p.farts = p.gear.startFarts` (kålrygsæk) sammen med dine nye nulstillinger, og udholdenhed ganges med `p.gear.staminaDrain` (handsker) også når man svinger. I `main.cpp` får `InitApp` stien til `savegame.txt` og dine net-linjer bagefter. Hovedmenuen har Free play (dit "Levels") + Host/Join.
- **Tekst i dine filer:** `DrawText`/`MeasureText` er skiftet til `DrawUI`/`MeasureUI` i `items.cpp`, `netplay.cpp`, `yeti.cpp`, `wolf.cpp`, så al tekst har pixel-skriften. Brug dem også fremover.
- **Grafik:** yeti, ulve, måger, bue, pisk, pile og reb er i mit område, så dem laver jeg pixel art til. Rør gerne logikken, men lad tegne-funktionerne være (jeg skifter dem til sprites).
- **`game.cpp`:** styrings-hjælpen øverst i banen er delt i to korte linjer, så den kan være på skærmen med den nye skrift. Ellers intet ændret i dine filer.
- **Tekst:** brug `DrawUI(tekst, x, y, størrelse, farve)` og `MeasureUI` (fra `font.h`) i stedet for `DrawText`/`MeasureText`, så al tekst har samme pixel-skrift. Jeg har skiftet det i `game.cpp`.
- **Tegneprogram: LibreSprite (gratis pixel art-program, fork af Aseprite).** Josefine har installeret det, og Claude styrer det fra terminalen. Fremover laves tegninger som `.ase`-filer med lag i `art/source/`, som man kan åbne og rette i programmet; PNG'erne til spillet eksporteres derfra til `assets/`.
  - Hent (valgfrit): https://github.com/LibreSprite/LibreSprite/releases (v1.3, `libresprite-v1.3-macos-arm64.dmg` til M-Mac). Første gang: højreklik → Åbn (ikke signeret af Apple).
  - Kommandolinje: `/Applications/libresprite.app/Contents/MacOS/libresprite -b <fil> --save-as <fil.png>` (også `--scale`, `--sheet`, `--split-layers`).
  - Du behøver det ikke for at bygge spillet: PNG'erne ligger altid i `assets/`.
- **Idiot Expeditions (branch `expeditions`) rører din kode lidt:** `Player` har et nyt felt `Gear gear` (fra `src/gear.h`). `player.cpp`: udholdenhedstab × `gear.staminaDrain`, hop × `gear.jump`, is-faktorer trækkes mod 1 med `gear.iceGrip`, `ResetPlayer` giver `gear.startFarts` prutter. `coop.cpp`: hale-op-tab × `gear.staminaDrain`. Standard-`Gear` ændrer intet, så Free play og dine tests er som før.
- **Is (`~`) rører din kode lidt** (branch `levels`): `RectHitsGrippable`/`RectHitsIce` i `physics.*`; `TouchingRock` og `WallSide` i `player.cpp` bruger nu `RectHitsGrippable` (is kan ikke gribes/kravles på); på is ganges gang-acceleration med `ICE_ACCEL_FACTOR` og friktion med `ICE_FRICTION_FACTOR` (nye i `config.h`). `ResetGame` kalder `RestoreCrumbles`. Styringsteksten er lys om natten. Test: `tests/ice_test.cpp`.
- **`tegninger` er merget ind i `main`** (2026-12-20). Den rører kun tegning i dine filer: `DrawEffects` (prutskyer som sprites, valgt efter `radius`, fader med `life`) og `DrawPads` (pixel-pad: pladen følger din `plateY`, fjedrene strækkes). Uden `assets/` tegnes dine gamle former.
- **`main` har nu alt** (2026-12-20): din `dev` (kravling, bære, hale op) + min `grafik` (pixel art, karaktervalg, navne, ny Kaboomer). Eneste konflikt var styringsteksten i `DrawGame` — nu "grip/climb" + "Esc pause  M levels". 124 tests grønne. **Hent `main` ind i `dev`, før du bygger videre** (`git switch dev && git merge origin/main`).
- **Grafik i dine filer, kun tegning:** `DrawPlayer` (sprite + `skin`/`facing` i `Player`), `DrawPlants` (kål-sprite), `DrawKaboomer` (ny pixel-Kaboomer: rolig/sur ansigt efter `anger`, blink efter lunten, pupil mod `lookAt`, ben efter `walkPhase` — din gamle tegning er reserve uden `assets/`), `DrawGame` (min baggrund). Din udholdenhedsbar og fart-prikker tegnes stadig ovenpå.
- **Controls-skærmen** viser nu også kravling og skub/grib/hal op.
- **Fald:** kun tilbage, når man falder ud af bunden af banen (`FALL_OUT_DEPTH`). **Esc** pauser.

## Log
### 2026-12-20
- **Job 7: Bryllupsklippen** (`tools/make_level7.py`, skumring): en nervøs brud, last bryllupskage. Høje klipper (10 felter, kan kravles hvis man falder), buen: pile i vægge er trappetrin, en pil i udhænget over kløften er et reb. Alle 3 ædelstene kræver buen eller rebet.
- **Job 8: Stormtoppen** (`tools/make_level8.py`, nyt tema `@theme storm`: mørk grå himmel, grå skyer, sne der fyger skråt i pixel-fnug foran alt): akt 2's finale med det hele - is, smuldrende bro, Kaboomer, pigge, jump pad, buen, mågeruter og yetien. Kunde: Dubious History Museum (en "ægte" yetitand).
- **Akt 2's historie:** opslagstavlen og dagbogen får brevet fra Mount Impossible, og efter job 5-8 kommer postkort 2 ("A letter!"). Hjælpeteksten og tiden er lyse på mørke himle (nat, grotte, storm). 254 tests.
- **Merget Bastians `main` (dybde, 4 spillere, netværks-søgning, faldende klippe) ind i `expeditions`** uden konflikter. Rettet bagefter: afsatsernes toppe i dybde-visningen er nu pixel art (`art/floors.py`: sne, is og grottesten, tre lysbånd, farvet efter skumring/nat), grottens lys følger alle spillere (også 3 og 4), Levels-skærmen har plads til 8 knapper. Alle skærme tjekket. 250 tests.
- **Job 6: Ulvedalen** (`levels/level6.txt`, laves af `tools/make_level6.py`). Yeti Watch Club vil have billeder af yetispor (last: kamera). Ulveflokke sover i dalen og jager jer, men kan ikke kravle: vægge og afsatser er sikre, og checkpoints ligger deroppe. Ædelstene: på afsatsen over jump pad, på et lille tårn, og midt mellem den sidste flok. Nyt banetegn `f` = yetifodspor (pynt). Dalen ligger så tæt under afsatserne, at man kan se ulvene, før man hopper ned.
- **Job 5: Grotten** (`levels/level5.txt`, laves af `tools/make_level5.py`). Nyt tema `@theme cave`: mørk sten med mos (ingen sne), grotte-baggrund med drypsten, ingen skyer. **Mørke**: man ser kun ved lys (begge spillere lige langt og ikke for langt, krystaller `c`, filmsettet ved målet) - tegnet i et kvart-opløst lag, så lyset falder i grove pixeltrin. Nye banetegn `c` krystal (lyser) og `i` drypsten (pynt, hænger fra klippen). Sikker rute: smuldrende bro; modig rute: pisken (ædelsten midt over kløften). Last: filmlampe, kunde: instruktør. Grafik: `art/cave.py`. Tests i `tests/cave_test.cpp`.
- **Intro, dagbog, opslagstavle-Job board, butik-Shop, synlig last:**
  - *Intro* første gang man åbner Expeditions: 3 sider (vi er et fragtfirma, kæden, sådan virker det). Huskes som `intro=` i savegame.
  - *Diary* på Base camp: alt fra historien, man har set (intro, anmeldelse, konkurrenten, postkort), kan læses igen.
  - *Job board* er en korktavle med papirlapper (niveau, last-ikon, løn, stjerner; låste er grå med LOCKED). *Shop* er Gary gedens butik: trævæg, varer på en hylde, prisskilte og niveau-prikker. Begge styres med pile/A-D (`PickFromGrid`), Back under.
  - *Last:* `@cargo pizza|selfie|flag|cocoa` i banefilen. Lasten sidder på spiller 1's ryg; kunden (vandrer, influencer, chef, yeti-nørd) venter ved målflaget og får den med "Thanks!" når I når toppen.
  - Ny grafik: `art/places.py` (korktavle, sedler, trævæg, hylde, prisskilt), `art/creatures.py` (last, 4 kunder).
- **Testbane `levels/playground.txt`** ("Test: playground" i Free play, ikke et job): én station for hver ting i spillet med skilte, checkpoints og yeti slået til. Laves af `tools/make_playground.py`. Testen `playground_has_every_thing_and_is_not_a_job` fejler, hvis et banetegn mangler i den. Erstatter `sandbox.txt`.
- **Historien, runde 1 (bygget):** nye banelinjer `@quote`, `@review1/2/3` (anmeldelse for 0–1/2/3 ★) og `@yeti off`. Jobkortet viser kunde + citat + opgave; Payday viser kundens anmeldelse, når tallene er talt op; Base camp har en opslagstavle (`StoryNote` i `src/story.*`); efter akt 1 (job 1–4 klaret) kommer et postkort med konkurrenten Summit Solutions' helikopter, én gang (gemt som `postcards=` i savegame). Job 1 er en ren introduktion; Bastians ting er i `levels/sandbox.txt`. Tests: tekster passer i panelerne, job bliver sværere, postkort-forløbet. Se `docs/historie-og-jobs.md`.
- **Pixel art til Bastians ting:** yeti (gå, arme op, svimmel), ulv (løb, stå, hyl, bange), måge (vinger op/ned, slået ud), prutbombe, bue, pisk, pil og konkurrentens helikopter (`art/creatures.py`). Hans former er stadig fallback uden grafik.
- **UI-tjek efter hver ændring:** `make screens` tager billeder af alle 15 skærme (`screens/`, samlet i `screens/_all.png`), og testen `all_text_uses_the_pixel_font` fejler, hvis noget tegner tekst uden pixel-skriften. 211 tests.
- **Merget Bastians `main` ind i `expeditions`** (bue, pisk, måger, ulve, yeti, netværks-co-op). Konflikter løst i `app.*`, `game.cpp`, `main.cpp`, `player.*`, `level1.txt`, så begge dele virker: hovedmenuen har Expeditions, Free play, Host, Join, Settings, Controls, Quit (alle i de ens træknapper); udstyr fra butikken virker sammen med hans nye spillerting. Join-skærmen har fået samme baggrund og papir-felt som resten. Controls viser "Use item" (E / Enter). Alle skærme tjekket på skærmbilleder. 210 tests.
- **UX-regel: alle menuknapper er ens.** Én størrelse (480×48, `MENU_BUTTON_W/H` i `menu.h`) og én tekststørrelse (3×) på alle skærme; valgt knap = lysere træ, intet hop. Knaptekster er gjort korte (pris/stjerner/niveau står i sidepanelet), "Restart from checkpoint" → "Last checkpoint", "Show controls in game" → "Show controls", testbaner hedder "Test: <navn>". Testen `every_menu_label_fits_on_a_button` fejler, hvis en knaptekst bliver for lang.
- **Makeover, første runde (efter inspo 10–15):** fed pixel-skrift med mørk kant og skygge (M/N/W/G/$ m.fl. tegnet i hånden i `art/font.py`). Kun tre tekststørrelser på samme pixelgitter (2×, 3×, 6×). Nye træknapper (afrundede, lys top, tyk underside), der **gentager** midten i stedet for at strække den (`Draw9Slice`). Knapper er lige så brede som den længste tekst i menuen, og alle knapper i en menu har samme tekststørrelse. Paneler ombryder tekst og rykker ned efter den (intet overlap). Baggrundsbjerge tegnet om: rene trekanter med jævne trin, diagonal skygge, takket sne, ingen tynd kant. Choose your idiot bruger træknapper.
- Egen pixel-skrift (`art/font.py` → `assets/ui/font.png` + `font.txt`, kun store bogstaver som malede træskilte). Al tekst tegnes med `DrawUI`/`MeasureUI` fra `src/font.h` (falder tilbage til raylibs skrift uden filen). Lange knaptekster bliver automatisk en størrelse mindre. Kenney Fonts (CC0) blev kigget på, men vi bruger vores egen.
- Tid vises som minutter:sekunder (`FormatTime`), og tiden i hjørnet er slået fra som standard. Rettede tynde streger mellem tiles: kameraet tegnes på hele pixels (`PixelCamera`) og tegninger gentages ikke ved kanterne (`TEXTURE_WRAP_CLAMP`). Baggrundsbjergene har jævne lys/skygge-flader i stedet for hakkede striber. 171 tests.
- `assets/` sorteret i emnemapper (88 tegninger flyttet med `git mv`). Tegne-scriptet og `sprites.cpp` bruger de nye stier. Slettede downloads, vi ikke bruger (Sprout Lands sprites, Free Protagonist, to parallax-pakker, wood panel).
- Egne parallax-baggrundslag (bjerge, bjerge, granskov) i vores stil på alle baner og i alle menuer, farvet efter tema. `.ase`-kilder i `art/source/`.
- Installerede LibreSprite (pixel art-program) og testede, at Claude kan styre det fra terminalen. Tegninger laves fremover som `.ase` med lag i `art/source/`.
- Downloadede asset-pakker ligger i `assets/packs/<pakke>/` (CC0 fra Kenney/OpenGameArt). Prøvede en snebjerg-parallax på Level 4: passede ikke i stil (3×-pixels, grå palet); vi tegner i stedet vores egne baggrundslag.
- Idiot Expeditions: penge, udstyr, crew, stjerner, Payday med count-up og "NEW!", jobtavle med stjernelåse, butik med før → efter og "Need $", gemning. Udstyr virker på spillerne via `gear.h` (små hooks i Bastians `player.cpp`/`coop.cpp`). Tæller for fald (`respawns`). Nye ikoner: stjerner, mønt, 5 udstyrsikoner, hytte, træknapper og pergament-panel. Research om lignende spil i `docs/research-idiot-expeditions.md`. 168 tests.
- Level 2, 3 og 4 + nye forhindringer: pigge `^`, istapper `v`, smuldrende klippe `%`, is `~`, ædelsten `*` med tæller, himmeltemaer (dag/dusk/nat med stjerner). Nye tegninger: pigge, istapper, smuldrende klippe i 3 stadier, isblok med frost. Nåbarhedstest for alle baner. Plan: `docs/superpowers/plans/2026-12-20-levels-2-4.md`. 144 tests.
- Fjernede 40 iCloud-kopier ("fil 2.png") fra git og tilføjede en regel i `.gitignore`. Merget `tegninger` ind i `main` (Bastians seneste var allerede med). 129 tests.
- Animationer: alle 6 figurer har 6 frames (stå, blink, gå A, gå B, hop, fald). Big Bjorn åbner øjnene i stedet for at blinke. Hop og fald har armene oppe, fald med opspilede øjne. Spillet vælger frame ud fra fart, luft/jord og tid; de to spillere blinker ikke samtidig.
- Pynt i banefilen (`T b o > m g`), topflag i guld ved målet, skyer og en fugl på himlen, pixel-prutskyer (3 størrelser efter Bastians radius) og pixel-jump pad (pladen følger Bastians animation, fjedrene strækkes). `level1.txt` pyntet. 128 tests.
- Ekstra tegninger i `assets/` (17 stk.): grantræ, busk, kampesten, træskilt, snemand, bjerggede, isblok, træplanke, jump pad, topflag i guld, ædelsten, sky, fugl (2 frames), prutskyer i 3 størrelser. Ikke koblet på spillet endnu.
- Samlede Bastians `dev` og `grafik` i `main` og pushede. Controls-skærm opdateret med kravling og skub/grib/hal op. 124 tests.
- Nye navne efter personlighed: Rudy, Bo, Big Bjorn, Zippy, Ace, Grumbo (`SKIN_*` og filerne i `assets/` omdøbt).
- Ny Kaboomer i pixel art: lille kasse-fyr på støvler med lunte. Rolig = lilla, søvnigt øje, smil og røde kinder. Sur (fra `anger` 0.4) = rød, opspilet øje, skråt bryn, sammenbidte tænder. Blinker hvidt med mørk kant, når lunten brænder. Pupillen tegnes i koden og kigger på spilleren; benene skifter, når den går. Bastians figur-tegning er tilbage som reserve uden `assets/`. 111 tests.
- Musepilen var usynlig i menuen, hvis musen allerede stod over vinduet, da spillet startede. Nu tjekkes musens position i stedet for raylibs `IsCursorOnScreen`. 108 tests.
- Karaktervalg ("Choose your idiot") mellem banevalg og bane, med tastatur og mus. Spillernes `skin` sættes ud fra valget. 107 tests.
- Grafik i spillet (`src/sprites.*`, `assets/`): bjerg-tiles, flag (grønt når nået, guld ved målet), idioter med stå/gå/hop og retning, kålplante, Kaboomerens krop (Bastians ben, øje og bryn tegnes stadig ovenpå), himmel med to lag bjerge, der glider langsommere end banen. Tiden flyttet ned under styringsteksten. 100 tests.
- Merget `menu` ind i `main` (konflikter løst: banefil, `game.cpp`, README). Bastians `P` og `J` sat ind i `level1.txt`.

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
