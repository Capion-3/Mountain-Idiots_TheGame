# Historie og jobs – oplæg (2026-12-20)

Oplæg til Josefine og Bastian. **Runde 1 er bygget** (2026-12-20): tekster i job 1–4, citat på jobkortet, anmeldelse på Payday, opslagstavle på Base camp, postkort efter akt 1. Job 5–12 (akt 2 og 3) er næste runde.
Tekst i spillet er på engelsk, så eksemplerne står på engelsk.

## 1. Kort sagt
**Idiot Expeditions** er verdens dårligste bjergføringsfirma. Rudy og Bo har startet det med
alle deres penge, og det eneste sikkerhedsudstyr, de havde råd til, var én kæde. Nu er de
lænket sammen. Kunderne er desperate, mærkelige eller begge dele. Målet: at gå fra
"1 stjerne på nettet" til at få **det store kontrakt-job på Mount Impossible** før det
glatte konkurrentfirma **Summit Solutions™** gør.

Tonen: tørt og fjollet, aldrig ondt. Korte tekster. Humoren kommer fra kunderne, opgaverne
og anmeldelserne, ikke fra lange scener.

## 2. Figurerne
| Figur | Rolle | Én linje |
|---|---|---|
| **Rudy** (rød) | grundlægger | "Has read half a book about mountains." |
| **Bo** (blå) | grundlægger | "Signed the papers without reading them." |
| **Big Bjorn** | crew | "Carries everything. Including grudges." |
| **Zippy** | crew | "Fast. Not in the right direction." |
| **Ace** | crew | "Has a certificate. Won't say in what." |
| **Grumbo** | crew | "Hates mountains. Hates you more." |
| **Summit Solutions™** | konkurrent | Glat firma med helikopter og slogan ("Altitude. Attitude."). Stjæler kunder. |
| **Yetien** | tilbagevendende | Ikke ond: territorial og meget sulten. Elsker pizza. Twist til sidst. |
| **Yeti Watch Club** | kunder | Tre nørder med kikkert, der altid er "så tæt på" at se yetien. |
| **Gary** | maskot | Bjerggeden (vi har den allerede som pynt) står altid på toppen før jer. |

## 3. Historien i tre akter
Banerne grupperes i "bjerge" på 4 job. Hvert bjerg slutter med et lille historie-øjeblik.

**Akt 1 – Startup (job 1–4, det vi har nu).** Små kunder, firmaet er ukendt. Slutning:
Summit Solutions™ lander med helikopter på toppen og tager billeder med *jeres* flag.
Et opslag på tavlen: *"Summit Solutions™ is now hiring. Pay: real money."*

**Akt 2 – Ry (job 5–8).** Større kunder (et filmhold, et bryllup, en museumsdirektør).
Konkurrenten stjæler et job lige før I når det; det kommer tilbage, fordi deres helikopter
blæser væk. Yetien dukker op oftere, og Yeti Watch Club begynder at betale for spor.
Slutning: et brev fra **Mount Impossible Tourist Board**: de vil åbne bjerget, og det firma,
der først leverer et skilt på toppen, får kontrakten.

**Akt 3 – Mount Impossible (job 9–12).** Is, storm, nat. Summit Solutions™ er foran hele vejen
(man ser deres skilte og efterladte kaffekopper). Sidste job: man når toppen, og yetien står
der. Twist: yetien er Mount Impossibles *rigtige* ejer, og den har bare været sulten hele
tiden. I giver den pizzaen fra job 1 (som den har ventet på). Yetien vælger jer.
Slutning: et postkort fra base camp, hvor Gary geden står på toppen. Igen.

## 4. Sådan fortælles den (godt UI og UX)
Ingen lange scener, intet man skal sidde igennem. Alt kan springes over, og alt passer i de
eksisterende paneler.

1. **Jobkortet** (Job board): kunde, opgave og et kort citat fra kunden.
2. **Anmeldelsen** (Payday): én linje fra kunden, der afhænger af stjernerne.
   0–1 ★ sur, 2 ★ blandet, 3 ★ begejstret. Det er belønningen for at spille godt, og det er sjovt at genspille for.
3. **Opslagstavlen** (Base camp): én ny note efter hvert bjerg (konkurrenten, breve, yetispor).
4. **Postkortet** efter hvert bjerg: ét billede + én linje. Enter fortsætter.

### Tekstlængder (så intet går ud af rammerne)
Sidepanelet har plads til ca. **22 tegn pr. linje** i brødtekst.

| Felt | Højst |
|---|---|
| Kunde (`@client`) | 22 tegn |
| Opgave (`@job`) | 3 linjer ≈ 60 tegn |
| Citat (`@quote`, nyt) | 3 linjer ≈ 60 tegn |
| Anmeldelse (`@review1/2/3`, nyt) | 2 linjer ≈ 44 tegn |
| Knaptekster | som i dag (testen tjekker det) |

