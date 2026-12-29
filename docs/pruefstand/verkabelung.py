"""Erzeugt den Verkabelungsplan des Tischaufbaus als SVG (verkabelung.svg).

Rendern: siehe render.sh (Chrome headless → PNG, sips → JPEG).
Klemmenbezeichnungen stehen in KLEMMEN, damit sie nach Recherche/Tischaufbau
an einer Stelle korrigiert werden können.
"""

from pathlib import Path

W, H = 3200, 1860

FARBE = {
    "st": "#d62828",   # +24 V Steuerung (F1)
    "fe": "#f77f00",   # +24 V Feld (F2)
    "0v": "#1d3557",   # 0 V
    "a": "#c99700",    # RS485 A
    "b": "#2a9d8f",    # RS485 B
    "sig": "#7b2cbf",  # geschaltete 24-V-Signale
    "l1": "#8b4513",   # L1 braun
    "l2": "#111111",   # L2 schwarz
    "l3": "#8a8a8a",   # L3 grau
    "n": "#1e90ff",    # N blau
    "pe": "#3a9d23",   # PE grün-gelb
}

KLEMMEN = {
    "plc_pwr": ("24V", "GND"),
    "plc_485": ("J1.3\nA", "J1.4\nB", "J1.1\nGND"),
    "u094": ("Pin 3\nA", "Pin 4\nB"),
    "dial_pwr": ("+ (6–36 V)", "−"),
    "ebyte": ("V+ ?", "GND ?", "485-A", "485-B"),
    "xymd": ("rot?\nV+", "schw.?\nGND", "gelb\nA", "weiß\nB"),
    "sensecap": ("rot\nV+", "schwarz\nGND", "gelb\nA", "grün\nB"),
    "zaehler": ("A ?", "B ?"),
}

out: list[str] = []


def e(s: str) -> None:
    """Hängt ein SVG-Fragment an."""
    out.append(s)


def farbe(f: str) -> str:
    """Löst einen Farbnamen aus FARBE auf, sonst bleibt der Wert."""
    return FARBE.get(f, f)


def linie(pts, f, w=4, dash=None):
    """Zeichnet einen Linienzug durch die Punkte; PE grün-gelb."""
    d = " ".join(f"{x},{y}" for x, y in pts)
    if f == "pe":
        e(f'<polyline points="{d}" fill="none" stroke="#f2c500" stroke-width="{w}" stroke-linejoin="round"/>')
        dash = "14,10"
    da = f' stroke-dasharray="{dash}"' if dash else ""
    e(f'<polyline points="{d}" fill="none" stroke="{farbe(f)}" stroke-width="{w}" stroke-linejoin="round"{da}/>')


def linie_hop(x0, x1, y, hops, f, w=4):
    """Waagrechte Linie von x0 nach x1 mit Brückenbogen an jedem x in hops (Kreuzung ohne Verbindung)."""
    if x0 > x1:
        x0, x1 = x1, x0
    d = f"M{x0},{y}"
    for hx in sorted(h for h in hops if x0 < h < x1):
        d += f" L{hx - 11},{y} A11,11 0 0 1 {hx + 11},{y}"
    d += f" L{x1},{y}"
    e(f'<path d="{d}" fill="none" stroke="{farbe(f)}" stroke-width="{w}"/>')


def punkt(x, y, f):
    """Verbindungspunkt."""
    e(f'<circle cx="{x}" cy="{y}" r="7" fill="{farbe(f)}"/>')


def text(x, y, s, size=20, anchor="start", weight="normal", farbe_="#222", italic=False, halo=False):
    """Beschriftung; mehrere Zeilen mit \\n; halo legt einen weißen Rand unter den Text (über Leitungen)."""
    st = ' font-style="italic"' if italic else ""
    if halo:
        st += ' stroke="#fff" stroke-width="5" paint-order="stroke"'
    for i, zeile in enumerate(s.split("\n")):
        zeile = zeile.replace("&", "&amp;").replace("<", "&lt;")
        e(f'<text x="{x}" y="{y + i * size * 1.25}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{farbe(farbe_)}"{st}>{zeile}</text>')


