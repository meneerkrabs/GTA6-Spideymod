# PC-analyse: GTA-6-Webshooters naast onze PS5-module

Volledige leesanalyse van de PC-mod `dreddsy/GTA-6-Webshooters` (GPL-3.0) tegenover onze onafhankelijke C-module. Alleen getallen, formules en gedrag zijn overgenomen; geen code of assets. De PC-bron is geraadpleegd als referentie voor het algemene spelidee. Geen em-dashes.


---

## Deel 1: mechanica van de PC-slingermod

Bron: `script/web_swing.template.luau` (1056 regels, hierna "L") en `script/build.py` (13 regels, hierna "B"). Regelnummers staan tussen haakjes. Alleen getallen, formules en gedrag; geen code overgenomen (GPL-3.0). Eenheden: meter, seconde, m/s, m/s2, graden tenzij anders vermeld. Z is omhoog.

## 0. Rol van build.py

- B vult in de template vier plaatsholders: `--DICTS--` (animatiedictionaries uit `patchlist.json`), `--CARRIER--` (vast model `prop_am_orn_clown_01b`, onzichtbaar), `--STRANDS--` en `--FAN--` (webmodellen uit `webmodels.json`) (B8, B9). Daarna schrijft het `web_swing.luau` en kopieert het de .wav-bestanden (B10-B12).
- Er zit geen fysica in build.py. Alle fysica staat in de template.
- Alle getallen komen volgens de header uit Fortnite (cm naar m) (L6); de TUNE-waarden zijn eigen schattingen (L21-L28).

## 1. Constantentabellen

### 1.1 F-tabel (L12-L20)

| Naam | Waarde | Betekenis en eenheid | Gebruikt (regel) |
|---|---|---|---|
| reel | 24.5 | maximale inkorting van het touw, m/s | L608 |
| reelLen | 40 | referentielengte voor de reelcurve, m | L608, L550 |
| gravity | 18 | zwaartekracht, m/s2 (niet 9.81) | L538, L577 |
| downExtra | 0.5 | extra neerwaartse versnelling tijdens zwaaien, m/s2 | L580 |
| hMax | 21 | horizontale snelheidslimiet, m/s | L493, L576 |
| inputMul | 2.5 | niet gebruikt in de template (alleen gedefinieerd) | |
| inputMulAir | 1.0 | vermenigvuldiger stuurkracht in lucht | L591 |
| inputFull | 12 | horizontale snelheid waarbij de stuurkracht volledig is, m/s | L533 |
| inputMin | 0.1 | minimale stuurfactor bij stilstand | L533 |
| noInputFriction | 1.0 | niet gebruikt | |
| attachSpeed | 5 | minimale snelheid richting anker bij vastzetten, m/s | L435 |
| jumpLen | 60 | normalisatielengte eerste sprong, m | L426 |
| jumpMax | 15 | maximale eerste opwaartse sprong, m/s | L426 |
| jumpFirst | 6 | minimale opwaartse sprong bij eerste web vanaf grond/lucht, m/s | L427 |
| jumpGround | 2 | gewicht van grondafstand in sprongformule | L426 |
| range | 48 | maximaal bereik van het richten, m | L370, L376 |
| range1 | 35 | bereik van de smalle sweep (straal 3 m), m | L376 |
| r1 | 3 | straal smalle sweep, m | L376 |
| r2 | 6 | straal brede sweep, m | L376 |
| rangeHigh | 1.8 | bereikfactor op grote hoogte | L369 |
| camOffset | 0.5 | minimale afstand van de straalstart voor de speler, m | L371 |
| walkable | 0.7 | normaal-Z-grens: een vlak met n_z gelijk aan of boven 0.7 telt als vloer, niet als anker; ook grens voor "loopbaar" bij landen | L372, L637 |
| maxWeb | 80 | web breekt boven deze lengte, m | L913-L914 |
| near | 4 | minimale afstand tot een voertuiganker, m | L372 |
| nearAim | 6 | minimale afstand tot een gewoon anker, m | L372 |
| slow | 4 | snelheidsdrempel voor "staat op de grond", m/s | L916 |
| slowTick | 0.2 | controle-interval van die teller, s | L915 |
| slowTicks, slowDots, hitKeep | 2, {0.75,0.9,0.9}, 5 | niet gebruikt | |
| carReel | 16 | inhaalsnelheid van het touw achter een auto, m/s | L550 |
| carMax | 16 | ondergrens van de horizontale snelheidslimiet bij slepen, m/s | L556 |
| carFriction | 0.2 | wrijving tijdens slepen, 1/s | L544 |
| again | 0.2 | wachttijd na loslaten voor een nieuw web, s | L995 |
| skidEnd | 6.4 | skid- en landingsdrempel, m/s | L436, L639, L646 |
| skidFriction | 2.0 | exponentiele wrijving in skid, 1/s | L590 |
| hitUp | 0.6 | normaal-Z-grens: onder 0.6 telt een botsing als muur | L558, L619 |
| rotMax | 6 | max. draaisnelheid lichaam naar touwrichting, rad/s | L659 |
| rotRamp | 0.75 | opbouwtijd van die draaisnelheid, s | L659 |
| rotAir | 2 | draaisnelheid in de lucht, rad/s | L654 |
| skidJump | 5 | opwaartse snelheid bij afspringen uit skid, m/s | L645 |
| lowPose | 0.7 | grondafstand voor "grondboog"-animatie, m | L684 |
| lowEnter, lowLeave | 1.5, 5 | in- en uitstap van lage-houding, m (hysterese) | L682 |
| rollSide | 22 | zijwaartse hoek voor links/rechts-animatie, graden | L692 |

### 1.2 TUNE-tabel (L29)

| Naam | Waarde | Betekenis | Gebruikt |
|---|---|---|---|
| accel | 8 | stuurversnelling in lucht en slepen, m/s2 | L535, L542 |
| swing | 9 | stuurversnelling langs de boog, m/s2 | L588 |
| swingTop | 26 | snelheid waarbij de boogsturing tot nul uitdooft, m/s | L588 |
| clear | 2.2 | gewenste vrije hoogte onderaan de boog, m | L607, L632 |
| short | 5 | kortste webstraal, m | L607, L610 |
| out | 2 | zwaaipunt ligt zoveel m uit de muur | L429 |
| over | 100 | niet gebruikt | |
| side | 0.65 | aandeel van de zijafstand dat uit het zwaaipunt wordt gehaald | L431 |
| sideMax | 14 | maximum van die zijcorrectie, m | L431 |
| tow | 7.5 | webstraal achter een auto, m | L550-L551 |
| towPull | 70 | maximale trekkracht van een auto, m/s2 | L554 |
| towOver | 6 | extra snelheid boven de auto tijdens inhalen, m/s | L550, L556 |
| pull | 110 | maximale trekkracht van het web in een zwaai, m/s2 | L616 |
| slack | 5 | opnemen van slap touw, m/s | L612 |
| climb | 1.5 | doorgaand optrekken richting zwaaipunt, m/s | L609 |
| calm | 1.5 | uitdoving van de zwaai in hang zonder stick, 1/s | L601 |
| calmStick | 0.5 | idem met stick, 1/s | L601 |
| tap | 0.3 | een klik korter dan dit is een tik, s | L908 |
| lift | 13 | opwaartse snelheid bij een tik, m/s | L909 |
| wait | 1.5 | minimale tijd tussen twee schoten, s | L994-L995 |

### 1.3 Reelcurve (L30-L31, L487-L492)

Stuurpunten (x = touwlengte gedeeld door 40 m, factor): (0, 0.75), (0.1, 0.75), (0.4, 0.7375), (1.0, 0.8125), (2.5, 0.842). Lineair geinterpoleerd; boven 2.5 blijft het 0.842. Reelsnelheid is dus 24.5 keer 0.74 tot 0.84, ongeveer 18 tot 20.6 m/s.

## 2. Toestanden

Modi in `W.mode`: `off`, `ready`, `swing`, `air`, `skid` (L107, L351). `W.held` betekent dat het script de speler bestuurt (L334-L348). Hang, tap, car tow en loskomen zijn deelstanden van `swing` of overgangen.

### 2.1 off en ready
Aan/uit via F8 of LB plus D-pad rechts (L798-L808, L962-L965). Een ander personage zet alles uit (L956-L959). Geen web tijdens ladderklimmen (L980, L983, L991) of in een voertuig (L972). Fire is muis links of RT (L793-L797).

