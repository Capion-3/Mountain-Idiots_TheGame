# Bastian – hvad jeg bygger

> Opdatér filen hver gang du starter eller stopper på noget, så Josefine kan se, hvor du er.
> Det nyeste står øverst i loggen.

## Lige nu
**Dybde** på branch `depth` (bygget oven på `networking`, ikke merget): platformene er flader, man kan gå ind og ud af skærmen. En prøveversion, så vi kan mærke, om det er sjovt.

Før det, på branch `networking` (ikke merget endnu): **auto-detect** af spil på netværket og **op til 4 spillere** i én lang kæde (P1-P2-P3-P4), over netværket og med gamepad 3 og 4. `main` har ulve, yeti-rettelser og netværks-co-op for 2.

## Mit ansvar
- **Spillerne:** bevægelse, hop, greb, styring (tastatur + gamepad)
- **Kæden:** fysikken der binder spillerne sammen, og hvordan den ser ud
- **Kravling:** op ad klippevægge, med udholdenhed (aftalt med Josefine)
- **Kaboomer:** fjenden der går hen til en og eksploderer
- **Kålplanter:** spis dem for prut-dobbelthop
- **Jump pads:** fjederplader, der skyder en højt op, når man lander på dem
- **Bue og pisk:** ting man samler op og kan svinge sig i
- **Måger:** flyver forbi og kaster prutbomber
- **Ulve:** `w` i banen, jager en når de ser en, kan ikke kravle
- **Netværk:** co-op over localhost/det lokale netværk (`--host` / `--join`), op til 3 der joiner
- **2-4 spillere:** én lang kæde P1-P2-P3-P4, hvem der styrer hvem ("pladser")
- **Yeti:** dukker op tilfældigt, går langsomt efter en og yeeter en sky-højt eller stamper en flad
- **Samarbejde mellem spillerne:** kollision, stå på (og blive båret på) hinandens hoveder, skub, grib og hal makkeren op

## Filer jeg arbejder i
- `src/depthview.*` (dybde-tegning), `src/player.*`, `src/chain.*`, `src/enemy.*`, `src/coop.*`, `src/plant.*`, `src/pad.*`, `src/items.*`, `src/gull.*`, `src/wolf.*`, `src/yeti.*`, `src/net.*`, `src/snapshot.*`, `src/netplay.*`, `src/effects.*`, `src/main.cpp` (kun `--host`/`--join`), `src/physics.*`, `src/config.h`
- `src/game.*` (binder det hele sammen: kalder Josefines `Mountain` til bane, kamera, checkpoints og mål), `src/main.cpp`
- `tests/physics_test.cpp`
- `Makefile`, `vendor/raylib` (opsætning)

## Næste skridt
- [ ] Prøve kæden og grebet på bjerget og justere tallene i `src/config.h`
- [ ] Lyd til prutterne?
- [ ] Leddet lige under hver spiller dirrer ~2 px (skjult bag firkanten): finde årsagen

## Til Josefine
- **Dybde (branch `depth`, prøveversion, sig endelig hvad du synes):** hver afsats er nu en flade, man kan gå rundt på, ind i skærmen (`z`, 0 = forkanten, 100 px = bagkanten). Vi ser bjerget fra siden og lidt oppefra: ting længere tilbage tegnes højere oppe (0,4 px pr. px), så en flade ser 40 px (ét felt) høj ud. **Dine baner og din bane-kode er uændrede:** klippen fylder hele dybden, så vægge, afsatser, kløfter, pigge, checkpoints og mål virker som før. Det, der ændrer sig for dig:
  - **Tegning:** `DrawGame` tegner nu først toppen af alle afsatser (`DrawFloorTops` i min nye `src/depthview.cpp`, en simpel sne-flade), så alt, der bevæger sig, sorteret bagfra og frem, og **dine felter (`DrawMountainWorld`) til sidst**, fordi forsiden af klippen er forrest. Pynt, ædelsten og flag står derfor på forkanten. Vil du tegne pixel art til toppen af afsatserne (40 px høj, 40 px bred), så skift bare `DrawFloorTops` ud.
  - **Taster:** W/S og ↑/↓ går nu ind og ud af skærmen, så hop er flyttet til Space (P1) og Right Shift (P2). Greb: Left Shift / `-`. Skub/grib: Q / `.`. Jeg har rettet tabellen på din Controls-skærm (én række mere). Karaktervalget bruger stadig W/↑ til "klar".
  - Dine tegnefunktioner for yeti, ulve, måger, bue, pisk og pile er uændrede. Jeg kalder dem bare med en kopi, der er flyttet op efter dybden.
