# Einkaufsliste

**Phase 1** (sicher heizen, messen, lüften, Bedienung am Dial) umfasst die Abschnitte Steuerung, Sicherheitskette, Sensorik und Verkabelung. Alles Weitere kommt später.

Alle Geräte, die durch Entscheidungen auf der [Map](https://github.com/zisami/sauna-O-matic/issues/6) feststehen. Jedes abgeschlossene Ticket trägt seine Geräte hier ein. Preise sind Richtwerte, leer heißt unbekannt.

**Status:** ✅ entschieden · 🧪 Versuch (Rückfallebene definiert) · ⏳ entschieden, Typ oder Position noch offen

## Steuerung und Kommunikation

| Gerät | Menge | Status | Preis ca. | Quelle |
|---|---|---|---|---|
| M5Stack StampPLC (ESP32-S3) | 1 | ✅ | | Vorgabe, [Kommunikation und Firmware-Basis](https://github.com/zisami/sauna-O-matic/issues/20) |
| M5Stack PoE/Ethernet-Modul A165 (nur Daten) | 1 | ✅ | | [Kommunikation und Firmware-Basis](https://github.com/zisami/sauna-O-matic/issues/20) |
| M5Stack IO-Modul A176 | 1 | ⏳ | | möglicher Schaltausgang für die Fühlerversorgung, [Versorgung der Busgeräte im Ruhezustand](https://github.com/zisami/sauna-O-matic/issues/39) |
| M5Stack Dial v1.1 (K130-V11), Bedieneinheit neben der Tür, Versorgung 24 V an der 6–36-V-Klemme | 1 | ✅ | | Vorgabe; [ADR 0002](adr/0002-lokale-bedieneinheit-ueber-modbus.md) |
| M5Stack Unit RS485-ISO (U094), Busanschluss des Dial (galvanisch getrennt, 5 V aus dem Grove-Port des Dial) | 1 | ✅ | | [ADR 0002](adr/0002-lokale-bedieneinheit-ueber-modbus.md) |
| Halterung für den Dial neben der Tür (Eigenbau, z. B. 3D-Druck) | 1 | ⏳ | | keine offizielle Wandhalterung |
| Netzteil 24 V DC, 60 W, Hutschiene (z. B. Mean Well HDR-60-24) | 1 | ✅ | | [I/O-Belegung und Busplan](https://github.com/zisami/sauna-O-matic/issues/36); Verbrauch ca. 19 W |
| Sicherungsklemme 5 × 20 mit LED 24 V (z. B. Phoenix UT 4-HESILED 24) | 2 | ✅ | ca. 15–25 EUR gesamt | F1 Steuerung, F2 Feld, [I/O-Belegung und Busplan](https://github.com/zisami/sauna-O-matic/issues/36) |
| Feinsicherung 5 × 20 träge, 1 A und 2 A | je 2–3 | ✅ | | dto. |
| Verteilerklemme 0 V, Endhalter | 1 Satz | ✅ | | dto. |

## Sicherheitskette und Leistung

| Gerät | Menge | Status | Preis ca. | Quelle |
|---|---|---|---|---|
| Sicherheitsschütz K1: Heschen CT1-32, 4 Schließer (L1–L3, N), Spule AC/DC 24 V | 1 | ✅ gekauft | | [Sicherheitskonzept](https://github.com/zisami/sauna-O-matic/issues/18), [I/O-Belegung und Busplan](https://github.com/zisami/sauna-O-matic/issues/36) |
| Regelschütz K2: Heschen CT1-32, 3 Pole genutzt, Spule AC/DC 24 V | 1 | ✅ gekauft | | [Leistungsstellung: stufig oder stufenlos](https://github.com/zisami/sauna-O-matic/issues/19), [I/O-Belegung und Busplan](https://github.com/zisami/sauna-O-matic/issues/36) |
| Energiezähler 3-phasig, Modbus RTU (Bosytro XTM024SD), zwischen K1 und K2, Rückmeldung der Schütze | 1 | ✅ gekauft | | [I/O-Belegung und Busplan](https://github.com/zisami/sauna-O-matic/issues/36); Registertabelle offen |
| STB KSD301 140 °C, Hand-Reset | 1 | ✅ | | [Sicherheitskonzept](https://github.com/zisami/sauna-O-matic/issues/18) |
| Türkontakt (Reed) | 1 | ✅ | | [Sicherheitskonzept](https://github.com/zisami/sauna-O-matic/issues/18) |

## Sensorik

| Gerät | Menge | Status | Preis ca. | Quelle |
|---|---|---|---|---|
| Pt1000-Kabelfühler, Silikonleitung bis 180 °C, 3-Leiter, ca. 5 m (Regelfühler über dem Ofen) | 1 | ✅ | | [Sensorik: Fühler und Positionen](https://github.com/zisami/sauna-O-matic/issues/21) |
| EBYTE MA01-XDXX0400 (4 × PT100/PT1000, Modbus RTU) | 1 | ✅ | | [Sensorik: Fühler und Positionen](https://github.com/zisami/sauna-O-matic/issues/21) |
| XY-MD04 T/H-Fühler (SHT40, Modbus RTU), an einer Sitzhöhe, wählbar als Regelfühler | 1 | 🧪 | | [Sensorik: Fühler und Positionen](https://github.com/zisami/sauna-O-matic/issues/21); Rückfallebene: Pt1000 an EBYTE |
| SenseCAP S-CO2-03 (CO₂/T/H, Modbus RTU), in der Kabine bodennah neben den Absaugöffnungen, Wert über CO₂-Probe | 1 | ✅ | | [Sensorik: Fühler und Positionen](https://github.com/zisami/sauna-O-matic/issues/21), [Lüftung](https://github.com/zisami/sauna-O-matic/issues/22) |

## Verkabelung und Bedienelemente

| Gerät | Menge | Status | Preis ca. | Quelle |
|---|---|---|---|---|
| Lüfterleitung 230 V (3-adrig), je Lüfter eine eigene bis zur Hauptschalteinheit | 2 × nach Leitungsweg | ✅ | | [Lüftung: Ansteuerung und Regelgrößen festlegen](https://github.com/zisami/sauna-O-matic/issues/22); Lüfter an StampPLC-Relais R3/R4, kein Zusatzgerät |
| Busleitung geschirmt, 2 × 2 × 0,5 mm² (RS485 + 24 V) | nach Leitungsweg | ✅ | | [Sensorik: Fühler und Positionen](https://github.com/zisami/sauna-O-matic/issues/21) |
| Abschlusswiderstand 120 Ω | 2 | ✅ | | dto. |
| Abzweigdosen außen an der Kabine (Stiche zu den Fühlern) | ca. 4 | ✅ | | dto. |
| Hitzefeste Kabeldurchführungen durch die Kabinenwand | ca. 5 | ✅ | | dto. |
| Kabinentaster (hitzefest, potenzialfrei) | ≥ 1 | ⏳ | | Stoßlüften ([Lüftung: Ansteuerung und Regelgrößen festlegen](https://github.com/zisami/sauna-O-matic/issues/22)), Aufguss auslösen ([Anwesenheit: Lösung und Einsatzzweck festlegen](https://github.com/zisami/sauna-O-matic/issues/25)); Anzahl und Zuordnung in Aufguss/Wacheln offen |

## Aufguss und Duft (Ausbaustufe 2/3)

Spezifiziert, gebaut wird später. Jetzt nur Leerrohre ([Wandaufbau: Leerrohre und Durchführungen für alle Funktionen](https://github.com/zisami/sauna-O-matic/issues/30)).

| Gerät | Menge | Status | Preis ca. | Quelle |
|---|---|---|---|---|
| Kanister 10–20 l, lichtdicht, Deckel mit Saugrohr und Schnellkupplung | 1–2 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Membranpumpe 24 V, selbstansaugend, trockenlauffest | 1 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Schlauch-Dosierpumpe 24 V mit Bürsten-DC-Motor (kein Schrittmotor, sonst kein Umpolen), Viton-Schlauch, z. B. Kamoer KFS/KCS (eine pro Duft) | 5, Ausbau bis Modulkanäle minus 2 | ⏳ | ab ca. 40 USD/Stk. (KFS) | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Modbus-Ausgangsmodul 16 Kanäle, Transistorausgänge (Düfte, Wasserpumpe) | 1 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Wenderelais 24 V, 2 Umschaltkontakte (Umpolung der Duftpumpen) | 1 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Duftflasche Braunglas GL45, ca. 150–250 ml, mit Mehrfachdeckel (Sauganschluss, Belüftung) | 1 pro Duft + Reserve | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| PTFE-Schlauch 6 × 1 mm | nach Leitungsweg | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Mischstelle: T-Stücke/Seitenabzweige 4/6 mm (Tropfbewässerung, Aquaristik oder PVDF), eine Einleitung pro Duft; Rückfall POM-Block selbst gefräst | 1 Satz | ⏳ | wenige EUR (PVDF ca. 4 EUR/Stk.) | [Mischstelle: Duftleitungen in die Aufgussleitung einbinden](https://github.com/zisami/sauna-O-matic/issues/29) |
| Aufgussbrause mit Handeinguss, Zuleitung Kupfer/Biegerohr | 1 | ⏳ | | [Aufgussbrause für runden Ofen Ø 70–80 cm mit Handeinguss](https://github.com/zisami/sauna-O-matic/issues/28) |
| M5Stack Dial (Bedieneinheit an der Aufguss-Einheit) | 1 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |
| Kabinentaster „Aufguss“ | 1 | ⏳ | | [Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23) |

## Bestand (vorhanden, nicht zu kaufen)

| Gerät | Menge | Daten | Quelle |
|---|---|---|---|
| Abluftlüfter MMotors JSC VOK-T 135/100, hitzebeständig bis 150 °C, mit Rückstauklappe | 2 | 230 V, 42 W, 0,34 A, Spaltpol (kein Kondensator), IP44, Ø 100 mm | [Bestandsaufnahme](https://github.com/zisami/sauna-O-matic/issues/17) |
| LED-Streifen HASDA BYT-3528X120N-12, warmweiß, IP68, 5 m | 2 | 12 V, 120 LEDs/m | [Bestandsaufnahme](https://github.com/zisami/sauna-O-matic/issues/17) |
| LED-Netzteil LED60W-12V mit integriertem Funk-Dimmer (Schlüsselanhänger-Fernbedienung), je Streifen eines | 2 | 12 V / 5 A / 60 W, IP67, ta max. 50 °C (außerhalb der Kabine) | [Bestandsaufnahme](https://github.com/zisami/sauna-O-matic/issues/17) |

## Noch nicht entschieden

Kommt hinzu, sobald die Tickets geschlossen sind (Kandidaten aus der Recherche in Klammern):

- **Wacheln** ([Wacheln: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/24)): Ventilator, Kanal, Regler (Richtpreis 300–800 EUR)
- **Licht** ([Licht: Ansteuerung von Weiß- und RGB-Licht festlegen](https://github.com/zisami/sauna-O-matic/issues/26)): RGBW-Strip bis 125 °C, Modbus-Dimmer, Netzteil

## Erweiterungsliste (bewusst nicht in Phase 1)

- Halbleiterrelais 3 × 30 A (z. B. Carlo Gavazzi RGC3A60D30KGE), für stufenlose Leistung ([Leistungsstellung: stufig oder stufenlos](https://github.com/zisami/sauna-O-matic/issues/19))
- Drehzahlregler Sentera MVS-1-15CDM (Modbus RTU, Hutschiene, Preis auf Anfrage), für stufenlose Lüftung; Verkabelung und Hutschienenplatz vorbereitet ([Lüftung: Ansteuerung und Regelgrößen festlegen](https://github.com/zisami/sauna-O-matic/issues/22))
- Beheizte Feuchtesonde E+E HTS801, falls die XY-MD04 ausfallen ([Sensorik: Modbus-RTU-Fühler](https://github.com/zisami/sauna-O-matic/issues/11))
- QR-Codes für Düfte (in der PWA erzeugen, ausdrucken, mit dem Handy einscannen), nur als Idee ([Aufguss und Duft: Lösung wählen](https://github.com/zisami/sauna-O-matic/issues/23))