### 2.2 Overnemen (take) en teruggeven (giveBack)
- Take: positie, snelheid en richting uit het spel; speler wordt onkwetsbaar en kan niet meer ragdollen (L316-L320, L334-L348). Een eventuele parachute of vrije val wordt beeindigd (L323-L330).
- Voorkeur is "carried": een onzichtbaar object draagt de speler (L180-L208, L342-L346); anders wordt snelheid gezet (L276).
- GiveBack: snelheid blijft, Z-snelheid wordt hooguit 0 (L359); 1.5 s zonder valschade (L360, L363-L365). Redenen om terug te geven: skid voorbij (L646), landing (L641), water (L941), onder de kaart Z lager dan -60 (L943), dood (L971), script uitgeladen (L1011).

### 2.3 Swing (eerste zwaai)
Start in `attach` (L411-L440):
1. Eerste sprong, alleen als het geen tow is en (er niet al gezwaaid werd of grondafstand g onder 1): sprong = klem01((lengte naar anker minus hoogteverschil minus 2 keer min(g,10)) gedeeld door 60) keer 15. Als dit boven de huidige Z-snelheid ligt, wordt die gezet; bij een eerste web vanaf de grond is het minimaal 6 m/s (L424-L428).
2. Zwaaipunt c: anker plus 2 m uit de muur (horizontale component van de normaal), daarna zijdelings verschoven met 0.65 keer de zijafstand, begrensd op 14 m, loodrecht op de looprichting (of kijkrichting bij snelheid onder 6 m/s) (L429-L431). Bij een voertuig is c gelijk aan het anker (L432).
3. Startradius r is de afstand c tot speler; vloerhoogte onthouden (L433).
4. Als de snelheid richting anker onder 5 m/s ligt (en geen tow), wordt het verschil tot 5 erbij opgeteld langs de richting naar het anker (L434-L435).
5. Cast-animatie 0.45 s (L421).

Fysica per stap (L573-L650, `step`), subdiv. n = ceil(dt keer 60) (L921):
- Versnelling in zwaai: Z = -(18 + 0.5). Stuurrichting: stick, anders 0.35 keer de huidige horizontale looprichting ("Fortnite swings on by itself"), en 0 als het touw al kalm is (L580, L586).
- Stuurversnelling = 9 keer klem01(1 min max(v op stuurrichting, 0) gedeeld door 26), langs de boog (richting geprojecteerd loodrecht op het touw) (L587-L588).
- Snelheid += a keer dt; daarna horizontale limiet (L592).
- Het touw houdt alleen vast en verkort; er is geen elastische veerkracht (L579).
- Touwverkorting: gewenste lengte = max(5, hoogte van c boven vloer min 1 min 2.2). Reelsnelheid = 24.5 keer curve(r/40) keer klem01((r minus gewenst)/4) keer klem01((tijd sinds web)/0.15). Minimaal (alleen als niet kalm) 1.5 keer klem01((r min 5)/3) keer klem01(tijd/0.5). Nieuwe r = max(min(5, r), r minus rate keer dt) (L607-L610).
- Slap touw: als afstand L kleiner is dan r, dan r = max(L, r minus 5 keer dt, 5) (L612). Als L meer dan 2.5 boven r komt, geeft het touw mee: r = max(r, L min 2.5) (L613).
- Trek: als L groter is dan r minus 0.05, extra snelheid langs het touw = rate plus klem((L minus r) keer 8, -0.4, 8) min snelheid langs touw (plus ankersnelheid bij voertuig), begrensd op 110 keer dt per stap (L614-L617).

### 2.4 Hang (kalm touw)
- Overgang naar kalm: touwleeftijd groter dan 3.5 s, of (leeftijd groter dan 0.7 s en (snelheid langs de oorspronkelijke richting onder 2 en speler voorbij het zwaaipunt in die richting) of (boogpositie groter dan 80 graden en Z-snelheid positief)) (L581-L585).
- In kalm: zwaaipunt schuift naar "thuis" (anker plus 0.6 m uit de muur, bij voertuig 0) met 3.5 m/s keer klem01((10 min snelheid)/6) keer klem01(tijd sinds kalm/1) (L595-L596). Radius groeit tot 2 m/s mee (L597).
- Zonder stick en korter touw bij de weg: snelheid wordt naar de loodlijn getrokken, tot 2.5 m/s2 (min(2.5, 6/afstand)) (L598-L600).
- Demping: snelheid relatief aan ankersnelheid vermenigvuldigd met exp(-(1.5 zonder stick, 0.5 met stick) keer (2.5 als boog boven 75 graden, anders 1) keer klem01(tijd kalm/0.6) keer dt) (L601-L602).
- Zonder stick wordt geen zelfstuurkracht meer toegevoegd (L586). Hangpose bij snelheid onder 3 en boog onder 25 graden (L688); met kalm touw bij relatieve snelheid onder 2.5 (4 om te blijven hangen) en grondafstand boven 0.5 (L680).
- Lichaam: draait richting touw, bij kalm gemengd met rechtop (L653-L669).
- Grondcontrole: snelheid onder 4 m/s en grondafstand onder 0.3 m gedurende 3 ticks van 0.2 s (en web ouder dan 0.6 s) geeft loslaten ("on the ground") (L915-L917).

### 2.5 Tap en boost
- Een tik: knop losgelaten binnen 0.3 s na het schieten en het is geen tow: Z-snelheid = max(huidig, 13), boog op 0 gezet, vlakke release (zonder kracht-formule) (L908-L909). De eerste sprong van 2.3 gaat daaraan vooraf, bij het vastzetten.
- Cooldown tussen schoten 1.5 s (L994-L995), zodat tikken achter elkaar geen eindeloze hoogte geven (L28).
- Loslaten na langer vasthouden is een gewone release (2.7).
- Camera-"boost" (schop in camerapositie) bij vastzetten en loslaten, zie 6.

### 2.6 Car tow (web aan een voertuig)
- Voertuiganker: raycast raakt entiteit die een voertuig is (L80-L86, L373). Ankerpositie wordt in lokale coordinaten onthouden en per tick teruggerekend (L416, L924-L927). Als het anker per tick meer dan 25 m verspringt of het voertuig verdwijnt, is het web "gone" en volgt een vlakke release (L927-L929, L911).
- Tow-test: het voertuig ligt ongeveer gelijk: hoogteverschil kleiner dan 5 m, of kleiner dan 0.35 keer de afstand (L407-L410). Dit wordt elke tick herbeoordeeld, ook midden in het slepen (L930).
- Bij tow: geen eerste sprong, geen aanvaarde extra snelheid, zwaaipunt gelijk aan anker, handanimatie 0 (L420, L425, L432, L435).
- Fysica (`stepTow`, L537-L572):
  - Z: -18 keer dt (L539).
  - Zijwaarts (loodrecht op de richting naar het anker): stuurkracht = klem(stick op zijrichting, -1, 1) keer 8 keer 1.5 = 12 m/s2 max; zijwaartse relatieve snelheid dooft uit met exp(-1.4 keer dt), of exp(-0.4 keer dt) als het stuurmoment groter is dan 1 (L541-L543).
  - Horizontale wrijving: exp(-0.2 keer dt) (L544).
  - Als de auto sneller is dan 3 m/s en er geen sterke stick is, drijft de speler achter de auto aan met 7 m/s2 (L546-L547).
  - Op de auto oplopen: als het touw slap is (L kleiner dan r plus 0.5) en de relatieve snelheid richting auto positief, wordt die geremd met 30 of 12 m/s2 (30 als vrije ruimte L min 4.5 kleiner is dan 0.8 keer die snelheid) (L548-L549).
  - Touwlengte: boven 7.5 m wordt ingehaald met snelheid = max(16 keer curve(r/40) min ankersnelheid-component, 6 keer 0.8 = 4.8) keer klem01((r min 7.5)/3) (L550). r daalt hiermee, valt niet onder 7.5 (L551); zit r onder 7.5, dan groeit het met 5 m/s terug tot 7.5 (L551).
  - Trek: als L groter is dan r, nodig = ankersnelheid-component plus rate plus min((L min r) keer 2.5, 8) min eigen snelheid-component; toegevoegd tot 70 keer dt (L552-L555).
  - Snelheidslimiet horizontaal: max(16, auto-snelheid plus 6 plus klem(L min r, 0, 10)) (L556).
  - Beweging via sweep (zie 4). Botsing: normaal-Z onder 0.6 en inslagsnelheid groter dan 5 m/s (bij L onder 6 relatief aan de auto) en 0.4 s sinds de vorige: geluid, muur-animatie 0.35 s; boven 14 m/s release "wall" (L558-L563, L913).
  - Grond: afstand onder 0.1 of (al slepend, onder 0.45 en Z-snelheid onder 1): op de grond gezet (0.02 m), Z-snelheid max(.,0) keer 0.5, `drag`-vlag aan (L565-L570).
  - Web te lang (boven 80 m) geeft release (L913).
