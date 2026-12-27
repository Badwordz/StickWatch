![StickWatch, smartwatch-firmware voor de M5Stack StickS3](docs/img/banner.jpg)

# StickWatch

Een smartwatch voor de **M5Stack StickS3**, liggend op je pols. Met negen wijzerplaten, acht kleurenthema's, het weer, muziek en afstandsbediening voor je telefoon, een tv-afstandsbediening en defensieve wifi- en bluetooth-hulpmiddelen. In 11 talen.

[English](README.md)

![De negen wijzerplaten](docs/img/faces.gif)

![Bewegende achtergronden](docs/img/motion.gif)

## Nieuw in 1.2

![Weer, muziek, telefoon en telefoon zoeken](docs/img/new.gif)

- **Weer** op vier pagina's: nu, regen in de komende twee uur, 24 uur en vijf dagen
- **Muziek** van je Android-telefoon zien en bedienen
- **Telefoon** als afstandsbediening: muziek, volume en camera, zonder app
- **Zoek telefoon**: het horloge laat je telefoon klinken
- **Tijd voorlezen**: houd op de klok KEY1 ingedrukt
- **Wekker** met nieuwe geluiden en nog 9 minuten, **zaklamp** en een menu dat je zelf samenstelt
- **11 talen**

## Installeren
Open **https://badwordz.github.io/StickWatch/** in Chrome of Edge op een computer en kies Install.

StickWatch staat ook op [M5Burner](https://burner.m5stack.com/firmwares?keyword=StickWatch). Bijwerken via M5Burner wist je instellingen, via de webpagina hierboven blijven ze bewaard.

Dit vervangt de firmware op je StickS3. De fabrieksfirmware zet je terug via de website van M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Wordt de StickS3 niet gevonden? Houd de resetknop aan de zijkant ongeveer 2 seconden ingedrukt tot de groene led knippert. Blijft het scherm na het installeren zwart, druk dan een keer kort op de aan/uit-knop.

## Eerste keer starten
1. Scan de QR-code op het horloge met je telefoon.
2. Kies je wifi-netwerk op de pagina die opent en vul het wachtwoord in.
3. Het horloge zet de tijd goed. Tijdzone, 12- of 24-uursklok en taal komen van je telefoon.

De taal wijzig je later bij Instellingen, Taal.

## Knoppen
| Waar | KEY1 | Lang KEY1 | KEY2 |
|---|---|---|---|
| Klok | menu | tijd voorlezen | volgende wijzerplaat (lang: ander lettertype) |
| Menu | openen | openen | volgende |
| Weer | volgende pagina | opnieuw ophalen | terug |
| Muziek | afspelen / pauze | vorige | volgende |
| Telefoon | versturen | terug (niet verbonden: opnieuw koppelen) | volgende knop |
| Zoek telefoon | laten klinken / stoppen | | terug |
| Zaklamp | wit, warm, rood | | terug |
| Wekker gaat af | uit | | nog 9 minuten |
| Lijsten | volgende regel | details (wifi) | terug |
| Infrarood | versturen | terug | volgende functie |
| Google TV | versturen | terug (niet verbonden: opnieuw koppelen) | volgende functie |
| Knop leren | volgende knop | volgende knop | terug |
| Memo | opnemen / stop | afspelen | terug |
| Stopwatch | start / stop | ronde / wissen | terug |
| Timer | start / pauze | andere tijd | terug |
| Trackers | zoeken | tag negeren | terug |
| Instellingen | wijzigen | terug | volgende |
| Menu kiezen (bij Instellingen) | aan / uit | terug | volgende |

Lang KEY2 gaat vanuit elk ander scherm naar de klok.

## Telefoon koppelen
**Afstandsbediening.** Open Telefoon op het horloge en kies **StickWatch Phone** bij de bluetooth-instellingen van je telefoon. Je hebt geen app nodig. De cameraknop stuurt volume omhoog; in de meeste camera-apps maakt dat een foto.

**Muziek en Zoek telefoon (Android).**
1. Installeer [Gadgetbridge via F-Droid](https://f-droid.org/packages/nodomain.freeyourgadget.gadgetbridge/). Neem de gewone versie; de aparte Bangle.js-versie is niet nodig.
2. Open Muziek of Zoek telefoon op het horloge.
3. Voeg in Gadgetbridge een apparaat toe en kies **Bangle.js StickWatch**.
4. Geef Gadgetbridge toegang tot je meldingen, anders ziet het horloge niet wat er speelt.

Het horloge is alleen met Gadgetbridge verbonden zolang Muziek of Zoek telefoon open is. Dat spaart de accu. Geluid van je telefoon via het horloge afspelen kan niet, want de chip heeft alleen Bluetooth LE.

## Weer en tijd voorlezen
![De vier weerpagina's](docs/img/weather-pages.png)

- **Weer** komt van [Open-Meteo](https://open-meteo.com/), zonder account. Vul je plaats in op de koppelpagina. Het horloge stuurt die plaats, afgerond op ongeveer een kilometer, alleen als je Weer opent en de gegevens ouder zijn dan een half uur, of als je zelf ververst.
- **Tijd voorlezen** gaat in het Nederlands of Engels. Bij de andere talen hoor je Engels. Van 23 tot 7 uur praat het horloge zachter.
- De **groene led** gaat uit als het horloge niet aan USB zit. Dat spaart de accu.

## Uiterlijk
- **Thema** en **Cijfers** kies je bij Instellingen. Het lettertype van de cijfers wisselt ook met lang KEY2 op de klok. Nixie en Horizon houden hun eigen kleuren.
- **Achtergrond:** Sterren, Golven, Sneeuw, Coderegen of Noorderlicht, op Toeren, Digitaal, Ringen en Woorden.
- **Beweging** loopt alleen als het scherm aan is en kost iets extra accu. Je kunt het uitzetten of alleen aan de lader toestaan. Onder 20% stopt het vanzelf.
- **Nachtrood** maakt het scherm van 23 tot 7 uur rood. Kies je 's nachts zelf een thema, dan blijft het uit tot de volgende nacht.

## Dragen
- Schijnt de infrarood-led tegen je arm? Draai de StickS3 om in de houder en zet **Scherm draaien** op de andere stand. Pols optillen draait dan mee en werkt alleen als het scherm rechtop staat.
- **Pols optillen** heeft drie standen: normaal, gevoelig en extra (standaard). Met Nachtrust aan staat het 's nachts uit. Kies een lagere stand als het horloge te vaak aangaat.
- **Stappen** tellen vanaf ongeveer 8 stappen achter elkaar, ook als het horloge slaapt.

## Infrarood
- Tv-merk wijzigen (Instellingen) stuurt meteen aan/uit van dat merk. Gaat je tv aan of uit, dan is dat het goede merk.
- Richt de kant met de IR-led (waar je het licht ziet) op de tv.
- Leren: houd de afstandsbediening op ongeveer 30 cm en druk kort. Bij Samsung, LG en de meeste andere merken is één keer genoeg, bij de rest twee keer.
- Leren: een groen bolletje bij een knop betekent dat je eigen code gebruikt wordt.
- Een Google TV-kastje heeft geen infrarood: gebruik het onderdeel Google TV (bluetooth).

## Licentie
MIT, zie [LICENSE](LICENSE). Lettertypen en bibliotheken hebben hun eigen licentie, zie [THIRD_PARTY.md](THIRD_PARTY.md).
