// PROTOTYP – wegwerfen. Bedienablauf aus prototypes/dial-bedienablauf.prototype.html auf dem echten M5Stack Dial.
// Der StampPLC läuft hier simuliert mit; Ereignisse aus der Welt (Tür, STB, CO₂ …) kommen über die serielle Konsole.
// Konsole: 115200 Bd, "?" zeigt die Befehle.
#include <M5Dial.h>
#include <vector>
#include <math.h>
#include "fonts.h"

// ============================================================ Hilfen
enum Zustand { AUS, AUFHEIZEN, BEREIT, TROCKNEN, STOERUNG };
enum Typ { DREHEN, DRUECKEN, HALTEN };
enum Ton { T_KEIN, T_TICK, T_KLICK, T_START, T_STOPP, T_NEIN, T_BEREIT, T_ENDE, T_FRAGE, T_WARNUNG, T_TUER, T_STOERUNG, T_ANZAHL };
static const char *NAMEN[] = {"Aus", "Aufheizen", "Bereit", "Trocknungslauf", "Störung"};
static const char *LAUT[] = {"aus", "leise", "mittel", "laut"};
static const char *TONARTEN[] = {"nüchtern", "8-Bit", "Melodie"};
static const char *FUEHLER[] = {"SHT40 oberste Bank", "Pt1000 über Ofen"};

static bool ok(float v) { return !isnan(v); }
static bool laeuft(int z) { return z == AUFHEIZEN || z == BEREIT; }
static String zwei(int v) { return (v < 10 ? "0" : "") + String(v); }
static String uhr(float min) {
  int m = (((int)lroundf(min)) % 1440 + 1440) % 1440;
  return zwei(m / 60) + ":" + zwei(m % 60);
}
static String uhrText(float min) { return uhr(min) + " Uhr"; }
static String hm(float min) {
  int h = (int)floorf(min / 60), r = (int)lroundf(fmodf(min, 60));
  if (r == 60) { h++; r = 0; }
  return String(h) + ":" + zwei(r) + " h";
}
/** Zahl im deutschen Format, höchstens n Nachkommastellen, "–" ohne Wert. */
static String zahl(float v, int n = 1) {
  if (!ok(v)) return "–";
  double f = pow(10, n), r = round(v * f) / f;
  bool neg = r < 0;
  r = fabs(r);
  long ganz = (long)floor(r + 1e-9);
  long frac = lround((r - ganz) * f);
  if (frac >= f) { ganz++; frac = 0; }
  String g = String(ganz);
  if (g.length() > 3) {
    String o;
    int c = 0;
    for (int i = g.length() - 1; i >= 0; i--) {
      o = String(g[i]) + o;
      if (++c % 3 == 0 && i > 0) o = String("\u00A0") + o;
    }
    g = o;
  }
  String s = (neg ? "-" : "") + g;
  if (n > 0 && frac > 0) {
    String fs = String(frac);
    while ((int)fs.length() < n) fs = "0" + fs;
    while (fs.endsWith("0")) fs.remove(fs.length() - 1);
    s += "," + fs;
  }
  return s;
}
static float rund(float v, int n = 0) { return ok(v) ? roundf(v * powf(10, n)) / powf(10, n) : NAN; }
static void log(const String &s) { Serial.println(s); }

// ============================================================ Register (StampPLC → Dial)
struct Meldung { String id; char art; String text; String grundtext; };  // art: s Störung, w Warnung, h Hinweis, f Rückfrage
struct Punkt { float ofen, sitz, sitzRF, boden, bodenRF, co2, leistung; };
struct Statistik {
  float aufheizMin, aufheizRate, energieAufheizen, ueberschwingen, bereitMin, bereitMax, einschaltquote, taktAn, taktAus, kosten;
  long schaltspiele, schaltspieleGesamt;
};
struct Reg {
  int zustand; float ist; int soll, dauer, rest, trockenRest, uhrzeit; float ende; bool gekappt, freigabe; int aufheizRestMin, abschalt;
  float ofen, sitz, sitzRF, sitzAF, boden, bodenRF, bodenAF, co2, feuchte, leistung, strom, energie;
  Statistik st; std::vector<Punkt> verlauf; int verlaufMin;
  int stufe, stossRest; bool tuerOffen; int tuerOffenMin, fuehler;
  int co2Stufe1, co2Stufe2, probe, stossDauer, tuerWarnung, tuerAus, preis; float hystOben, hystUnten; int lautstaerke, tonart;
  int einstellungen;  // 0 gesperrt, 1 offen, 2 Code falsch
  String startSperre; int signalArt, signalSeq, alarm; std::vector<Meldung> meldungen; int quittSeq;
};

static float feldWert(const Reg &r, const String &f) {
  if (f == "soll") return r.soll;
  if (f == "dauer") return r.dauer;
  if (f == "rest") return r.rest;
  if (f == "co2Stufe1") return r.co2Stufe1;
  if (f == "co2Stufe2") return r.co2Stufe2;
  if (f == "probe") return r.probe;
  if (f == "stossDauer") return r.stossDauer;
  if (f == "abschalt") return r.abschalt;
  if (f == "tuerWarnung") return r.tuerWarnung;
  if (f == "tuerAus") return r.tuerAus;
  if (f == "preis") return r.preis;
  if (f == "hystOben") return r.hystOben;
  if (f == "hystUnten") return r.hystUnten;
  if (f == "lautstaerke") return r.lautstaerke;
  if (f == "tonart") return r.tonart;
  if (f == "fuehler") return r.fuehler;
  return 0;
}

// ============================================================ DialLogik
struct Grenze { const char *feld; float min, max, schritt; };
static const Grenze GRENZEN[] = {
  {"soll", 40, 110, 5}, {"dauer", 30, 360, 15}, {"rest", 15, 360, 15}, {"co2Stufe1", 600, 2000, 100}, {"co2Stufe2", 700, 3000, 100},
  {"probe", 1, 15, 1}, {"stossDauer", 5, 30, 5}, {"abschalt", 540, 900, 30}, {"tuerWarnung", 1, 10, 1}, {"tuerAus", 5, 30, 5},
  {"preis", 10, 80, 1}, {"hystOben", 0.5, 5, 0.5}, {"hystUnten", 0.5, 5, 0.5}, {"lautstaerke", 0, 3, 1}, {"tonart", 0, 2, 1},
};
static const char *EINSTELLBAR[] = {"soll", "dauer", "hystOben", "hystUnten", "co2Stufe1", "co2Stufe2", "probe", "stossDauer",
                                    "abschalt", "tuerWarnung", "tuerAus", "preis", "lautstaerke", "tonart"};
static const Grenze *grenze(const String &f) {
  for (auto &g : GRENZEN) if (f == g.feld) return &g;
  return nullptr;
}
static bool einstellbar(const String &f) {
  for (auto e : EINSTELLBAR) if (f == e) return true;
  return false;
}
static const uint32_t BUS_TIMEOUT = 3000, EDIT_TIMEOUT = 10000, ZURUECK_NACH = 8000, MENUE_TIMEOUT = 60000, DIMMEN_NACH = 60000, ALARM_ALLE = 4000;

struct Befehl { bool da = false; String art; float wert = 0; String id, code; int seq = 0; };
struct Dial {
  bool hatPlc = false; Reg plc; uint32_t seitMaster = 0; int seite = 0;
  bool edit = false; String editFeld; float editWert = 0;
  String menue; bool pin = false; int pinZ[4]; int pinN = 0, pinAktuell = 0;
  Befehl befehl; int seq = 0; std::vector<String> gesehen; uint32_t ruhe = 0; bool gedimmt = false; uint32_t alarmMs = 0;
  int tonArt = T_KEIN, tonVar = -1, tonNr = 0; String notiz;
} D;

static bool verbunden() { return D.hatPlc && D.seitMaster < BUS_TIMEOUT; }

static std::vector<String> seiten() {
  std::vector<String> l;
  if (!D.hatPlc) return l;
  auto add = [&](std::initializer_list<const char *> x) { for (auto s : x) l.push_back(s); };
  const Reg &p = D.plc;
  if (D.menue == "messwerte") add({"m_ofen", "m_sitz", "m_sitzRF", "m_boden", "m_bodenRF", "m_co2", "m_leistung", "zurueck"});
  else if (D.menue == "statistik") add({"s_aufheizen", "s_halten", "s_quote", "s_takt", "s_schaltspiele", "s_energie", "zurueck"});
  else if (D.menue == "einstellungen") {
    if (p.einstellungen == 1) add({"fuehler", "hystOben", "hystUnten", "co2Stufe1", "co2Stufe2", "probe", "stossDauer", "abschalt",
                                   "tuerWarnung", "tuerAus", "preis", "lautstaerke", "tonart", "zurueck"});
    else add({"code"});
  } else if (laeuft(p.zustand)) add({"uebersicht", "soll", "rest", "lueftung", "messwerte", "statistik", "einstellungen"});
  else if (p.zustand == TROCKNEN) add({"trocknen", "start", "soll", "dauer", "messwerte", "statistik", "einstellungen"});
  else if (p.zustand == STOERUNG) add({"stoerung"});
  else add({"start", "soll", "dauer", "messwerte", "statistik", "einstellungen"});
  return l;
}

static const Meldung *offeneMeldung() {
  if (!D.hatPlc) return nullptr;
  for (auto &m : D.plc.meldungen) if (m.art == 's') return &m;
  for (auto &m : D.plc.meldungen) if (m.art == 'f') return &m;
  for (auto &m : D.plc.meldungen) {
    if (m.art != 'w') continue;
    bool g = false;
    for (auto &id : D.gesehen) if (id == m.id) g = true;
    if (!g) return &m;
  }
  return nullptr;
}

static void ton(int art, int variante = -1) { D.tonArt = art; D.tonVar = variante; D.tonNr++; }
static void sende(const String &art, float wert = 0, const String &id = "", const String &code = "") {
  D.seq++;
  D.befehl = {true, art, wert, id, code, D.seq};
}
static void menueVerlassen() {
  if (D.menue == "einstellungen") sende("sperren");
  D.menue = ""; D.pin = false; D.edit = false; D.seite = 0;
}