- Als het voertuig na vastzetten boven hem hangt (geen tow) is het een gewone zwaai met een bewegend anker (L416-L439, L576). Daar is de horizontale limiet max(21, ankersnelheid plus 8) (L576).

### 2.7 Release en loskomen
Zie ook webChecks (L905-L919).
Triggers: knop los (tik of lange release, L908-L910), web te lang (80 m, L914), "op de grond" (L917), voertuig weg (L911), muur bij tow (L913), toggle uit (L801).

Detachmentkracht (alleen niet-"plain", dus bij gewone loslaat, L461-L470), in cm als Fortnite, uitgedrukt hier in meters per seconde na omrekening:
- g = grondafstand in cm (max 9900).
- k = 0.5 plus 0.1 keer klem01((g min 100)/500).
- s = teken(x) keer wortel(|x|), met x = (richting naar anker keer max(L keer 100, 250)) dot (snelheid keer 100).
- pull = 1.8 keer klem01((s plus 200)/1100).
- Doelsnelheid (cm/s) = snelheid keer 100 plus (0, 0, 200) plus richting naar anker keer klem(L keer 100, 300, 450) keer k keer pull.
- Z-component minimaal k keer 1150 cm/s (dus 5.75 tot 6.9 m/s).
- Daarna delen door 100 naar m/s (L469). Dit geeft dus altijd minstens 2 m/s extra omhoog plus een trek richting anker.
- Edge launch (L443-L455, L467-L468): als hij op een muur af vliegt (hoek-cosinus groter dan 0.6, L446), wordt gekeken of er nog muur is een en twee verdiepingen (3.84 m) hoger (L448-L451). De doelrichting heeft Z keer 2.5 plus 3 (L452); bij afstand kleiner dan 1.5 m extra uit de muur (L453). Snelheid 20 m/s in die richting als die Z-snelheid groter is dan het basisresultaat ("over the edge", L468). Niet bij voertuiganker (L467).
- Plain release (tik, op grond, te lang, weg): alleen snelheid behouden, geen kracht (L460).
- Na release: modus `air`, `lastDetach`, rotatie-timer reset (L472). Het losse touwuiteinde valt 0.55 s lang (L864-L870).
- Release-animatie volgt de boogpositie: grond (g onder 1) rground; boog boven 67 graden of over de rand r90; boven 22: r45 (kiest per grondafstand onder 5); boven -22: r0; boven -67: rm45; anders rm90 (L473-L479).
- Cooldown na loslaten voor nieuw web: 0.2 s (F.again, L995), plus de algemene 1.5 s tussen schoten.

### 2.8 Air (vrije vlucht)
- Versnelling: Z = -18, horizontale stuurversnelling = 8 keer 1.0 keer m, met m = 0.1 plus 0.9 keer klem01(horizontale snelheid/12) (L532-L535, L591).
- Horizontale limiet verloopt: `W.cap` daalt met 12 m/s per seconde naar 21 (L576).
- Valanimatie: Z-snelheid onder -30 geeft vrije val (L713).
- Landing: grondafstand onder 0.1 en Z-snelheid niet positief: op de grond gezet (L636). Als het oppervlak steil is (n_z onder 0.7), wordt 3 m/s horizontaal langs de normaal toegevoegd en blijft hij vallen (L637). Anders: bij snelheid boven 6.4 gaat hij naar `skid`; eronder "landed" en terug naar het spel (L638-L641).

### 2.9 Skid
- Z-snelheid op 0; horizontale wrijving exp(-2.0 keer dt); stuurversnelling 8 keer 0.5 keer m (L590).
- Blijft zolang grondafstand onder 0.8 (daarboven weer `air`) en snelheid boven 6.4 m/s (L644, L646). Eindigt bij snelheid onder 6.4 ("skid over", L646).
- Afspringen met spatie of A: Z-snelheid 5, positie 0.12 m omhoog, modus `air` (L645, L978).
- Lichaam kijkt in cameraricht (L667). Animatie op de hoek tussen snelheid en lichaam: onder 45 graden "fast", boven 135 graden "back", anders links/rechts (L698-L703). Stof elke 0.09 s bij snelheid boven 3 (L884).

## 3. Anker en raycast

### 3.1 Straalmechaniek
- Lijn-trace met vlaggen SOLID = 1+2+16 (wereld, voertuigen, objecten) voor botsing en grond (L58); TARGET = SOLID plus 256 (bomen) voor richten (L58, L373). Skip-vlag standaard 4 (zonder botsing); 1 (glas) en 2 (doorzichtig) worden niet overgeslagen, omdat overslaan van 2 hem door metalen vloeren liet vallen (L61).
- De speler zelf wordt genegeerd (L63).

### 3.2 Richten (`target`, L368-L391)
1. Bereik: far = 48 keer (1 plus 0.8 keer klem01(hoogte boven grond/30)). Dus 48 m op de grond, 86.4 m bij 30 m of meer boven de grond; tijdens richten op de grond meet hij 0 (L369, L986).
2. Straalstart: cameraposities, maar nooit achter de speler; minimaal 0.5 m voor de camera en tot op de speler (projectie van speler-camera op de kijkrichting) (L371).
3. Eerste ruwe: een rechte straal door het midden (L373).
4. Geldig anker (`ok`): afstand tot speler boven 6 m (4 m bij voertuig) en onder far; voor niet-voertuigen moet de normaal n_z kleiner zijn dan 0.7, dus alleen steile vlakken, geen vloeren (L372, L374).
5. Mislukt dit, dan twee sweeps (L376-L389): eerst straal 3 m op bereik 35 m, daarna straal 6 m op bereik 48 m (beide geschaald met far/48). Per sweep 8 stralen op een cirkel (45 graden stappen) rond de kijkrichting, volle breedte aan het einde; de reikwijdte is begrensd op de afstand van de eerste treffer plus de straal (L378-L381). Kandidaten moeten geldig zijn en voor de speler liggen (dot groter dan 0). Gekozen wordt de kleinste zijdelingse afstand tot de kijkas (L383-L385). De smalle sweep wint, de brede is terugval.
6. Richt-update elke 3e tick, en direct bij de eerste klik (L985).

### 3.3 Wat als vast geldt
- Alles in TARGET met geldige normaal telt: gebouwen, objecten, bomen, voertuigen. Skip-vlag is alleen 4 (zonder botsing): glas en doorzichtige oppervlakken geven dus wel een treffer (L61). Vloeren (n_z gelijk aan of boven 0.7) niet (L372).
- Tijdens `swing` wordt niet opnieuw gericht (L983). Elk web is dus een nieuw schot op moment dat de modus `swing` verlaten is en de cooldown van 1.5 s is verstreken (L994-L995).
- Schieten vereist: geladen drager en webstukken (L992), geen cooldown, `W.used` onwaar (een vastgehouden knop schiet slechts een keer tot loslaten, L990, L995-L996), en geen ladder.

## 4. Botsingen

### 4.1 Lichaamsmodel (`sweep`, L494-L520)
- Vijf punten: drie op de middenlijn (+0.5, 0, -0.6 m) en twee op 0.3 m zijwaarts. Straal R = 0.4 m. Tot 3 iteraties per stap (L495-L503).
- Per iteratie schiet hij vijf stralen over lengte plus 0.4 in bewegingsrichting. Dichtstbijzijnde treffer met normaal tegen de beweging in telt (L504-L506). Positie schuift tot R voor de treffer; de rest van de beweging glijdt langs het vlak (plus 0.002 weg van het vlak); de snelheidscomponent in het vlak wordt verwijderd (L508-L510).
- Hoekcorrectie: vier stralen van 0.42 m (links, rechts, vooruit, achteruit t.o.v. snelheid): bij treffer met n dot d kleiner dan -0.2 wordt de positie teruggeduwd en de snelheid in de wand weggehaald (L513-L518).

### 4.2 Gebouwen en muren
- Als de normaal n_z onder 0.6 ligt en de inslagsnelheid boven 3 m/s en 0.4 s sinds de vorige muurtik: geluid, muur-animatie 0.35 s, stofeffect, touw kalm (L619-L627). Alleen cosmetica en `calm`; de snelheid wordt al door sweep geprojecteerd. Er is geen schade en geen directe release in een gewone zwaai. Bij tow geldt hogere drempel: 5 m/s voor de animatie, 14 m/s voor release (L558-L563).
- Muur bij tow (bovengrens 14 m/s) geeft release "wall" (L913).
- Camera botst met wanden via een straal (L765-L766).

