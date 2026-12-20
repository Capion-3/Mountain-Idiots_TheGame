# Idiot Expeditions – plan (Claude, til eget brug)

Josefine valgte idé A: to idioter driver verdens dårligste bjergføringsfirma. Kunder betaler for leveringer
til toppen; pengene bruges på udstyr og nye medarbejdere. Idé B (influencere) og C (yeti-jægere) gemmes i `docs/josefine.md`.

## Loop
Main menu → **Expeditions** → **Base Camp** (penge, ry/stjerner) → **Jobs** (en bane = et job med kunde, opgave og løn)
→ Choose your idiot (kun ansatte) → klatr → **Payday** (udbetaling i dele) → tilbage til Base Camp.
Base Camp har også **Shop** (udstyr) og **Crew** (ansæt Big Bjorn, Zippy, Ace, Grumbo). **Free play** er det gamle banevalg uden penge (også testbaner).

## Penge pr. job (Payday)
- Løn for at nå toppen: `@pay` fra banefilen
- Ædelsten: 25 pr. sten
- Tid: guld (≤ `@par` sek.) +100, sølv (≤ 1,5 × par) +50
- Sikkerhedsbonus: 60 − 15 pr. gang I ryger tilbage (mindst 0)
- Heldig hjelm (udstyr): +10 % pr. niveau på det hele
Stjerner pr. bane (bedste gemmes): ★ toppen, ★ alle ædelsten, ★ guldtid.

## Jobs låses op med stjerner
Level 1: 0 ★, Level 2: 1 ★, Level 3: 3 ★, Level 4: 5 ★ (`@stars` i banefilen, standard 0).

## Udstyr (Shop), 3 niveauer hver
| Udstyr | Virkning | Kode |
|---|---|---|
| Climbing gloves | udholdenhed tømmes 20/35/50 % langsommere | Bastian: `STAMINA_*_DRAIN` × faktor |
| Spiked boots | 40/70/100 % mindre glat på is | Bastian: is-faktorer trækkes mod 1 |
| Spring boots | hop 5/10/15 % højere fart | Bastian: `JUMP_SPEED` × faktor |
| Cabbage backpack | start banen og hvert respawn med 1/2/3 prutter | Bastian: `farts` ved reset |
| Lucky helmet | +10/20/30 % udbetaling | Josefine |
Priser stiger pr. niveau. Effekterne samles i `struct Gear` på hver `Player` (begge spillere deler firmaets udstyr).

## Crew
Rudy og Bo er ansat fra start. Big Bjorn 300, Zippy 400, Ace 500, Grumbo 600. Kun ansatte kan vælges.

## Gemning
`savegame.txt` ved siden af spillet (key=value). Ignoreres af git.

## Nye banelinjer
`@pay 150`, `@par 90`, `@stars 1`, `@job Deliver a pizza to the summit hut`, `@client Hungry hikers`.

## Tegninger
Mønt, ikoner til de 5 slags udstyr, hytte til Base Camp.

## Tests
Udbetaling, stjerner, køb (penge, max-niveau), ansættelse, gem/indlæs, oplåsning, banelinjer, tæller for respawns,
udstyr virker på spilleren (hop, udholdenhed, is, prutter), app-flow (Expeditions → job → sejr → penge gemt).