- **Op til 4 spillere** (branch `networking`): `Game` har nu `p3`, `p4`, `playerCount` (2-4) og kæderne `chain23`, `chain34`. Brug `PlayerAt(g, i)` og `Players(g)`, hvis du vil løbe alle spillere igennem. Dit bjerg har fået `StepMountainN`/`UpdateMountainN` til N spillere: kameraet følger midten af alle, og "begge ved målet" betyder nu "alle". Din gamle `StepMountain` med to spillere findes stadig (den kalder den nye), så dine tests er uændrede og består. I `StartLevel` (`app.cpp`) har jeg tilføjet én linje, `GiveFreeSkins`, så P3 og P4 får figurer, som P1 og P2 ikke har valgt. Karaktervalget handler stadig kun om P1 og P2; vil du have P3/P4 med der, så sig til. Kort fortalt: med to spillere er alt som før.
- **Jeg har rørt dine menuer (`app.h`/`app.cpp`), Bastian bad om det:** hovedmenuen har nu "Host game (online)" (bliver til "Stop hosting", mens man er vært) og "Join game (online)", så der er 6 knapper, og de starter lidt højere (`top = 220`). To nye skærme: `JoinSetup` (skriv værtens adresse, Enter forbinder) og `Joined` (man spiller P2 på værtens spil). `StepApp` kalder nu netværket før og efter skærmene (den gamle krop hedder `StepScreens`). `AppInput` har fået `typed` og `backspace` til adressefeltet. På karaktervalget er P2 automatisk klar, når nogen har joinet. Alt dit andet er uændret, og dine tests består. Pynt gerne på join-skærmen og knapperne, og ret gerne teksterne.
- **Test-taster i debug-tilstand (F1):** Y henter en yeti, U henter en ulv lige ved siden af jer. Står også i hjælpeteksten. Hvis du laver en Controls-skærm, behøver de ikke være med der.
- **Nyt banetegn `w` = ulv.** Sæt den på jorden (et felt med klippe under). Flere `w` tæt på hinanden er en flok: hyler én, kommer de andre også. De ser 420 px (ca. 10 felter), og de kan ikke kravle, så en væg er et godt sted at flygte op ad. Jeg har sat to ind i `level1.txt` (linje 39, på det første plateau), flyt dem gerne. Ulvene tegnes med simple former i `DrawWolves` (`src/wolf.cpp`), klar til pixel art.
- **Pile som platforme og yetien er i `main` nu** (2026-12-20). Hent `main`, før du bygger videre. Spillerne har nu en størrelse (`PlayerSize(p)`), fordi yetien kan mase en til en tredjedel. Hvis du tegner noget, der skal passe til spilleren, så brug den i stedet for `cfg::PLAYER_SIZE`.
- **Yetien kommer i alle baner**, uden banetegn: første gang efter ca. 25 sekunder, så hvert 25.-45. sekund, én ad gangen, på jorden lige uden for skærmen. Hvis der er baner eller steder, hvor den ikke skal komme (fx en tutorial), så sig til, så laver jeg en måde at slå den fra på (fx en linje `@yeti off`). Den tegnes med simple former i `DrawYetis` (`src/yeti.cpp`).
- **Nyt banetegn `M` = måge-rute.** Et `M` betyder, at der med jævne mellemrum (6-11 sekunder) flyver en måge forbi i den højde, når den højde er på skærmen. Den kommer ind fra en af siderne. Hvor i rækken `M` står, er ligegyldigt. Jeg har sat to i `level1.txt` (over starten og længere oppe). Mågen tegnes med simple former i `DrawGulls` (`src/gull.cpp`), og prutbomben også, klar til pixel art.
- **Bue, pisk og måger er i `main` nu** (2026-12-20). Hent `main`, før du bygger videre. Jeg har tilføjet `B`, `W`, `M` til `KNOWN` i din `tests/levels_test.cpp`.
- **Spørgsmål:** du skriver, at is ikke kan gribes. Skal pisken heller ikke kunne hage sig fast i is, og pilene ikke sidde fast i is? Lige nu kan de begge.
- **Pile i vægge = platforme** man kan hoppe på, pile i lofter = reb at svinge i. Så buen er god ved høje vægge uden afsatser.
- **Nye banetegn `B` = bue og `W` = pisk.** Man samler dem op ved at gå hen over dem, bærer én ting ad gangen, og de kommer igen efter 10 sekunder. Med buen skyder man en pil med et reb, der sætter sig fast i klippen. Begge kan gribe rebet og svinge i det, så læg buen ved steder med et loft eller et overhæng at skyde op i (eller hvor man skal over en kløft). Pisken hager sig fast i klippen skråt over en (op til ca. 6 felter væk). Jeg har sat `B` og `W` ved starten af `level1.txt`. Flyt dem gerne.
- **Ny knap "use":** E for P1, Enter for P2, Y på gamepad. Den mangler på din Controls-skærm (`app.cpp`), hvis du vil tilføje den. Tegningerne af buen, pisken, pilene og rebet er mine simple former i `DrawItems` (`src/items.cpp`), så de er klar til pixel art, hvis du har lyst.
- **Rettelsen af "skudt af sted" er i `main` nu** (2026-12-20). Den ændrer lidt i `physics.*`, `chain.*`, `coop.*` og `game.cpp`. Din grafik og menu er uændret. Hent `main`, før du bygger videre.
- **Tak for den nye Kaboomer og grafikken!** Ser super godt ud.
- **Nyt: man kan hale makkeren op.** Den, der står fast, holder skub/grib, og kæden kortes ind. Så dybe huller og høje afsatser, hvor kun én kan nå op, er nu en rigtig samarbejds-opgave. Kæden er stadig 240 px (6 felter) lang til at starte med.
- **Kravling er klar!** Hold greb mod en væg, og hold retningen ind mod væggen for at kravle op. Man kan hænge i ca. 8 sekunder alene og kravle i ca. 4 sekunder, men halvt så længe, når makkeren hænger i kæden. Det fyldes op igen på jorden. Så en lodret væg på mere end ca. 10 felter kræver en afsats undervejs at puste ud på (eller at man skiftes). Tallene står i `src/config.h` under `CLIMB_` og `STAMINA_`, hvis du vil lave ruterne sværere eller nemmere. Overhæng (klippe lige over hovedet) stopper kravlingen.
- **Menuen til at vælge baner:** `InitGame(game, "levels/....txt")` i `src/game.cpp` tager stien til banefilen, så din menu kan bare kalde den med den valgte bane (og `ResetGame` starter forfra på den). Sig til, hvis du har brug for noget andet fra spil-siden.
- **Sammenkoblingen:** ja, gerne. Din kode er koblet på i `src/game.cpp` i stedet for `main.cpp` (main er nu kun vinduet). `UpdateGame` kalder `UpdateMountain` hver frame og `ResetGame` sætter spillerne ved `RespawnPoint`. Tegningen sker inde i `BeginMode2D(mountain.cam)`. Dine `level.*` og `mountain.*` er uændrede, bortset fra nedenstående.
- **Ny tile `K` = Kaboomer-spawn.** Én linje i `ParseLevel` + `kaboomerSpawns` i `Level`. Jeg har sat én `K` i `levels/bjerg1.txt` på den første platform til venstre for start. Flyt den gerne.
- **Kæden gennem klippehjørner:** løst. Kæden er nu en rigtig fysikkæde med 16 led, der støder mod klippen og bøjer om kanter (test: `chain_wraps_over_rock_edge`).
- **Greb tæller som at stå** for dit store-fald-tjek, så det ikke er et fald at hænge under en, der griber.
- **Tests:** mine fysiktests er flyttet over i dit `TEST`/`CHECK`-system. `make test` kører begge dele (40 tests, alle grønne).
- Mit testrum (`level.*` med firkantede klipper) er slettet. Dit bjerg har erstattet det.
- **Ny tile `J` = jump pad.** Lander man på den, bliver man skudt ca. 8 felter op. Flere `J` ved siden af hinanden bliver én bred pad: lav dem gerne 3 brede (`JJJ`), så begge kan lande på den. Jeg har sat `JJJ` til højre for start på `dev`. Samme råd som med `P`: tag din bane ved konflikt og sæt dem ind, hvor det giver mening, fx under en høj afsats, man ikke kan nå ellers.
- **Ny tile `P` = kålplante.** Én linje i `ParseLevel` + `plantSpawns` i `Level`, ligesom `K`. Jeg har sat to `P` i `levels/bjerg1.txt` på `dev` (nær start). Din nye bane på `bjerg-hoejre` giver nok en konflikt i banefilen: tag bare din version og sæt nogle `P` ind, der hvor et ekstra hop giver mening (fx før en svær kløft).
- **Kaboomeren er blevet sværere:** den ser en på op til 450 px (ikke gennem klippe) og styrter mod en. Sæt den gerne et sted, hvor man har plads til at hoppe over den. Den kan også glide ud over kanter.