### 4.3 Grond
- `groundBelow` (L395-L406): straal 70 m naar beneden vanaf de positie; afstand g = Z min 1 min treffer-Z (voeten zitten 1 m onder het middelpunt). Is g boven 0.15 en niet in `swing`, en Z-snelheid onder 2, dan nog acht voetstralen van 2.2 m diep op offsets van ongeveer 0.1 tot 0.22 m; alleen oppervlakken met n_z boven 0.5 tellen en de kleinste afstand wordt gebruikt.
- Swing: onder 2.2 m grondafstand en Z-snelheid onder (2.2 min g) keer 3 wordt Z met 45 m/s2 omhoog gedrukt tot die grens (geen slepen) (L632). Bij g onder 0.02 wordt de positie rechtgezet en Z-snelheid niet meer negatief (L633).
- Air: landen zoals 2.8. Skid: zie 2.9.
- Hoogte Z-vloer wordt onthouden en stuurt de gewenste touwlengte (L631, L607).

### 4.4 Voertuigen
- Als anker: zie 2.6. Het voertuig is geen obstakel voor de speler tijdens `carried` (collision uit op de drager, L203), maar de sweep gebruikt SOLID inclusief voertuigen, dus tegen een voertuig botst hij net als tegen een muur (L58, L505).
- Let op: `SET_ENTITY_COORDS_NO_OFFSET` met tweede vlag false, omdat true alle voertuigen en peds in de doos zou verwijderen (L280).

### 4.5 Water
- Binnen een web: boven 0.2 ondergedompeld en Z-snelheid onder 4: Z met 40 m/s2 omhoog tot 4 m/s (L942). Zonder web (air of skid): onder meer dan 0.55 ondergedompeld en 0.5 s na de vorige release: teruggeven aan het spel (L941).

## 5. Snelheidslimieten en tijden (overzicht)

| Grootheid | Waarde | Regel |
|---|---|---|
| Horizontale limiet, vrij | 21 m/s, boven die waarde terugschalen | L493, L576 |
| Limiet bij zwaai aan een voertuig | max(21, ankersnelheid plus 8) | L576 |
| Limiet bij tow | max(16, ankersnelheid plus 6 plus min(L min r, 10)) | L556 |
| Na release (air) | limiet daalt 12 m/s per s naar 21 | L576 |
| Sturen boogkracht | stopt bij 26 m/s langs de stuurrichting | L588 |
| Verticale limiet | geen harde bovengrens; gravity 18 | L577 |
| Maximale touwlengte | 80 m, daarboven release | L914 |
| Eerste sprong | tot 15 m/s, minimaal 6 | L426-L427 |
| Tik | Z minimaal 13 m/s | L909 |
| Trek touw | 110 m/s2 (tow: 70) | L616, L554 |
| Frame-dt | begrensd op 1/240 tot 0.1 s; sub-stappen tot 60 Hz | L954, L921 |
| Skidgrens | 6.4 m/s | L639, L646 |
| Valanimatie vrije val | Z-snelheid onder -30 | L713 |
| Cooldown tussen schoten | 1.5 s (aiming-dot weg) | L994 |
| Cooldown na loslaten | 0.2 s | L995 |
| Muurtik-interval | 0.4 s | L621, L560 |
| Tap-venster | 0.3 s | L908 |
| Valschade-vrije tijd na teruggeven | 1.5 s | L360 |
| Camera-aan-ramp | 0.3 s aan, 1.0 s uit | L740 |

## 6. Camera (kort, beinvloedt de zwaai niet)

- Eigen scriptcamera (L742-L746); opbouw 0.3 s, afbouw 1 s (L740).
- Achterwaartse verschuiving "back" begrensd op -3.5 m, groter bij snelheid 4 tot 13 m/s, zijsnelheid en stijgsnelheid (L747-L750). Boost bij vastzetten: 1.6 s en -1.8 m, bij loslaten 2.4 s en -2.2 m, met curve ZOOM (0,0), (0.1625,1), (0.376,0.924), (1,0) (L438, L480, L728, L751-L754).
- FOV 80 tot 106 (breedte) afgebeeld over snelheid 0 tot 21 m/s, versoepeld met 2.5/s (L767-L769).

## 7. Lichaam en animatie

- Draaisnelheid lichaam naar touwrichting: 6 rad/s keer klem01(tijd/0.75) tijdens zwaai met grondafstand boven 1 en geen tow; 2 rad/s in lucht; 5 anders (L654-L660). Gemengd met wat versoepeling (L663).
- Uitgangshoek: als het touw onder de horizontaal komt (z kleiner dan -0.2) wordt dat begrensd (L658).
- Boogpositie (`arcAngle`): atan2 van het horizontale deel tegen Z; links/rechts-lean uit de zijcomponent; gebruikt voor animatie- en release-keuze (L673-L676).
- Animatiestappen: 45 graden bij tweehandig (hand 1), 60 graden bij eenhandig (L689); performances 4.2 s en 3.7 s (L672).

## 8. Onzekerheden en punten om te verifieren

- inputMul, noInputFriction, slowTicks, slowDots, hitKeep en TUNE.over staan in de tabellen maar worden niet gebruikt (zie 1). Het is niet uitgesloten dat dit overblijfselen zijn.
- Mijn leesresultaat van de grondcontrole (L398-L405): de precieze offsets van de acht voetstralen staan in L394 (0.22, 0.11 en 0 in verschillende combinaties); hier alleen samengevat.
- De exacte details van `edgeLaunch` (L443-L455) zijn samengevat, niet volledig gesimuleerd; de vloer van 3.84 m per verdieping is een bronwaarde.
- De waarden in de F-tabel komen volgens het commentaar uit Fortnite-bestanden (L6); de TUNE-waarden zijn schattingen van de auteur (L21).

---

## Deel 2: invoer, camera, animaties, geluid, modellen en tests

Alles hieronder is alleen gelezen uit de repo; er is niets uitgevoerd. Regelnummers verwijzen naar `script/web_swing.template.luau` (afgekort: `tpl`), tenzij anders vermeld.

## 1. Besturing

| Actie | Toetsenbord | Controller | Bron |
|---|---|---|---|
| Webschieters aan/uit | F8 (`just_pressed`) | D-pad rechts + LB tegelijk | tpl 962-964, README 9 |
| Web schieten | linkermuisknop vasthouden (virtuele toets 0x01) | RT vasthouden | tpl 793-797, 782-783, README 10 |
| Sturen | W/A/S/D | linkerstick | tpl 521-531 |
| Swing-camera aan/uit | F9 | geen | tpl 965, README 12 |
| Afspringen tijdens skid | spatie | A (INPUT_JUMP / FRONTEND_ACCEPT) | tpl 978, 782 |

Gedrag:
- **Vasthouden = swing.** Knop loslaten laat het web los (`release`, tpl 907-910). Blijft de knop ingedrukt, dan hangt de speler na de zwaai stil (`calm`, tpl 601, README 14-15).
- **Tikken = hoogte winnen.** Een tik korter dan `TUNE.tap` geeft een opwaartse stoot van `TUNE.lift` (tpl 908-909). De regel met `TUNE` is op regel 29 afgekapt in mijn uitvoer, dus de exacte waarden van `tap` en `wait` heb ik niet gezien. README 16 noemt 1,5 s tussen twee webs (`TUNE.wait`, gebruikt op tpl 994-995).
- **Cooldowns:** `TUNE.wait` (tpl 994), plus `F.again = 0.2` s na loslaten (tpl 18, 995). Een vastgehouden knop schiet opnieuw zodra de cooldown voorbij is. `W.used` voorkomt dat één druk meerdere webs geeft (tpl 990, 995-996).
- **Toggle-logica:** `toggle()` (tpl 798-808) zet `W.on`. Aanzetten speelt geluid `equip` en de equip-animatie, mits de animatie-dictionaries geladen zijn. Uitzetten midden in een zwaai zet de modus op `air` (tpl 801).
- **Combo-detectie** voorkomt dat D-pad rechts alleen telt: de combo geldt alleen als `RIGHT` niet als toets `RIGHT` is ingedrukt (tpl 962).
- **Geblokkeerde spelacties** (tpl 786, 973): aanvallen, richten en melee worden elk frame uitgezet. De parachute-knoppen worden alleen uitgezet zolang het web de speler vasthoudt (tpl 787, 974).
- **Geen webs:** op een ladder (tpl 980-991), in een voertuig (tpl 972), dood (tpl 971), of als de carrier en webmodellen nog niet klaar zijn (tpl 992-993; README 126 noemt ca. 20 s na een save).
- Richten: ray naar het midden van het scherm, daarna 8 ray-sweeps van 3 m en 6 m breed (tpl 368-391). Bereik 35 en 48 m, tot `rangeHigh` 1,8x bij hoogte (tpl 15, 369).

