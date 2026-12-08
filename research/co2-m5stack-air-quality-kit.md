# CO₂-Fühler: M5Stack Air Quality Kit (SCD40/SEN55) prüfen

Stand: 2026-11-25. Frage aus [Issue #35](https://github.com/zisami/sauna-O-matic/issues/35). Vorgaben: [Sensorik #21](https://github.com/zisami/sauna-O-matic/issues/21) (S-CO2-03 bodennah in der Kabine, RS485-Strang, StampPLC Master, 9600 8N1), [Lüftung #22](https://github.com/zisami/sauna-O-matic/issues/22) (Schwellen 1000/1300 ppm, harter Grenzwert ca. 2000 ppm), [ADR 0001](../docs/adr/0001-eigene-firmware-stampplc-fuehrt-ablaeufe.md) (StampPLC autark), [Leerrohrplan](../docs/leerrohrplan.md) (CO₂ läuft in K6 mit).

Legende: **[DB]** = Herstellerdatenblatt bzw. Herstellerdoku selbst gelesen. **[Shop]** = Preis aus dem Herstellershop, Stand heute. **[Snippet]** = nur Such-Auszug, Original nicht geöffnet. **[Schätzung]** = eigene Bewertung, keine Quelle.

---

## 1. Empfehlung

**Das Kit passt nicht.** Eine M5Stack-Lösung **passt mit Umbau**: nur der CO₂-Sensor als **Unit CO2L (SCD41)**, an einem eigenen Modbus-Slave (Atom + Atomic RS485 Base) außen an der Kabine. Sie hat mehr Temperaturreserve als der S-CO2-03 (60 °C statt 50 °C), braucht aber eigene Firmware und ein Gehäuse. Der SenseCAP S-CO2-03 bleibt die einfachere Lösung, wenn die Messung am Boden unter 50 °C bleibt.

---

## 2. Kernaussagen

1. **Das Kit ist nur für 0–40 °C freigegeben.** M5Stack nennt für das Air Quality v1.1 eine Betriebstemperatur von 0–40 °C; versorgt wird es über USB-C und einen eingebauten 600-mAh-Akku (3,7 V). Bodennah in der Kabine bzw. im Abluftkanal ist das zu knapp, und ein Li-Akku gehört nicht in eine beheizte Kabine. [DB: M5Stack Docs Air Quality v1.1](https://docs.m5stack.com/en/core/Air_Quality_v1.1)
2. **Das Kit hat kein RS485.** Es gibt einen einzigen Grove-Port (HY2.0-4P, PORT.A: GND, 5 V, G13, G15). Die Werkfirmware schickt Daten per WLAN in die M5Stack-Cloud (EZDATA). Anbindung per WLAN/MQTT widerspricht der Modbus-Vorgabe und der Autarkie laut ADR 0001: Fällt das WLAN aus, fehlt die Regelgröße der Lüftung. [DB: M5Stack Docs Air Quality v1.1](https://docs.m5stack.com/en/core/Air_Quality_v1.1)
3. **SCD40 ist nur bis 2000 ppm spezifiziert, SCD41 bis 5000 ppm.** SCD40: 400–2000 ppm, ±(50 ppm + 5 % vom Messwert). SCD41: 400–1000 ppm ±(50 ppm + 2,5 %), 1001–2000 ppm ±(50 ppm + 3 %), 2001–5000 ppm ±(40 ppm + 5 %). Ausgabebereich beider: 0–40 000 ppm. Die Schwellen 1000/1300 ppm liegen beim SCD40 im spezifizierten Bereich, der harte Grenzwert von ca. 2000 ppm genau an dessen Rand. Für einen Fühler, der den Grenzwert sicher erkennen soll, ist der **SCD41** die richtige Variante. [DB: Sensirion SCD4x Datasheet v1.7, April 2025, Tab. 1](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf)
4. **Der SCD4x verträgt mehr Wärme als der S-CO2-03.** SCD4x: Betrieb −10–60 °C, 0–95 %RH **nicht kondensierend**, Lagerung kurzzeitig −40–70 °C. S-CO2-03: 0–50 °C „due to CO2 sensor limitations“, 0–85 %RH ohne Kondensation. Ein SCD41 bodennah hat also 10 K mehr Reserve. Beide dürfen nicht betaut werden; gegen Aufgussdampf schützt keiner von beiden. [DB: SCD4x Datasheet v1.7, Tab. 5](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf); [DB: S-CO2-03 Datenblatt, Kap. 3](CO2_Sensor_Datasheet(S-CO2-03).pdf)
5. **Der SEN55 ist der schwächste Teil.** Absolutgrenzen −10–50 °C und 0–90 %RH nicht kondensierend, empfohlen 10–40 °C und 20–80 %RH; „must not be exposed towards condensing conditions at any time“. Er hat einen Lüfter, der Kabinenluft durch den Sensor saugt. Feinstaub, VOC und NOx sind für die Lüftung keine Regelgröße; VOC reagiert auf Holz und Aufgussöle und liefert nur einen relativen Index. **Ballast.** [DB: Sensirion SEN5x Datasheet, Version 2, März 2022, Kap. 2.5.1](https://sensirion.com/resource/datasheet/sen5x)
6. **ASC (Selbstkalibrierung) funktioniert in der Kabine nur eingeschränkt.** Sie ist ab Werk an und nimmt an, dass der Sensor nach jeder Woche Betriebszeit mindestens einmal > 3 min Frischluft mit 400 ppm sieht; gezählt werden nur Messphasen von mindestens 4 h am Stück. Das Zielniveau ist per Befehl einstellbar (`set_automatic_self_calibration_target`, Werkwert 400 ppm), ASC ist abschaltbar, und eine Zwangskalibrierung (FRC) gegen einen Referenzwert ist per Befehl möglich. Für die Kabine: Sensor dauerhaft versorgen (nicht nur während des Saunaabends), sonst kommt ASC nie zum Zug; nach dem Trocknungslauf liegt die Kabine nahe am Vorraumniveau, das aber über 400 ppm liegen kann. [DB: SCD4x Datasheet v1.7, Kap. 3.8, Fußnote 15](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf)
7. **Umbauvariante mit M5Stack-Teilen ist günstig.** Unit CO2L (U104, SCD41, I²C 0x62, 5 V über Grove, 48 × 24 × 16 mm) 36,72 USD (Liste 45,90); Unit CO2 (U103) hat den SCD40 und ist daher zweite Wahl. Atomic RS485 Base (A131) nimmt 6–24 V vom Bus und versorgt über einen DC-DC-Wandler das Atom mit 5 V, 8,46 USD (Liste 9,95). Das Kit kostet 85,41 USD (Liste 89,90). [DB: Unit CO2L](https://docs.m5stack.com/en/unit/Unit_CO2L); [DB: Unit CO2](https://docs.m5stack.com/en/unit/co2); [DB: Atomic RS485 Base](https://docs.m5stack.com/en/atom/Atomic%20RS485%20Base); [Shop: Unit CO2L](https://shop.m5stack.com/products/co2l-unit-with-temperature-and-humidity-sensor-scd41); [Shop: Atomic RS485 Base](https://shop.m5stack.com/products/atomic-rs485-base); [Shop: Air Quality Kit](https://shop.m5stack.com/products/air-quality-kit-v1-1-with-m5stamps3a-sen55-scd40)
8. **S-CO2-03 zum Vergleich:** 79,00 USD bei Seeed (SKU 101991028), fertiges IP65-Gehäuse, Modbus RTU 9600 8N1 ab Werk, 5–24 V, NDIR 0–10 000 ppm ±(50 ppm + 3 %). Kalibrierung nur per Taste im Gerät an Frischluft (Deckel öffnen), keine Kalibrierung per Modbus beschrieben. [Shop: Seeed](https://www.seeedstudio.com/SenseCAP-CO2-Temperature-and-Humidity-Sensor-with-RS485-SDI-12-p-5720.html); [DB: S-CO2-03 Datenblatt, Kap. 3 und 6](CO2_Sensor_Datasheet(S-CO2-03).pdf)

---

## 3. Anbindungsvarianten

| Variante | Bewertung |
|---|---|
| Kit per WLAN/MQTT an den StampPLC | **Verworfen.** Widerspricht Modbus-Vorgabe und ADR 0001 (Regelgröße hinge am WLAN), 0–40 °C, Akku in der Kabine. |
| Kit (StampS3A) mit RS485-Wandler am Grove-Port als Modbus-Slave | **Verworfen.** Grenzen 0–40 °C bleiben, Akku und E-Ink bleiben, SEN55 bleibt, keine 24-V-Versorgung im Kit. Unit RS485 (U034) braucht 12 V DC Eingang. [DB](https://docs.m5stack.com/en/unit/rs485) |
| Nur SCD41 (Unit CO2L) + Atom + Atomic RS485 Base als Modbus-Slave | **Passt mit Umbau.** Atom mit RS485 Base in der Dose außen an der Kabine (24 V vom Bus, kein Wandler nötig), nur die Unit CO2L als kurzer Stich durch die hitzefeste Durchführung bodennah in die Kabine. I²C über ca. 0,5–1 m geht bei Standard-Mode [Schätzung]; längere I²C-Leitungen vermeiden. Eigene Firmware (Modbus-RTU-Slave, Registerkarte, ASC/FRC per Register) nötig. |
| SCD4x direkt per I²C an den StampPLC | **Verworfen** [Schätzung]: Strecke Verteiler → Kabine zu lang für I²C, und der Bus soll RS485 bleiben. |

Ein fertiger SCD41-Modbus-Transmitter mit Datenblatt wurde nicht gefunden; der BRTSys-Modbus-CO₂-Sensor (9–24 V Bus, 400–2000 ppm spezifiziert) war als Datenblatt nicht abrufbar. [Snippet: Mouser BRT DS Modbus CO2 Multi Sensor](https://www.mouser.com/datasheet/3/1561/1/BRT_DS_Modbus_CO2_Multi_Sensor.pdf)

---

## 4. Preisvergleich (Herstellershops, netto ohne Versand)

| Lösung | Preis | Quelle |
|---|---|---|
| Air Quality Kit v1.1 | 85,41 USD (Liste 89,90) | [Shop] |
| S-CO2-03 | 79,00 USD | [Shop Seeed] |
| Unit CO2L + Atomic RS485 Base + Atom (z. B. AtomS3 Lite) | 36,72 + 8,46 + Atom (Preis nicht geprüft, Shop lieferte 429) | [Shop] |

---

## 5. Offene Punkte

- **Messung am Boden und im Abluftkanal während eines Aufgusses** (Bestandsaufnahme): entscheidet zwischen S-CO2-03 (≤ 50 °C) und SCD41-Eigenbau (≤ 60 °C). Liegt der Boden über 60 °C oder betaut er, passt keiner von beiden.
- **Betauung**: keine der Quellen gibt einen Schutz an. Ein Gehäuse mit Membran (z. B. PTFE-Belüftung) für die Unit CO2L wäre nötig [Schätzung, keine Quelle geprüft].
- **ASC-Strategie** beim SCD41: ASC an mit angepasstem Ziel, ASC aus mit FRC per Modbus-Register, oder Abgleich gegen einen HA-Außenwert. Hängt davon ab, ob der 24-V-Bus dauerhaft versorgt ist.
- **Atom-Modell und Grove-Belegung**: ob das gewählte Atom (z. B. AtomS3 Lite) neben der RS485 Base einen freien Grove-Port für die Unit CO2L hat, ist nicht geprüft.
- **Bauteil-Temperatur der Unit CO2L**: M5Stack nennt nur den Messbereich −10–60 °C, nicht die Freigabe der Platine (LDO, Stecker). Annahme: SCD4x-Grenze ist maßgeblich.
- **Firmware-Aufwand** für einen eigenen Modbus-Slave gegen 0 Aufwand beim S-CO2-03.

---

## 6. Vorschlag Einkaufsliste

Nur falls die Messung am Boden über 50 °C, aber unter 60 °C liegt:

| M5Stack Unit CO2L (U104, SCD41) + Atomic RS485 Base (A131) + Atom als Modbus-Slave, Atom in der Dose außen, Sensor bodennah in der Kabine | 1 | ⏳ | | [CO₂-Fühler: M5Stack Air Quality Kit prüfen](https://github.com/zisami/sauna-O-matic/issues/35); Alternative zum S-CO2-03, eigene Firmware nötig |