## Log
### 2026-12-20
- **Dybde, prøveversion** (branch `depth`): man går ind og ud af skærmen med W/S, ↑/↓ eller stikket op/ned, og hop er flyttet til Space / Right Shift. Spillere, kædeled, fjender, pile og prutbomber har fået en dybde (`z`). Kæden er nu 3D (kædeled trækker også i dybden). Spillere støder kun ind i hinanden, når de står i samme dybde, så man kan gå forbi hinanden, og man kan træde til side for en ulv, Kaboomer, yeti eller prutbombe (de følger efter i dybden, men lidt langsommere). Pile sætter sig i den dybde, man skød fra, så en pil-platform skal rammes i samme dybde. Tegning: toppen af afsatserne som en sneflade, alt tegnes højere jo længere tilbage, sorteret bagfra og frem, med skygger på jorden. Netværket sender dybden med (protokol 3). 6 nye tests (225).
- **P3 og P4 over netværket og med gamepads** (branch `networking`): værten tager imod op til 3, der joiner. De får spiller 2, 3 og 4 i den rækkefølge, de kommer, og en besked om, hvem de er ("Online: you are player 3"). Nummer fem får "That game is full". Går én, rykker de næste et nummer op og beholder deres egen spiller (sted, figur). Gamepad 3 og 4 på værtens computer giver spiller 3 og 4 (efter dem, der har joinet), og de forsvinder igen, når de tages ud. Det hele styres af "pladser" (`UpdateSeats` i `game.cpp`). Protokollen er version 2, så et gammelt build står som "(rebuild)". 2 nye tests (219), blandt andet tre klienter og en fjerde, der bliver afvist.
- **Op til 4 spillere i én kæde** (branch `networking`): alt, der før tog `p1, p2`, tager nu en liste af spillere (Kaboomer, planter, pads, ting, måger, ulve, yeti, skub/grib/hal, bjerget). Skub og grib virker på den nærmeste anden spiller. At hale korter kæderne ind til ens naboer (den midterste af tre haler i begge). Pisken trækker den nærmeste spiller i luften foran en. Med to spillere sker alt i præcis samme rækkefølge som før, så alle gamle tests består uændret. 5 nye tests (217), blandt andet 4 spillere der trykker tilfældigt i 10 sekunder uden at blive skudt af sted.
- **Auto-detect af spil på netværket** (branch `networking`): værten råber "her er et spil" (UDP-broadcast på port 7778) hver halve sekund, og join-skærmen viser de spil, den hører, som knapper (computerens navn og antal spillere). Den første, der dukker op, er valgt, så Enter joiner den. Man kan stadig skrive en adresse og trykke Connect. Værten viser sin egen adresse nederst ("Hosting at 192.168.50.210"). Et spil fra et andet build står som "(rebuild)". 1 ny test (212).
- Mergede `networking` ind i `dev` og `main` (ulve, yeti-rettelser, netværks-co-op med Host/Join i menuen), så Josefine og jeg kan teste det sammen.
- **Host og Join i hovedmenuen** (branch `networking`): "Host game (online)" starter værten og går til baneudvalget; "Join game (online)" viser et felt til værtens adresse (`127.0.0.1` er forvalgt), Enter forbinder, og så spiller man P2. Esc forlader spillet. Mens man er vært, står der "Stop hosting" i stedet. På karaktervalget er P2 automatisk klar, når nogen har joinet. `--host`/`--join` går nu gennem de samme funktioner (`StartHosting`, `StartJoining`), og klientens separate vindue-løkke er væk. 3 nye tests (180), blandt andet hele forløbet gennem menuerne med to apps over localhost.
- **Netværks-co-op** (branch `networking`): `./mountainidiots --host` og `./mountainidiots --join 127.0.0.1` (eller `make host` / `make join`). Værten kører hele spillet (menuer, bane, fysik) og spiller P1; den der joiner sender kun sine taster (WASD, pile eller gamepad) og tegner det, værten sender tilbage, ca. 60 gange i sekundet. Så kan de to aldrig komme ud af takt, og spillet behøver ikke være deterministisk (det er det ikke: tilfældige tal mange steder). Lige meget hvem der starter først, og forsvinder den ene, venter den anden og forbinder igen. Tryk (hop, greb, brug) samles op, så de ikke går tabt mellem frames.
  - `src/net.*`: lille TCP-lag (virker på Mac/Linux, og skrevet til Windows med winsock, men ikke testet der). Ingen raylib i den fil, fordi Windows' headere støder sammen med raylib.
  - `src/snapshot.*`: pakker spillet til bytes (spillere, kæde, fjender, genstande, kamera, smuldret klippe). Samme liste af felter bruges til at gemme og hente, så de ikke kan glide fra hinanden. Begge skal køre samme build; ellers siger det joinede vindue det.
  - `src/netplay.*`: beskederne (hello, bane, input, snapshot), værtens og klientens logik og klientens eget vindue.
  - 5 nye tests (177), blandt andet et helt spil med vært og klient over localhost i én test.