## 2. Camera

**Twee bronnen van het camerabeeld** (tpl 94-104):
- Zonder eigen camera leest het script de uiteindelijk gerenderde camera: `GET_FINAL_RENDERED_CAM_ROT/COORD/FOV` (tpl 95, 97).
- Met een scripted camera actief leest het de gameplay-camera: `GET_GAMEPLAY_CAM_ROT/COORD/FOV` (tpl 94, 97). De gerenderde camera zou anders het eigen resultaat teruglezen.
- De rotatie komt als drie hoeken (rx, ry, rz) uit `GET_*_CAM_ROT` met rotatievolgorde 2 (tpl 98); `basis()` maakt daar voorwaarts/rechts/omhoog-vectoren van (tpl 89-93). Als FOV ontbreekt is de standaard 50 (tpl 102).

**Hoe "het cameragetal" wordt gevonden:** er is geen scan naar een geheugenadres. Het script zoekt geen getal; het vraagt natives. Wat in de buurt komt:
- Het handvat van de eigen camera is wat `CAMERA::CREATE_CAMERA` teruggeeft, met type-hash `0x19286A9` (DEFAULT_SCRIPTED_CAMERA, tpl 743). Is het resultaat nil, 0 of -1, dan wordt `Cam.wanted` uitgezet en de log meldt "no script camera" (tpl 744).
- Alle andere camerawaarden komen uit de zes `GET_*`-natives hierboven. Als je met "cameragetal" iets anders bedoelt (bijvoorbeeld een vaste hash of constante), vind ik in de bestanden alleen deze `0x19286A9`; de hash staat hard in de code en wordt niet afgeleid.