static void evMaster(const Reg &r) {
  bool hatte = D.hatPlc;
  int altZustand = D.plc.zustand, altEinst = D.plc.einstellungen, altSignal = D.plc.signalSeq, altAlarm = D.plc.alarm;
  D.plc = r; D.hatPlc = true; D.seitMaster = 0; D.notiz = "";
  if (D.befehl.da && r.quittSeq >= D.befehl.seq) D.befehl.da = false;
  if (D.menue == "einstellungen" && hatte && altEinst == 1 && r.einstellungen != 1) {
    D.menue = ""; D.edit = false; D.seite = 0; D.notiz = "Einstellungen gesperrt";
  }
  if (D.menue == "" && (!hatte || altZustand != r.zustand)) { D.seite = 0; D.edit = false; D.gedimmt = false; D.ruhe = 0; }
  D.seite = min(D.seite, max(0, (int)seiten().size() - 1));
  std::vector<String> g;
  for (auto &id : D.gesehen) for (auto &m : r.meldungen) if (m.id == id) { g.push_back(id); break; }
  D.gesehen = g;
  if (hatte && r.signalSeq != altSignal) ton(r.signalArt);
  if (r.alarm && (!hatte || altAlarm != r.alarm)) { ton(r.alarm); D.alarmMs = 0; D.gedimmt = false; }
}

static void evZeit(uint32_t ms) {
  D.seitMaster += ms; D.ruhe += ms; D.notiz = "";
  if (D.edit && D.ruhe > EDIT_TIMEOUT) { D.edit = false; D.notiz = "Einstellen verworfen (10 s ohne Eingabe)"; }
  if (D.pin && D.ruhe > EDIT_TIMEOUT) { D.pin = false; D.menue = ""; D.seite = 0; D.notiz = "Code-Eingabe abgebrochen"; }
  if (D.menue != "" && D.ruhe > MENUE_TIMEOUT && verbunden()) { menueVerlassen(); D.notiz = "Menü nach 60 s ohne Eingabe verlassen"; }
  if (D.menue == "" && !D.edit && D.seite != 0 && D.ruhe > ZURUECK_NACH) { D.seite = 0; D.notiz = "zurück zur ersten Seite"; }
  if (D.hatPlc && !laeuft(D.plc.zustand) && D.ruhe > DIMMEN_NACH) D.gedimmt = true;
  if (D.hatPlc && D.plc.alarm && verbunden()) {
    D.alarmMs += ms;
    if (D.alarmMs >= ALARM_ALLE) { ton(D.plc.alarm); D.alarmMs = 0; }
  } else D.alarmMs = 0;
}

static void evEingabe(int typ, int richtung) {
  if (!verbunden()) { D.notiz = "Eingabe ignoriert: keine Verbindung"; return; }
  D.ruhe = 0; D.notiz = "";
  if (D.gedimmt) { D.gedimmt = false; D.notiz = "Dial geweckt"; return; }
  if (typ != HALTEN) ton(typ == DREHEN ? T_TICK : T_KLICK);
  int z = D.plc.zustand;
  auto liste = seiten();
  String seite = liste.empty() ? "" : liste[D.seite];
  const Meldung *m = offeneMeldung();

  if (typ == HALTEN) {
    if (laeuft(z) || (z == TROCKNEN && seite != "start")) {
      ton(T_STOPP); sende("stopp");
      D.menue = ""; D.pin = false; D.edit = false; D.seite = 0; D.notiz = "Halten: Stopp gesendet"; return;
    }
    if (m) { ton(T_NEIN); D.notiz = "Erst die Meldung quittieren"; return; }
    if (seite == "start" && D.menue == "") {
      if (D.plc.startSperre.length()) { ton(T_NEIN); D.notiz = "Start gesperrt: " + D.plc.startSperre; return; }
      ton(T_START); sende("start"); D.notiz = "Halten: Start gesendet"; return;
    }
    ton(T_NEIN); D.notiz = "Halten: hier ohne Wirkung"; return;
  }
  if (m && m->art == 'f') {
    String id = m->id;
    if (typ == DRUECKEN) { sende("quittieren", 0, id); D.notiz = "Rückfrage: verlängern"; }
    else { sende("ablehnen", 0, id); D.notiz = "Rückfrage: nein"; }
    return;
  }
  if (m) {
    if (typ == DRUECKEN) {
      String id = m->id; char art = m->art;
      sende("quittieren", 0, id);
      if (art == 'w') D.gesehen.push_back(id);
      D.notiz = "Meldung " + id + " quittiert";
    } else D.notiz = "Erst die Meldung quittieren (Drücken)";
    return;
  }
  if (D.pin) {
    if (typ == DREHEN) { D.pinAktuell = (D.pinAktuell + richtung + 10) % 10; return; }
    D.pinZ[D.pinN++] = D.pinAktuell;
    if (D.pinN < 4) { D.pinAktuell = 0; return; }
    String code;
    for (int i = 0; i < 4; i++) code += String(D.pinZ[i]);
    sende("entsperren", 0, "", code); D.pin = false; D.seite = 0; D.notiz = "Code gesendet"; return;
  }
  if (D.edit) {
    if (typ == DREHEN) {
      if (D.editFeld == "fuehler") { D.editWert = D.editWert == 1 ? 0 : 1; return; }
      const Grenze *g = grenze(D.editFeld);
      D.editWert = constrain(D.editWert + richtung * g->schritt, g->min, g->max);
      if (D.editFeld == "tonart") ton(T_BEREIT, (int)D.editWert);
      return;
    }
    sende(D.editFeld, D.editWert); D.edit = false; D.notiz = D.editFeld + " = " + zahl(D.editWert) + " gesendet"; return;
  }
  if (typ == DREHEN) { int n = liste.size(); D.seite = (D.seite + richtung + n) % n; return; }
  if (einstellbar(seite)) { D.edit = true; D.editFeld = seite; D.editWert = feldWert(D.plc, seite); return; }
  if (seite == "start") D.notiz = "Zum Starten 2 s halten";
  else if (seite == "rest") { D.edit = true; D.editFeld = "rest"; D.editWert = max(15.0f, ceilf(D.plc.rest / 15.0f) * 15); }
  else if (seite == "fuehler") {
    if (laeuft(z)) D.notiz = "Regelfühler nur ohne Heizen wählbar";
    else { D.edit = true; D.editFeld = "fuehler"; D.editWert = D.plc.fuehler; }
  } else if (seite == "lueftung") { sende("stoss"); D.notiz = "Stoßlüften gesendet"; }
  else if (seite == "einstellungen") {
    D.menue = "einstellungen"; D.seite = 0;
    if (D.plc.einstellungen != 1) { D.pin = true; D.pinN = 0; D.pinAktuell = 0; }
  } else if (seite == "code") { if (D.plc.einstellungen == 2) { menueVerlassen(); D.notiz = "Falscher Code, zurück"; } }
  else if (seite == "messwerte" || seite == "statistik") { D.menue = seite; D.seite = 0; }
  else if (seite == "zurueck") { menueVerlassen(); D.notiz = "Menü verlassen"; }
}

// ============================================================ Simulierter StampPLC
static const char *CODE = "1234";
static const int TAKT_MIN = 5, VERLAUF_PUNKTE = 60;
static const long SCHALTSPIELE_BISHER = 4306;

struct Plc {
  int zustand = AUS; float ist = 21; int soll = 80, dauer = 180; float rest = 0, trockenRest = 0, ah = 10, co2 = 600;
  int stufe = 0; float stossRest = 0; bool tuerOffen = false; float tuerOffenMin = 0; bool tuerStumm = false;
  int fuehler = 0; bool kette = true, busOk = true, shtOk = true;
  int co2Stufe1 = 1000, co2Stufe2 = 1500, probe = 4, stossDauer = 10, abschalt = 720, tuerWarnung = 2, tuerAus = 10, preis = 30, einstellungen = 0;
  float hystOben = 1, hystUnten = 2; int lautstaerke = 2, tonart = 0;
  float zeit = 19 * 60; bool freigabe = false, abgelehnt = false; int signalArt = 0, signalSeq = 0;
  bool k2 = false; float seitSchalt = 99, leistung = 0, energie = 0, energieAufheizen = NAN, uhr = 0, aufheizEnde = NAN, startTemp = 21;
  float bereitMin = NAN, bereitMax = NAN, bereitZeit = 0, bereitAn = 0; std::vector<float> taktAn, taktAus; long schaltspiele = 0;
  std::vector<Punkt> verlauf; std::vector<Meldung> meldungen; int quittSeq = 0;
} P;

static float sitzTemp() { return 20 + (P.ist - 20) * 0.75f; }
static float bodenTemp() { return 20 + (P.ist - 20) * 0.35f; }
static float relFeuchte(float ah, float t) { return min(100.0f, (ah * (273.15f + t)) / (6.112f * expf((17.67f * t) / (t + 243.5f)) * 2.1674f)); }
static bool regelOk() { return P.fuehler != 0 || P.shtOk; }
static float regelwert() { return P.fuehler == 1 ? P.ist : P.shtOk ? sitzTemp() : NAN; }
static float abschaltUhr() { return fmodf(P.abschalt + 720, 1440); }
static float bisAbschalt() { return fmodf(abschaltUhr() - P.zeit + 1440, 1440); }
static float aufheizRest() { return P.zustand == BEREIT || !regelOk() ? 0 : max(0.0f, (P.soll - P.hystUnten - regelwert()) / 1.3f); }
static float geplanteMin() { return aufheizRest() + (laeuft(P.zustand) ? P.rest : P.dauer); }
static bool gekappt() { return !P.freigabe && geplanteMin() > bisAbschalt(); }
static float endeUhr() { return gekappt() ? abschaltUhr() : fmodf(P.zeit + geplanteMin(), 1440); }
static void signal(int art) { P.signalArt = art; P.signalSeq++; }
static bool hatMeldung(const char *id) { for (auto &m : P.meldungen) if (m.id == id) return true; return false; }
static void meldungWeg(const char *id) {
  for (size_t i = 0; i < P.meldungen.size();) if (P.meldungen[i].id == id) P.meldungen.erase(P.meldungen.begin() + i); else i++;
}
static void meldungSetzen(const Meldung &m) { meldungWeg(m.id.c_str()); P.meldungen.push_back(m); }

static Punkt messwerte() {
  float s = sitzTemp(), b = bodenTemp();
  return {P.ist, P.shtOk ? s : NAN, P.shtOk ? relFeuchte(P.ah, s) : NAN, b, relFeuchte(P.ah, b), P.co2, P.leistung};
}