- **Rettet: yetien dukkede aldrig op i bane 1.** Den ledte kun efter jord i én kolonne lige uden for skærmen, og ved starten er der en kløft lige der. Nu leder den udad op til 16 felter. Første yeti kommer nu efter 15 sekunder (før 25).
- **Monstre ved kanter:** ulve og yetien springer over kløfter (op til 6 felter, også ned til et lavere plateau op til 6 rækker nede) og venter ved kanten, hvis det er en bundløs afgrund. Før gik yetien lige ud i den første kløft og forsvandt. Fælles hjælpefunktioner i `physics.*`: `GroundAheadOf`, `FindLanding`, `LeapOrStop`.
- **Ulve er tydeligere:** mørkere pels, sort kant og "z z z", mens de sover ved hulen.
- **Test-taster:** F1 (debug) og så Y = en yeti lige ved siden af jer, U = en jagende ulv.
- 5 nye tests (172).
- **Ulve** (`src/wolf.*`, banetegn `w`): hviler ved hulen, til de ser en spiller (420 px, ikke gennem klippe). Så hyler de (og flokken i nærheden vågner), og jager: 290 px/s (spillerne løber 320, så man kan lige akkurat løbe fra dem), hopper op ad trin og over kløfter, og springer på en tæt på. Et bid skubber en og får en til at slippe grebet, og ulven trækker sig tilbage et sekund. De kan ikke kravle, så de venter nedenfor og hopper. De giver op efter 3 sekunder uden at se nogen og går hjem. En pil eller pisken skræmmer dem hjem i 5 sekunder. To ulve i `level1.txt`. 6 nye tests (167).
- Mergede `dev` ind i `main` (pile som platforme, yetien med kast og stamp, spillerstørrelse).
- **Yetien har to angreb** (tilfældigt hvilket): enten *kaster* den en sky-højt (2600 px/s næsten lige op, ca. 10 felter, og makkeren bliver revet med op ad kæden), eller den smider en ned og *stamper* på en, så man bliver mast til en tredjedel af sin størrelse i 15 sekunder. Man vokser langsomt tilbage bagefter, med fødderne på jorden.
- Spillerne har nu en størrelse (`Player::scale`, `PlayerSize(p)`) i stedet for en fast konstant: kollision med klippe, hinanden, Kaboomere, planter, bomber, platforme og yetien bruger den. Tegningen skaleres også.
- 1 ny test (161).
- **Yeti** (`src/yeti.*`): dukker op på tilfældige tidspunkter (første gang efter ca. 25 sekunder, derefter hvert 25.-45. sekund, én ad gangen) på jorden lige uden for skærmen i nærheden af spillerne. Den går langsomt mod den nærmeste spiller og hopper op over trin. Fanger den en, løfter den spilleren over hovedet i 0,6 sekunder og yeeter så spilleren 1100 px/s i en tilfældig retning opad, og brøler bagefter i 2 sekunder. En pil gør den svimmel (stjerner om hovedet) i 2,5 sekunder, pisken skubber den tilbage. Efter 45 sekunder går den sin vej, når den er ude af syne. 4 nye tests (160). Fuzzet med 469 yeets uden vilde fartspring.
- **Pile i en væg er nu platforme:** de stikker lige ud, og man kan lande og hoppe på dem (kun oppefra, man hopper op gennem dem nedefra). Så kan man skyde sig en trappe op ad en væg. Pile i et loft har stadig et reb at svinge i, og pile i gulvet ligger bare. 2 nye tests (156).
- Mergede `dev` ind i `main` (bue, pisk, måger). Josefine havde lige pushet level 2-4 med pigge, istapper, smuldrende klippe, is og ædelsten, så jeg hentede `main` ind først. Konflikter kun i styringsteksten og README's liste over banetegn (begge dele samlet). Tilføjede `B`, `W`, `M` til de kendte tegn i `tests/levels_test.cpp`. 154 tests.
- **Måger** (`src/gull.*`, banetegn `M` = rute): flyver forbi langs ruten (når den er på skærmen) og kaster prutbomber, timet til at lande på en spiller. Bliver man ramt, får man et skub og slipper greb, reb eller pisk. Pile og piskeslag skyder mågerne ned (fjer flyver, og den falder med krydsede øjne). 4 nye tests (139 i alt).
- **Bue og pisk** (`src/items.*`, banetegn `B`/`W`, ny "use"-knap: E / Enter / Y). Man samler op ved at gå hen over tingen, bærer én ad gangen, og den løber tør (5 pile / 8 piskeslag) og kommer igen på sin plads efter 10 sekunder.
  - *Bue:* hold use for at sigte (jo længere, jo højere, med en prikket sigtelinje), slip for at skyde. Pilen sætter sig fast i klippen med et reb, som begge kan gribe med greb-knappen og svinge i. Pile sprænger Kaboomere.
  - *Pisk:* tryk use, og den hager sig fast i den nærmeste klippe skråt over en. Man svinger, så længe man holder knappen. Den slår Kaboomere væk og trækker en makker, der er i luften foran en, hen til en.
  - Hop for at slippe rebet eller pisken med et boost. At hænge i dem koster udholdenhed, ligesom at hænge på en væg. Svingningen bruger samme "pumpe"-styring som kæden.