**Cameramodel** (`camTick`, tpl 738-778, naar Fortnite's `CameraModifier_GrappleParent`, tpl 88, 727):
- Wegfade: gewicht `Cam.w` loopt in 0,3 s op en in 1,0 s af (tpl 740). Camera is alleen actief als de speler gehouden wordt (`W.held`) en `Cam.wanted` aan staat (tpl 739). Bij gewicht 0 wordt de camera vernietigd (`camOff`, tpl 731-737, 741).
- Snelheid wordt gladgestreken met snelheid 20/s (tpl 747). Camera valt naar achteren op basis van snelheid (4-13 m/s), zijdelingse snelheid (-8..8) en verticale snelheid (-24..16), begrensd op -3,5 tot 0 m (tpl 748-750).
- Een "kick" bij vangen en loslaten via `Cam.boost` met de curve `ZOOM` (`GrappleParent_Curve_ReelInZoom`, tpl 728, 751-754, gezet op tpl 438 en 480).
- Positie van de speler wordt relatief aan de gamecamera uitgevlakt (tpl 756-763), zodat ongelijke framelengtes geen trilling geven.
- Zijwaartse en opwaartse verschuiving (tpl 764), en een ray tegen muren zodat de camera er niet doorheen gaat (tpl 765-766).
- FOV: 80 tot 106 graden horizontaal, omgerekend op 16:9 en geschaald naar de basis-FOV (tpl 767-769), zacht gevolgd met 2,5/s.
- Rotatie wordt ongewijzigd van de gamecamera doorgegeven (tpl 771); de speler stuurt de blik dus nog zelf.
- Daarnaast tekent het script HUD-lijnen, een richtpunt en snelheidsstrepen via `vise.ui` (tpl 1028-1055). Dat is een tweede beeldlaag naast de camera.

## 3. Animaties en geluiden

### Animaties
- De animaties zijn Fortnite-clips `WestSausage_*` (56 bestanden, `fortnite_files.txt`). De conversie gebeurt in `converter/clips.py` (1-72; let op: de swing-logica zit in dat bestand, niet in `bodies.py`): swing-pose per plek op de boog, plus een 4 s "performance" erbovenop, plus zijwaartse lean, alles additief (docstring clips.py 2).
- Ze worden naar het GTA-VI-skelet geretarget (`converter/retarget.py` 15-20, bonenpaar-tabel) en geschreven in bestaande NPC-dansclips van `ambient@scenarios@stand...@dance@` (`converter/slots.py` 16; README 120). Per dictionary bevat een slot meerdere clips met tijdsvensters (`clips.py` 42, `ms` in 70).
- Het script start ze met `TASK::PLAY_ENTITY_SCRIPTED_ANIM` (tpl 162-171) met dict- en clip-hash uit `DICTS` (tpl 8-10, 149-152), en controleert elke 0,5 s via `IS_ENTITY_PLAYING_ANIM` of de clip nog speelt (tpl 718-724).
- Clip-id's die het script gebruikt: `equip`, `up1/up2/down1/down2`, `castskid`, `a1..a5`/`b1..b5` met `l`/`r`, `low`, `hang`, `gl1-4`, `gr1-4`, `r0/rm45/rm90/rground/r45/r45b/r45c/r90/r90b`, `fallinto/fallloop/freefall/wall`, `m_*`/`f_*` skids (clips.py 27-38, tpl 437, 472-479, 622, 680-715). Man/vrouw wordt gekozen met `IS_PED_MALE` (tpl 977).

**Vervangbaar zonder Fortnite-assets?** Beperkt:
- De dispatch is naam-gebaseerd. Eigen clips kunnen wel, maar ze moeten als `.psa` met Fortnite-bonennamen (UE-skelet) onder `work/fortnite/WestSausage_<naam>.psa` staan, want `clips.py` 5-6 leest precies die bestanden (`psa.read`) en de bonentabel in `retarget.py` 16-20 verwacht UE-namen.
- Zonder Fortnite-bestanden en zonder eigen `.psa` bouwt `convert` niet, en zonder `patchlist.json` krijgt `build.py` geen `DICTS` (build.py 5-6).
- Het script zelf heeft geen terugval naar zichtbare GTA-animaties; ontbreekt een clip, dan doet `play()` niets (tpl 164) en blijft de speler in de basispose.
- De sleuteltechniek (spelanimaties vervangen via anim.rpf) is los van Fortnite; alleen de bron-`.psa` is Fortnite.

### Geluiden
- 29 wav-bestanden uit Fortnite (`Player_Grappling_*`, `WestSausage_*`, `Sliding_Dirt_*`; `fortnite_files.txt`). `build.py` 11-12 kopieert elke `.wav` uit `config.SRC` naar `<scripts>/webswing/` en haalt de prefixen `WestSausage_` en `Player_Grappling_` van de naam.
- Eenmalig: `sound()` kiest willekeurig uit een lijst (tpl 112-119). Loops (`loopSound`, tpl 121-131): verticale/horizontale whoosh, rope stress, speed, lowest point, 3 skid-lagen, gemengd op snelheid (0-20 m/s), webhoek (20-75 graden) en weblengte (10-50 m) (tpl 132-144). Alle geluid staat op `LOUD = 0.35` (tpl 111).
- Afspelen: `vise.audio.play_at("webswing/<naam>.wav", ...)` met de luisteraar op (0,0,0), loops krijgen volume via afstand (tpl 113, 128-130, 975).
- **Vervangbaar:** ja, eenvoudig. Het script leest alleen `webswing/*.wav` op naam. Zet eigen wav's met dezelfde bestandsnamen (zonder prefix) in die map of in `config.SRC` vóór `mod.py script`. Let op dat `build.py` bestanden uit `SRC` laat overschrijven; een map met alleen eigen bestanden werkt dus ook. Geen Fortnite-asset nodig voor de runtime, wel voor de standaardset. Ontbrekende bestanden worden niet in het script gecontroleerd (geen fallback zichtbaar).
- `mod.py convert` noemt radadec.exe voor muziek (README 31, 58, 134); dat geldt voor het omzetten van Fortnite-audio, niet voor de runtime.

## 4. Modellen en webs

Alle webmodellen worden **in het bestaande `levels.rpf` van GTA VI overschreven**; ze krijgen geen nieuwe objecten (README 118, 127; `webs/webs.ps1` 1).

- Zes "gastmodellen", props die het spel nooit plaatst (`webs/hosts.json` 2, namen op regel 5, 81, 157, 239, 309, 391): `s40` = `prop_am_collect_mask_tactical_01a`, `s20` = `..._tactical_03a`, `s10` = `prop_am_collect_mask_smgrb_01a`, `s5` = `prop_am_ped_bracelet_mr1_001_01a`, `s2.5` = `prop_am_excon_ivory_pipe_01a`, `fan` = `prop_am_cs_coke_line_01a`.
- Vijf strengen van 2,5/5/10/20/40 m, plus een "fan" (de draden waarmee het web aan de muur vastzit). Het script combineert twee stukken (één van elk uiteinde) om elke afstand te dekken (tpl 210, 291-297; `make.py` 47-49).
- De strengen zijn **procedureel gemaakt** (`webs/meshes.py` 1-24: gedraaide draden, `tube`/`strand`), niet uit Fortnite. Alleen de fan komt uit het Fortnite-mesh `SpiderWebshooter_Anchor` (`make.py` 16-17, `fortnite_files.txt` laatste regel; `meshes.anchor` op regel 30).
- Zonder dat Fortnite-mesh: `wall()` geeft `[]` (make.py 16), `FAN` is leeg, `body('fan')` geeft `None` (make.py 25) en `webmodels.json` krijgt geen `fan` (make.py 48); `build.py` schrijft dan `nil` (build.py 9) en het script doet gewoon zonder wandwebben (tpl 214, 233).
- Textuur: de modellen krijgen de effen witte textuur van het spel (`make.py` 13-14); de bijbehorende texturehashes worden vervangen (make.py 34-35).
- Schrijven: `make.py` past de geometrie in de oude bytelengte met zopfli-vulling (`webs/exact.py` 1-33), schrijft ook de definities (box, bol, tekenafstand, make.py 50-56), en levert `web.patch` en `webmodels.json` (make.py 57-61). `webs.ps1` controleert eerst de SHA-256 van elke plek, schrijft de originelen naar `web_shooters.undo` en verifieert na schrijven (webs.ps1 19-44).
- Offsets en hashes in `hosts.json` gelden voor GTA VI 1.0.2.1 (README 127). Bij een andere versie weigert `webs.ps1` (regel 30) en tekent het script lijnen op het scherm (`webLine`, tpl 889-902; objAgain-fallback tpl 222).
- **De carrier:** een onzichtbaar object, `prop_am_orn_clown_01b` (build.py 8), dat de speler draagt. Het script maakt het aan met `VISE::_CREATE_OBJECT`, zet het onzichtbaar, zonder botsing en bevroren (tpl 180-208), en hecht de speler eraan (tpl 345). Zonder carrier valt het script terug op snelheid zetten (`by velocity`, tpl 342, 347).
- Particles: eigen spel-FX uit `ent_core` (`ent_dst_drugs_cocaine`, `ent_dst_polystyrene`, `ent_col_dust_gen`, `ent_anm_human_foot_kick_sand_dust`, tpl 308-315, 861, 624, 887).

## 5. Puur PC / VISE

Zonder Fortnite maar met VISE (script-loader, README 21-22):
- Alle natives lopen via `vise.native.call` met GTA V-achtige namen (tpl 35-42), en `vise.joaat`, `vise.mm3_64` (tpl 151, 187).
- Input: `vise.input.is_down/is_key_down/just_pressed` (tpl 522, 794, 963-965, 978).
- Audio: `vise.audio.play_at/stop/move/playing/listener` (tpl 113, 124-130, 975).
- UI/HUD: `vise.ui.on_hud`, `draw_line`, `draw_rect`, `viewport_size` (tpl 1028-1055). Op een render-thread zonder natives (tpl 1017).
- Tijd en levenscyclus: `vise.time.clock`, `vise.on_tick`, `vise.on_unload` (tpl 44, 953, 1010), `vise.log` (tpl 33).
- Objecten: `VISE::_CREATE_OBJECT` (tpl 193, 245).
- Toetsen F8/F9/spatie/WASD en muisknop 0x01 zijn pc-invoer; controller via `PAD::*` natives.
- Pc-/Windows-tooling: `mod.py` met `powershell` (mod.py 17), `webs.ps1`, FortniteExport.exe (.NET 10, config.py 12), `game_scarlett_master.exe` en Windows-bestandsslot (`config.running`, config.py 28-31), SixNG en OpenRage.
- Het spelgedrag zelf (fysica, touw, rays, camera, HUD) is eigen Luau-code en dus onafhankelijk van Fortnite; alleen waarden komen uit Fortnite (`F`, `CURVE`, `ZOOM`, tpl 6, 12-20, 31, 728).

Afhankelijk van Fortnite (bron): de bron-`.psa`'s, `.wav`-bestanden, het ene mesh `SpiderWebshooter_Anchor`, en gameplay-getallen als reelsnelheid, bereik en gravity (tpl 6, 12-20).

## 6. Tests

`tests/run.py` (regels 1-10) bouwt het script naar een tijdelijke map via `script/build.py`, plakt het in `tests/street.luau` en `tests/car.luau` op de plek `--SCRIPT--`, en draait dat met `luau.exe` (pad als argument). Het exitnummer is de som van de Luau-returncodes; geen drempels in Python, alleen `ok`/`FAILED` plus een gefilterde uitvoer (run.py 9). Ik heb de tests niet uitgevoerd.

### Gesimuleerde wereld (beide)
- Nep-natives in `N[...]` (street 31-86, car 33-88), een nep-`vise` (street 88-97, car 90-99), tick van 1/30 s (street 113, car 105), startklok 1000 (street 2).
- Straat: grond tot z=0 (street 7) en 21 paren torens op y=i*40; breedte x van -42..-12 en 12..42; hoogtes `40 + (i*37)%50` en `35 + (i*23)%60` (street 8) plus een eindtoren (street 9).
- Camera: start (0, -4, 2.5), pitch 0,35, yaw 0 (street 5); FOV 50 (street 41); camerapositie volgt de speler 4 m achter en 1,5 m hoger (street 118).
- Hand: lokale offset rechts 0,3, voor 0,2, omhoog 0,6 (street 65, 68); `GET_PED_BONE_COORDS` geeft een gemeten "vorig frame"-positie (street 69, 114 `SNAP`).
- Ray-test: eigen box-intersectie met normaal (street 11-28), grating-vloer van balkjes 0,1 m breed om de 0,4 m bij `GRATE` (street 36-37). Zwaartekracht 9,8 voor niet-vastgehouden speler, vloer bij z=1 (street 115-117).
- Fout als de speler in een box komt (street 121) of NaN in positie/rotatie/camera/FX (street 44, 58-59, 86). FOV moet tussen 20 en 120 liggen (street 45).
- Webcheck (street 102-108): na 0,15 s moeten zichtbare stukken de hand en muur exact dekken; toleranties: stuk niet langer dan afstand +0,05 en gat niet groter dan 0,05 m.

### street.luau, scenario's (street 125-160)
1. 22 s opstarten, F8, 1,5 s equip.
2. Eerste swing (yaw 0,35, pitch 0,5, 1,2 s vast) en een keten van 8 swings (yaw ±0,35, pitch 0,45, 1,3 s vast, 0,45 s los). Print: afgelegde afstand, topwaarde z, snelste snelheid, rays per tick (street 128).
3. Afdalen en 7 s vasthouden zonder input: print `held`, `invincible`, `attached`, `z` (street 129-130), camera-afstand (`camFar`), grootste FOV, `still rendering`.
4. Gebruikte clips: telling per clip-id (street 131), webstuklengtes en "worst end / line error" (street 133), `web end to hand: worst/mean` (street 134).
5. Hangtest: vier camerastanden `{0.35,0.55}`, `{0.35,1.0}`, `{-0.35,0.8}`, `{0.8,0.6}`, 14 s hoogte/snelheid, rust, stick 3 s vooruit (street 137-143).
6. Taps: 5 tikken van 0,12 s met 0,45 s pauze; print hoogtewinst (street 144).
7. Water: diepte 0,5 en 1,7 m (street 146-148).
8. Skydive en parachute: web moet het overnemen en zichtbaar blijven (street 62-63, 149-152).
9. Ladder: verwachte uitkomst expliciet `(false, false, true)` als drie booleans (street 153-154).
10. Landen op een grating vanaf 12 plekken (x = i*0,037, z=34, vlak op 20, val bij 60 stappen): geteld hoe vaak de speler eronder doorvalt (`fell`), verwacht 0 (street 155-157; de expliciete 0 staat niet als assert maar als print).
11. Spam: 10 s knop hameren, tel webs en hoogste hoogte (street 158-160), om te bewijzen dat taps geen onbeperkte hoogte geven (comment tpl 28).

### car.luau (car 1-123)
- Zelfde wereld, plus een auto-box 2 m x 3,6 m x 1,2 m (car 15) met `V.s` snelheid, `V.h` koers (car 11, 105).
- Scenario (car 118-123): web aan auto, auto optrekken naar 18 m/s (5 s), sturen met D (2 s), rechtuit (2 s), 32 m/s (4 s), remmen naar 0 (5 s), draaien met +0,25 en -0,25 rad/s (2 s elk), loslaten (3 s), dan grijpen terwijl de auto op 25 m/s rijdt (3 s), en "car gone" (2 s, `V.gone`). Elke halve seconde een regel met auto- en speler-positie, snelheid en afstand (car 119).
- Referentiewaarden zijn dus ingevoerd (snelheden 18/32/25 m/s, draaisnelheid 0,25, versnelling 6 en remmen 9 m/s2 in car 105); de uitvoer wordt niet automatisch vergeleken.

### Wat de tests wel en niet bewijzen
- Wel: geen crashes of NaN in de volledige tick, geen doorvallen in boxen, webstukken die kloppen met de hand/muurplek, geen eindeloze hoogte door spammen.
- Niet: echte GTA-fysica, echte natives (de nep-versies zijn mijn bron), echte animatie-/geluidsbestanden (alle `HAS_*_LOADED` geven direct `true`, street 73-74), echte `levels.rpf`-inhoud, of de pc/controller-invoer (`PAD::*` stubs geven altijd `false`/0, street 80-81).
- `run.py` 9 filtert de uitvoer op regels die beginnen met o.a. `travelled`, `hold (`, `  at rest`, `taps`, `water`, `ladder`, `landing`, `hammering`, `skydive`, `parachute`, `web end`, of een Luau-foutmelding. Alleen de returncode bepaalt slagen of falen.

## 7. Onzekerheden
- `TUNE` (tpl 29) en enkele lange regels (o.a. 84, 949) zijn in mijn leesweergave afgekapt, dus exacte waarden voor `tap`, `wait`, `lift`, `calm` en `clear` heb ik niet zelf gelezen; de README noemt `wait` = 1,5 s.
- "Cameragetal": ik heb het opgevat als het cameradescriptor of de camera-hash; als je iets anders bedoelt (een geheugenscan of berekende offset), die komt in deze bestanden niet voor.
- Er is geen kopie van code gemaakt; alleen verwijzingen.

---

## Deel 3: vergelijking PC-webshooter met PS5-module (GTA6-Spideymod)

Bronnen: `pc-webshooters/script/web_swing.template.luau` (tabellen `F` en `TUNE`, plus de swing-, tap- en release-logica), `GTA6-Spideymod/src/webswing.c`, `webswing.h`, `tests/test_webswing.py`, `README.md`.
Licentie: de PC-bron is GPL-3.0. Dit rapport bevat alleen getallen en gedrag, geen code.

Randvoorwaarden PS5: drie bewezen natives (pedpositie zetten, collisie aan/uit, heading lezen), 20 Hz tick (dt = 0,05 s), virtueel anker 7 m voor en 22 m boven de speler, geen raycast, geen animaties.

De PC-mod rekent in Fortnite-achtige eenheden (m/s, m/s2) en zijn `TUNE`-waarden zijn zelf schattingen van het Fortnite-gedrag. Het zijn dus richtwaarden, geen heilige getallen.

## 1. Zwaartekracht

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| `F.gravity = 18`. Aan de lijn komt `downExtra = 0.5` erbij, dus 18,5 m/s2 | Vrije val 18,0. Aan de lijn 16,0 | Aan de lijn 18,5 (18 + 0,5). Vrije val blijft 18,0 |

## 2. Anker en lijnlengte

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Echte raycast vanaf de camera. Bereik `range = 48` m, eerste ring `range1 = 35` m, straal `r1 = 3`, `r2 = 6`. Bij hoogte groeit bereik tot x1,8 (`rangeHigh`, volledig bij 30 m hoogte). Minimale afstand `nearAim = 6` m | Virtueel punt: 7 m voor, 22 m omhoog, afstand ca. 23,1 m. Richting is heading, of horizontale snelheid als die boven 3 m/s ligt | Geen raycast, dus vaste geometrie. Houd de lijnlengte rond 23 m (binnen 6 tot 48 m). Hoogte-afhankelijk bereik overnemen als `afstand = 23 * (1 + 0,8 * min(hoogte_boven_start, 30) / 30)`; dat is een eigen vertaling van `rangeHigh` |
| Kortste lijn `short = 5` m (`TUNE.short`) | Ondergrens 5,0 m | Gelijk, geen wijziging |
| Maximale lijn `maxWeb = 80` m: daarboven laat de web los | Klem op 60 m, geen loslaten | Bovengrens 80 m, en bij overschrijding loslaten in plaats van klemmen |
| Zwaaipunt ligt `out = 2` m van de muur af | Niet van toepassing (geen muren) | Niet over te nemen |

## 3. Zwaaien (versnelling langs de boog)

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Versnelling langs de boog `swing = 9` m/s2, lineair afnemend tot 0 bij boogsnelheid `swingTop = 26` m/s: `9 * clamp(1 - v_langs_boog / 26, 0, 1)` | Constante 9 m/s2 horizontaal richting anker, maar alleen de eerste 36 ticks (1,8 s), daarna niets | Vervang de 36-tickgrens door de afnemende factor: `9 * clamp(1 - v_naar_voren / 26, 0, 1)`. Geen vaste tijdslimiet meer |
| Zonder stickinvoer zwaait hij zelf door met 0,35 x de richting van zijn horizontale snelheid (`DefaultForwardInputAccel`) | Geen eigen voorwaartse duw; alleen de eerste 1,8 s anker-trek | Voeg 0,35 x genormaliseerde horizontale snelheid toe als richting als er geen d-pad-invoer is |
| Aanzet bij vastraken: snelheid minimaal `attachSpeed = 5` m/s. Eronder wordt aangevuld tot 5 | Altijd +6 m/s in de kijkrichting, ook als hij al snel is | Aanvullen tot 5 m/s horizontaal, niet +6 erbovenop. Voorkomt snelheidsopbouw bij snel opnieuw schieten |
| Horizontale snelheidsklem `hMax = 21` m/s (op een auto: `carMax = 16`) | Klem op 34 m/s totale snelheid (3D) | Horizontale klem 21 m/s. Verticaal los klemmen, zie punt 7 |

## 4. Sturen

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Stuurversnelling `accel = 8` m/s2 aan de lijn, schaal x1,0 in de lucht (`inputMulAir`). Invoer wordt geschaald met `inputMin = 0,1` tot `inputFull = 12` m/s: `0,1 + 0,9 * min(v_horizontaal / 12, 1)` | D-pad links/rechts: constant 12 m/s2 dwars op de ankerrichting, onafhankelijk van snelheid | 8 m/s2 in plaats van 12, met de snelheidsschaal `0,1 + 0,9 * min(v_h / 12, 1)`. Op de grond (`inputMul = 2,5`) niet relevant: wij hebben geen loopmodus |
| Sideslip-correctie: `side = 0,65` van de zijafstand tot het anker, begrensd op `sideMax = 14` m | Geen | Niet nodig bij een virtueel anker recht voor de speler |

## 5. Inhalen en inkorten van de lijn

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Inkorten met `reel = 24,5` m/s maximaal, vermenigvuldigd met een curve op lijnlengte / `reelLen = 40` m (curve zelf is een asset, onbekend), en met `clamp01((lengte - gewenst) / 4)`. Gewenst = max(`short` 5, ankerhoogte - vloer - 1 - `clear` 2,2) | 1,3 m/s inkorten, 2,4 m/s bij d-pad omhoog, -1,2 m/s bij d-pad omlaag | Eigen waarden zijn veel lager, wat een trage pendel geeft. Neem over: gewenste lengte = max(5, ankerhoogte_boven_grond - 3,2), en een inkortsnelheid die lineair loopt van 0 bij die lengte tot 12 m/s bij 4 m erboven. 24,5 m/s volledig is te agressief zonder curve; 12 is een eigen halve waarde |
| Na het eerste zwaaien blijft hij aan de lijn hangen en komt tot rust: demping `calm = 1,5` /s zonder stick, `calmStick = 0,5` /s met stick; x2,5 bij hoek boven 75 graden | Geen demping aan de lijn | Voeg `v *= exp(-1,5 * dt)` toe na de eerste zwaai (zie criteria hieronder), en 0,5 als d-pad actief is |
| "Eerste zwaai voorbij" als lijn ouder dan 3,5 s, of ouder dan 0,7 s en hij komt niet meer vooruit (voorwaartse snelheid onder 2 m/s) | Niet aanwezig | Zelfde criteria: calm na 3,5 s, of na 0,7 s als voorwaartse component onder 2 m/s |
| Slap touw: `slack = 5` m/s opname, trekkracht `pull = 110` m/s2 om de lijn gespannen te houden | Harde lengtebeperking (positie wordt direct op de bol geklemd, naar buiten gerichte snelheid weggehaald) | Behouden (harde klem is stabiel). De 110 m/s2 trek niet nodig zolang we klemmen |
| Na zwaai omhoog klimmen: `climb = 1,5` m/s | Geen | 1,5 m/s extra inkorten zolang de lijn langer is dan 5 m en geen d-pad actief is |

## 6. Tap (kort indrukken) en opnieuw schieten

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Tap = loslaten binnen `tap = 0,3` s. Dan `vz = max(vz, lift = 13)` m/s, dus zet alleen omhoog, telt niet op | Tap = onder 3 ticks (0,15 s). `vz += 9`, klem op 18 | Tapgrens 0,3 s = 6 ticks. `vz = max(vz, 13)` in plaats van +9 met klem 18 |
| Wachttijd tussen twee webs `wait = 1,5` s, zodat opeenvolgende taps geen oneindige hoogte geven. Opnieuw schieten pas na `again = 0,2` s na loslaten | `coolTicks = 14` (0,7 s) na elk loslaten | 1,5 s = 30 ticks, gerekend vanaf het schot (niet vanaf het loslaten). Daarnaast minimaal 4 ticks (0,2 s) na loslaten |

## 7. Vrije vlucht en grond

| PC-mod | Onze module nu | Over te nemen |
|---|---|---|
| Lijn laat los als hij op de grond staat met snelheid onder `slow = 4` m/s (controle elke 0,2 s, drie keer) | Niet aanwezig; web blijft zolang R2 vast is | Elke 4 ticks controleren: als hoogte boven vloer onder 0,3 m en snelheid onder 4 m/s, twee keer achter elkaar, dan loslaten |
| Grondwrijving schaatsen `skidFriction = 2,0` /s, einde bij 6,4 m/s, sprong eruit 5 m/s | Bij landen x0,93 per tick op horizontale snelheid (ca. 1,45 /s) zonder web | 2,0 /s: `v_h *= exp(-2,0 * dt)` (= 0,905 per tick) |
| Vrije val: stuurkracht `inputMulAir = 1,0` x 8 m/s2, horizontale klem 21 m/s | Geen luchtsturen zonder web | Luchtsturen via d-pad mag, 8 m/s2 met dezelfde schaal. Optioneel |
| Vloer = echte grond uit de physics | Vloer = hoogte op het moment van inschakelen (`floorZ`), blijft hetzelfde | Zie "Wat niet kan op PS5" |

## 8. Wat de tests nu afdekken

`tests/test_webswing.py` (7 tests): enable zet collisie uit en positie; zwaai gaat omhoog en vooruit en z >= 30; loslaten plus boost; cooldown blokkeert direct opnieuw schieten (15 ticks daarna weer aan); open menu negeert invoer; disable zet collisie aan. De testwaarden (cooldown 14 + 1 tick, tap-boost) moeten mee veranderen bij de nieuwe getallen. De tests dekken geen demping, geen klem op maximumsnelheid en geen grondcheck.

## Over te nemen tuning

Alle PC-getallen komen uit `F` en `TUNE`; waar een getal een eigen vertaling is, staat dat erbij.

1. Zwaartekracht aan de lijn: 18,5 m/s2 (18 + `downExtra` 0,5). Vrije val 18,0 (onveranderd).
2. Zwaaiversnelling: 9 m/s2 maal `clamp(1 - v_voorwaarts / 26, 0, 1)`. Tijdsgrens van 36 ticks vervalt.
3. Zelfdoorzwaai zonder invoer: richting 0,35 x genormaliseerde horizontale snelheid, tot de lijn "calm" is.
4. Stuurversnelling: 8 m/s2 (was 12), geschaald met `0,1 + 0,9 * min(v_h / 12, 1)`.
5. Vastraksnelheid: horizontaal aanvullen tot minimaal 5 m/s (was altijd +6).
6. Horizontale snelheidsklem: 21 m/s (was 34 m/s in 3D). Aparte verticale klem blijft nodig; houd 34 m/s voor |vz|.
7. Tap: loslaten binnen 0,3 s (6 ticks) geeft `vz = max(vz, 13)` m/s (was +9, klem 18, 3 ticks).
8. Wachttijd tussen webs: 1,5 s (30 ticks) vanaf het schot, plus minimaal 0,2 s (4 ticks) na loslaten (was 14 ticks).
9. Lijnlengte: kortste 5 m (blijft), maximaal 80 m met loslaten bij overschrijding (was klem op 60).
10. Ankerafstand: ca. 23 m, optioneel x(1 + 0,8 * min(hoogte, 30) / 30) bij hoogte (eigen vertaling van `rangeHigh` 1,8).
11. Calm-demping na eerste zwaai: `exp(-1,5 * dt)` zonder d-pad, `exp(-0,5 * dt)` met d-pad. Factor x2,5 boven 75 graden hoek. Calm start na 3,5 s, of na 0,7 s als voorwaartse snelheid onder 2 m/s.
12. Inkorten: gewenste lengte = max(5, ankerhoogte_boven_grond - 3,2). Snelheid 0 tot 12 m/s over de laatste 4 m boven die lengte (eigen halve waarde van `reel` 24,5). Klimmen 1,5 m/s extra.
13. Grondwrijving na landing: `exp(-2,0 * dt)` (= 0,905 per tick) in plaats van 0,93.
14. Loslaten op de grond: elke 4 ticks controleren, hoogte onder 0,3 m en snelheid onder 4 m/s, twee keer achter elkaar.

Volgorde van impact en risico: 7, 8 en 2 eerst (voelbaar, laag risico); 11 en 12 daarna (meer state); 10 en 14 het laatst, want die hangen af van de vloermeting (zie onder).

## Wat niet kan op PS5

1. Geen raycast: geen echt aanhechtpunt op gebouwen. Het anker blijft virtueel (7 m voor, 22 m omhoog). Bereiksvormen `r1`, `r2`, `range1`, `walkable 0,7`, `near`, `nearAim` zijn onbruikbaar.
2. Geen muur- of dakdetectie: `hitUp`, `hitKeep`, `out`, `side`, `sideMax`, loslaten bij muur en wandklimmen vervallen.
3. Geen echte grondhoogte of ondergrond: de vloer is `floorZ` van het moment van inschakelen. Over een heuvel of van een dak af valt de speler niet echt. Vloerafhankelijke tuning (`clear`, gewenste lengte, grondcheck punt 14) rekent daardoor op de startvloer.
4. Geen voertuigen vastpakken: `carReel`, `carMax`, `carFriction`, `tow`, `towPull`, `towOver` vallen weg (geen entiteitsverwijzing via bewezen natives).
5. Geen animaties: geen `play(...)`-poses (`up`, `down`, `castskid`, `gl`/`gr`), geen rotatie van het lichaam (`rotMax`, `rotRamp`, `rotAir`, `lowPose`, `rollSide`). De speler glijdt door de lucht in zijn bestaande pose.
6. Geen visuele lijn of HUD-richtstip: geen webdraad, geen aim-dot.
7. Geen camera-uitlezing: geen cameravector (`cam.f`), dus richting komt van heading of horizontale snelheid. Geen vrije richtkeuze met de rechterstick.
8. Collisie staat uit zolang de module aan is: geen botsing met gebouwen, auto's of mensen, en geen echte schaats- of landingsstatus. Positie wordt direct gezet (teleportstijl bij 20 Hz), dus geen echte physics-snelheid van het spel.
9. 20 Hz is grover dan de PC-tick: beweging gaat in stappen van `v * 0,05` m (bij 21 m/s ca. 1,05 m per stap). Tijdsgrenzen die korter zijn dan een tick (`slowTick` 0,2 s is 4 ticks) moeten naar hele ticks worden afgerond.
10. Niets hiervan is op een console bevestigd (zie README). Elk getal hierboven is een startwaarde voor tuning op de console, geen gemeten uitkomst.
