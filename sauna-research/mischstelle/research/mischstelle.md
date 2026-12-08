# Mischstelle: Duftleitungen in die Aufgussleitung einbinden

Ticket: #29 (Research), Eingang aus #23. Stand der Quellen: Herstellerunterlagen, Beständigkeitstabellen, Sicherheitsdatenblätter und Händlerseiten, abgerufen im November 2026.
Kennzeichnung: *(Schluss)* = eigene Folgerung, *(offen)* = in den Quellen nicht gefunden.

Randbedingungen aus #23: Aufguss-Einheit im Vorraum, 24-V-Membranpumpe aus dem Kanister, PTFE-Schlauch 6 × 1 mm (Innendurchmesser 4 mm) zur Brause. 5 bis 14 Düfte, je eine 24-V-Schlauchpumpe, gemeinsames Wenderelais für Vorwärts und Rückwärts. Befüllen bis zum ersten Tropfen an der Mischstelle, Zurückpumpen bis zur Marke, nie ganz leer. Dosis teils nur wenige Tropfen.

## Kurzantwort

- **Bauform: ein Verteilerblock mit durchgehendem Wasserkanal**, in den jeder Duft über einen eigenen, sehr kurzen Stichkanal mündet. Kein Sammelrohr für die Düfte vor dem Wasser, sonst mischen sich die Düfte im gemeinsamen Kanal. Werkstoff PVDF (spanbar, beständig gegen Terpene und Ethanol) oder Edelstahl 1.4404. Duftanschlüsse von oben oder seitlich, nicht von unten *(Schluss)*.
- **Keine Rückschlagventile in den Duftkanälen.** Ein Rückschlagventil sperrt genau die Richtung, in die zurückgepumpt werden soll. Die Schlauchpumpe dichtet im Stillstand selbst ab, weil immer mindestens eine Rolle den Schlauch abquetscht (Watson-Marlow). Das ersetzt Rückschlagventil und Rücksaugschutz, solange der Schlauch richtig sitzt und nicht verschlissen ist.
- **Belüftung am Verteiler** (Rückschlagventil, das Luft *hinein* lässt, oder Magnetventil), damit beim Zurückpumpen Luft statt Wasser in die Duftleitungen gezogen wird *(Schluss, im Prototyp prüfen)*.
- **Ablauf je Wurf:** Wasser an, Fluss abwarten, Duft in den laufenden Strom, Duft aus, kurz zurückziehen, Wasser läuft mindestens das Leitungsvolumen bis zur Brause nach *(Schluss)*.
- **Pumpenschlauch ist der Schwachpunkt.** Saunakonzentrate sind Ethanol mit Terpenen. Kein gängiger Pumpenschlauch ist laut Tabellen gegen beides sehr gut beständig: PharMed und Norprene gut gegen Ethanol, schlecht gegen ätherische Öle; Viton (FKM) sehr gut gegen Limonen, gegen Ethanol widersprüchlich bewertet. EOS verlangt den Wechsel des Duftschlauchs mindestens jährlich.
- **Pumpe mit Bürsten-Gleichstrommotor wählen**, nicht mit Schrittmotor: Nur ein DC-Motor dreht beim Umpolen durch das Wenderelais um. Kamoer KCM ist ein Schrittmotor und passt deshalb nicht zur Ansteuerung (a); Kamoer KFS und KCS gibt es mit 24-V-DC-Motor und Viton-Schlauch.
- **Preis Mischstelle (ohne Pumpen):** Eigenbau-Block aus PVDF mit 14 Anschlüssen ca. 100 bis 200 EUR *(Schluss)*, Kette aus PVDF-T-Stücken ab ca. 4 EUR je Stück, fertige PVDF- oder PEEK-Verteiler 150 bis 430 EUR und für diesen Zweck ungünstig.

## 1. Wie Hersteller Duft einspeisen

