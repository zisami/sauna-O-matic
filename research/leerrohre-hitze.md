# Leerrohre in Saunawand und -decke: hitzefeste Alternativen zu PVC

Stand: 2026-11-25. Kontext: Eigenbau-Kabine (AT). Aufbau von innen nach außen: Holzpaneel, Hinterlüftung (Lattung), Alu-Dampfsperre, Mineralwolle zwischen Ständern, Außenbeplankung. Leerrohre sollen auf der kalten Seite der Dampfsperre in der Dämmebene liegen, kurze Silikonleitungs-Stummel durch Bohrungen in die Kabine.

Legende: **[DB]** = Herstellerdatenblatt bzw. Normtext selbst gelesen. **[Snippet]** = nur Such-Auszug bzw. Händlerseite, Original nicht geöffnet. **[Schätzung]** = eigene Rechnung, keine Quelle.

---

## 1. Kernaussagen

1. **Die Dämmebene gehört normativ noch zur Sauna.** IEC 60364-7-703 (in AT: OVE E 8101, Teil 7-703) begrenzt die Zonen 1 und 2 durch „the cold side of the thermal insulation“ der Wände bzw. der Decke. Ein Leerrohr in der Mineralwolle liegt also innerhalb der Saunazone, nicht außerhalb. [DB: IEC 60364-7-703 Ed. 2.0, Leseprobe, Abschnitt 703.32.1/703.32.2](https://assets.vde-verlag.de/iec-normen/preview-pdf/info_iec60364-7-703%7Bed2.0%7Db.pdf)
2. **Die Leitung muss mindestens 170 °C aushalten, egal in welchem Rohr sie liegt.** Harvia: Leitungen höher als 1000 mm über dem Boden *oder innerhalb der Saunawände* müssen unter Last mindestens 170 °C aushalten; PVC-isolierte Leitung ist wegen thermischer Versprödung verboten; Geräte über 1000 mm müssen T125 sein. [DB: Harvia BX90, Kap. 3.3](https://www.manualslib.com/manual/2356990/Harvia-Bx90.html?page=12). Für Zone 3 nennt die Norm laut Sekundärquellen 125 °C für Betriebsmittel und 170 °C für Isolierung und Mantel von Leitungen. [Snippet; Normtext zu Zone 3 nicht in der Leseprobe]
3. **Das Rohr ist nur mechanischer Schutz und Nachzieh-Hilfe.** Seine Temperaturklasse muss die Temperatur an seinem Ort abdecken. Direkt hinter der Dampfsperre unter der Decke sind das grob 85–100 °C, siehe Abschnitt 2. Standard-PVC-Flexrohr (+60 °C) ist dort klar zu schwach. Rohre der Klasse +105 °C liegen am Limit, Rohre der Klasse ≥ +150 °C (PA6-HT, Metall) haben Reserve.
4. **Silikonleitung im geschlossenen Rohr:** LAPP weist darauf hin, dass Silikonleitungen ab +100 °C bei Luftabschluss vorzeitig mechanisch nachlassen („ausreichende Belüftung vorausgesetzt“). Ein dichtes Rohr in der Dämmung unter der Decke ist genau dieser Fall. Deshalb: Rohr nicht vollstopfen, und die heißesten Abschnitte kurz halten. [DB: LAPP ÖLFLEX HEAT 180 SiHF](https://www.zajadacz.de/documents/AZ_DB_LA_LAPP_OELFLEX_HEAT_180_SIHF.pdf)

---

## 2. Temperatur in der Dämmung direkt hinter der Dampfsperre

Eine gemessene Primärquelle (Messbericht oder Herstellerangabe) habe ich **nicht** gefunden. Forenbeiträge nennen ≥ 120 °C als Anforderung an Sauna-Dampfsperren, sind aber keine Messung.

**[Schätzung]** Stationäre 1-D-Rechnung für die Decke bei 100 °C Luft innen und 20 °C außen:

| Schicht | R (m²K/W) |
|---|---|
| Wärmeübergang innen | ≈ 0,13 |
| Holzpaneel 15 mm | ≈ 0,11 |
| Hinterlüftung | ≈ 0,15 |
| Mineralwolle 100 mm (λ 0,04) | ≈ 2,5 |
| Rest außen | ≈ 0,1 |

Die Wärmeübergänge und Werte sind typische Bauphysik-Annahmen. Etwa 85 % des Temperaturgefälles fallen in der Dämmung ab. Daraus folgt:

- **Folie bzw. erste Zentimeter der Dämmung:** ≈ Lufttemperatur minus 10 K, also rund 85–90 °C bei 100 °C Deckenluft. Bei 110 °C, über dem Ofen und bei Aufguss-Spitzen eher 95–105 °C.
- **Wand unter ca. 1 m:** Luft 40–60 °C, also Dämmung innen etwa 35–55 °C.
- **Leerrohr mitten in der Dämmung (ca. 50 mm tief):** etwa in der Mitte zwischen Folien- und Außentemperatur, also ca. 50–60 °C unter der Decke.

Konsequenz: Liegt das Rohr außen an der Beplankung oder in der Mitte der Dämmung statt direkt an der Folie, sinkt seine Temperatur deutlich. Eine Lage direkt an der Folie ist der schlechteste Fall.

---

## 3. Rohr-Optionen im Vergleich

| Option | Material | Dauertemperatur | Biegeverhalten | M20/M25/M32 | EN 61386 | Halogenfrei | Preis (DE/AT, grob) | Beispiel |
|---|---|---|---|---|---|---|---|---|
| Standard-Flexrohr („Panzerrohr“ grau) | PVC / PP | −25 … **+60 °C** (FFKuS-EM-F) [Snippet] | biegsam | ja | -22 | nein (PVC) | ≈ 1,2–1,5 €/m [Snippet](https://www.elektrikshop.de/50m-kunststoff-panzerrohr-m20-flexibel-ffkus-em-f-20-fraenkische.html) | Referenz, **ungeeignet** im Heißbereich |
| **Fränkische FFKuS-EM-F-LS0H** | Spezialkunststoff, halogenfrei | **−45 … +105 °C** (Klasse 5/3) | biegsam, R ≥ 90/110/130 mm | 20/25/32 (AD) | **-22** (750 N), Code 33532 | **ja** (EN 50642), Low Smoke | ⚠ nicht gefunden, Größenordnung 2–4 €/m | [DB](https://zajadacz.de/documents/assets_18cd2384-7c58-4f8d-a5b1-5058e3b850e2_a224fe9f-ab15-4055-b191-d4c6bfabf80a.pdf), Art. 255 10 020/025/032, laut DB „auf Holz“ und „im Fertigbau“ |
| Fränkische FFKuS-EM-F 105 | Kunststoff | bis +105 °C | biegsam | ja | -22 (750 N) | ⚠ nicht geprüft | ≈ wie Standard + Aufpreis | [DB](https://webshop.kluxen.de/dasd/pd/media/574231025a248197e82507b2a83114d5/ATFV5U8PI00JF86GM27D53J8FK/KFLM1SMCURBH623EVHOV6E23D4/pdb_FFKuSEMF105.pdf) [Snippet] |
| **Dietzel Univolt HFX HG** (AT-Hersteller, Wien) | PP-Blend, halogenfrei | **−15 … +105 °C** | biegsam, R 80/100/128 mm | 20/25/32 | **-22**, Code 23332 (320 N) | **ja** | ⚠ nicht gefunden, ca. 1–2 €/m | [DB HFX HG](https://www.dietzel-univolt.com/media/HFX%5fTurbo%5fHG%5fde%2epdf), Art. 102296/97/98, „auf Holz: ja“, „Hohlwand: nein“ |
| Dietzel HFIRM HG (starr) | PP-Blend, halogenfrei | −25 … +105 °C | starr, 3-m-Stangen mit Muffe | 20/25/32 | -21/-22 | ja | – | [DB HFIRM HG](https://www.dietzel-univolt.com/media/HFIRM%5fHG%5fde%2epdf) |
| **Flexa ROHRflex PA 6** | Polyamid 6 | **−40 … +120 °C**, kurz +150 °C | flexibel, R stat. 45/55/65 mm | AD 21,2/28,5/34,5 (passt zu M20/M25/M32-Verschraubungen FLEXAquick) | als Wellschlauch; EN-61386-23-Prüfwerte im PA-6-HT-DB, für PA 6 nicht im DB | **ja** (silikon-, cadmium-, halogenfrei), V0 | **≈ 4,1–4,7 €/m** (Bürklin) [Snippet](https://www.buerklin.com/en/p/flexa/protective-tubes/10233202016/91F3896) | [DB ROHRflex PA 6](https://static.mercateo.com/33/46120173547f4560a0f07fe7c8fbf31a/pdf/datenblatt.pdf?v=208), Art. 10233202016/023/029 |
| **Flexa ROHRflex PA 6-HT** | PA 6 hitzestabilisiert | **−25 … +150 °C**, kurz **+170 °C** | flexibel, R stat. 45/55/65 mm | AD 21,2/28,5/34,5 | **klassifiziert nach DIN EN IEC 61386-23** („non flame propagating“, >320 N) | **ja** (DIN 53474) | ⚠ nicht gefunden, geschätzt 6–9 €/m | [DB PA 6-HT](https://mardag.co.nz/wp-content/uploads/2024/02/PA6-HT-M25-DS.pdf), Art. 10254202016/023/029 |
| PMA/ABB PA-Wellrohre (z. B. PIS, LLPA, PCS) | PA6 / PA12 | LLPA: −40 … +105 °C dauernd, +120 °C/10.000 h [Snippet]; ABB JLLPA −18 … +105 °C [Snippet] | flexibel | NW 17/23/29 bzw. M20/M25/M32 | PMA allgemein EN 61386-23 [Snippet] | PMA: halogenfrei [Snippet] | ≈ 3–6 €/m [Schätzung] | [ABB PMA Wellrohre](https://new.abb.com/low-voltage/de/produkte/kabelschutz/pma/produkte/alle-produkte/pma-wellrohre/pis-pih-wellrohr) (Seite lud nicht, Werte unbestätigt) |
| Schlemmer / Reiku PA6 | PA6 | typ. −40 … +120 °C [Snippet] | flexibel | ja | teils -23 | meist ja | ≈ 2–5 €/m | Schlemmer-Datenblatt nicht gefunden |
| **LAPP SILVYN AS** (Metallschlauch) | Stahl verzinkt, gewickelt | **bis +220 °C** | flexibel, R 45 (19) / 50 (21) / 63 (27) mm | NW 19/21/27/36 (ID 16/18/23/31) | **IEC EN 61386-23**, Bauart G | ja (blankes Metall) | ⚠ ≈ 6–16 €/m je Variante [Snippet](https://www.buerklin.com/en/p/lapp/protective-tubes/61802410/31P9500) | [LAPP SILVYN AS](https://products.lappgroup.com/online-catalogue/protective-cable-conduit-systems-and-cable-carrier-systems/metal-protective-cable-conduit-systems/galvanized-steel-versions/silvyn-as.html) |
| Edelstahl-Metallschlauch (ABB Adaptaflex SS) | Edelstahl | statisch −60 … +350 °C, IEC 61386-23 dynamisch −45 … +250 °C [Snippet] | flexibel | M16–M63 | -23 | ja | teuer, ≈ 15–30 €/m [Schätzung] | [ABB Adaptaflex Typ SS](https://new.abb.com/docs/librariesprovider84/lpcw/adaptaflex/datasheets/metalli/met-conduits/type-ss.pdf?sfvrsn=2) (PDF lud nicht) |
| Anamet Sealtite (PVC-ummantelter Metallschlauch) | Stahl + PVC-Mantel | −45 … +105 °C [Snippet] | flexibel | ja | teils | **nein** (PVC-Mantel) | – | nicht empfohlen, der Mantel begrenzt die Temperatur |
| **Stahlpanzerrohr (Stapa), starr** | Stahl galv. verzinkt / feuerverzinkt / Edelstahl | **−45 … +400 °C** (Klasse 7); schwarz lackiert +250 °C | **starr** (Bögen, Muffen) | M16/M20/M25/M32 (Wand 1,5 mm) | **EN 61386-21**, Code 5571 / 4471 | ja | ≈ 7–9 €/m (30-m-Gebinde 220–273 €) [Snippet](https://www.elektromax24.de/30m-obo-sm20w-ft-stapa-gewinderohr-mit-gewindemuffe-m20-3000mm-st-ft) | [OBO Metallrohre-Katalog](https://obo.ch/out/media/Metallrohre_de.pdf), SM20W G Art. 2046862 |
| Aluminium-Installationsrohr | Al | unkritisch (> 150 °C) | starr | ja | -21 möglich | ja | – | im DACH-Handel selten; wie Stapa, leichter |
| Silikonschlauch | Silikon | typ. −60 … +200 °C (z. B. LAPP ISS bis +220 °C) [Snippet](https://products.lappgroup.com/artno=61760100) | sehr flexibel, knickt aber | Schlauchmaße, keine M-Größen | **nein** (Isolierschlauch, kein Installationsrohr) | ja | ≈ 2–10 €/m | nur als Hülse bzw. Knickschutz an der Durchführung, **nicht als Leerrohr**: kein Druckschutz, Nachziehen schwierig |
| Kupferrohr (Installations-Cu) | Cu | unkritisch | biegbar mit Werkzeug, Weichkupfer im Ring | 18/22/28 mm AD | **nein** | ja | ≈ 8–15 €/m [Schätzung] | kein Elektro-Systemrohr; bei Metall Erdung bzw. Potenzialausgleich klären; scharfe Schnittkanten entgraten |

Hinweise:

- EN-61386-Klassifizierung, 3. und 4. Ziffer = Min.- und Max.-Temperatur. Max.-Klassen: 1 = +60, 2 = +90, 3 = +105, 4 = +120, 5 = +150, 6 = +250, 7 = +400 °C. [DB: OBO-Katalog, Tabelle zu IEC EN 61386-1](https://obo.ch/out/media/Metallrohre_de.pdf)
- Teil -21 = starr, -22 = biegsam (bleibt in Form), -23 = flexibel (federt zurück).
- Fränkische: alle Rohre nach DIN EN 61386 geprüft, Einsatz „bis zu den im Datenblatt angegebenen Temperaturen“. [DB: Fränkische FAQ](https://www.fraenkische.com/en/faq-item/up-to-what-temperature-can-conduits-40-e-g-ffkus-em-f-fby-el-f-41-be-installed)

---

## 4. Was Saunahersteller vorgeben

- **Harvia** (BX90, gleichlautend D23e, SS20): Anschlussdose spritzwassergeschützt, höchstens 500 mm über dem Boden. Ofenzuleitung Gummi H07RN-F oder gleichwertig. PVC-Leitung verboten. Leitungen über 1000 mm oder in den Saunawänden ≥ 170 °C unter Last. Geräte über 1000 mm T125. [DB](https://www.manualslib.com/manual/2356990/Harvia-Bx90.html?page=12)
- **EOS** (Invisio): Alle Anschlussleitungen innerhalb der Kabine silikonisoliert, für mindestens 170 °C Umgebung. **Einzeladern müssen in flexiblem Metallschlauch geführt werden.** [DB: EOS Invisio S. 20](https://www.manualslib.de/manual/398855/Eos-Invisio.html?page=20). EOS Emotec: Fühler- und Netzleitungen nicht zusammen und nicht durch eine gemeinsame Durchführung verlegen (Störungen). [Snippet](https://www.manualslib.de/manual/301254/Eos-Emotec-Dc-9000.html)
- **Harvia Zubehör:** Alu-Klebeband 50 mm „to glue and connect all thermal insulation joints and holes“. [Harvia SAS10002](https://www.harvia.com/en/products/SAS10002/aluminium-tape-50-mm-x-50-m). Alu-Papier muss „intact and leak-proof“ sein. [Harvia Design-Guide](https://www.harvia.com/en/ideas-and-trends/inspiration/how-to-design-a-sauna/)
- **Klafs, ÖNORM:** Keine frei zugängliche Primärquelle gefunden. Maßgeblich in AT ist OVE E 8101 Teil 7-703 (entspricht HD 60364-7-703). Sie gilt für vor Ort gebaute Kabinen, nicht für typgeprüfte Fertigkabinen. [DB: IEC 60364-7-703, 703.11](https://assets.vde-verlag.de/iec-normen/preview-pdf/info_iec60364-7-703%7Bed2.0%7Db.pdf)
- **Leitungstyp in der Heißzone:** Silikonleitung SiHF (Mantel und Ader Silikon), z. B. **LAPP ÖLFLEX HEAT 180 SiHF**: −60 … +180 °C, 300/500 V, halogenfrei, Anwendung ausdrücklich „Sauna und Solarienbau“, *„auf ausreichende Belüftung ist zu achten“*. [DB](https://www.zajadacz.de/documents/AZ_DB_LA_LAPP_OELFLEX_HEAT_180_SIHF.pdf). Für Einzeladern: SiF bzw. SiD im Metallschlauch (nach EOS).

---

## 5. Abdichtung der Durchführung durch die Alu-Dampfsperre

- **Alu-Klebeband mit Temperaturangabe ≥ 120 °C:**
  - ROCKWOOL Teclit Alutape (AT-Datenblatt): **−40 … +130 °C**, glasfaserverstärkt, Polyacrylat-Kleber, sd > 1500 m. [DB](https://www.rockwool.com/syssiteassets/rw-at/datenblaetter/teclit-kaeltedaemmung/db-teclit-alutape-rockwool-at.pdf)
  - Harvia SAS10002 Alu-Tape, Temperatur nicht angegeben. [Harvia](https://www.harvia.com/en/products/SAS10002/aluminium-tape-50-mm-x-50-m)
  - Viele Baumarkt-Alubänder liegen nur bei +80 °C bzw. kurzzeitig +100 °C (z. B. Muepro). [Snippet](https://www.muepro.de/out/media/DATENBLATT_34181_DEU_DEU.PDF)
  - Normale Luftdicht-Bänder (Siga u. ä.) sind für die Sauna ungeeignet: Sie erweichen. [Snippet, Forum](https://bau.de/forum/sauna/10061.php)
- **Tülle bzw. Manschette:** Für die Sauna gibt es keine fertige EPDM- oder Butyl-Manschette mit Temperaturfreigabe (die Dachbau-Manschetten haben meist keine ausreichende Freigabe). Praktikabel:
  1. Silikontülle, Silikon-Dichteinsatz (z. B. HELUKABEL UNI-DICHT Silikon-Dichteinsatz, −60 … +200 °C) [Snippet](https://shop.helukabel.com/nl-nl/uni-dicht-sealing-insert-silicone-m904254) oder ein Stück Silikonschlauch straff auf die Leitung.
  2. Folie kreuzweise einschneiden, Lappen an Tülle oder Schlauch anlegen.
  3. Mit Hochtemperatur-Alu-Tape sternförmig plus Ring überkleben.
  - Alternativ: hitzefestes Silikon (Ofen- bzw. Sanitärsilikon, ≥ 180 °C) als Dichtring zwischen Leitung und Hülse.
- **Ein Loch pro Leitung**, keine Sammeldurchführung (EOS-Hinweis zu Fühler- und Netzleitung; Dichtheit).
- **Rohrende nicht durch die Folie ziehen.** Rohr endet hinter der Folie, nur die Leitung geht durch. Sonst wird das Rohr zum Dampfkanal in die Dämmung.

---

## 6. Empfehlung je Temperaturzone

| Zone | Erwartete Rohr-Temperatur [Schätzung] | Empfehlung Rohr | Leitung |
|---|---|---|---|
| **Heißzone:** Decke, oberes Wanddrittel, Ofenbereich (Zone 1, ≥ 1 m) | 85–105 °C direkt an der Folie | **Flexa ROHRflex PA 6-HT** (+150 °C, EN 61386-23, halogenfrei) oder **Metallschlauch SILVYN AS** (+220 °C, EN 61386-23). Wo die Decke gerade Strecken erlaubt: Stahlpanzerrohr (EN 61386-21, +400 °C). Rohr möglichst in die äußere Hälfte der Dämmung legen. | SiHF 180 °C (ÖLFLEX HEAT 180 SiHF o. ä.). Einzeladern nur im Metallschlauch. |
| **Kühlere Wandzone:** unter ca. 1 m, weg vom Ofen (Zone 2) | 35–60 °C | +105-°C-Rohr genügt: **Fränkische FFKuS-EM-F-LS0H** oder **Dietzel HFX HG** (beide EN 61386-22, halogenfrei, „auf Holz“). Flexa PA 6 (+120 °C) als Reserve-Variante. | Harvia: unter 1000 mm keine 170-°C-Pflicht. Silikon trotzdem sinnvoll, weil die Leitung meist in die Heißzone weiterläuft. Ofenzuleitung H07RN-F. |
| **Außerhalb der Kabine** (hinter der Außenbeplankung, Vorraum) | Raumtemperatur | Normales Installationsrohr (PVC/PP, EN 61386-22), gern halogenfrei | Übliche Installationsleitung. Übergang auf Silikon in einer Dose außerhalb oder am Kabinenrand, ≤ 500 mm über Boden (Harvia-Vorgabe für die Ofen-Anschlussdose). |

Nicht empfohlen in der Heißzone:

- Standard-PVC-Flexrohr (+60 °C)
- PVC-ummantelter Metallschlauch (+105 °C, PVC)
- Silikonschlauch und Kupferrohr als „Leerrohr“: kein EN-61386-System, kein Zubehör

---

## 7. Offene Punkte

- Preise für FFKuS-EM-F-LS0H, Dietzel HFX HG und Flexa PA 6-HT nicht gefunden. Beim Großhandel (AT: Rexel, Sonepar, Schäcke) anfragen.
- ABB/PMA-Datenblätter (PIS, PCS, Adaptaflex SS) ließen sich nicht laden. Die Werte oben sind aus Such-Auszügen.
- Normtext zu Zone 3 und Abschnitt 703.52 (Leitungsverlegung) liegt nicht vor. Die Leseprobe endet bei Zone 2. Für verbindliche Aussagen OVE E 8101 beziehen oder den Elektriker fragen.
- Keine gemessenen Temperaturen hinter der Dampfsperre gefunden. Ein Thermoelement hinter der Folie an der Decke beim ersten Aufheizen würde die Schätzung prüfen.
