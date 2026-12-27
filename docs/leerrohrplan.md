# Leerrohrplan Saunakabine

Stand: Entwurf aus [Wandaufbau: Leerrohre und Durchführungen für alle Funktionen](https://github.com/zisami/sauna-O-matic/issues/30). Die Positionen fehlen noch, sie folgen aus der Grundriss-Skizze.

## Grundsätze

- **Kalte Seite:** Rohre laufen außen auf der Dämmung, also auf der kalten Seite und ohne Temperaturproblem. Normales PVC-Rohr bzw. PVC-Schlauch reicht.
- **Durch die Dämmung:** Wo eine Leitung die Dämmung durchquert, liegt sie in einem kurzen Stich aus **Metallpanzerschlauch**. Durch die Dampfsperre geht nur die Leitung, mit Silikontülle und Hochtemperatur-Alutape (bis +130 °C, kein Baumarkt-Tape). Hintergrund: [research/leerrohre-hitze.md](../research/leerrohre-hitze.md).
- **Hinter dem Paneel:** In der Hinterlüftung läuft die Silikonleitung frei zu ihrem Endpunkt. Ein Durchstich kann mehrere Punkte auf derselben Wand versorgen.
- **Leitungen:** alle in Silikonausführung.
- **Klemmstellen:** keine in der Kabine und keine in den Außenwänden. Ausnahme: die **Dose an der Abluft** im Kabinenraum, ca. 20 cm über dem Boden, geschützt ausgeführt. Sie ist Busende (120 Ω) mit dem CO₂-Fühler und einem ca. 2 m langen Stich zum Feuchte-/Temperaturfühler. Dosen gibt es nur außen an der Vorraumwand (Ofen-Dose, neben der Tür) und im Verteiler in der Werkstatt.
- **Trennung:** 230 V bzw. 400 V und Kleinspannung in getrennten Rohren.
- **Weg und Kennzeichnung:** Alle Rohre laufen über die linke Ecke (von der Tür aus gesehen) zum Verteiler in der Werkstatt. In jedem Rohr liegt ein Zugdraht, jedes Rohr ist an beiden Enden beschriftet.
- **Elektronik:** sitzt nur im Verteiler. Die Ofen-Dose ist passiv.
- **Wacheln:** Zwei Wandfelder (Ansaugen oben, Auslass auf Körperhöhe) bleiben frei von Leitungen und Riegeln. Sie werden vermessen und fotografiert, damit man sie später ausschneiden kann.

## Rohre

| # | Art | Größe | von → nach | Inhalt | Status | Lage |
|---|---|---|---|---|---|---|
| L1 | Last | M32 | Verteiler → Ofen | Zuleitung Ofen 5 × 2,5 mm² | belegt | offen |
| L2 | Last | M25 | Verteiler → Lüfter | 2 Lüfterleitungen, je eigene Leitung | belegt | offen |
| L3 | Last | M25 | Verteiler → Platz für Wachel-Ventilator | 230 V | Reserve | offen |
| K1 | Kleinspannung | M25 | Verteiler → Ofen-Dose (Vorraumwand außen) | RS485 und 24 V; STB-Leitung; Pt1000 3-adrig | belegt | offen |
| K2 | Kleinspannung | Panzerschlauch | Ofen-Dose → Decke über dem Ofen | Pt1000, STB (KSD301) | belegt | offen |
| K3 | Kleinspannung | M25 | Ofen-Dose → neben der Tür (Vorraum) | Bedieneinheit, Reed (Tür öffnet nach außen, Reed außen) | belegt | offen |
| K4 | Kleinspannung | M25 | Ofen-Dose → Aufguss-Einheit (Vorraum) | RS485, 24 V | Reserve | offen |
| K5 | Kleinspannung | M32 | Verteiler → Bank gegenüber der Tür | XY-MD04, Tasterfeld, Licht unter der Bank | belegt / Reserve | offen |
| K6 | Kleinspannung | M32 | Verteiler → Bank links | XY-MD04 (2 Höhen), Tasterfeld, Licht unter der Bank, CO₂ bodennah | belegt / Reserve | offen |
| K8 | Kleinspannung | M25 | Verteiler → Decke | 1 × Licht | Reserve | offen |
| K9 | Kleinspannung | M25 | Verteiler → Wachelfeld | Wacheln | Reserve | offen |
| H1 | Hüllrohr Metall | Ø 28–35 mm | Vorraumwand, auf der Ofenachse | Aufgussleitung (Kupfer 15/18 oder PTFE) | Reserve | Höhe offen |
| H2 | Hüllrohr Metall | Ø 28–35 mm | ca. 30 cm unter H1 | Ausweichlage für H1 | Reserve | Höhe offen |

Die Nummer K7 ist frei: Der CO₂-Fühler läuft in K6 mit.

## Leitungen

- **Bus (RS485 + 24 V), Bereich außerhalb der Dämmung:** Netzwerk-Verlegekabel Cat 6 S/FTP, Mantel aus PVC oder LSZH.

  | Paar | Belegung |
  |---|---|
  | 1 | A/B |
  | 2 | 24 V |
  | 3 | 0 V |
  | 4 | frei |

  Schirm einseitig im Verteiler aufgelegt, 120 Ω an beiden Enden der Linie. Gilt für K1 und für die Zuleitungen zu den Bankrohren.
- **Fühler in der Kabine:** mit der eigenen Leitung des Fühlers durch den Panzerschlauch-Stich. Die Verbindung zum Cat-Kabel liegt auf der kalten Seite: gelötet, mit Schrumpfschlauch, schlank genug, um durch das Rohr zu passen. Im Verteiler bleibt eine Reserveschlaufe, damit man Fühler und Verbindung zum Tausch in die Kabine ziehen kann.
- **Pt1000 und STB über dem Ofen:** Kabelfühler mit Silikonleitung ab Werk, STB mit Silikon-Einzeladern (SiF), beide im Panzerschlauch bis zur Ofen-Dose. Ab dort normale Leitung zum Verteiler.

## Dosen

- **Ofen-Dose:** außen an der Vorraumwand, nahe am Ofen. Passiver Klemmpunkt für den RS485-Abzweig und den Übergang zu K2, K3 und K4. Das Pt1000-Modul EBYTE MA01 bleibt im Verteiler.
- **Dose neben der Tür (Vorraum):** Bedieneinheit und Reed. Ein Not-Aus ist nicht vorgesehen.

## Offen

- Grundriss, Deckenschräge, Lage von Bänken, Fenster, Zuluft, Abluft und Lüftern (Skizze folgt). Daraus ergibt sich die Spalte „Lage“ und die Höhe von H1 und H2.
- Lage der vorhandenen weißen LED-Streifen und ihrer Netzteile.
- Zeichnung: Grundriss, Wandabwicklungen, Seitenansicht der Schräge. Sie wird als SVG und DXF aus einer Datendatei erzeugt.

## Bus

Eine Linie, 9600 8N1: Dial (120 Ω) – K3 – Ofen-Dose (nur durchverbunden) – K1 – Verteiler (StampPLC, EBYTE, Energiezähler) – K6 – Dose an der Abluft (120 Ω). Details in [I/O-Belegung und Busplan StampPLC](https://github.com/zisami/sauna-O-matic/issues/36).