def box(x, y, w, h, titel, unter="", fill="#f8f9fa", dash=None, ty=32, tsize=23):
    """Gerätekasten: Titel = Funktion im Klartext, darunter Typ/Adresse; ty verschiebt den Titel nach unten."""
    da = f' stroke-dasharray="{dash}"' if dash else ""
    e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{fill}" stroke="#333" stroke-width="3"{da}/>')
    text(x + 14, y + ty, titel, tsize, weight="bold")
    if unter:
        text(x + 14, y + ty + 26, unter, 17, farbe_="#555")


def klemme(x, y, label, seite="oben"):
    """Klemme als kleines Quadrat mit Beschriftung innen am Kasten."""
    e(f'<rect x="{x - 8}" y="{y - 8}" width="16" height="16" fill="#fff" stroke="#333" stroke-width="2"/>')
    if seite == "oben":
        text(x, y + 30, label, 16, anchor="middle")
    elif seite == "unten":
        text(x, y - 16 - 20 * label.count("\n"), label, 16, anchor="middle")
    elif seite == "rechts":
        text(x - 16, y + 6, label, 16, anchor="end")
    elif seite == "links":
        text(x + 16, y + 6, label, 16)


def amperemeter(x, y, name):
    """Messpunkt für das Multimeter in Reihe (Kreis mit A)."""
    e(f'<circle cx="{x}" cy="{y}" r="20" fill="#fff" stroke="#000" stroke-width="3"/>')
    text(x, y + 8, "A", 22, anchor="middle", weight="bold")
    text(x + 26, y - 14, name, 18, weight="bold", farbe_="#000")


def widerstand_v(x, y1, y2):
    """Abschlusswiderstand senkrecht zwischen A (y1) und B (y2)."""
    m = (y1 + y2) / 2
    linie([(x, y1), (x, m - 18)], "#000", 3)
    linie([(x, m + 18), (x, y2)], "#000", 3)
    e(f'<rect x="{x - 9}" y="{m - 18}" width="18" height="36" fill="#fff" stroke="#000" stroke-width="3"/>')


def schalter(x, y1, y2, label, f="sig"):
    """Schließer senkrecht von y1 nach y2."""
    linie([(x, y1), (x, y1 + 14)], f, 4)
    linie([(x, y2 - 14), (x, y2)], f, 4)
    linie([(x, y2 - 14), (x - 18, y1 + 18)], f, 4)
    punkt(x, y1 + 14, f)
    text(x + 14, (y1 + y2) / 2 + 6, label, 17)


def spule(x, y, w, h, titel, unter):
    """Schützspule als Kasten mit A1 links und A2 rechts."""
    box(x, y, w, h, titel, unter, fill="#fff3e6", tsize=20, ty=28)
    klemme(x, y + h / 2, "", None)
    klemme(x + w, y + h / 2, "", None)
    text(x - 14, y + h / 2 - 14, "A1", 16, anchor="end")
    text(x + w + 14, y + h / 2 - 14, "A2", 16)


def lampe(cx, cy, label):
    """Lampe (Kreis mit Kreuz), Beschriftung darüber."""
    e(f'<circle cx="{cx}" cy="{cy}" r="22" fill="#fffbe6" stroke="#000" stroke-width="3"/>')
    linie([(cx - 15, cy - 15), (cx + 15, cy + 15)], "#000", 3)
    linie([(cx - 15, cy + 15), (cx + 15, cy - 15)], "#000", 3)
    text(cx, cy - 32, label, 16, anchor="middle")


def sicherung(x, y, w, name, unter):
    """Sicherungsklemme / Schutzorgan als Kasten mit zwei Textzeilen."""
    e(f'<rect x="{x}" y="{y}" width="{w}" height="54" rx="8" fill="#f8f9fa" stroke="#333" stroke-width="3"/>')
    text(x + 10, y + 23, name, 18, weight="bold")
    text(x + 10, y + 44, unter, 14, farbe_="#555")


def kontakt(x, y, f):
    """Schließer-Hauptkontakt in einer senkrechten Leitung bei y (Lücke mit Schrägstrich)."""
    e(f'<rect x="{x - 6}" y="{y - 14}" width="12" height="28" fill="#fff"/>')
    linie([(x, y + 14), (x - 16, y - 12)], f, 4)
    punkt(x, y - 14, f)