| Anlage | Duftpumpe | Einspeisung | Absicherung | Quelle |
|---|---|---|---|---|
| EOS Duft-Tec Quattro (Dampfbad, bis 4 Düfte) | 2 bis 4 Schlauchdosierpumpen „mit Spezialschlauch für Duftstoff“ | je Duft eine eigene Dosierleitung PTFE 4 × 1 und ein eigenes Dosierventil VA 3/8", eingeschraubt in die Dosierstelle | federbelastetes Rückschlagventil je Duft gegen zurückdrückenden Dampf und Leerlaufen bei höherer Dampfleitung | Bedienungsanleitung Duft-Tec 4 (06/10) |
| WDT/EOS AromaTec II Basic (Sauna, 1 Duft) | Schlauchpumpe | Rückschlag-/Dosierventil in der Wasserleitung, Öffnungsdruck 0,69 bar; PTFE 6 × 1 zur Ofenbrause | Duft erst ab Wasserdruck über 1,2 bar | Anleitung, siehe Vorgängerrecherche `research/aufguss-duft.md` |
| Harvia Autodose (Sauna, 1 Duft) | Schlauchpumpe (Ersatzteil „Fragrance pump“ und Ersatzschlauch), Saugschlauch 0,5 m | Magnetventil für Wasser, Duftpumpzeit 1 bis 20 s, Auslass 2,5 m auf die Steine; Art der Einmündung nicht beschrieben *(offen)* | Startverzögerung 30 min gegen kalte Steine | Installationsanleitung 2011 (CZ/EN) |
| Harvia Schlauchpumpe SPZVR-779 | Ersatzpumpe „to transfer liquids such as oils“ für Autodose, HGP und Duftpumpe ZG-900 | | | harvia.com |
| Klafs | *(offen)*, keine technische Unterlage gefunden | | | |

Folgerungen:
- Alle gefundenen Anlagen nutzen **Schlauchpumpen** für den Duft. EOS begründet das damit, dass sie kleinste Mengen auch mit Luftblasen in der Saugleitung sicher fördert.
- Mehrere Düfte führt EOS **getrennt bis zur Einspeisestelle**, jeder mit eigenem Ventil. Ein gemeinsamer Duftsammler kommt in den Unterlagen nicht vor.
- Die Hersteller-Rückschlagventile sind für Anlagen ohne Zurückpumpen gedacht. Die Anlage hier pumpt zurück, deshalb passen sie nicht *(Schluss, Abschnitt 3)*.
- EOS warnt: „Duftstoffkonzentrate sind außerordentlich aggressiv.“ Wartung: bei jedem Kanisterwechsel auf verquollenen Schlauch prüfen, Dosierschlauch mindestens jährlich wechseln, Dosierventil jährlich auf Rückschlagfestigkeit prüfen. Bei längerem Stillstand Leitungen entleeren und spülen.
- Cleopatra (NL) empfiehlt für den Schlauch seiner Duftpumpe einen Wechsel alle zwei Jahre gegen Austrocknen; Ersatzschlauch-Set 70,78 EUR.

## 2. Bauform der Mischstelle

**Grundsatz:** Der Wasserkanal läuft durch, jeder Duft hat seinen eigenen Einlass direkt am Kanal. So wäscht das Wasser jeden Einlass beim Wurf aus, und kein Duft muss durch den Kanal eines anderen *(Schluss)*.

**Variante A, Eigenbau-Verteilerblock (empfohlen):** *(Schluss)*
- Block aus PVDF (oder Edelstahl 1.4404), Längsbohrung Ø 4 mm passend zum Innendurchmesser des PTFE 6 × 1. Ein- und Ausgang über Klemmringverschraubungen für Rohr 6 mm.
- Je Duft ein Gewinde (z. B. M5) für eine Einschraubtülle oder Steckverschraubung, darunter ein Stichkanal Ø 1 mm, 3 bis 5 mm lang. Totvolumen je Stich damit ca. 2 bis 4 µl, kleiner als ein Tropfen (ca. 30 bis 50 µl).
- Länge bei 14 Anschlüssen im Raster 15 mm ca. 25 cm. Alternativ zwei Reihen versetzt.
- Teile: Steckverschraubung M5 für Rohr 4 mm aus 1.4404 mit **FKM-Dichtung**, für PTFE-Rohr freigegeben, −0,99 bis 25 bar (eHorst, Preis nur nach Login); Gewinde-Stecknippel M5 für 4 mm, 1.4404, 22,79 EUR (Contorion). Einschraubtülle M5 für Schlauch-Innendurchmesser 4 mm, 1.4571 (eHorst). Preise für PVDF-Vierkant *(offen)*, Halbzeug bei Kunststoffhändlern anfragen.
- Vorteil: kleinstes Totvolumen, alle Stiche gleich kurz, ein Bauteil. Nachteil: Bohr- und Gewindearbeit nötig.