static std::vector<Punkt> verlaufVerdichten() {
  const auto &v = P.verlauf;
  if ((int)v.size() <= VERLAUF_PUNKTE) return v;
  std::vector<Punkt> out;
  float k = (float)v.size() / VERLAUF_PUNKTE;
  for (int i = 0; i < VERLAUF_PUNKTE; i++) {
    int a = floorf(i * k), e = floorf((i + 1) * k);
    Punkt o = {0, 0, 0, 0, 0, 0, 0};
    for (int j = a; j < e; j++) {
      o.ofen += v[j].ofen; o.sitz += v[j].sitz; o.sitzRF += v[j].sitzRF; o.boden += v[j].boden;
      o.bodenRF += v[j].bodenRF; o.co2 += v[j].co2; o.leistung += v[j].leistung;
    }
    float n = e - a;
    out.push_back({o.ofen / n, o.sitz / n, o.sitzRF / n, o.boden / n, o.bodenRF / n, o.co2 / n, o.leistung / n});
  }
  return out;
}

static float mittel(const std::vector<float> &a) {
  if (a.empty()) return NAN;
  float s = 0;
  for (float x : a) s += x;
  return s / a.size();
}

static Reg plcRegister() {
  Punkt m = messwerte();
  bool l = laeuft(P.zustand);
  Reg r;
  r.zustand = P.zustand; r.ist = regelOk() ? roundf(regelwert()) : NAN; r.soll = P.soll; r.dauer = P.dauer; r.rest = lroundf(P.rest);
  r.trockenRest = lroundf(P.trockenRest); r.uhrzeit = (int)floorf(P.zeit);
  r.ende = l || P.zustand == AUS ? roundf(endeUhr()) : NAN; r.gekappt = gekappt(); r.freigabe = P.freigabe;
  r.aufheizRestMin = lroundf(aufheizRest()); r.abschalt = P.abschalt;
  r.ofen = rund(m.ofen); r.sitz = rund(m.sitz); r.sitzRF = rund(m.sitzRF); r.sitzAF = P.shtOk ? rund(P.ah, 1) : NAN;
  r.boden = rund(m.boden); r.bodenRF = rund(m.bodenRF); r.bodenAF = rund(P.ah, 1); r.co2 = rund(m.co2); r.feuchte = rund(m.sitzRF);
  r.leistung = P.leistung; r.strom = P.k2 ? 15.9 : 0; r.energie = rund(P.energie, 1);
  Statistik &s = r.st;
  s.aufheizMin = P.aufheizEnde;
  s.aufheizRate = ok(P.aufheizEnde) ? rund((P.soll - P.startTemp) / max(1.0f, P.aufheizEnde), 1) : NAN;
  s.energieAufheizen = rund(P.energieAufheizen, 1);
  s.ueberschwingen = ok(P.bereitMax) ? rund(P.bereitMax - P.soll) : NAN;
  s.bereitMin = rund(P.bereitMin); s.bereitMax = rund(P.bereitMax);
  s.einschaltquote = P.bereitZeit > 0 ? roundf(100 * P.bereitAn / P.bereitZeit) : NAN;
  s.taktAn = rund(mittel(P.taktAn)); s.taktAus = rund(mittel(P.taktAus));
  s.schaltspiele = P.schaltspiele; s.schaltspieleGesamt = SCHALTSPIELE_BISHER + P.schaltspiele;
  s.kosten = rund(P.energie * P.preis / 100, 2);
  r.verlauf = verlaufVerdichten(); r.verlaufMin = P.verlauf.size();
  r.stufe = P.stufe; r.stossRest = (int)ceilf(P.stossRest); r.tuerOffen = P.tuerOffen; r.tuerOffenMin = (int)floorf(P.tuerOffenMin);
  r.fuehler = P.fuehler; r.co2Stufe1 = P.co2Stufe1; r.co2Stufe2 = P.co2Stufe2; r.probe = P.probe; r.stossDauer = P.stossDauer;
  r.tuerWarnung = P.tuerWarnung; r.tuerAus = P.tuerAus; r.preis = P.preis; r.einstellungen = P.einstellungen;
  r.hystOben = P.hystOben; r.hystUnten = P.hystUnten; r.lautstaerke = P.lautstaerke; r.tonart = P.tonart;
  r.startSperre = !P.kette ? "Sicherheitskette offen" : !regelOk() ? "Regelfühler SHT40 fehlt" : "";
  r.signalArt = P.signalArt; r.signalSeq = P.signalSeq;
  r.alarm = T_KEIN;
  for (auto &x : P.meldungen) if (x.art == 's') r.alarm = T_STOERUNG;
  if (!r.alarm) for (auto &x : P.meldungen) if (x.id == "tuer" && x.art == 'w') r.alarm = T_TUER;
  r.meldungen = P.meldungen; r.quittSeq = P.quittSeq;
  return r;
}

static void mitternachtPruefen() {
  bool offen = hatMeldung("mitternacht");
  if (laeuft(P.zustand) && gekappt() && !P.abgelehnt) {
    if (!offen) {
      meldungSetzen({"mitternacht", 'f', "Verlängern bis ca. " + uhr(P.zeit + geplanteMin()) + " Uhr?", ""});
      signal(T_FRAGE);
      log("StampPLC: fragt nach, ob über " + uhr(abschaltUhr()) + " Uhr hinaus");
    }
  } else if (offen) meldungWeg("mitternacht");
}

static void saunaabendEnde(const String &grund, bool mitTon = true) {
  P.zustand = TROCKNEN; P.trockenRest = 30; P.rest = 0; P.stossRest = 0;
  meldungWeg("mitternacht"); meldungWeg("tuer");
  if (mitTon) signal(T_ENDE);
  log("StampPLC: " + grund + ", Trocknungslauf");
}

static void plcBefehl(const Befehl &b) {
  P.quittSeq = b.seq;
  bool l = laeuft(P.zustand);
  static const char *EINST[] = {"fuehler", "hystOben", "hystUnten", "lautstaerke", "tonart", "co2Stufe1", "co2Stufe2", "probe",
                                "stossDauer", "abschalt", "tuerWarnung", "tuerAus", "preis"};
  for (auto e : EINST) if (b.art == e && P.einstellungen != 1) { log("StampPLC lehnt ab: Einstellungen gesperrt"); return; }
  const String &a = b.art;
  int w = (int)b.wert;
  if (a == "start") {
    if (!P.kette) { log("StampPLC lehnt Start ab: Sicherheitskette offen"); return; }
    if (!regelOk()) { log("StampPLC lehnt Start ab: Regelfühler SHT40 fehlt"); return; }
    P.zustand = AUFHEIZEN; P.rest = P.dauer; P.trockenRest = 0; P.verlauf.clear(); P.uhr = 0; P.energie = 0; P.energieAufheizen = NAN;
    P.aufheizEnde = NAN; P.startTemp = regelwert(); P.freigabe = false; P.abgelehnt = false; P.bereitMin = NAN; P.bereitMax = NAN;
    P.bereitZeit = 0; P.bereitAn = 0; P.taktAn.clear(); P.taktAus.clear(); P.schaltspiele = 0; P.seitSchalt = 99; P.tuerStumm = false;
    meldungWeg("tuerAus"); meldungWeg("sht40");
    log("StampPLC: Saunaabend gestartet, Saunazeit zählt ab Bereit");
    mitternachtPruefen();
  } else if (a == "stopp") {
    if (l) saunaabendEnde("Saunaabend beendet", false);
    else if (P.zustand == TROCKNEN) { P.zustand = AUS; P.trockenRest = 0; log("StampPLC: Trocknungslauf abgebrochen"); }
  } else if (a == "soll") P.soll = w;
  else if (a == "dauer") { P.dauer = w; P.abgelehnt = false; }
  else if (a == "rest") { P.rest = min(360, w); P.abgelehnt = false; mitternachtPruefen(); }
  else if (a == "fuehler") { if (!l) P.fuehler = w; else log("StampPLC lehnt ab: heizt gerade"); }
  else if (a == "co2Stufe1") P.co2Stufe1 = min(w, P.co2Stufe2 - 100);
  else if (a == "co2Stufe2") P.co2Stufe2 = max(w, P.co2Stufe1 + 100);
  else if (a == "probe") P.probe = w;
  else if (a == "stossDauer") P.stossDauer = w;
  else if (a == "tuerWarnung") P.tuerWarnung = w;
  else if (a == "preis") P.preis = w;
  else if (a == "hystOben") P.hystOben = b.wert;
  else if (a == "hystUnten") P.hystUnten = b.wert;
  else if (a == "lautstaerke") P.lautstaerke = w;
  else if (a == "tonart") P.tonart = w;
  else if (a == "tuerAus") P.tuerAus = max(w, P.tuerWarnung + 1);
  else if (a == "abschalt") { P.abschalt = w; P.abgelehnt = false; mitternachtPruefen(); }
  else if (a == "stoss") { P.stossRest = P.stossDauer; log("StampPLC: Stoßlüften " + String(P.stossDauer) + " min, beide Lüfter"); }
  else if (a == "entsperren") { P.einstellungen = b.code == CODE ? 1 : 2; log(String("StampPLC: Code ") + (b.code == CODE ? "richtig" : "falsch")); }
  else if (a == "sperren") P.einstellungen = 0;
  else if (a == "ablehnen") {
    if (b.id == "mitternacht") { P.abgelehnt = true; meldungWeg("mitternacht"); log("StampPLC: endet um " + uhr(abschaltUhr()) + " Uhr"); }
  } else if (a == "quittieren") {
    Meldung *m = nullptr;
    for (auto &x : P.meldungen) if (x.id == b.id) m = &x;
    if (!m) return;
    if (m->id == "mitternacht") { P.freigabe = true; meldungWeg("mitternacht"); log("StampPLC: über " + uhr(abschaltUhr()) + " Uhr hinaus freigegeben"); return; }
    if (m->id == "tuer") { P.tuerStumm = true; m->art = 'h'; log("StampPLC: Tür-Warnton aus, Hinweis bleibt"); return; }
    if (m->id == "kette" && !P.kette && m->art == 's') {
      m->text = m->grundtext + " – Ursache besteht noch.";
      log("StampPLC: Quittieren abgelehnt, Ursache besteht");
      return;
    }
    String id = m->id;
    meldungWeg(id.c_str());
    bool nochStoerung = false;
    for (auto &x : P.meldungen) if (x.art == 's') nochStoerung = true;
    if (P.zustand == STOERUNG && !nochStoerung) { P.zustand = TROCKNEN; P.trockenRest = 30; }
    log("StampPLC: Meldung " + id + " gelöscht");
  }
}

