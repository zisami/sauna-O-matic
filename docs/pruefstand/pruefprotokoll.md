# Prüfstand – Kurzprotokoll

Aufbau nach [verkabelung.jpg](verkabelung.jpg). Seriellen Monitor öffnen (115200), Taste `x` → Busprüfung, `?` zeigt alle Befehle.

Datum: ________  Firmware-Commit: ________

## 1. Adressen setzen

Die Messmodule und der Kabinenfühler kommen alle mit Adresse 1. Deshalb **immer nur das eine neue Gerät am Bus**, dann:

```
scan 1 50            zeigt Adresse und erkanntes Gerät
adresse 1 2          Beispiel: Gerät auf Adresse 1 bekommt Adresse 2
scan 1 50            Kontrolle
```

Antwortet nichts: A/B tauschen. Antwortet es weiterhin nicht: `probiere 1` (andere Baudrate/Parität?).

| Gerät | Ziel | Werkadresse gefunden | Gesetzt ✓ | A/B getauscht? |
|---|---|---|---|---|
| Ofenfühler-Messmodul (EBYTE MA01) | 1 | | | |
| Kabinenfühler (XY-MD04) | 2 | | | |
| CO₂-Fühler (SenseCAP, Werk 45) | 3 | | | |
| Bedieneinheit (Dial) | 10 | – (eigene Firmware) | | |
| Energiezähler (XTM024SD) | 4 | | | |

Zum Schluss alle Geräte an den Bus, `scan 1 50`: Alle Adressen müssen ohne Fehler erscheinen.

## 2. Werte plausibel?

`geraete` oder `beob`:

| Prüfung | Ergebnis |
|---|---|
| Ofenfühler zeigt Raumtemperatur | ____ °C |
| Ofenfühler abgeklemmt: Fühlerbruch erkannt | ja / nein |
| Kabinenfühler: T und rF plausibel | ____ °C / ____ % |
| CO₂-Fühler nach ein paar Minuten > 0 ppm | ____ ppm |

## 3. Eingänge und Relais

`io`, `relais 1 an` …

| Prüfung | ✓ |
|---|---|
| Kippschalter → I1 schaltet | |
| Reedkontakt → I2 schaltet | |
| R1/R2 ziehen K1/K2 an | |
| R3/R4 schalten die Lampen | |

## 4. Strom (Multimeter, nur zwei Werte)

Die Dauerlast im Ruhezustand entscheidet das Ticket [Versorgung der Busgeräte im Ruhezustand](https://github.com/zisami/sauna-O-matic/issues/39).

| Messung | mA |
|---|---|
| Feldversorgung gesamt (alle Busgeräte + Dial), Relais aus | |
| Steuerung (StampPLC), Relais aus | |

## 5. Energiezähler

`probiere 4` bzw. ohne passende Adresse `scan`. Danach `f 4 4 0 3` (Spannungen), mit Last `f 4 4 8 3` (Ströme).

| Frage | Ergebnis |
|---|---|
| Hat RS485? Werkadresse / Baud / Parität | |
| Spannung L1–L3 an Register | |
| Strom L1–L3 an Register | |
| Wortfolge ABCD oder CDAB | |

## Abweichungen / Notizen

```



```