**Variante B, Kette aus T-Stücken:**
- PVDF-T-Schlauchverbinder 4 mm, 4,11 EUR inkl. MwSt. (Landefeld, PN 10 laut Produktgruppe). Riegler-T-Stück PFA für Schlauch 4/6 mm, ca. 49 bis 58 EUR (Preisvergleich). Edelstahl-T-Steckverbinder 4 mm ca. 38 EUR (Riegler).
- Nachteil: Jedes T-Stück hat einen längeren Abzweig als ein gebohrter Stich, dazu viele Dichtstellen. PTFE sitzt auf Schlauchtüllen schlecht, weil es zu steif ist; für PTFE besser Klemmring- oder Steckverschraubungen *(Schluss)*.
- Bei 14 Düften ergibt das 14 Verbindungen in Reihe; geeignet für einen schnellen Prototyp mit 5 Düften *(Schluss)*.

**Variante C, fertige Mehrfachverteiler (geprüft, nicht empfohlen):**
- Cole-Parmer PVDF-Manifold 10 Ports, NPT-Innengewinde 1/4" Einlass, 1/8" Abgänge, 150 psi; Fisher Europa 315 bis 432 EUR. Gewinde müssen auf Schlauch adaptiert werden.
- IDEX P-151 PEEK, 7 Ports für Rohr 1/8", Bohrung 1,6 mm, 83 µl, 500 psi, 147,02 USD (IDEX-Shop); 7-Port-PEEK bei Darwin Microfluidics 157,30 bis 171,20 EUR.
- Die IDEX-Verteiler sind Sternverteiler mit 1,6 mm Bohrung. Als Wasserkanal zu eng, als Duftsammler würden sich alle Düfte im gemeinsamen Raum mischen (83 µl sind etwa zwei Tropfen) *(Schluss)*.