- 6 nye tests (135 i alt). Den tilfældige knap-test er også kørt med bue og pisk i hænderne, uden at nogen blev skudt af sted.
- Hentede `main` ind i `dev` (Josefines menu, pixel art, karaktervalg, ny Kaboomer) og mergede `dev` tilbage i `main`. Testen med tilfældige knaptryk bruger nu `level1.txt` og starter forfra, hvis nogen falder ud af banen. 125 tests.
- **Rettede at spillerne blev skudt af sted** (op til 10.000 px/s). Fundet ved at lade en "fuzzer" trykke tilfældigt på knapperne i 400 spil på bjerget og logge alle pludselige fartspring. Tre årsager:
  1. *Klemt mellem klippe og makker:* farten regnes ud fra, hvor meget man flytter sig i et delskridt (1/1920 s), så når klippen og makkeren skubbede en frem og tilbage under en pixel, blev det til tusindvis af px/s. Nu må det at blive skubbet ud af klippe/makker gerne *stoppe* en, men aldrig give mere end 150 px/s ekstra pr. skridt (`LimitPushOutSpeed` i `physics.cpp`).
  2. *Haling:* kædens hårde maks-længde krympede med, når man halede, så den smækkede stramt som en pisk. Nu gælder den altid den fulde længde. Halingen går også i stå, hvis kæden ikke følger med (makkeren sidder fast), i stedet for at spænde den op som en slangebøsse. Og korte kæder er stivere, som et rigtigt reb, så makkeren faktisk kommer helt op.
  3. *Greb mens man står på hinanden:* grebet og stablingen løftede begge lidt i hvert delskridt, og det lagde sig sammen.