static void plcSchritt(float dt) {
  if (dt == 0) return;
  if (laeuft(P.zustand) && !P.freigabe && bisAbschalt() <= dt) {
    P.zeit = fmodf(P.zeit + dt, 1440);
    saunaabendEnde("Abschaltzeit " + uhr(abschaltUhr()) + " Uhr erreicht");
  } else P.zeit = fmodf(P.zeit + dt, 1440);

  if (P.tuerOffen) P.tuerOffenMin += dt; else { P.tuerOffenMin = 0; P.tuerStumm = false; }
  if (laeuft(P.zustand) && P.tuerOffen) {
    if (P.tuerOffenMin >= P.tuerAus) {
      saunaabendEnde("Tür " + String(P.tuerAus) + " min offen, Ofen aus");
      meldungSetzen({"tuerAus", 'w', "Ofen aus: Die Tür war " + String(P.tuerAus) + " min offen.", ""});
    } else if (P.tuerOffenMin >= P.tuerWarnung) {
      bool neu = !hatMeldung("tuer");
      meldungSetzen({"tuer", P.tuerStumm ? 'h' : 'w', "Tür seit " + String((int)P.tuerOffenMin) + " min offen. Bitte schließen, sonst geht der Ofen nach " +
                     String(P.tuerAus) + " min aus.", ""});
      if (neu) log("StampPLC: Tür-Warnung");
    }
  }
  if (!P.tuerOffen) meldungWeg("tuer");
  bool l = laeuft(P.zustand);

  float r = regelwert();
  P.seitSchalt += dt;
  bool k2 = P.k2;
  if (!l || !P.kette || !ok(r)) k2 = false;
  else if (P.zustand == AUFHEIZEN) k2 = true;
  else if (P.k2 && r >= P.soll + P.hystOben && P.seitSchalt >= TAKT_MIN) k2 = false;
  else if (!P.k2 && r <= P.soll - P.hystUnten && P.seitSchalt >= TAKT_MIN) k2 = true;
  if (k2 != P.k2) {
    if (P.zustand == BEREIT && P.bereitZeit >= P.seitSchalt) (P.k2 ? P.taktAn : P.taktAus).push_back(P.seitSchalt);
    if (k2) P.schaltspiele++;
    P.k2 = k2; P.seitSchalt = 0;
  }
  P.ist += P.k2 ? 1.3f * dt : -max(0.05f, (P.ist - 20) * 0.01f) * dt;
  if (P.ist < 20) P.ist = 20;
  P.leistung = P.k2 ? 11 : 0;
  P.energie += P.leistung * dt / 60;
  if (P.zustand == AUFHEIZEN && ok(r) && regelwert() >= P.soll - P.hystUnten) {
    P.zustand = BEREIT; P.aufheizEnde = roundf(P.uhr); P.energieAufheizen = P.energie;
    signal(T_BEREIT);
    log("StampPLC: Solltemperatur erreicht nach " + String((int)P.aufheizEnde) + " min, Saunazeit läuft");
  }
  if (P.zustand == BEREIT) {
    P.bereitZeit += dt;
    if (P.k2) P.bereitAn += dt;
    float rw = regelwert();
    P.bereitMax = ok(P.bereitMax) ? max(P.bereitMax, rw) : rw;
    if (P.bereitZeit > 10) P.bereitMin = ok(P.bereitMin) ? min(P.bereitMin, rw) : rw;
  }
  if (l || P.zustand == TROCKNEN) {
    int vorher = floorf(P.uhr);
    P.uhr += dt;
    if ((int)floorf(P.uhr) > vorher) P.verlauf.push_back(messwerte());
  }
  if (laeuft(P.zustand)) {
    if (P.zustand == BEREIT) P.rest -= dt;
    P.co2 += (P.stufe == 0 ? 15 : P.stufe == 1 ? -5 : -40) * dt;
    P.ah = max(6.0f, P.ah + (P.stufe == 0 ? 0.15f : P.stufe == 1 ? 0.05f : -0.1f) * dt);
    if (P.rest <= 0) saunaabendEnde("Saunazeit abgelaufen");
  } else P.co2 += (450 - P.co2) * std::min(1.0f, 0.05f * dt);
  if (P.zustand == TROCKNEN || P.zustand == STOERUNG) {
    P.trockenRest -= dt; P.ah = max(8.0f, P.ah - 0.3f * dt);
    if (P.zustand == TROCKNEN && P.trockenRest <= 0) { P.zustand = AUS; P.trockenRest = 0; log("StampPLC: Trocknungslauf fertig"); }
  }
  bool warStoss = P.stossRest > 0;
  P.stossRest = max(0.0f, P.stossRest - dt);
  if (warStoss && P.stossRest == 0) log("StampPLC: Stoßlüften vorbei, Automatik übernimmt");
  if (P.stossRest > 0 || P.zustand == TROCKNEN || P.zustand == STOERUNG) P.stufe = 2;
  else if (P.zustand == AUFHEIZEN || !laeuft(P.zustand)) P.stufe = 0;
  else P.stufe = P.co2 > P.co2Stufe2 ? 2 : P.co2 > P.co2Stufe1 ? 1 : 0;
  if (P.co2 > 2000 && !hatMeldung("co2")) {
    meldungSetzen({"co2", 'w', "CO₂ hoch (" + String((int)P.co2) + " ppm). Lüftung läuft auf Stufe 2.", ""});
    signal(T_WARNUNG);
  }
  if (P.co2 < 1200) meldungWeg("co2");
  mitternachtPruefen();
}

// Ereignisse aus der Welt, über die serielle Konsole ausgelöst
static void weltTuer() { P.tuerOffen = !P.tuerOffen; log(P.tuerOffen ? "Welt: Tür offen" : "Welt: Tür zu"); }
static void weltBus() { P.busOk = !P.busOk; log(P.busOk ? "Welt: Bus wieder verbunden" : "Welt: Bus getrennt"); }
static void weltStb() {
  P.kette = !P.kette;
  if (!P.kette) {
    String g = "Sicherheitskette offen, Ofen aus. STB am Ofen prüfen und von Hand zurücksetzen.";
    if (laeuft(P.zustand)) { P.zustand = STOERUNG; P.rest = 0; P.trockenRest = 30; }
    meldungSetzen({"kette", 's', g, g});
    log("Welt: STB ausgelöst");
  } else log("Welt: STB von Hand zurückgesetzt");
}
static void weltCo2() {
  P.co2 = 2400;
  meldungSetzen({"co2", 'w', "CO₂ hoch (2400 ppm). Lüftung läuft auf Stufe 2.", ""});
  signal(T_WARNUNG);
  log("Welt: CO₂ steigt auf 2400 ppm");
}
static void weltSht() {
  P.shtOk = !P.shtOk;
  if (!P.shtOk) {
    if (P.fuehler == 0 && laeuft(P.zustand)) {
      String g = "Regelfühler SHT40 antwortet nicht – Ofen aus. Zum Weitersaunieren in den Einstellungen Pt1000 wählen und neu starten.";
      P.zustand = STOERUNG; P.rest = 0; P.trockenRest = 30;
      meldungSetzen({"sht40", 's', g, g});
    } else {
      meldungSetzen({"sht40", 'w', P.fuehler == 0 ? "SHT40 oberste Bank antwortet nicht. Starten nur mit Pt1000 als Regelfühler (Einstellungen)."
                                                  : "SHT40 oberste Bank antwortet nicht. Geregelt wird weiter über den Pt1000.", ""});
      signal(T_WARNUNG);
    }
  } else {
    for (size_t i = 0; i < P.meldungen.size();)
      if (P.meldungen[i].id == "sht40" && P.meldungen[i].art != 's') P.meldungen.erase(P.meldungen.begin() + i); else i++;
  }
  log(P.shtOk ? "Welt: SHT40 wieder da" : "Welt: SHT40 fällt aus");
}

// ============================================================ Töne (Buzzer)
struct Note { uint16_t hz, ms, bis; };
typedef std::vector<Note> Folge;
static const bool BEDIEN[T_ANZAHL] = {false, true, true, true, true, true, false, false, false, false, false, false};
static const char *TONNAME[T_ANZAHL] = {"", "Tick", "Klick", "Start", "Stopp", "Geht nicht", "Temperatur erreicht", "Saunaabend endet",
                                         "Rückfrage", "Warnung", "Tür offen", "Störung"};
static const Folge TOENE[T_ANZAHL][3] = {
  {{}, {}, {}},
  {{{2400, 12}}, {{3200, 8}}, {{1200, 12}}},
  {{{1600, 35}}, {{2000, 40, 1200}}, {{1200, 25}, {1800, 30}}},
  {{{880, 80}, {1320, 120}}, {{300, 250, 1200}, {0, 30}, {1600, 80}}, {{523, 100}, {659, 100}, {784, 200}}},
  {{{1320, 80}, {880, 120}}, {{1200, 300, 250}}, {{784, 100}, {659, 100}, {523, 200}}},
  {{{300, 150}}, {{180, 80}, {0, 40}, {180, 120}}, {{440, 100}, {330, 200}}},
  {{{660, 120}, {880, 120}, {1320, 250}}, {{523, 60}, {659, 60}, {784, 60}, {1047, 60}, {1319, 60}, {1568, 250}},
   {{659, 140}, {784, 140}, {0, 40}, {784, 100}, {1047, 450}}},
  {{{1320, 150}, {880, 150}, {660, 300}}, {{1400, 600, 180}}, {{1047, 200}, {784, 200}, {659, 200}, {523, 500}}},
  {{{1000, 100}, {0, 80}, {1000, 100}}, {{700, 100}, {0, 30}, {1000, 180, 1500}}, {{523, 120}, {659, 120}, {587, 300, 700}}},
  {{{1800, 150}, {0, 100}, {1800, 150}}, {{1200, 100}, {0, 50}, {800, 200}}, {{988, 120}, {784, 120}, {988, 120}, {784, 200}}},
  {{{2200, 120}, {0, 80}, {2200, 120}, {0, 80}, {2200, 120}}, {{260, 50}, {0, 90}, {260, 50}, {0, 300}, {260, 50}, {0, 90}, {260, 50}},
   {{880, 300}, {698, 550}}},
  {{{600, 300}, {400, 300}, {600, 300}}, {{400, 250, 1000}, {1000, 250, 400}, {400, 250, 1000}, {1000, 250, 400}},
   {{523, 200}, {494, 200}, {466, 200}, {440, 600, 400}}},
};
static volatile int tonAnfrage = -1, tonAnfrageVar = 0, tonAnfrageVol = 255;