**Lage und Ausrichtung:** *(Schluss)*
- Mischstelle direkt hinter der Wasserpumpe (Entscheidung #23). So kommt kein Duft in die Membranpumpe, deren Membran- und Ventilwerkstoffe gegen Öle nicht geprüft sind.
- Duftanschlüsse von **oben**: Die Konzentrate sind leichter als Wasser (Dichte 0,891 g/cm³ bzw. < 1 g/cm³ laut Datenblättern). Duft bleibt dann im Stich stehen, statt in den Wasserkanal aufzusteigen. Luftblasen sammeln sich im Stich statt im Kanal.
- Verteiler möglichst am höchsten Punkt der Einheit mit Gefälle zur Brause, damit er nach dem Wurf leerläuft (AromaTec verlangt eine selbst leerlaufende Aufgussleitung). Ob das geht, hängt von der Höhe der Brause gegenüber der Einheit ab (#28, #30).

## 3. Rückschlagventile und Zurückpumpen

**Konflikt:** Ein Rückschlagventil im Duftkanal lässt nur in Richtung Wasser durch. Rückwärts pumpt die Schlauchpumpe dann gegen das geschlossene Ventil und zieht Vakuum, der Duft kommt nicht zurück in die Flasche *(Schluss)*. Ein Ventil, das sich in beide Richtungen öffnen lässt, wäre ein zusätzliches Magnetventil je Duft (14 zusätzliche Ausgänge), das passt nicht zur Kanalzahl aus #23.

**Lösung: Schlauchpumpe als Absperrung.**
- Watson-Marlow: Peristaltikpumpen brauchen keine Ventile, weil immer mindestens eine Rolle den Schlauch gegen die Bahn drückt; das verhindert Rückfluss und Heberwirkung bei stehender Pumpe und ersetzt Rückschlagventile.
- Einschränkung (US-Patent 10947966, „Peristaltic pump with controlled stop“): Toleranzen von Schlauch und Gehäuse und die Stellung der Rollen können im Stillstand einen Durchfluss an den Rollen vorbei zulassen. Die Dichtheit hängt also an Schlauchzustand und Anpressung.
- Höchster Gegendruck, den eine stehende Kamoer-Pumpe hält: *(offen)*, im Datenblatt nicht angegeben. Im normalen Betrieb ist die Leitung zur Brause offen, der Druck an der Mischstelle bleibt klein. Gefährlich ist eine verstopfte Brause, dann baut die Membranpumpe ihren Höchstdruck auf *(Schluss)*.
- Prüfung im Prototyp: Brause zuhalten, Wasserpumpe laufen lassen, Füllstand der Duftflaschen beobachten *(Schluss)*.

**Rücksaugen von Wasser beim Zurückpumpen:** *(Schluss)*
- Steht beim Zurückpumpen Wasser im Verteiler, zieht jede Duftpumpe Wasser in ihre Leitung. Ethanolhaltige Konzentrate mischen sich mit Wasser, der Duft in der Leitung wird verdünnt und beim nächsten Befüllen kommt zuerst Wasser.
- Abhilfe 1: Verteiler läuft nach dem Saunaabend leer (Gefälle zur Brause), dann ziehen die Pumpen Luft.
- Abhilfe 2: Belüftung am Verteiler. Ein Rückschlagventil mit kleinem Öffnungsdruck, Durchlass von außen nach innen, öffnet bei Unterdruck und schließt bei Wasserdruck. Entenschnabelventile öffnen ab ca. 0,5 psi (Beswick CKV), medizinische Varianten ab ≤ 25 mbar; Fluorsilikon-Ausführungen bei Vernay und McMaster-Carr. Beständigkeit des Ventilwerkstoffs gegen Terpene prüfen.
- Abhilfe 3: kleines 24-V-Magnetventil als Belüftung, braucht einen weiteren Ausgang.

**Einspeisung im freien Fall (Trichter):** *(Schluss)*
- Duftleitungen enden mit Luftspalt über einem offenen Trichter, Wasser läuft ebenfalls hinein und fließt mit Gefälle zur Brause. Rücksaugen ist physikalisch ausgeschlossen, Zurückpumpen zieht nur Luft, Rückschlagventile entfallen. Aquarien-Dosieranlagen arbeiten so.
- Voraussetzung: Trichter höher als die Brause, weil danach keine Pumpe mehr fördert. Mit der Einheit im Vorraum und der Brause über dem Ofen (#28) kaum umsetzbar. Sonst müsste der Trichter vor der Wasserpumpe sitzen; dann läuft Duft durch die Membranpumpe (Werkstoff, Verschleppung).
- Nur sinnvoll, wenn die Einheit hoch über der Brause hängen kann.

**Rückschlagventile, falls doch gewünscht** (dann ohne Zurückpumpen): PVDF-Impfventil G3/8" bis G1/2" 27,80 bis 32,80 EUR (eBay-Händler), Einspritzventil 3/8" 15,55 EUR netto (Pooltechnik), Rückschlagventil „multifix“ G 3/8, Öffnungsdruck ab 0,1 bar, ca. 33 EUR (Hug). Bei 14 Düften 220 bis 470 EUR.

## 4. Verschleppung, Totvolumen, Spülen

**Volumina:**
- Hauptleitung PTFE 6 × 1: 12,6 ml je Meter. Bei z. B. 5 m bis zur Brause stehen 63 ml in der Leitung *(Schluss, gerechnet)*.
- Duftleitung PTFE 4 × 2 (passt in Steckverschraubung 4 mm): 3,1 µl je mm, also 0,31 ml je 10 cm. Das bestimmt die Befüll- und Rückpumpzeit.
- Pumpenschläuche Kamoer: 1,6 × 4,8 mm, 2,4 × 5,6 mm oder 3,2 × 6,4 mm (KCM-Datenblatt); Viton-Schlauch bei KCS mit 0,85 mm Wand, die übrigen 1,6 mm.

**Ablauf je Wurf (Vorschlag):** *(Schluss)*
1. Wasserpumpe an, Fluss abwarten (AromaTec gibt Duft erst bei bestätigtem Wasserdruck frei).
2. Duftpumpe(n) für die Portion, in den laufenden Strom. Bei 4 mm Kanal und ca. 1 l/min fließt das Wasser mit ca. 1,3 m/s turbulent (Reynolds-Zahl ca. 5000), der Duft wird gut eingemischt.
3. Duftpumpe kurz rückwärts (Bruchteil einer Sekunde): Der Tropfen am Stich wird zurückgezogen, es tropft nichts nach und weniger Duft löst sich zwischen den Würfen. Übliche Technik beim Dosieren mit Schlauchpumpen („suck back“), hier über das Wenderelais. Da das Wenderelais alle Duftpumpen gemeinsam umpolt, nur die eben benutzten Kanäle ansteuern.
4. Wasser läuft nach, mindestens das Volumen von Mischstelle bis Brause plus Reserve. Erst danach ist der Wurf zu Ende.

**Verschleppung zwischen Düften:**
- Jeder Duft hat seinen eigenen Stich, die Düfte berühren sich nur im durchgespülten Wasserkanal.
- Restmengen: Film im Kanal und das, was aus den Stichen in das stehende Wasser diffundiert. Kurze Stiche, Anschluss von oben und Zurückziehen halten das klein *(Schluss)*.

**Spülen:** *(Schluss)*
- Nach dem Saunaabend: Spülwurf nur mit Wasser, dann Düfte zurückpumpen.
- Duftwechsel in einem Kanal: zurückpumpen, Flasche tauschen, neu befüllen. Die ersten Tropfen des neuen Dufts nicht auf die kalten Steine geben (Duftansammlung, Brandgefahr laut AromaTec), sondern über einen Spülauslass. Vorschlag: handbetätigter Dreiwegehahn hinter dem Verteiler, Stellung „Brause“ oder „Becher“, oder eine Schnellkupplung zum Abziehen.
- Bei längerem Stillstand Leitungen entleeren und spülen (EOS), Pumpenschläuche entlasten.

## 5. Werkstoffe

**Was in den Konzentraten steckt (Sicherheitsdatenblätter):**
- cosiMed Saunaduftkonzentrat Citro-Orange: Ethanol 30 bis < 40 %, Limonen 15 bis < 20 %, dazu Pinen und Terpinen; organische Lösemittel 50 bis 60 %, Wasser 40 bis 50 %; Flammpunkt 26 °C; Dichte 0,891 g/cm³; „teilweise löslich“ in Wasser.
- A. Baur Pharma Saunaaufgusskonzentrat „Stressfrei“: Ethanol 87,2 bis 99,8 %, Limettenöl 2 bis 3 % (enthält d-Limonen), Flammpunkt > 14 °C, Dichte < 1 g/cm³, mit Wasser vollständig mischbar.
- Saunaduftölset (Hornbach): Ethanol und Campher 0,1 bis 2,9 %, Flammpunkt > 14 °C.
- Ergebnis: Hauptbestandteil ist meist **Ethanol**, dazu **Terpene** (Limonen, Pinen, Campher). Beides muss jeder benetzte Werkstoff aushalten. Ein Emulgator wird in keinem der Datenblätter genannt.

**Starre Teile (Verteiler, Fittings, Leitungen):**

| Werkstoff | Ätherische Öle | Terpentin | Limonen / Zitrusöl | Ethanol | Quelle |
|---|---|---|---|---|---|
| PTFE | A | A | | A (96 %) | SCAT (20 °C, A = keine Schädigung nach > 30 Tagen) |
| PFA | | A | | A | SCAT |
| PEEK | A | A | | A | SCAT |
| Edelstahl V4A | A | A | | A | SCAT |
| PE-HD | C | B | | A | SCAT (C = unbeständig) |
| PP | C | C | | A | SCAT |
| PVDF | A | A | A (d-Limonen, Zitronen-, Orangen-, Pinienöl) | A | ISM-Tabelle 2022 |
| PVDF (Kynar) | | bis 140 °C | Zitronenöl bis 120 °C | bis 140 °C | Kynar-Tabelle (Boedeker, Höchsttemperaturen Homopolymer) |

- **Geeignet:** PTFE, PFA, PVDF, PEEK, Edelstahl 1.4404/1.4571.
- **Meiden:** PP und PE als benetzte Teile. Achtung: Der Anschluss („Connector“) der Kamoer-KCM-Pumpe ist aus PP, das Gehäuse aus PC/PA/POM (KCM-Datenblatt). Bei anderen Kamoer-Modellen den Anschlusswerkstoff prüfen *(offen)*.
- **Dichtungen:** FKM (Viton) statt NBR oder EPDM, wo Duft hinkommt. PTFE-Leitungen mit Klemmring- oder Steckverschraubungen mit FKM-Dichtung.

**Pumpenschläuche:**

| Schlauch | Ätherische Öle | Limonen | Terpentin | Ethanol | Quelle |
|---|---|---|---|---|---|
| PharMed BPT | 4 | 4 | 4 | 1 | Tabelle Saint-Gobain-Schläuche (BNL), 1 = sehr gut, 4 = nicht empfohlen |
| PharMed BPT | D | | D | C | Darwin Microfluidics nach Masterflex-Daten, 21 °C |
| Norprene A-60-G | 4 | 4 | 4 | 1 | BNL |
| Norprene | D | | D | C | Darwin nach Masterflex |
| Silikon (Platin/Peroxid) | 4 | 4 | 4 | 2 | BNL |
| Tygon F-4040-A | 3 | 3 | 2 | 2 | BNL |
| Viton (Flurane F-5500-A) | 1 | 1 | 1 | 4 | BNL |
| Viton | keine Daten | | A | A | Darwin nach Masterflex |

- Kein Schlauch ist gegen Terpene **und** Ethanol eindeutig gut. Zu Viton und Ethanol widersprechen sich die Tabellen (BNL: nicht empfohlen, Masterflex: sehr gut).
- **Tygon F-4040-A** ist der Kompromiss: laut Saint-Gobain für Kraftstoffe und Schmierstoffe, gegen Quellen und Verhärten durch Kohlenwasserstoffe, für Peristaltikpumpen geeignet, bis 74 °C. Einzelne Händler führen ihn als „nicht peristaltiktauglich“, also Größe und Verfügbarkeit für die gewählte Pumpe prüfen *(offen)*.
- Saint-Gobain schreibt im PharMed-Datenblatt selbst, dass eine vollständige Beständigkeitstabelle auf Anfrage erhältlich ist; die gefundenen Tabellen sind Richtwerte. Kamoer: „Need to check chemical compatibility or conduct immersion tests.“
- Masterflex ordnet Viton und Silikon bei der Lebensdauer im Pumpenkopf unten ein, Norprene und PharMed oben (Masterflex-FAQ).
- **Empfehlung** *(Schluss)*: Pumpe mit Viton-Schlauch als Ausgangspunkt, weil die Terpene das größere Problem für die anderen Schläuche sind; PharMed als Vergleich. Vor dem Kauf aller 14 Pumpen einen Tauchtest: Schlauchstücke 2 Wochen in den tatsächlich genutzten Konzentraten lagern, Länge, Gewicht und Härte vergleichen. Schlauchwechsel jährlich einplanen (EOS). Duftpumpen über einer Auffangwanne montieren, weil ein geplatzter Schlauch brennbare Flüssigkeit freisetzt (Flammpunkt teils unter 30 °C).

## 6. Pumpenwahl für die Ansteuerung (a)

- **Kamoer KCM:** Schrittmotor, 24 V, 0 bis 200 ml/min, BPT-Schlauch, Schlauchlebensdauer BPT 1000 h, Anschluss PP. Ein Schrittmotor dreht nicht durch Umpolen um, braucht einen Treiber. Passt nicht zu Wenderelais plus Transistorausgang (KCM-Datenblatt A/4, 2022).
- **Kamoer KFS:** Bürsten-DC 6/12/24 V oder bürstenlos 12/24 V, 1 bis 85 ml/min (Bürste), Schlauch Silikon, PharMed BPT oder „imported MasterFlex fluorine rubber tube“ (Viton), Getriebe 1:14 oder 1:196 (Kamoer-Katalog). Richtpreis ab ca. 40 USD netto (MedicalExpo, unverbindlich).
- **Kamoer KCS:** DC-Motor 24 V (Variante SC), 4 bis 99 ml/min, Schlauch Silikon, PharMed BPT oder Fluorkautschuk (Kamoer-Katalog).
- Bürstenlose Varianten drehen durch Umpolen nicht um; für das Wenderelais nur **Bürstenmotoren** *(Schluss)*.
- Kleine Dosen: Bei 10 ml/min entspricht ein Tropfen (ca. 40 µl) etwa 0,25 s Laufzeit. Langsame Untersetzung (1:196) und dünner Schlauch machen die Portion feiner *(Schluss)*.

## 7. Preise (Überblick)

| Teil | Preis | Quelle |
|---|---|---|
| PVDF-T-Schlauchverbinder 4 mm | 4,11 EUR inkl. MwSt. | Landefeld |
| PFA-T-Stück für Schlauch 4/6 mm (Riegler) | ca. 49 bis 58 EUR | Preisvergleich |
| Edelstahl-T-Steckverbinder 4 mm | ca. 38 EUR | Riegler (über Suche) |
| Gewinde-Stecknippel M5, 4 mm, 1.4404 | 22,79 EUR | Contorion |
| PVDF-Manifold 10 Ports (Cole-Parmer) | 315 bis 432 EUR | Fisher Europa |
| PEEK-Manifold 7 Ports (IDEX P-151) | 147,02 USD; 157 bis 171 EUR | IDEX, Darwin |
| PVDF-Impfventil (Rückschlag) | 27,80 bis 32,80 EUR | eBay-Händler |
| Rückschlagventil G 3/8 „multifix“ | ca. 33 EUR | Hug-Technik |
| Ersatzschlauch Duftpumpe (Cleopatra) | 70,78 EUR | cleopatra.nl |
| Kamoer KFS | ab ca. 40 USD netto | MedicalExpo |
| **Mischstelle Eigenbau-Block, 14 Anschlüsse** | **ca. 100 bis 200 EUR** | *(Schluss: Halbzeug, 14 Anschlüsse à 3 bis 10 EUR, 2 Klemmringverschraubungen, Belüftungsventil)* |
| Dreiwegehahn Spülauslass PVDF | *(offen)* | |

## Offene Punkte

- Höhe der Brause gegenüber der Einheit (#28, #30): entscheidet, ob Verteiler und Leitung leerlaufen und ob freier Fall überhaupt möglich ist.
- Welchen Gegendruck eine stehende Kamoer-Pumpe mit Viton- bzw. PharMed-Schlauch hält; Höchstdruck der gewählten Membranpumpe.
- Viton gegen Ethanol: widersprüchliche Tabellen, Tauchtest mit echten Konzentraten.
- Tygon F-4040-A in Kamoer-Größen und als Pumpenschlauch verfügbar?
- Anschlusswerkstoff der Kamoer KFS/KCS (beim KCM PP).
- Belüftungsventil: Werkstoff (Fluorsilikon, FKM) und Öffnungsdruck; Funktion im Prototyp prüfen.
- Wie Harvia Autodose und Klafs den Duft einmünden lassen: nicht dokumentiert gefunden.
- Preise für PVDF-Halbzeug und Spül-Dreiwegehahn.

## Quellen

- EOS: Bedienungsanleitung Duft-Tec 4 / Duft-Tec Quattro (06/10), https://esaunashop.com/pdf/EOS-Duft-TecQuattro-instrukcija-DE.pdf
- WDT/EOS AromaTec II Basic: über die Vorgängerrecherche `research/aufguss-duft.md` (Branch research/aufguss-duft).
- Harvia: Autodose, Instructions for installation and use (CZ/EN, 2011), https://www.sauna.cz/files/files/harvia_autodose_cz.0.pdf; Schlauchpumpe SPZVR-779, https://www.harvia.com/en/products/SPZVR-779/hose-pump-blue
- Cleopatra: Service set hose for fragrance pump, https://cleopatra.nl/en/spare-parts/cl-serviceset-slang-v-eucapomp-03-12/page/22/
- Watson-Marlow: Peristaltic pumps, how do they work?, https://www.watson-marlow.com/en-us/support/pump-principles/peristaltic-pumps-how-they-work/
- US-Patent 10947966, Peristaltic pump with controlled stop, https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10947966
- Kamoer: KCM Product Manual A/4 (2022), https://funduinoshop.com/media/pdf/8e/f4/3b/3WK082.pdf; Kamoer-Katalog (KCS, KFS), https://robu.in/wp-content/uploads/2021/12/kamoer-catalog-1.pdf; KFS bei MedicalExpo, https://www.medicalexpo.com/prod/kamoer-fluid-tech-shanghai-co-ltd/product-301647-1039119.html
- SCAT Europe: Beständigkeitstabelle Chemikalien, https://scat-europe.com/media/cf/ce/f8/1761034849/SCAT%20Bestaendigkeitstabelle%20Chemikalien.pdf
- ISM: PVDF (Kynar) Chemical Compatibility Chart, 28.10.2022, https://cdn-aorpci1.actonsoftware.com/acton/cdna/30397/f-ca6d2059-be86-479a-a730-c30909b217a0/1/1/pvdf-kynar-chemical-compatibility-chart-from-ism.pdf
- Kynar PVDF Chemical Resistance Chart (Boedeker), https://www.boedeker.com/Portals/0/Documents/kynar-pvdf-chemical-resistance-chart-boedeker-plastics.pdf
- Chemical Compatibility of the Tubing Materials (Saint-Gobain-Schläuche, bei BNL), https://www.bnl.gov/esh/shsd/pdf/compressed_gas/chem_comp_tubing_material.pdf
- Darwin Microfluidics nach Masterflex-Daten: PharMed BPT, https://blog.darwin-microfluidics.com/pharmed-bpt-chemical-compatibility-chart/; Norprene, https://blog.darwin-microfluidics.com/norprene-chemical-compatibility-chart/; Viton, https://blog.darwin-microfluidics.com/viton-chemical-compatibility-chart/
- Saint-Gobain: PharMed BPT Technical Data Sheet; Tygon F-4040-A, https://www.processsystems.saint-gobain.com/products/tygon-f-4040-lubricant-fuel-tubing
- Masterflex/Avantor: Tubing and pump systems FAQ, https://www.avantorsciences.com/ca/en/support/tech-articles/masterflex/tubing-pump-systems-faqs
- Sicherheitsdatenblätter: cosiMed Saunaduftkonzentrat Citro-Orange (sport-tec.de, Nr. 24269); A. Baur Pharma Saunaaufgusskonzentrat Stressfrei, https://media.holzland.de/docs/79032_5859576.pdf; Saunaduftölset, https://media.hornbach.de/hb/msds/as.47339105.pdf
- Verteiler und Fittings: IDEX P-151, https://www.idex-hs.com/store/product-detail/peek_manifold_assembly_7_port_for_1_8_od; Darwin 7-Port-Manifold, https://darwin-microfluidics.com/products/manifold-7-ports-1-4-28-peek; Cole-Parmer PVDF-Manifold (Fisher), https://www.fishersci.se/shop/products/pvdf-manifold-10-port-3/11705298; Landefeld T 4 PVDF, https://www.landefeld.com/artikel/en/t-hose-connector-4mm-pvdf/T%204%20PVDF; eHorst Steckverschraubung M5 FPM 1.4404, https://www.ehorst.de/en/Steckverschraubung-gerade-NonPlusUltra-M5-4-mm-FPM-FDA-Edelstahl-1-4404-1732486.html; Contorion Stecknippel M5, https://contorion.de/p/riegler-gewinde-stecknippel-m5-a-stecknippel-4-mm-es-1-4404-96596091; Riegler PFA-T-Stück (Preisvergleich), https://www.nextag.de/preisvergleich/500000221847_riegler-tschlauchverbindung-pfa-fuer-schlauch.html
- Rückschlagventile: Beswick CKV, https://datasheets.globalspec.com/ds/Beswick-Engineering/ckv/ba9f68fe-8760-44bc-9d81-ac340799d10e; Vernay Duckbill, https://vernay.com/products/check-valves/duckbill-check-valves; Hug-Technik multifix G 3/8, https://www.hug-technik.com/rueckschlagventil-multifix-bg-1-g-3-8/6659028/