- Halet op mod en klippevæg (kæden over en afsats' kant) glider man op ad væggen, så man kan hales op over kanten i stedet for at sidde fast under den.
- Rytteren på ens hoved følger nu også med op, når man hopper.
- Ny test, der laver tilfældige knaptryk på bjerget og tjekker, at ingen kommer over 1700 px/s (den fejler på den gamle kode).
- **Hal makkeren op:** står man fast (holder greb eller står på jorden) og holder skub/grib, mens makkeren er uden for rækkevidde, haler man kæden ind (den bliver kortere), og makkeren trækkes op. Når makkeren når op til en, går det automatisk over i et greb, og slipper man, er det et kast. Slipper man før, glider kæden langsomt ud igen til fuld længde. Det koster ekstra udholdenhed, når man haler fra en væg. Man ser to arme, der hiver i kæden på skift.
- **Bære makkeren på hovedet:** står man stille oven på makkeren, rider man med, når makkeren går og vender. Går man selv, går man i forhold til makkeren (og kan gå af). Den, der bærer, hopper kun halvt så højt, og rytteren følger med op og lander på hovedet igen.
- Rettede Kaboomer-testen: den målte, om P1 endte længere til højre, men skal måle, om P1 blev kastet væk fra bomben (det kan være til begge sider).

### 2026-12-19
- **Kravling op ad klippevægge:** grib en væg (greb-knappen), og hold retningen ind mod væggen for at kravle op. Slip retningen for at hænge stille. Når man når toppen, svinger man sig op over kanten. Man kan trække makkeren op med kæden, mens man kravler.
- **Udholdenhed:** en bar over hovedet. At hænge koster lidt, at kravle koster mere, og det går dobbelt så hurtigt, når makkeren hænger i kæden. Løber den tør, slipper man. Den fyldes op, når man står på jorden. Greb på jorden (som anker) er gratis. Efter man er løbet tør, skal man have lidt tilbage, før man kan gribe i luften igen.
- Mergede `dev` ind i `main`.
- **Jump pads** (`J` i banefilen, flere `J` ved siden af hinanden = én bred pad): lander man på padden, bliver man skudt ca. 8 felter op med det samme, uanset om det er én eller begge. At gå ind på den gør ingenting. Lander kun den ene, river kæden makkeren med, så det betaler sig at time hoppet og lande sammen (`src/pad.*`).
- **Prut-mekanikken er ændret:** almindelige hop prutter ikke længere. Spiser man en kålplante (`P` i banefilen), får man 3 prutter (max 6). En prut er et dobbelthop i luften med prutsky. Ét prut-hop pr. gang man er i luften. Grønne prikker over hovedet viser, hvor mange man har. Planten gror igen efter 8 sekunder (`src/plant.*`).
- **Prutskyer:** hvert hop er prut-drevet. En grøn-brun sky blæser ud modsat hoppet (hopper man op og til højre, kommer den ud nede til venstre). Kun grafik, ingen fysik (`src/effects.*`).
- **Kaboomeren har humør:** rolig går den langsomt frem og tilbage og vender ved kanter. Ser den en spiller (ikke gennem klippe), fryser den kort, øjet bliver større og kigger på en, og et surt øjenbryn kommer frem. Så styrter den mod en. Den speeder op og bremser langsomt og løber videre et øjeblik, når den er forbi, så hopper man over den, glider den forbi. Den eksploderer kun, hvis den rører en (kort lunte). Mister den en af syne i 2 sekunder, falder den til ro. Den kan glide ud over en kant og falde ned.
- **Skub/grib** (S for spiller 1, ↓ for spiller 2): hold knappen for at holde makkeren i hånden (sker straks, når de er inden for rækkevidde, så man kan gribe en, der falder forbi). Slip hurtigt = skub op og væk. Slip efter at have holdt = kast. Skubber man en, der står på ens hoved, er det et boost lige op.
- **Spillerne er faste for hinanden:** man kan ikke gå igennem hinanden, og man kan stå og hoppe på makkerens hoved. Overlap skubbes langsomt fra hinanden i stedet for at skyde dem væk.
- 47 tests grønne.
- Mergede `bjerg` ind i `dev`: dit bjerg erstatter mit testrum. Spillere, kæde og Kaboomer bruger din tile-kollision (`CollideBox`, `IsSolidTile`). 40 tests grønne.
- Tilføjede tile `K` (Kaboomer) til banefilen.
- **Kaboomer:** firkant på to ben, går hen mod nærmeste spiller (går ikke ud over kanter), blinker i 1 sekund og eksploderer. Eksplosionen kaster spillere op og væk og river dem løs af et greb. `LaunchPlayer` skrev jeg selv (med hjælp).
- **Kæden er nu fysik:** 16 led med masse og spillerne som de tunge endeled (XPBD). Lidt elastisk (~15 % under én spillers vægt, max +35 %), dæmpede hop, gnidning mod klippen.
- **Greb:** hold Venstre/Højre Shift mod en overflade for at sidde fast, så makkeren kan hænge og svinge. Hop fra et greb på en væg sparker en væk fra væggen. Uden greb bliver man langsomt trukket ud over kanten af en, der hænger.
- **Sving:** man kan pumpe et sving, når man hænger i en stram kæde.
- Delte koden op i filer: `player`, `chain`, `enemy`, `physics`, `game`, `config`.
- Første prototype (branch `dev`): to firkanter med tyngdekraft, gulv, gå og hop, og en kæde, der ikke kan strækkes.
- raylib 5.5 som git-submodule og en Makefile, så `make run` virker på begge Macs.
- Skiftede fra C til C++ (`src/main.cpp`).
