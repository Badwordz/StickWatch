![StickWatch, smartwatch-firmware voor de M5Stack StickS3](docs/img/banner.jpg)

# StickWatch

Een smartwatch voor de **M5Stack StickS3**, liggend op je pols. Met negen wijzerplaten, acht kleurenthema's, bewegende achtergronden, defensieve wifi- en bluetooth-hulpmiddelen, een tv-afstandsbediening en meer. In het Nederlands en Engels.

[English](README.md)

![De negen wijzerplaten](docs/img/faces.png)

![Bewegende achtergronden](docs/img/motion.gif)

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
| Klok | menu | volgend kleurenthema | volgende wijzerplaat (lang: ander lettertype) |
| Menu | openen | openen | volgende |
| Lijsten | volgende regel | details (wifi) | terug |
| Infrarood | versturen | terug | volgende functie |
| Google TV | versturen | terug (niet verbonden: opnieuw koppelen) | volgende functie |
| Knop leren | volgende knop | volgende knop | terug |
| Memo | opnemen / stop | afspelen | terug |
| Stopwatch | start / stop | ronde / wissen | terug |
| Timer | start / pauze | andere tijd | terug |
| Trackers | zoeken | tag negeren | terug |
| Instellingen | wijzigen | terug | volgende |

Lang KEY2 gaat vanuit elk ander scherm naar de klok.

## Uiterlijk
- **Thema** en **Cijfers** kies je bij Instellingen, of met lang drukken op de klok. Nixie en Horizon houden hun eigen kleuren.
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