/** Startet einen Ton im Ton-Task; Bedientöne in der eingestellten Lautstärke, alles andere immer laut. */
static void spiele(int art, int variante) {
  if (art <= T_KEIN || art >= T_ANZAHL) return;
  int stufe = D.hatPlc ? D.plc.lautstaerke : 2;
  int vol = BEDIEN[art] ? (int[]){0, 50, 130, 255}[stufe] : 255;
  if (!BEDIEN[art]) log(String("♪ ") + TONNAME[art]);
  if (!vol) return;
  tonAnfrageVar = variante; tonAnfrageVol = vol; tonAnfrage = art;
}

/** Spielt Tonfolgen unabhängig vom Zeichnen, damit Takt und Gleittöne sauber bleiben. */
static void tonTask(void *) {
  const Folge *folge = nullptr;
  size_t i = 0;
  uint32_t start = 0;
  auto note = [&]() {
    const Note &n = (*folge)[i];
    if (n.hz) M5Dial.Speaker.tone(n.hz, n.ms + 20); else M5Dial.Speaker.stop();
  };
  for (;;) {
    if (tonAnfrage >= 0) {
      folge = &TOENE[tonAnfrage][tonAnfrageVar];
      M5Dial.Speaker.setVolume(tonAnfrageVol);
      tonAnfrage = -1; i = 0; start = millis();
      note();
    }
    if (folge) {
      const Note &n = (*folge)[i];
      uint32_t t = millis() - start;
      if (t >= n.ms) {
        if (++i >= folge->size()) { folge = nullptr; M5Dial.Speaker.stop(); }
        else { start = millis(); note(); }
      } else if (n.bis && n.hz) M5Dial.Speaker.tone(n.hz + ((int)n.bis - (int)n.hz) * (float)t / n.ms, 30);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ============================================================ Ablauf: Abfrage, Ereignisse
static bool angehalten = false, leise = false;
static int letzterTon = 0;
static String letzteNotiz;

static void nachEreignis() {
  if (D.notiz.length() && !leise && D.notiz != letzteNotiz) log("Dial: " + D.notiz);
  letzteNotiz = D.notiz;
  if (D.tonNr != letzterTon) {
    letzterTon = D.tonNr;
    if (!leise) spiele(D.tonArt, D.tonVar >= 0 ? D.tonVar : (D.hatPlc ? D.plc.tonart : 0));
  }
}
static void eingabe(int typ, int richtung = 0) { evEingabe(typ, richtung); nachEreignis(); }
static void abfrage(float simMin, uint32_t ms) {
  if (P.busOk && D.befehl.da && D.befehl.seq > P.quittSeq) plcBefehl(D.befehl);
  plcSchritt(simMin);
  if (P.busOk) { evMaster(plcRegister()); nachEreignis(); }
  evZeit(ms); nachEreignis();
}
static void vorspulen(int min) {
  leise = true;
  for (int i = 0; i < min * 2 - 1; i++) abfrage(0.5, 500);
  leise = false;
  abfrage(0.5, 500);
  log("— " + String(min) + " min vorgespult —");
}

// ============================================================ Darstellung
M5Canvas cv;
static const uint8_t *aktFont = nullptr;
static void font(const uint8_t *f) {
  if (f == aktFont) return;
  if (aktFont) cv.unloadFont();
  cv.loadFont(f);
  aktFont = f;
}
static uint16_t C(uint32_t h) { return lgfx::color565((h >> 16) & 255, (h >> 8) & 255, h & 255); }
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  auto k = [&](int s) { return (uint32_t)(((a >> s) & 255) * (1 - t) + ((b >> s) & 255) * t) << s; };
  return k(16) | k(8) | k(0);
}
static String gross_(String s) {
  s.toUpperCase();
  s.replace("ä", "Ä"); s.replace("ö", "Ö"); s.replace("ü", "Ü");
  return s;
}
static int zeichen(const String &s) {
  int n = 0;
  for (size_t i = 0; i < s.length(); i++) if (((uint8_t)s[i] & 0xC0) != 0x80) n++;
  return n;
}

struct Farbe { const char *k; uint32_t bg, tf; };
static const Farbe FARBEN[] = {
  {"uebersicht", 0x000000, 0x3A3A3A}, {"start", 0x0C2814, 0x1F7A3A}, {"soll", 0x2C1505, 0xC25A12}, {"dauer", 0x0A1A30, 0x2366B8},
  {"rest", 0x0A1A30, 0x2366B8}, {"trocknen", 0x0A1A30, 0x2366B8}, {"lueftung", 0x052626, 0x1A8A8A},
  {"einstellungen", 0x1A1E24, 0x56626E}, {"messwerte", 0x0F1C26, 0x3F6F8F}, {"statistik", 0x1E1B0A, 0x8A7A2A},
  {"menue_einstellungen", 0x1A1E24, 0x56626E}, {"menue_messwerte", 0x0F1C26, 0x3F6F8F}, {"menue_statistik", 0x1E1B0A, 0x8A7A2A},
  {"stoerung", 0x7A1010, 0xC42A2A}, {"warnung", 0x6E4A06, 0xC48A12}, {"frage", 0x2A1240, 0x8A44C8},
};
static Farbe farbe(const String &k) {
  for (auto &f : FARBEN) if (k == f.k) return f;
  return FARBEN[0];
}

// Eine Zeile der mittleren Spalte; mit "rechts" eine zweispaltige Zeile.
struct Zeile { String t; const uint8_t *f; uint32_t c; int vor; int maxB; String rechts; int icon; int ofen = -1, luefter = -1; };
static Zeile Z(const String &t, const uint8_t *f, uint32_t c, int vor = 0, int maxB = 188) { return {t, f, c, vor, maxB, "", 0}; }
static Zeile label(const String &t) { return Z(gross_(t), F_R11, 0xAAAAAA, 0); }
static Zeile klein(const String &t, uint32_t c = 0xBBBBBB) { return Z(t, F_R12, c, 5); }
static Zeile hint(const String &t, uint32_t c = 0x999999, int maxB = 170) { return Z(t, F_R10, c, 7, maxB); }
static Zeile mittel(const String &t, uint32_t c = 0xFFFFFF) { return Z(t, F_B24, c, 0); }
static Zeile grossZ(const String &t, uint32_t c = 0xFFFFFF) {
  const uint8_t *f = F_B46;
  font(f);
  if (zeichen(t) > 6 || cv.textWidth(t) > 170) f = F_B34;
  font(f);
  if (cv.textWidth(t) > 180) f = F_B24;
  return Z(t, f, c, 2);
}
static Zeile spalten(const String &l, const String &r) { Zeile z = Z(l, F_R12, 0xBBBBBB, 3); z.rechts = r; return z; }
static Zeile grossMitSymbolen(const String &t, bool ofenAn, int stufe) { Zeile z = grossZ(t); z.ofen = ofenAn; z.luefter = stufe; return z; }
static Zeile icon(int nr) { Zeile z = Z("", F_R12, 0xFFFFFF, 0); z.icon = nr; return z; }

static std::vector<String> umbrechen(const String &t, int maxB) {
  std::vector<String> out;
  String zeile, wort;
  auto pruefe = [&](const String &w) {
    String probe = zeile.length() ? zeile + " " + w : w;
    if (cv.textWidth(probe) <= maxB || !zeile.length()) zeile = probe;
    else { out.push_back(zeile); zeile = w; }
  };
  for (size_t i = 0; i <= t.length(); i++) {
    if (i == t.length() || t[i] == ' ') { if (wort.length()) pruefe(wort); wort = ""; }
    else wort += t[i];
  }
  if (zeile.length()) out.push_back(zeile);
  return out;
}

static void zeichneIcon(int nr, int cx, int y) {
  uint16_t w = C(0xFFFFFF);
  int cy = y + 15;
  if (nr == 1) {  // Messwerte: Verlauf
    int xs[] = {-16, -8, -1, 6, 16}, ys[] = {8, -2, 4, -10, -6};
    for (int i = 0; i < 4; i++) cv.drawWideLine(cx + xs[i], cy + ys[i], cx + xs[i + 1], cy + ys[i + 1], 1.5, w);
    cv.drawFastHLine(cx - 18, cy + 13, 36, C(0x888888));
  } else if (nr == 2) {  // Statistik: Balken
    int hs[] = {10, 22, 15};
    for (int i = 0; i < 3; i++) cv.fillRect(cx - 15 + i * 11, cy + 12 - hs[i], 8, hs[i], w);
  } else if (nr == 3) {  // Einstellungen: Zahnrad
    for (int i = 0; i < 8; i++) {
      float a = i * PI / 4;
      cv.drawWideLine(cx + 9 * cosf(a), cy + 9 * sinf(a), cx + 15 * cosf(a), cy + 15 * sinf(a), 2.5, w);
    }
    cv.fillSmoothCircle(cx, cy, 11, w);
    cv.fillSmoothCircle(cx, cy, 5, C(0x000000));
  } else if (nr == 4) {  // Warndreieck
    cv.fillTriangle(cx, cy - 13, cx - 15, cy + 12, cx + 15, cy + 12, w);
    cv.fillRect(cx - 1, cy - 4, 3, 9, C(0x000000));
    cv.fillRect(cx - 1, cy + 7, 3, 3, C(0x000000));
  }
}

static void flamme(int cx, int cy, bool an) {
  uint16_t aussen = C(an ? 0xE8742A : 0x555555);
  float t = millis() / 1000.0f;
  float h = an ? 13 + 2.5f * sinf(t * 13) + 1.5f * sinf(t * 7.3f) : 13, x = an ? 1 + 1.5f * sinf(t * 5.1f) : 1;
  cv.fillSmoothCircle(cx, cy + 4, 7, aussen);
  cv.fillTriangle(cx - 7, cy + 3, cx + 7, cy + 3, cx + x, cy - h, aussen);
  if (!an) return;
  uint16_t innen = C(0xFFD24A);
  cv.fillSmoothCircle(cx, cy + 6, 3.5, innen);
  cv.fillTriangle(cx - 3, cy + 6, cx + 3, cy + 6, cx + x * 0.6f, cy - 2 - 2 * sinf(t * 11), innen);
}
static void luefterSymbol(int cx, int cy, bool an, float umdrehungenProS = 0) {
  uint16_t c = C(an ? 0x33CCCC : 0x555555);
  float dreh = an ? fmodf(millis() / 1000.0f * umdrehungenProS, 1) * 2 * PI : 0;
  for (int k = 0; k < 3; k++) {
    float w = k * 2 * PI / 3 - PI / 2 + dreh;
    cv.fillTriangle(cx, cy, cx + 8 * cosf(w - 0.3f), cy + 8 * sinf(w - 0.3f), cx + 8 * cosf(w + 0.6f), cy + 8 * sinf(w + 0.6f), c);
  }
  cv.fillSmoothCircle(cx, cy, 2, c);
}

/** Zeichnet Zeilen senkrecht zentriert zwischen oben und unten. */
static void mitte(const std::vector<Zeile> &zs, int oben = 30, int unten = 200) {
  struct Block { const Zeile *z; std::vector<String> l; int lh; int h; };
  std::vector<Block> bl;
  int gesamt = 0;
  for (auto &z : zs) {
    Block b{&z, {}, 0, 0};
    if (z.icon) { b.h = 34; }
    else {
      font(z.f);
      b.lh = cv.fontHeight() + 1;
      b.l = z.rechts.length() ? std::vector<String>{z.t} : umbrechen(z.t, z.maxB);
      if (z.rechts.length()) { font(F_B18); b.lh = max(b.lh, (int)cv.fontHeight()); }
      b.h = b.lh * b.l.size();
    }
    b.h += z.vor;
    gesamt += b.h;
    bl.push_back(b);
  }
  int y = oben + (unten - oben - gesamt) / 2;
  for (auto &b : bl) {
    y += b.z->vor;
    if (b.z->icon) zeichneIcon(b.z->icon, 120, y);
    else if (b.z->rechts.length()) {
      font(b.z->f); cv.setTextColor(C(b.z->c)); cv.setTextDatum(bottom_left); cv.drawString(b.z->t, 47, y + b.lh - 3);
      font(F_B18); cv.setTextColor(C(0xFFFFFF)); cv.setTextDatum(bottom_right); cv.drawString(b.z->rechts, 193, y + b.lh - 2);
    } else {
      font(b.z->f); cv.setTextColor(C(b.z->c)); cv.setTextDatum(top_center);
      for (size_t i = 0; i < b.l.size(); i++) cv.drawString(b.l[i], 120, y + i * b.lh);
      if (b.z->ofen >= 0 || b.z->luefter >= 0) {
        int halb = cv.textWidth(b.l[0]) / 2, cy = y + b.lh / 2;
        if (b.z->ofen >= 0) flamme(120 - halb - 16, cy, b.z->ofen);
        if (b.z->luefter >= 0) {
          float tempo = b.z->luefter == 2 ? 1.6f : 0.9f;
          luefterSymbol(120 + halb + 14, cy - 10, b.z->luefter >= 1, tempo);
          luefterSymbol(120 + halb + 14, cy + 10, b.z->luefter == 2, tempo);
        }
      }
    }
    y += b.h - b.z->vor;
  }
}

static void kopf(const String &t, int luefterStufe = -1) {
  font(F_R10);
  cv.setTextColor(C(0xBBBBBB));
  int b = cv.textWidth(t), extra = luefterStufe < 0 ? 0 : luefterStufe == 2 ? 30 : 16;
  int x = 120 - (b + extra) / 2;
  cv.setTextDatum(top_left);
  cv.drawString(t, x, 36);
  if (luefterStufe < 0) return;
  auto luefter = [&](int cx, bool an) {
    uint16_t c = C(an ? 0x33CCCC : 0x555555);
    int cy = 41;
    for (int k = 0; k < 3; k++) {
      float w = k * 2 * PI / 3 - PI / 2;
      cv.fillTriangle(cx, cy, cx + 6 * cosf(w - 0.3f), cy + 6 * sinf(w - 0.3f), cx + 6 * cosf(w + 0.6f), cy + 6 * sinf(w + 0.6f), c);
    }
    cv.fillSmoothCircle(cx, cy, 1.6, c);
  };
  luefter(x + b + 11, luefterStufe > 0);
  if (luefterStufe == 2) luefter(x + b + 25, true);
}

static const float BOGEN_ANFANG = 180 - asinf(66.0f / 112) * 180 / PI, BOGEN_WINKEL = 360 - 2 * (BOGEN_ANFANG - 90);
static void bogen(float a0, float a1, uint32_t c) {
  uint16_t f = C(c);
  if (a1 <= 360) cv.fillArc(120, 120, 108, 116, a0, a1, f);
  else { cv.fillArc(120, 120, 108, 116, a0, 360, f); cv.fillArc(120, 120, 108, 116, 0, a1 - 360, f); }
  for (float a : {a0, a1}) cv.fillSmoothCircle(120 + 112 * cosf(a * PI / 180), 120 + 112 * sinf(a * PI / 180), 4, f);
}
static void ring(float anteil, uint32_t farbe_, uint32_t bg) {
  anteil = constrain(anteil, 0, 1);
  bogen(BOGEN_ANFANG, BOGEN_ANFANG + BOGEN_WINKEL, mix(bg, 0xFFFFFF, 0.12));
  if (anteil > 0) bogen(BOGEN_ANFANG, BOGEN_ANFANG + BOGEN_WINKEL * anteil, farbe_);
}
static void punkte(int n, int aktiv) {
  float r = 95, s = 12 / r, st = -PI / 2 - (n - 1) * s / 2;
  for (int i = 0; i < n; i++) {
    float w = st + i * s;
    if (i == aktiv) cv.fillSmoothCircle(120 + r * cosf(w), 120 + r * sinf(w), 4, C(0xFFFFFF));
    else cv.fillSmoothCircle(120 + r * cosf(w), 120 + r * sinf(w), 3, C(0x666666));
  }
}
static void taste(const String &t, uint32_t tf, uint32_t bg) {
  if (!t.length()) return;
  uint32_t f = mix(bg, tf, 0.82);
  cv.fillRect(0, 194, 240, 46, C(f));
  cv.drawFastHLine(0, 194, 240, C(mix(f, 0xFFFFFF, 0.3)));
  font(F_B12); cv.setTextColor(C(0xFFFFFF)); cv.setTextDatum(top_center);
  cv.drawString(t, 120, 200);
  cv.fillTriangle(115, 224, 125, 224, 120, 230, C(0xFFFFFF));
}
static void diagramm(const std::vector<float> &w, float soll, uint32_t farbe_) {
  const int X = 38, Y = 100, B = 164, H = 52;
  float mn = INFINITY, mx = -INFINITY;
  int gueltig = 0;
  for (float v : w) if (ok(v)) { mn = min(mn, v); mx = max(mx, v); gueltig++; }
  font(F_R9); cv.setTextColor(C(0x888888));
  if (gueltig < 2) { cv.setTextDatum(top_center); cv.drawString("noch kein Verlauf", 120, 120); return; }
  if (ok(soll)) { mn = min(mn, soll); mx = max(mx, soll); }
  if (mx - mn < 1) { mx += 1; mn -= 1; }
  auto x = [&](int i) { return X + (float)i / (w.size() - 1) * B; };
  auto y = [&](float v) { return Y + H - (v - mn) / (mx - mn) * H; };
  if (ok(soll)) for (int i = 0; i < B; i += 6) cv.drawFastHLine(X + i, y(soll), 3, C(0x777777));
  for (size_t i = 1; i < w.size(); i++)
    if (ok(w[i - 1]) && ok(w[i])) cv.drawWideLine(x(i - 1), y(w[i - 1]), x(i), y(w[i]), 1.0, C(farbe_));
  cv.setTextDatum(top_right);
  cv.drawString(String((int)lroundf(mx)), 34, 96);
  cv.drawString(String((int)lroundf(mn)), 34, 144);
}

static String grad(const Reg &p) { return ok(p.ist) ? String((int)p.ist) : "–"; }
static String klima(const Reg &p) { return "Feuchte " + (ok(p.feuchte) ? String((int)p.feuchte) : String("–")) + " % · CO₂ " + String((int)p.co2) + " ppm"; }
static String fmtFeld(const String &f, float v) {
  if (f == "abschalt") return uhrText(fmodf(v + 720, 1440));
  if (f == "hystOben") return "+" + zahl(v) + "°";
  if (f == "hystUnten") return "−" + zahl(v) + "°";
  if (f == "lautstaerke") return LAUT[(int)v];
  if (f == "tonart") return TONARTEN[(int)v];
  if (f == "soll") return String((int)v) + "°";
  if (f == "dauer" || f == "rest") return hm(v);
  return String((int)v);
}
struct Feld { const char *f, *label, *einheit; };
static const Feld FELDER[] = {
  {"co2Stufe1", "CO₂ ab hier Stufe 1", "ppm"}, {"co2Stufe2", "CO₂ ab hier Stufe 2", "ppm"}, {"probe", "CO₂-Probe alle", "min"},
  {"stossDauer", "Stoßlüften dauert", "min"}, {"abschalt", "Spätestens aus um", "später nur nach Rückfrage"},
  {"preis", "Strompreis", "ct/kWh"}, {"tuerWarnung", "Tür offen: Warnton nach", "min"}, {"tuerAus", "Tür offen: Ofen aus nach", "min"},
  {"hystOben", "Ofen aus bei", "über Soll"}, {"hystUnten", "Ofen wieder ein bei", "unter Soll · ab hier „Bereit“"},
  {"lautstaerke", "Lautstärke Bedientöne", "Warnungen und Alarme immer laut"},
  {"tonart", "Tonart", "für alle Töne · Drehen spielt Probe"},
};

static float haltAnteil = 0;

static void zeichneBildschirm() {
  const Reg &p = D.plc;
  uint32_t bg = 0x000000;
  if (!D.hatPlc) {
    cv.fillScreen(C(bg));
    mitte({mittel("Startet …"), klein("wartet auf StampPLC")});
    return;
  }
  if (!verbunden()) {
    bg = (millis() / 1000) % 2 ? 0xC4720E : 0x6A3E04;
    cv.fillScreen(C(bg));
    mitte({icon(4), mittel("Keine Verbindung"), klein("Der Saunaabend läuft am Verteiler weiter.", 0xEEEEEE),
           hint("seit " + String(D.seitMaster / 1000) + " s", 0xDDDDDD)});
    return;
  }
  if (D.gedimmt) {
    cv.fillScreen(C(0));
    mitte({mittel(grad(p) + " °C", 0x595959), hint("Drehen oder Drücken weckt", 0x363636)});
    return;
  }
  auto liste = seiten();
  String seite = liste.empty() ? "" : liste[D.seite];
  bool startHalten = seite == "start" && D.menue == "" && !laeuft(p.zustand);
  auto halte = [&](uint32_t b) { if (haltAnteil > 0) ring(haltAnteil, startHalten ? 0x44CC44 : 0xEE3333, b); };

  const Meldung *m = offeneMeldung();
  if (m && m->art == 'f') {
    Farbe f = farbe("frage");
    bool warte = D.befehl.da && (D.befehl.art == "quittieren" || D.befehl.art == "ablehnen");
    String abschalt = uhrText(fmodf(p.abschalt + 720, 1440));
    cv.fillScreen(C(f.bg)); halte(f.bg); kopf("Abschaltzeit");
    mitte({Z("Ende um " + abschalt, F_B18, 0xFFFFFF), Z(m->text, F_R12, 0xFFFFFF, 5),
           hint(warte ? "wird übernommen …" : "Drehen: nein, Ende um " + abschalt, 0xDDDDDD)});
    taste(warte ? "" : "Verlängern", f.tf, f.bg);
    return;
  }
  if (m) {
    bool st = m->art == 's';
    Farbe f = farbe(st ? "stoerung" : "warnung");
    bg = st ? ((millis() / 500) % 2 ? 0xC41E1E : 0x5E0A0A) : ((millis() / 1000) % 2 ? 0xC4720E : 0x6A3E04);
    bool warte = D.befehl.da && D.befehl.art == "quittieren";
    cv.fillScreen(C(bg)); halte(bg); kopf(st ? "Störung" : "Warnung");
    std::vector<Zeile> z = {Z(m->text, F_B14, 0xFFFFFF, 0, 180)};
    if (warte) z.push_back(hint("wird quittiert …", 0xFFFFFF));
    mitte(z, 50);
    taste(warte ? "" : m->id == "tuer" ? "Ton aus" : "Quittieren", f.tf, bg);
    return;
  }

  Farbe f = farbe(D.menue.length() ? "menue_" + D.menue : seite);
  bg = f.bg;
  cv.fillScreen(C(bg));
  int oben = D.menue.length() ? 56 : 30;

  if (D.pin) {
    halte(bg); kopf("Einstellungen");
    String a;
    for (int i = 0; i < 4; i++) a += (i ? " " : "") + (i < D.pinN ? String("•") : i == D.pinN ? String(D.pinAktuell) : String("_"));
    mitte({label("Code"), Z(a, F_B34, 0xFFFFFF, 2), hint("Drehen: Ziffer wählen")}, 56);
    taste(D.pinN == 3 ? "OK" : "Weiter", f.tf, bg);
    return;
  }

  String tastentext;
  std::vector<Zeile> z;
  int deko = 0; float dekoAnteil = 0; uint32_t dekoFarbe = 0;
  String kopfText = D.menue == "einstellungen" ? "Einstellungen" : D.menue == "messwerte" ? "Messwerte" : D.menue == "statistik" ? "Statistik" : "";
  int luefterKopf = -1;
  auto wert = [&](const String &feld, float anzeige, const String &zusatz) {
    if (D.edit && D.editFeld == feld) {
      tastentext = "OK";
      z.push_back(grossZ(fmtFeld(feld, D.editWert), 0xE8742A));
      if (zusatz.length()) z.push_back(klein(zusatz));
      z.push_back(hint("Drehen: ändern"));
      return;
    }
    bool wartet = D.befehl.da && D.befehl.art == feld;
    tastentext = wartet ? "" : "Ändern";
    z.push_back(grossZ(fmtFeld(feld, anzeige)));
    if (zusatz.length()) z.push_back(klein(zusatz));
    if (wartet) z.push_back(hint("wird übernommen …"));
  };
  bool hinweisTuer = false;
  for (auto &x : p.meldungen) if (x.id == "tuer" && x.art == 'h') hinweisTuer = true;
  auto tuerZeile = [&]() {
    if (p.tuerOffen) z.push_back(klein("Tür offen" + (p.tuerOffenMin ? " · " + String(p.tuerOffenMin) + " min" : String("")), hinweisTuer ? 0x7AB4FF : 0xFF8888));
  };

  if (seite == "start") {
    kopfText = uhrText(p.uhrzeit);
    z = {label(p.zustand == TROCKNEN ? "Neuer Saunaabend" : "Sauna aus"), grossMitSymbolen(grad(p) + "°", p.leistung > 0, p.stufe), klein(klima(p)),
         klein(String(p.soll) + " °C · " + hm(p.dauer), 0xFFFFFF)};
    tuerZeile();
    if (p.startSperre.length()) z.push_back(hint("Gesperrt: " + p.startSperre, 0xFF8888));
    else if (D.befehl.da && D.befehl.art == "start") z.push_back(hint("startet …"));
    tastentext = p.startSperre.length() || (D.befehl.da && D.befehl.art == "start") ? "" : "Start · halten";
  } else if (seite == "uebersicht") {
    bool heizt = p.zustand == AUFHEIZEN;
    kopfText = uhrText(p.uhrzeit);
    deko = 1;
    dekoAnteil = heizt ? (p.ist - 20) / max(1, p.soll - 20) : (float)p.rest / max(1, p.dauer);
    dekoFarbe = heizt ? 0xE8742A : 0x44CC44;
    z = {label(NAMEN[p.zustand]), grossMitSymbolen(grad(p) + "°", p.leistung > 0, p.stufe), klein(klima(p)),
         klein(heizt ? "Soll " + String(p.soll) + " °C" : "noch " + hm(p.rest), 0xFFFFFF)};
    if (p.tuerOffen) tuerZeile();
    else if (ok(p.ende)) z.push_back(klein((heizt ? "Ende ca. " : "bis ") + uhrText(p.ende)));
    tastentext = "Stopp · halten";
  } else if (seite == "soll") {
    z = {label("Solltemperatur")}; wert("soll", p.soll, "");
  } else if (seite == "dauer" || seite == "rest") {
    bool editHier = D.edit && D.editFeld == seite;
    float v = editHier ? D.editWert : seite == "dauer" ? p.dauer : p.rest;
    float ende = p.zustand == AUS || editHier || !ok(p.ende) ? p.uhrzeit + p.aufheizRestMin + v : p.ende;
    z = {label(seite == "rest" && p.zustand == BEREIT ? "Restzeit" : "Saunazeit ab Bereit")};
    wert(seite, seite == "dauer" ? p.dauer : p.rest, "Ende ca. " + uhrText(ende));
  } else if (seite == "lueftung") {
    bool wartet = D.befehl.da && D.befehl.art == "stoss";
    if (p.stossRest > 0) { deko = 1; dekoAnteil = (float)p.stossRest / max(1, p.stossDauer); dekoFarbe = 0x33CCCC; }
    static const char *ST[] = {"aus", "ein Lüfter", "beide Lüfter"};
    z = {label("Lüftung"), grossZ(String(p.stufe)), klein(ST[p.stufe])};
    if (wartet) z.push_back(hint("wird übernommen …"));
    else if (p.stossRest > 0) { z.push_back(klein("Stoßlüften noch " + String(p.stossRest) + " min", 0xFFFFFF)); z.push_back(klein("bis " + uhrText(p.uhrzeit + p.stossRest))); }
    tastentext = wartet ? "" : p.stossRest > 0 ? "Neu starten" : "Stoßlüften";
  } else if (seite == "messwerte" || seite == "statistik" || seite == "einstellungen") {
    z = {icon(seite == "messwerte" ? 1 : seite == "statistik" ? 2 : 3),
         mittel(seite == "messwerte" ? "Messwerte" : seite == "statistik" ? "Statistik" : "Einstellungen")};
    z[1].vor = 6;
    tastentext = seite == "einstellungen" && p.einstellungen != 1 ? "Code" : "Öffnen";
  } else if (seite == "code") {
    if (p.einstellungen == 2) { z = {mittel("Code falsch", 0xFF8888)}; tastentext = "Zurück"; }
    else z = {Z("Code wird geprüft …", F_B18, 0xFFFFFF)};
  } else if (seite == "fuehler") {
    bool gesperrt = laeuft(p.zustand);
    if (D.edit && D.editFeld == "fuehler") {
      z = {label("Regelfühler"), Z(FUEHLER[(int)D.editWert], F_B18, 0xE8742A, 2, 160), hint("Drehen: wechseln")};
      tastentext = "OK";
    } else {
      bool wartet = D.befehl.da && D.befehl.art == "fuehler";
      z = {label("Regelfühler"), Z(FUEHLER[p.fuehler], F_B18, 0xFFFFFF, 2, 160),
           hint(gesperrt ? "gesperrt: nur ohne Heizen" : wartet ? "wird übernommen …" : "Nach dem Wechsel Soll prüfen: Der Pt1000 misst etwa 20 °C mehr.")};
      tastentext = gesperrt || wartet ? "" : "Ändern";
    }
  } else if (seite == "zurueck") {
    z = {mittel("Zurück")};
    if (D.menue == "einstellungen") z.push_back(hint("sperrt die Einstellungen wieder"));
    tastentext = "Zurück";
  } else if (seite == "trocknen") {
    z = {label("Trocknungslauf"), grossZ(String(max(0, p.trockenRest)) + "′"), klein(grad(p) + " °C"), klein(klima(p))};
    tastentext = "Stopp · halten";
  } else if (seite == "stoerung") {
    z = {label("Störung"), mittel("Ofen aus"), klein("Ofen " + zahl(p.ofen, 0) + " °C"), klein(klima(p))};
  } else if (seite.startsWith("m_")) {
    auto t = [](float v, const char *e) { return ok(v) ? zahl(v) + " " + e : String("–"); };
    String titel, wertT, quelle, info; float soll = NAN; uint32_t fc = 0; float Punkt::*feld = &Punkt::ofen;
    if (seite == "m_ofen") { titel = "Temperatur über Ofen"; wertT = t(p.ofen, "°C"); feld = &Punkt::ofen; soll = p.soll; fc = 0xE8742A; quelle = "Pt1000 am EBYTE MA01"; info = p.fuehler == 1 ? "Regelfühler · Linie = Soll" : "Linie = Soll"; }
    else if (seite == "m_sitz") { titel = "Temperatur oberste Bank"; wertT = t(p.sitz, "°C"); feld = &Punkt::sitz; soll = p.soll; fc = 0xE8A02A; quelle = "SHT40 im XY-MD04"; info = p.fuehler == 0 ? "Regelfühler · Linie = Soll" : "Linie = Soll"; }
    else if (seite == "m_sitzRF") { titel = "Feuchte oberste Bank"; wertT = t(p.sitzRF, "%"); feld = &Punkt::sitzRF; fc = 0x4AA8E8; quelle = "SHT40 im XY-MD04"; info = ok(p.sitzAF) ? "absolut " + zahl(p.sitzAF) + " g/m³" : ""; }
    else if (seite == "m_boden") { titel = "Temperatur Boden"; wertT = t(p.boden, "°C"); feld = &Punkt::boden; fc = 0xC8A070; quelle = "SenseCAP S-CO2-03"; info = "Fühler max. 50 °C"; }
    else if (seite == "m_bodenRF") { titel = "Feuchte Boden"; wertT = t(p.bodenRF, "%"); feld = &Punkt::bodenRF; fc = 0x6AC0E8; quelle = "SenseCAP S-CO2-03"; info = "absolut " + zahl(p.bodenAF) + " g/m³"; }
    else if (seite == "m_co2") { titel = "CO₂ Boden"; wertT = t(p.co2, "ppm"); feld = &Punkt::co2; soll = p.co2Stufe1; fc = 0x8AD06A; quelle = "SenseCAP S-CO2-03"; info = "Linie = Schwelle Stufe 1"; }
    else { titel = "Ofenleistung"; wertT = t(p.leistung, "kW"); feld = &Punkt::leistung; fc = 0xE85A5A; quelle = "Energiezähler XTM024SD"; info = zahl(p.strom) + " / " + zahl(p.strom) + " / " + zahl(p.strom) + " A · " + zahl(p.energie) + " kWh"; }
    halte(bg); kopf(kopfText);
    font(F_R11); cv.setTextColor(C(0xAAAAAA)); cv.setTextDatum(top_center); cv.drawString(gross_(titel), 120, 52);
    font(F_B24); cv.setTextColor(C(0xFFFFFF)); cv.drawString(wertT, 120, 66);
    std::vector<float> w;
    for (auto &pt : p.verlauf) w.push_back(pt.*feld);
    diagramm(w, soll, fc);
    font(F_R9); cv.setTextColor(C(0x888888));
    cv.setTextDatum(top_left); cv.drawString("Start", 38, 156);
    cv.setTextDatum(top_right); cv.drawString("jetzt · " + (p.verlaufMin ? hm(p.verlaufMin) : String("–")), 202, 156);
    font(F_R10); cv.setTextColor(C(0xAAAAAA)); cv.setTextDatum(top_center);
    cv.drawString(quelle, 120, 172); cv.drawString(info, 120, 185);
    punkte(liste.size(), D.seite);
    return;
  } else if (seite.startsWith("s_")) {
    const Statistik &st = p.st;
    if (seite == "s_aufheizen") {
      z = {label("Aufheizzeit"), grossZ(ok(st.aufheizMin) ? hm(st.aufheizMin) : p.zustand == AUFHEIZEN ? "läuft" : "–")};
      if (ok(st.aufheizRate)) z.push_back(klein(zahl(st.aufheizRate) + " °C/min · " + zahl(st.energieAufheizen) + " kWh"));
    } else if (seite == "s_halten") {
      z = {label("Temperaturband"), grossZ(ok(st.bereitMin) ? String((int)st.bereitMin) + "–" + String((int)st.bereitMax) + "°" : "–")};
      if (ok(st.ueberschwingen)) z.push_back(klein("Überschwingen " + String(st.ueberschwingen >= 0 ? "+" : "") + String((int)st.ueberschwingen) + " °C"));
    } else if (seite == "s_quote") {
      float kw = ok(st.einschaltquote) ? st.einschaltquote * 11 / 100 : NAN;
      z = {label("Wärmebedarf"), grossZ(ok(kw) ? zahl(kw) + " kW" : "–")};
      if (ok(st.einschaltquote)) z.push_back(klein("Ofen " + String((int)st.einschaltquote) + " % der Zeit an"));
      z.push_back(hint("Verlust der Kabine beim Halten"));
    } else if (seite == "s_takt") {
      z = {label("Ofen-Takt"), spalten("an", ok(st.taktAn) ? "je " + String((int)st.taktAn) + " min" : "–"),
           spalten("aus", ok(st.taktAus) ? "je " + String((int)st.taktAus) + " min" : "–"), hint("je Schaltung im Mittel, beim Halten")};
    } else if (seite == "s_schaltspiele") {
      z = {label("Schaltspiele K2"), spalten("heute", String(st.schaltspiele)), spalten("gesamt", zahl(st.schaltspieleGesamt, 0))};
    } else {
      z = {label("Energie"), grossZ(zahl(p.energie) + " kWh"), klein("≈ " + zahl(st.kosten, 2) + " € bei " + String(p.preis) + " ct/kWh")};
    }
    halte(bg); kopf(kopfText); mitte(z, 56); punkte(liste.size(), D.seite);
    return;
  } else {
    for (auto &fd : FELDER) if (seite == fd.f) { z = {label(fd.label)}; wert(seite, feldWert(p, seite), fd.einheit); }
  }

  if (deko) ring(dekoAnteil, dekoFarbe, bg);
  halte(bg);
  if (kopfText.length()) kopf(kopfText, luefterKopf);
  mitte(z, oben);
  punkte(liste.size(), D.seite);
  taste(tastentext, f.tf, bg);
}

// ============================================================ Konsole
static int encSchritt = 4, encRichtung = 1;
static void hilfe() {
  Serial.println(
    "Sauna-O-Matic Dial-Testfirmware (PROTOTYP)\n"
    "  t Tür öffnen/schließen   s STB auslösen/zurücksetzen   c CO₂ steigt stark   h SHT40 fällt aus/wieder da\n"
    "  b Bus trennen/verbinden  1 +1 min   0 +10 min   6 +1 h   p Saunazeit anhalten/weiter\n"
    "  l Saunaabend läuft schon (Bereit, 103 °C)   z Uhrzeit 22:30   n alles zurücksetzen   v Zustand ausgeben\n"
    "  r Drehrichtung umkehren   e Raststufen 2/4 umschalten   Code für die Einstellungen: 1234");
}
static void zustandAusgeben() {
  Serial.printf("%s · %s · Regelwert %s / Soll %d °C (%s) · Ofen %.1f °C · Stufe %d · Tür %s · Meldungen %d · Befehl %s\n",
                uhrText(P.zeit).c_str(), NAMEN[P.zustand], grad(D.plc).c_str(), P.soll, FUEHLER[P.fuehler], P.ist, P.stufe,
                P.tuerOffen ? "offen" : "zu", (int)P.meldungen.size(), D.befehl.da ? D.befehl.art.c_str() : "keiner");
}
static void konsole() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 't': weltTuer(); break;
      case 's': weltStb(); break;
      case 'c': weltCo2(); break;
      case 'h': weltSht(); break;
      case 'b': weltBus(); break;
      case '1': vorspulen(1); break;
      case '0': vorspulen(10); break;
      case '6': vorspulen(60); break;
      case 'p': angehalten = !angehalten; log(angehalten ? "Saunazeit angehalten" : "Saunazeit läuft"); break;
      case 'l': P.zustand = BEREIT; P.ist = 103; P.soll = 80; P.rest = 120; P.aufheizEnde = 45; P.energieAufheizen = 8.3; log("Saunaabend läuft"); break;
      case 'z': P.zeit = 22 * 60 + 30; log("Uhrzeit 22:30"); break;
      case 'n': P = Plc(); D = Dial(); letzterTon = 0; log("— zurückgesetzt —"); break;
      case 'v': zustandAusgeben(); break;
      case 'r': encRichtung = -encRichtung; log("Drehrichtung umgekehrt"); break;
      case 'e': encSchritt = encSchritt == 4 ? 2 : 4; log("Raststufe: " + String(encSchritt) + " Zählschritte"); break;
      case '?': hilfe(); break;
    }
  }
}

