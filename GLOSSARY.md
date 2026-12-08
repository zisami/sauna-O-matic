# Glossar

**Aufguss**: Gesamter Ablauf aus einer oder mehreren Wellen. Er wird von Hand oder automatisch ausgeführt.

**Welle**: Teil eines Aufgusses: mehrere Würfe hintereinander, danach Wacheln.

**Wurf**: Einzelne Gabe Wasser (optional mit Duft) auf die Saunasteine.

**Duftrezept**: Gespeichertes, bewährtes Mischverhältnis eines oder mehrerer Düfte, das man für Aufgüsse wiederverwendet.

**Aufguss-Schema**: Gespeicherte Parameter eines Aufgusses: Wassermenge, Duft und Dosierung, Wachelprofil, zeitlicher Ablauf.

**Wacheln**: Verteilen des Aufgussdampfes in der Kabine durch bewegte Luft.

**Saunagang**: Phase mit Solltemperatur und Dauer, in der Aufgüsse nach Aufguss-Schema stattfinden.

**Saunaabend**: Gespeicherte Abfolge aus Aufheizen, Saunagängen und Ruhephasen bis zum Abschalten.

**Sicherheitskette**: Fest verdrahtete Abschaltung des Ofens (STB, Not-Aus), die unabhängig von jeder Software wirkt. Die Steuerung kann sie nur beobachten, nie überbrücken oder zurücksetzen.

**STB** (Sicherheitstemperaturbegrenzer): Bimetall-Schalter über dem Ofen, der bei Übertemperatur auslöst und nur von Hand zurückgesetzt werden kann.

**Hauptschalteinheit**: Verteilerkasten mit der Steuerung, den Leistungsschaltern und allen festen Verkabelungen.

**Bedieneinheit**: Rolle eines separaten Bediengeräts außerhalb der Kabine (z. B. Tab5, Dial, Tough); es können mehrere sein. Eine Bedieneinheit ist entweder *lokal* (fest in Kabinennähe) oder *fern*.

**Scharfschalten**: Lokale Handlung an einer lokalen Bedieneinheit oder am Taster, ohne die kein Fernstart möglich ist.

**Fernstart**: Start eines Saunaabends über die PWA oder Home Assistant, nur nach vorherigem Scharfschalten.

**Sicherheitsschütz**: Schütz, das den Ofen allpolig trennt, sobald die Sicherheitskette öffnet. Es schaltet nur bei Start, Ende und Abschaltung, nie zur Regelung.

**Regelschütz**: Schütz, das den Ofen zur Temperaturregelung ein- und ausschaltet. Es liegt in Reihe zum Sicherheitsschütz; ein Fehler am Regelschütz darf die Sicherheitskette nicht aushebeln.

**Kabinentaster**: Hitzefester, potenzialfreier Taster ohne Elektronik in der Kabine, mit dem man einzelne Funktionen auslöst (z. B. Stoßlüften). Er ist keine Bedieneinheit.

**Trocknungslauf**: Lüften der Kabine nach dem Ende des Saunaabends oder nach einer Abschaltung, bis sie trocken ist oder eine Höchstzeit erreicht ist.

**Lüftungsstufe**: Wie stark die Kabine gerade entlüftet wird: aus, ein Lüfter oder beide Lüfter.

**Stoßlüften**: Zeitlich begrenztes Lüften mit der höchsten Lüftungsstufe, danach übernimmt wieder die Automatik.