Forslag: en test, der fejler, hvis en banefils tekster er for lange, ligesom knaptesten.

## 5. Hvad gør et job godt?
Hvert job har fem ting:
1. **En kunde** med en personlighed (én linje er nok).
2. **En last** der er sjov at forestille sig (pizza, selfiestang, brudekage, et klaver?).
3. **Én ny idé** at lære: en ny forhindring eller ting, introduceret sikkert først og så brugt svært.
4. **En rute med et valg**: en sikker vej og en hurtig vej (guldtid) – ædelstenene ligger på
   den modige vej.
5. **En anmeldelse** der belønner, hvordan det gik.

Regler (fra researchen): banerne skal kunne klares uden udstyr; højst én ny idé pr. job;
ingen nye valutaer (penge og stjerner er nok).

## 6. De fire job vi har – forslag til bedre tekster
Samme baner, kun nye tekster (passer i panelerne):

| Job | Kunde | Opgave | Citat | Anmeldelser (1★ / 2★ / 3★) |
|---|---|---|---|---|
| 1 | Hungry hikers | Deliver a pizza to the summit hut | "Extra cheese. No yeti." | "Cold pizza. Cold hearts." / "Pizza was fine. You weren't." / "Best pizza ever climbed!" |
| 2 | An influencer | Carry a selfie stick to the top. Don't ask. | "My followers need content NOW." | "Unfollowed." / "Mid. 4 likes." / "Viral!! You're in my vlog!" |
| 3 | Your boss (also you) | Plant the company flag before sunset | "We need a win. Any win." | "You're fired. (You're the boss.)" / "Acceptable. Barely." / "Employee of the month! Both of you!" |
| 4 | Yeti Watch Club | Bring hot cocoa to the night watch | "We saw it! Probably!" | "Cocoa was ice. Like the yeti." / "Warm-ish. Thanks." / "Hottest cocoa on the mountain!" |

### Job-rækkefølgen
- ~~Job 3 og 4 er byttet om~~ – **forkert fund** (jeg læste output forkert): level3 kræver 3 ★ og betaler 300,
  level4 kræver 5 ★ og betaler 400. Det er rigtigt. Testen `jobs_get_harder_pay_more_and_need_more_stars` holder øje med det.
- **Job 1 er gjort til en ren introduktion (bygget):** bue, pisk, måger og ulve er flyttet til testbanen
  `levels/sandbox.txt` ("Test: sandbox" i Free play), og job 1 og 2 har `@yeti off`.

## 7. Forslag til job 5–12
Én ny idé pr. job, så alle Bastians nye ting får en rigtig introduktion.

| Job | Bjerg/tema | Kunde | Opgave | Ny idé |
|---|---|---|---|---|
| 5 | Akt 2, **grotte (bygget)** | A film crew | Carry the big lamp to the cave film set | **Mørke + lys** og **pisken** |
| 6 | Akt 2, dag, **ulvedalen (bygget)** | Yeti Watch Club | Photograph the yeti tracks before they melt | **Ulve** (flygt op ad væggen) |
| 7 | Akt 2, skumring, **bryllupsklippen (bygget)** | A nervous bride | Get the wedding cake to the chapel. Intact-ish. | **Buen** (pile som platforme) |
| 8 | Akt 2, **storm (bygget)** | Dubious History Museum | Fetch a 'genuine' yeti tooth from the storm peak | **Yetien** for alvor + **måger** + alt det andet |
| 9 | Akt 3, storm | Mount Impossible Tourist Board | Put up the first trail sign | Alt sammen, kortere checkpoints |
| 10 | Akt 3, is | Summit Solutions™ (!) | Rescue their stuck helicopter pilot | Is + smuldrende klippe |
| 11 | Akt 3, nat | Nobody. You're on your own. | Overtake Summit Solutions™ | Kapløb (konkurrenten som "spøgelse") |
| 12 | Akt 3, top | The yeti | Deliver the pizza. Finally. | Finale |

## 8. Spørgsmål til jer
1. Kan I lide konkurrenten Summit Solutions™ og twistet med yetien som ejer af bjerget?
2. Skal historien kunne ses i Free play også, eller kun i Expeditions?
3. Skal job 1 være uden yeti, bue, pisk, måger og ulve (en ren introduktion)?
4. Skal Bastians nye ting fordeles på job 5–8 som foreslået?
5. Akt 2's ting kræver nye baner: hvem laver dem, og hvornår (efter jeres test)?

Når I har svaret, kan jeg skrive de endelige tekster ind i banefilerne og lave det, der skal bygges
(citat og anmeldelse på jobkort og Payday, opslagstavle, postkort) som en plan.
