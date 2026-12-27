# Lokale Bedieneinheit über Modbus RTU statt über die API

Der M5Stack Dial neben der Tür hängt als Modbus-RTU-Slave am selben RS485-Bus wie die Fühler, nicht per WLAN an der REST/WebSocket-API aus [ADR 0001](0001-eigene-firmware-stampplc-fuehrt-ablaeufe.md). Vor Ort soll die Sauna ohne WLAN bedienbar sein. Die Leitung (RS485 und 24 V im Rohr K3) liegt ohnehin, und ein zweiter Bus (CAN) hätte eine zweite Leitung und ein zweites Protokoll gebraucht.

Der StampPLC bleibt einziger Master. Er schreibt Zustand, Messwerte und Meldungen (als Text) in den Dial und fragt dessen abgelegte Bedienbefehle ab. Der Dial entscheidet nichts. Fällt der Bus aus, zeigt er „keine Verbindung“, der Ablauf läuft weiter. Die API gilt weiter für PWA und Home Assistant (Phase 2 und 3).

Siehe [Kommunikation und Firmware-Basis](https://github.com/zisami/sauna-O-matic/issues/20).