def umbrechen(s: str, n: int) -> str:
    """Bricht eine Zeile an Leerzeichen vor n Zeichen um (beliebig oft)."""
    zeilen, rest = [], s
    while len(rest) > n:
        k = rest[:n].rsplit(" ", 1)[0]
        zeilen.append(k)
        rest = rest[len(k) + 1:]
    return "\n".join(zeilen + [rest])


# ------------------------------------------------------------------ Rahmen
e(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Helvetica, Arial, sans-serif">')
e(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')
text(40, 56, "Tischaufbau: Prüfstand für die Firmware: Verkabelungsplan", 36, weight="bold")
text(40, 92, "Statt Ofen: Lasten 230 V je Phase hinter K1 → Energiezähler → K2. Statt Lüftern: 230-V-Lampen an R3/R4. Bus 9600 8N1. Klemmen mit ? am Gerät prüfen.", 20, farbe_="#555")

# ------------------------------------------------------------------ Versorgung 24 V
box(40, 130, 230, 200, "Netzteil 24 V", "Mean Well HDR-60-24")
for i, lab in enumerate(("L", "N", "PE")):
    klemme(40, 230 + i * 35, lab, "links")
klemme(270, 230, "+V", "rechts")
klemme(270, 300, "−V", "rechts")
linie([(0, 230), (32, 230)], "l1", 3)
linie([(0, 265), (32, 265)], "n", 3)
linie([(0, 300), (32, 300)], "pe", 3)
text(44, 370, "230 V: L, N, PE von F5\n(rechts im Leistungsteil)", 16, farbe_="l1", italic=True)

linie([(278, 230), (300, 230), (300, 170), (320, 170)], "st")
linie([(300, 230), (300, 250), (320, 250)], "st")
punkt(300, 230, "st")
sicherung(320, 143, 170, "F1 · 2 A träge", "Sicherung Steuerung")
sicherung(320, 223, 170, "F2 · 1 A träge", "Sicherung Feld")

Y_ST, Y_FE, Y_0V = 170, 250, 330
R_END = 2340
linie([(490, Y_ST), (520, Y_ST)], "st")
amperemeter(540, Y_ST, "M1")
linie([(560, Y_ST), (R_END, Y_ST)], "st", 5)
linie([(490, Y_FE), (520, Y_FE)], "fe")
amperemeter(540, Y_FE, "M2")
linie([(560, Y_FE), (R_END, Y_FE)], "fe", 5)
linie([(278, 300), (290, 300), (290, Y_0V), (R_END, Y_0V)], "0v", 5)
punkt(290, 300, "0v")
text(R_END, Y_ST - 12, "+24 V Steuerung (F1)", 20, anchor="end", farbe_="st", weight="bold")
text(R_END, Y_FE - 12, "+24 V Feld (F2)", 20, anchor="end", farbe_="fe", weight="bold")
text(R_END, Y_0V - 12, "0 V", 20, anchor="end", farbe_="0v", weight="bold")

# ------------------------------------------------------------------ Hauptsteuerung
PX, PY, PW, PH = 640, 470, 620, 380
box(PX, PY, PW, PH, "Hauptsteuerung", "M5Stack StampPLC (6–36 V) + PoE-Modul A165 (LAN optional)", fill="#eef4ff", ty=74, tsize=26)
p24, pgnd = KLEMMEN["plc_pwr"]
klemme(PX + 40, PY, p24)
klemme(PX + 100, PY, pgnd)
linie([(PX + 40, Y_ST), (PX + 40, PY - 8)], "st")
punkt(PX + 40, Y_ST, "st")
linie([(PX + 100, Y_0V), (PX + 100, PY - 8)], "0v")
punkt(PX + 100, Y_0V, "0v")

I1x, I2x, COMx = PX + 200, PX + 260, PX + 480
klemme(I1x, PY, "I1")
klemme(I2x, PY, "I2")
text(PX + 370, PY + 30, "I3–I8 frei", 16, anchor="middle", farbe_="#777")
klemme(COMx, PY, "COM")
linie([(COMx, Y_0V), (COMx, PY - 8)], "0v")
punkt(COMx, Y_0V, "0v")
text(PX + 14, PY + 150, "Eingänge: 24 V = aktiv, COM an 0 V", 17, farbe_="#555")
text(PX + 14, PY + 174, "I1 Sicherheitskette OK · I2 Tür zu", 17, farbe_="#555")
text(PX + 14, PY + 230, "USB-C → Mac (Flashen, Konsole „Busprüfung“)", 17, farbe_="#555")
text(PX + 14, PY + 256, "Relais sind Wechsler: NC frei, Klemmenfolge am Gerät prüfen", 17, farbe_="#555")

S1x = I1x - 60
linie([(S1x, Y_ST), (S1x, 360)], "st")
punkt(S1x, Y_ST, "st")
schalter(S1x, 360, 430, "Kippschalter\n(statt STB)")
linie([(S1x, 430), (S1x, 445), (I1x, 445), (I1x, PY - 8)], "sig")
punkt(I1x, 445, "sig")
REEDx = I2x + 40
linie([(REEDx, Y_ST), (REEDx, 360)], "st")
punkt(REEDx, Y_ST, "st")
schalter(REEDx, 360, 420, "Türkontakt\n(Reed)")
linie([(REEDx, 420), (REEDx, 432), (I2x, 432), (I2x, PY - 8)], "sig")

ra, rb, rg = KLEMMEN["plc_485"]
RAx, RBx, RGx = PX + 60, PX + 120, PX + 180
klemme(RAx, PY + PH, ra, "unten")
klemme(RBx, PY + PH, rb, "unten")
klemme(RGx, PY + PH, rg, "unten")
text(PX + 14, PY + 292, "RS485: J1.2 führt 24 V → frei lassen!", 17, weight="bold", farbe_="#b00")
text(PX + 14, PY + 316, "Abschluss-Schiebeschalter (Platine): AUS", 17, weight="bold", farbe_="#b00")

RELX = PX + PW
rel_y = [PY + 90, PY + 170, PY + 250, PY + 330]
for i, y in enumerate(rel_y):
    klemme(RELX, y - 18, f"R{i + 1} COM", "rechts")
    klemme(RELX, y + 18, f"R{i + 1} NO", "rechts")

FEEDx = RELX + 30   # +24 V zu R2 COM (oben) und 230 V L zu R3/R4 COM (unten)
KNx = RELX + 60     # Kettenknoten zu R1 COM

linie_hop(I1x, KNx, 445, [I2x, COMx, FEEDx], "sig")
linie([(KNx, 445), (KNx, rel_y[0] - 18), (RELX + 8, rel_y[0] - 18)], "sig")
linie([(FEEDx, Y_ST), (FEEDx, rel_y[1] - 18), (RELX + 8, rel_y[1] - 18)], "st")
punkt(FEEDx, Y_ST, "st")

# ------------------------------------------------------------------ Spulen und 230-V-Lampen
LX = 1560
RET0 = 2080
spule(LX, rel_y[0] - 34, 300, 68, "K1 Sicherheitsschütz: Spule", "Heschen CT1-32, 24 V AC/DC")
spule(LX, rel_y[1] - 34, 300, 68, "K2 Regelschütz: Spule", "Heschen CT1-32, 24 V AC/DC")
linie_hop(RELX + 8, 1400, rel_y[0] + 18, [FEEDx], "sig")
linie([(1400, rel_y[0] + 18), (1400, rel_y[0]), (1430, rel_y[0])], "sig")
amperemeter(1450, rel_y[0], "M4")
linie([(1470, rel_y[0]), (LX - 8, rel_y[0])], "sig")
linie([(RELX + 8, rel_y[1] + 18), (1420, rel_y[1] + 18), (1420, rel_y[1]), (LX - 8, rel_y[1])], "sig")
linie([(RET0, Y_0V), (RET0, rel_y[1])], "0v")
punkt(RET0, Y_0V, "0v")
for y in rel_y[:2]:
    linie([(LX + 308, y), (RET0, y)], "0v")
punkt(RET0, rel_y[0], "0v")
text(1560, PY - 10, "Sicherheitskette: +24 V → Kippschalter (STB) → I1 → R1 → Spule K1 → 0 V", 18, weight="bold", farbe_="sig", halo=True)

Y_L, Y_N = 880, 910
LAMPx, NRETx = 1700, 1770
lampe(LAMPx, rel_y[2], "")
lampe(LAMPx, rel_y[3], "")
text(NRETx + 20, rel_y[2] + 6, "H3 Lampe 230 V (statt Lüfter 1)", 17)
text(NRETx + 20, rel_y[3] + 6, "H4 Lampe 230 V (statt Lüfter 2)", 17)
for y in rel_y[2:]:
    linie_hop(RELX + 8, 1440 + (y - rel_y[2]) / 4, y + 18, [FEEDx], "l1")
    xk = 1440 + (y - rel_y[2]) / 4
    linie([(xk, y + 18), (xk, y), (LAMPx - 22, y)], "l1")
    linie([(LAMPx + 22, y), (NRETx, y)], "n")
linie([(NRETx, rel_y[2]), (NRETx, Y_N)], "n")
punkt(NRETx, rel_y[3], "n")
punkt(NRETx, Y_N, "n")
linie([(FEEDx, rel_y[2] - 18), (FEEDx, Y_L)], "l1")
for y in rel_y[2:]:
    linie([(FEEDx, y - 18), (RELX + 8, y - 18)], "l1")
punkt(FEEDx, rel_y[3] - 18, "l1")
punkt(FEEDx, Y_L, "l1")

# ------------------------------------------------------------------ Bus
Y_A, Y_B, Y_BV, Y_BG = 1000, 1032, 1064, 1096
BX0, BX1 = 280, 2350
ZAx, ZBx = 2320, 2300   # senkrechte A/B-Leitungen vom Energiezähler
linie_hop(BX0, BX1, Y_A, [ZBx], "a", 5)
linie([(BX0, Y_B), (BX1, Y_B)], "b", 5)
linie([(BX0, Y_BV), (BX1, Y_BV)], "fe", 4)
linie([(BX0, Y_BG), (BX1, Y_BG)], "0v", 4)
text(BX1 + 12, Y_A + 6, "A", 20, farbe_="a", weight="bold")
text(BX1 + 12, Y_B + 6, "B", 20, farbe_="b", weight="bold")
text(BX1 + 12, Y_BV + 6, "+24 V Feld", 17, farbe_="fe", weight="bold")
text(BX1 + 12, Y_BG + 6, "0 V", 17, farbe_="0v", weight="bold")
text(900, Y_A - 24, "Busleitung (Tisch: verdrillte Adern; Anlage: Cat 6, Paar 1 A/B, Paar 2 +24 V, Paar 3 0 V)", 18, farbe_="#555")

FDx = 470
linie([(FDx, Y_FE), (FDx, Y_BV), (BX0, Y_BV)], "fe")
punkt(FDx, Y_FE, "fe")
punkt(FDx, Y_BV, "fe")
linie([(FDx + 30, Y_0V), (FDx + 30, Y_BG)], "0v")
punkt(FDx + 30, Y_0V, "0v")
punkt(FDx + 30, Y_BG, "0v")

for x, y, f in ((RAx, Y_A, "a"), (RBx, Y_B, "b"), (RGx, Y_BG, "0v")):
    linie([(x, PY + PH + 8), (x, y)], f)
    punkt(x, y, f)


def busgeraet(x, w, titel, unter, pins, y=1180, h=210):
    """Busteilnehmer unter dem Bus; pins: Liste aus (label, schiene) mit schiene in a/b/fe/0v."""
    box(x, y, w, h, titel, unter, ty=78)
    schiene_y = {"a": Y_A, "b": Y_B, "fe": Y_BV, "0v": Y_BG}
    n = len(pins)
    for i, (lab, s) in enumerate(pins):
        px = x + w * (i + 1) / (n + 1)
        klemme(px, y, lab)
        linie([(px, schiene_y[s]), (px, y - 8)], s)
        punkt(px, schiene_y[s], s)


# Bedieneinheit + Busadapter (Busende 1)
box(40, 1180, 230, 230, "Bedieneinheit", "M5Stack Dial v1.1\nAdr. 10", fill="#eef4ff", ty=78)
dp, dm = KLEMMEN["dial_pwr"]
klemme(100, 1180, dp)
klemme(200, 1180, dm)
linie([(100, Y_BV), (100, 1172)], "fe")
linie([(200, Y_BG), (200, 1172)], "0v")
linie([(100, Y_BV), (BX0, Y_BV)], "fe")
linie([(200, Y_BG), (BX0, Y_BG)], "0v")
amperemeter(100, 1130, "M3")
text(54, 1350, "Port B (Grove) ──►", 17)
text(54, 1378, "USB-C → Mac (Flashen)", 15, farbe_="#555")
box(300, 1180, 240, 230, "Busadapter Dial", "M5Stack Unit RS485-ISO\n(U094), galv. getrennt", fill="#eef4ff", ty=84, tsize=21)
linie([(270, 1345), (300, 1345)], "#000", 6)
ua, ub = KLEMMEN["u094"]
klemme(360, 1180, ua)
klemme(460, 1180, ub)
for x, y, f in ((360, Y_A, "a"), (460, Y_B, "b")):
    linie([(x, y), (x, 1172)], f)
    punkt(x, y, f)
text(314, 1360, "Pin 1 Schirm, Pin 2 n. c.\n5 V über Grove\nRichtung automatisch", 14, farbe_="#777")
widerstand_v(BX0 + 20, Y_A, Y_B)
text(BX0 - 10, Y_A - 24, "120 Ω (Busende 1, liegt U094 lose bei)", 16, weight="bold", halo=True)

EBX = 880
eb = KLEMMEN["ebyte"]
busgeraet(EBX, 320, "Ofenfühler-Messmodul", "EBYTE MA01-XDXX0400 · Adr. 1",
          [(eb[0], "fe"), (eb[1], "0v"), (eb[2], "a"), (eb[3], "b")])
text(EBX + 14, 1340, "Versorgung 8–28 V · CH1: Pt1000, 3-Leiter\nTyp PT1000: Register 0x04AF = 1", 15)
e(f'<rect x="{EBX + 60}" y="1440" width="200" height="34" rx="6" fill="#fff" stroke="#000" stroke-width="3"/>')
text(EBX + 160, 1463, "Pt1000 Ofenfühler", 17, anchor="middle")
for x in (EBX + 110, EBX + 160, EBX + 210):
    linie([(x, 1390), (x, 1440)], "#000", 3)

xy = KLEMMEN["xymd"]
busgeraet(1240, 300, "Kabinenfühler T/rF", "XY-MD04 (SHT40) · Adr. 2",
          [(xy[0], "fe"), (xy[1], "0v"), (xy[2], "a"), (xy[3], "b")])

sc = KLEMMEN["sensecap"]
busgeraet(1580, 380, "CO₂-Fühler", "SenseCAP S-CO2-03 · Adr. 3 (Werk 45)",
          [(sc[0], "fe"), (sc[1], "0v"), (sc[2], "a"), (sc[3], "b")])
text(1594, 1360, "braun + orange (SDI-12): isolieren", 16, farbe_="#b00")

widerstand_v(BX1 - 10, Y_A, Y_B)
text(2285, Y_A - 24, "120 Ω (Busende 2)", 16, anchor="end", weight="bold", halo=True)

# ------------------------------------------------------------------ Leistungsteil 230/400 V
KX, KY, KW, KH = 2480, 120, 680, 1415
e(f'<rect x="{KX}" y="{KY}" width="{KW}" height="{KH}" rx="12" fill="#fff8f0" stroke="#8b4513" stroke-width="3" stroke-dasharray="16,8"/>')
text(KX + 20, KY + 38, "Leistungsteil 230/400 V", 28, weight="bold", farbe_="l1")
text(KX + 20, KY + 66, "statt Ofen und Lüftern · nur durch Elektrofachkraft", 17, farbe_="#555")

XL = {"l1": 2660, "l2": 2740, "l3": 2820, "n": 2900, "pe": 2980}
Y_EIN = 260
for k, x in XL.items():
    text(x, Y_EIN - 10, k.upper(), 18, anchor="middle", weight="bold", farbe_=k)
text(KX + 20, Y_EIN - 30, "Einspeisung\n400 V 3N~\nCEE 16 A\n5-polig", 16)

Y_FI, Y_LS, Y_K1, Y_ZT, Y_ZB, Y_K2, Y_LAST, Y_STERN = 300, 450, 580, 690, 870, 1000, 1170, 1270
segmente = {
    "l1": [Y_EIN, Y_STERN - 110], "l2": [Y_EIN, Y_STERN - 110], "l3": [Y_EIN, Y_STERN - 110],
    "n": [Y_EIN, Y_STERN], "pe": [Y_EIN, Y_STERN + 40],
}
for k, (ya, yb) in segmente.items():
    linie([(XL[k], ya), (XL[k], yb)], k)

# FI und LS
sicherung(2630, Y_FI, 300, "F3 · FI 40 A / 30 mA, Typ A", "4-polig (L1–L3, N)")
sicherung(2630, Y_LS, 220, "F4 · LS B16, 3-polig", "Lastkreis")

# Abzweig 230 V für Netzteil und R3/R4: F5 hinter dem FI
Y_TAP_L, Y_TAP_N = 385, 405
F5L, F5N = 2540, 2580
linie([(XL["l1"], Y_TAP_L), (F5L, Y_TAP_L), (F5L, Y_LS)], "l1")
punkt(XL["l1"], Y_TAP_L, "l1")
linie_hop(XL["n"], F5N, Y_TAP_N, [XL["l1"], XL["l2"], XL["l3"]], "n")
linie([(F5N, Y_TAP_N), (F5N, Y_LS)], "n")
punkt(XL["n"], Y_TAP_N, "n")
sicherung(2500, Y_LS, 110, "F5 · B6", "LS 1+N")

# K1 Hauptkontakte (4 Pole)
e(f'<rect x="2620" y="{Y_K1 - 40}" width="320" height="80" rx="8" fill="none" stroke="#333" stroke-width="2" stroke-dasharray="6,6"/>')
for k in ("l1", "l2", "l3", "n"):
    kontakt(XL[k], Y_K1, k)
text(2630, Y_K1 - 50, "K1 Sicherheitsschütz: Hauptkontakte (Spule an R1)", 15, weight="bold", halo=True)

# Energiezähler
e(f'<rect x="2620" y="{Y_ZT}" width="320" height="{Y_ZB - Y_ZT}" rx="10" fill="#f8f9fa" stroke="#333" stroke-width="3"/>')
text(2690, Y_ZT + 76, "Energiezähler", 22, weight="bold")
text(2690, Y_ZT + 102, "Bosytro XTM024SD · Adr. 4", 16, farbe_="#555")
text(2690, Y_ZT + 126, "Rückmeldung K1/K2", 15, farbe_="#555")
for k in ("l1", "l2", "l3", "n"):
    klemme(XL[k], Y_ZT, k.upper())
    klemme(XL[k], Y_ZB, k.upper(), "unten")
za, zb = KLEMMEN["zaehler"]
Y_ZA, Y_ZB_ = Y_ZT + 70, Y_ZT + 110
klemme(2620, Y_ZA, za, "links")
klemme(2620, Y_ZB_, zb, "links")

# K2 Hauptkontakte (3 Pole, N durch)
e(f'<rect x="2620" y="{Y_K2 - 40}" width="240" height="80" rx="8" fill="none" stroke="#333" stroke-width="2" stroke-dasharray="6,6"/>')
for k in ("l1", "l2", "l3"):
    kontakt(XL[k], Y_K2, k)
text(2630, Y_K2 - 50, "K2 Regelschütz: Hauptkontakte (Spule an R2)", 15, weight="bold", halo=True)

# Lasten im Stern
for k in ("l1", "l2", "l3"):
    x = XL[k]
    e(f'<rect x="{x - 16}" y="{Y_LAST - 40}" width="32" height="80" fill="#fff" stroke="#000" stroke-width="3"/>')
    linie([(x, Y_LAST + 40), (x, Y_STERN)], "n")
punkt(XL["n"], Y_STERN, "n")
linie([(XL["l1"], Y_STERN), (XL["n"], Y_STERN)], "n")
for k in ("l2", "l3"):
    punkt(XL[k], Y_STERN, "n")
text(2634, Y_LAST - 56, "Lasten je Phase gegen N (statt Ofen)", 15, weight="bold", halo=True)
notes_lt0 = "Je Phase eine Last 230 V (Glühlampe, Halogenstrahler, Heizlüfter). Für die 1-A-Prüfung (K2 verschweißt) mindestens 250 W je Phase."
text(2994, Y_STERN + 34, "PE an Gehäuse", 14, farbe_="pe")

# Zähler A/B zum Bus (links heraus, über F5-Leitungen und L/N gebrückt)
linie_hop(ZAx, 2612, Y_ZA, [F5L, F5N], "a")
linie_hop(ZBx, 2612, Y_ZB_, [F5L, F5N], "b")
linie([(ZAx, Y_ZA), (ZAx, Y_A)], "a")
linie([(ZBx, Y_ZB_), (ZBx, Y_B)], "b")
punkt(ZAx, Y_A, "a")
punkt(ZBx, Y_B, "b")

# 230 V L/N von F5 zu den Lampen
linie([(F5L, Y_LS + 54), (F5L, Y_L)], "l1")
linie([(F5N, Y_LS + 54), (F5N, Y_N)], "n")
linie_hop(FEEDx, F5L, Y_L, [NRETx, ZBx, ZAx], "l1")
linie_hop(NRETx, F5N, Y_N, [ZBx, ZAx, F5L], "n")

notes_lt = [
    "F5 versorgt das Netzteil 24 V (L, N, PE) und die Lampen an R3/R4.",
    "Ohne Drehstrom: L1–L3 hinter F4 brücken und mit 230 V einspeisen.",
    "Zähler versorgt sich aus der Spannung zwischen K1 und K2: antwortet nur bei K1 ein.",
    "R3/R4 schalten 230 V (Relais 250 V/5 A): Berührschutz, Abstand zu den 24-V-Klemmen.",
]
yy = Y_STERN + 60
for s_ in [notes_lt0] + notes_lt:
    t = umbrechen(s_, 82)
    text(KX + 20, yy, t, 15)
    yy += 19 * (t.count("\n") + 1) + 8

# ------------------------------------------------------------------ Legende
LY = 1560
e(f'<rect x="40" y="{LY}" width="{W - 80}" height="270" rx="10" fill="#fcfcfc" stroke="#bbb" stroke-width="2"/>')
text(60, LY + 34, "Legende und Hinweise", 22, weight="bold")
leg = [("st", "+24 V Steuerung hinter F1 (Steuerung, Kette, Spulen)"),
       ("fe", "+24 V Feld hinter F2 (Busgeräte, Bedieneinheit)"),
       ("0v", "0 V (gemeinsam, auch RS485-GND)"),
       ("a", "RS485 A"), ("b", "RS485 B"), ("sig", "geschaltete 24-V-Signale"),
       ("l1", "L1 (braun)"), ("l2", "L2 (schwarz)"), ("l3", "L3 (grau)"),
       ("n", "N (blau)"), ("pe", "PE (grün-gelb)")]
for i, (f, s) in enumerate(leg):
    yy = LY + 70 + (i % 3) * 32
    xx = 60 + (i // 3) * 470
    linie([(xx, yy - 6), (xx + 50, yy - 6)], f, 5)
    text(xx + 62, yy, s, 16)
text(60, LY + 190, "Bogen in einer Leitung = Kreuzung ohne Verbindung · Punkt = Verbindung · gestrichelter Kasten = Hauptkontakte eines Schützes (Spule links)", 16, farbe_="#555")
notes = [
    "M1–M4: Multimeter (mA) in Reihe: M1 Steuerung gesamt · M2 Feld gesamt · M3 Bedieneinheit (Anzeige an/aus) · M4 Spule K1 (Anzug/Halten).",
    "Busreihenfolge: Bedieneinheit (120 Ω) · Hauptsteuerung · Ofenfühler-Messmodul · Kabinenfühler · CO₂-Fühler · Energiezähler (120 Ω).",
    "Abschlüsse prüfen: ohne Versorgung zwischen A und B messen, ca. 60 Ω = 2 × 120 Ω richtig. Stellung des Abschluss-Schiebeschalters so ermitteln.",
    "Adressen einzeln setzen (Messmodul, Kabinenfühler, Zähler ab Werk alle 1!): nur das eine Gerät am Bus, dann neu starten; Messmodul zuletzt.",
    "Energiezähler: erst prüfen, ob er RS485-Klemmen hat, ab Werk evtl. 8E1; Handbuch aus dem Karton fotografieren. Schirm am Tisch nicht aufgelegt.",
]
for i, s in enumerate(notes):
    text(1980, LY + 34 + i * 48, umbrechen(s, 120), 15)

e("</svg>")
Path(__file__).with_name("verkabelung.svg").write_text("\n".join(out), encoding="utf-8")
print("verkabelung.svg geschrieben")