// ============================================================ Setup und Hauptschleife
static long encBasis = 0;
static bool warGedrueckt = false, gehalten = false;
static uint32_t haltStart = 0, letzteAbfrage = 0, letztesBild = 0;
static bool warGedimmt = false;

void setup() {
  auto cfg = M5.config();
  M5Dial.begin(cfg, true, false);
  Serial.begin(115200);
  M5Dial.Display.setBrightness(160);
  cv.setColorDepth(16);
  cv.createSprite(240, 240);
  encBasis = M5Dial.Encoder.read();
  xTaskCreatePinnedToCore(tonTask, "ton", 4096, nullptr, 2, nullptr, 0);
  abfrage(0, 0); abfrage(0, 0);
  letzteAbfrage = millis();
  hilfe();
}

void loop() {
  M5Dial.update();
  konsole();

  long pos = M5Dial.Encoder.read();
  while (pos - encBasis >= encSchritt) { encBasis += encSchritt; eingabe(DREHEN, encRichtung); }
  while (encBasis - pos >= encSchritt) { encBasis -= encSchritt; eingabe(DREHEN, -encRichtung); }

  bool gedrueckt = M5Dial.BtnA.isPressed() || M5Dial.Touch.getCount() > 0;
  uint32_t jetzt = millis();
  if (gedrueckt && !warGedrueckt) { haltStart = jetzt; gehalten = false; }
  if (gedrueckt && !gehalten && jetzt - haltStart >= 2000) { gehalten = true; eingabe(HALTEN); }
  if (!gedrueckt && warGedrueckt && !gehalten) eingabe(DRUECKEN);
  warGedrueckt = gedrueckt;
  haltAnteil = gedrueckt && !gehalten && jetzt - haltStart > 150 ? (jetzt - haltStart) / 2000.0f : 0;

  if (jetzt - letzteAbfrage >= 500) {
    letzteAbfrage += 500;
    abfrage(angehalten ? 0 : 0.5, 500);
  }
  if (D.gedimmt != warGedimmt) { M5Dial.Display.setBrightness(D.gedimmt ? 30 : 160); warGedimmt = D.gedimmt; }
  if (jetzt - letztesBild >= 60) {
    letztesBild = jetzt;
    zeichneBildschirm();
    cv.pushSprite(&M5Dial.Display, 0, 0);
  }
  delay(2);
}
