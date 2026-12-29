// PROTOTYP – wegwerfen. Bedienung aus prototypes/stampplc-bedienung.prototype.html auf dem echten M5Stack StampPLC.
// Sauna, Dial, Netz und Home Assistant laufen simuliert; Ereignisse aus der Welt kommen über die serielle Konsole (115200 Bd, "?").
// Die Relais werden in der Simulation nie angesteuert – auch der Relaistest zeigt nur an.
// Ausnahme: Modus „Busprüfung“ (Taste x, buspruefung.cpp) für den Tischaufbau, dort nur auf ausdrücklichen Befehl.
#include <M5Unified.h>
#include <vector>
#include <functional>
#include <math.h>
#include "fonts.h"
#include "buspruefung.h"

// ============================================================ Hilfen
enum Zustand { AUS, AUFHEIZEN, BEREIT, TROCKNEN, STOERUNG };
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

// ============================================================ Grenzen und Befehle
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
struct Befehl { bool da = false; String art; float wert = 0; String id, code; int seq = 0; };

// ============================================================ Simulierter StampPLC
static const char *CODE = "1234";
static const int TAKT_MIN = 5, VERLAUF_PUNKTE = 60;
static const long SCHALTSPIELE_BISHER = 4306;

struct Plc {
  int taktMin = TAKT_MIN;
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
struct ProtEintrag { float zeit; char art; String text; };
static std::vector<ProtEintrag> protokoll;
static void meldungSetzen(const Meldung &m) {
  bool neu = true;
  for (auto &x : P.meldungen) if (x.id == m.id && x.art == m.art) neu = false;
  if (neu) { protokoll.insert(protokoll.begin(), {P.zeit, m.art, m.text}); if (protokoll.size() > 50) protokoll.pop_back(); }
  meldungWeg(m.id.c_str()); P.meldungen.push_back(m);
}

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
  else if (P.k2 && r >= P.soll + P.hystOben && P.seitSchalt >= P.taktMin) k2 = false;
  else if (!P.k2 && r <= P.soll - P.hystUnten && P.seitSchalt >= P.taktMin) k2 = true;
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

// ============================================================ Netz, Dienste, Service (nur im StampPLC)
struct Netz {
  bool link = true, dhcp = true;
  uint8_t ip[4] = {192, 168, 1, 40}, maske[4] = {255, 255, 255, 0}, gw[4] = {192, 168, 1, 1}, dns[4] = {192, 168, 1, 1};
  bool hotspot = false; float hotspotRest = 0;
  bool sd = true; float sdFrei = 1.2;
  bool mqttAn = true, brokerDa = true; uint8_t broker[4] = {192, 168, 1, 10}; int port = 1883;
  std::vector<String> geraete = {"PWA Handy", "Home Assistant"}; int32_t kopplungMs = 0;
  bool ntp = true; float offsetPt = 0, offsetSht = 0;
  int startPlc = 1, summer = 2, displayAus = 5;  // startPlc: 0 gesperrt, 1 mit Rückfrage, 2 ohne Rückfrage; summer: 0 aus, 1 Störungen, 2 alle
  String relaisTest; int32_t relaisMs = 0;
  float betriebsstunden = 412; long fehlerSht = 0, fehlerDial = 0;
} N;

static String ipText(const uint8_t *a) { return String(a[0]) + "." + a[1] + "." + a[2] + "." + a[3]; }
static String mqttStatus() { return !N.mqttAn ? "aus" : !N.link ? "kein Netz" : N.brokerDa ? "verbunden" : "getrennt"; }
static const char *ART[] = {"Störung", "Warnung", "Hinweis", "Rückfrage"};
static const char *artName(char a) { return a == 's' ? ART[0] : a == 'w' ? ART[1] : a == 'h' ? ART[2] : ART[3]; }

/** Führt einen Befehl am StampPLC selbst aus: ohne Code, ohne Befehlsfeld des Dials. */
static void lokal(const String &art, float wert = 0, const String &id = "") {
  int e = P.einstellungen, q = P.quittSeq;
  P.einstellungen = 1;
  Befehl b; b.da = true; b.art = art; b.wert = wert; b.id = id; b.seq = q;
  plcBefehl(b);
  P.einstellungen = e; P.quittSeq = q;
  log("StampPLC-Tasten: " + art + (id.length() ? " " + id : String("")) + (art == "soll" || art == "rest" || art == "dauer" ? " = " + zahl(wert) : String("")));
}

// ============================================================ Bedienung am StampPLC
enum ETyp { E_INFO, E_ZURUECK, E_MENUE, E_ZAHL, E_WAHL, E_IP, E_AKTION };
struct Eintrag {
  ETyp typ = E_INFO; String label, ziel, frage;
  std::function<String()> wert, gesperrt;
  std::function<float()> get; std::function<void(float)> set;
  float lo = 0, hi = 0, schritt = 1; std::function<String(float)> fmt;
  std::vector<String> namen;
  uint8_t *ip = nullptr;
  std::function<void()> aktion;
};
struct Menue { String titel, seite; std::vector<Eintrag> e; };

static Eintrag info(const String &l, std::function<String()> w) { Eintrag e; e.label = l; e.wert = w; return e; }
static Eintrag infoT(const String &l, const String &t) { return info(l, [t] { return t; }); }
static Eintrag unter(const String &l, const String &ziel, std::function<String()> w = nullptr) { Eintrag e; e.typ = E_MENUE; e.label = l; e.ziel = ziel; e.wert = w; return e; }
static Eintrag zahlE(const String &l, std::function<float()> g, std::function<void(float)> s, float lo, float hi, float schritt,
                     std::function<String(float)> fmt, std::function<String()> gesperrt = nullptr) {
  Eintrag e; e.typ = E_ZAHL; e.label = l; e.get = g; e.set = s; e.lo = lo; e.hi = hi; e.schritt = schritt; e.fmt = fmt; e.gesperrt = gesperrt;
  e.wert = [g, fmt] { return fmt(g()); };
  return e;
}
static Eintrag wahlE(const String &l, std::function<float()> g, std::function<void(float)> s, std::vector<String> namen, std::function<String()> gesperrt = nullptr) {
  Eintrag e; e.typ = E_WAHL; e.label = l; e.get = g; e.set = s; e.namen = namen; e.gesperrt = gesperrt; e.lo = 0; e.hi = namen.size() - 1;
  e.wert = [g, namen] { return namen[(int)g()]; };
  return e;
}
static Eintrag ipE(const String &l, uint8_t *ip, std::function<String()> gesperrt = nullptr) {
  Eintrag e; e.typ = E_IP; e.label = l; e.ip = ip; e.gesperrt = gesperrt; e.wert = [ip] { return ipText(ip); };
  return e;
}
static Eintrag aktionE(const String &l, std::function<void()> a, const String &frage = "", std::function<String()> gesperrt = nullptr) {
  Eintrag e; e.typ = E_AKTION; e.label = l; e.aktion = a; e.frage = frage; e.gesperrt = gesperrt;
  return e;
}

struct Ui {
  std::vector<String> pfad; std::vector<int> stapel; int idx = 1, statusSeite = 0;
  bool edit = false; Eintrag editE; float editWert = 0; uint8_t editIp[4]; int oktett = 0;
  bool frage = false; String frageText; std::function<void()> frageJa;
  uint32_t ruhe = 0; bool aus = false; std::vector<String> spaeter;
  String notiz; int32_t notizMs = 0;
} U;

static const char *STATUSSEITEN[] = {"Übersicht", "Messwerte", "Anlage"};
static const char *KOPPELCODE = "482 913";
static void notiz(const String &t) { U.notiz = t; U.notizMs = 3000; log("StampPLC: " + t); }
static void zurueck() {
  if (U.pfad.size()) U.pfad.pop_back();
  if (U.stapel.size()) { U.idx = U.stapel.back(); U.stapel.pop_back(); } else U.idx = 1;
}
static void zumStatus() { U.pfad.clear(); U.stapel.clear(); U.edit = false; U.frage = false; U.statusSeite = 0; }
static void oeffne(const String &ziel) { U.stapel.push_back(U.idx); U.pfad.push_back(ziel); U.idx = ziel.startsWith("seite:") ? 0 : 1; }

static String startGrund() {
  if (N.startPlc == 0) return "Start nur an der Bedieneinheit (Service)";
  if (!P.kette) return "Sicherheitskette offen";
  if (!regelOk()) return "Regelfühler SHT40 fehlt";
  return "";
}
static void starten() {
  String g = startGrund();
  if (g.length()) { notiz(g); return; }
  if (N.startPlc == 1) { U.frage = true; U.frageText = "Kabine geprüft? Nichts liegt auf dem Ofen?"; U.frageJa = [] { lokal("start"); }; }
  else lokal("start");
}

struct BusTeilnehmer { int adr; const char *name; };
static const BusTeilnehmer BUS[] = {{1, "EBYTE MA01 (Pt1000)"}, {2, "XY-MD04 (SHT40)"}, {3, "SenseCAP CO₂"}, {4, "Energiezähler"}, {10, "Dial"}};
static bool busDa(int adr) { return adr == 2 ? P.shtOk : adr == 10 ? P.busOk : true; }
static int busOkZahl() { int n = 0; for (auto &b : BUS) n += busDa(b.adr); return n; }

struct Relais { bool r1, r2, r3, r4; };
static Relais relais() {
  bool l = laeuft(P.zustand);
  const String &t = N.relaisTest;
  return {(l && P.kette) || t == "R1", P.k2 || t == "R2", P.stufe >= 1 || t == "R3", P.stufe == 2 || t == "R4"};
}

static void werkseinstellungen() {
  Plc neu;
  P.soll = neu.soll; P.dauer = neu.dauer; P.fuehler = neu.fuehler; P.hystOben = neu.hystOben; P.hystUnten = neu.hystUnten;
  P.co2Stufe1 = neu.co2Stufe1; P.co2Stufe2 = neu.co2Stufe2; P.probe = neu.probe; P.stossDauer = neu.stossDauer; P.abschalt = neu.abschalt;
  P.tuerWarnung = neu.tuerWarnung; P.tuerAus = neu.tuerAus; P.preis = neu.preis; P.lautstaerke = neu.lautstaerke; P.tonart = neu.tonart; P.taktMin = neu.taktMin;
  N.offsetPt = 0; N.offsetSht = 0; N.startPlc = 1; N.summer = 2; N.displayAus = 5;
  notiz("Werkseinstellungen geladen");
}

static String vorz(float v) { return String(v > 0 ? "+" : v < 0 ? "−" : "±") + zahl(fabsf(v)) + " °C"; }

static Eintrag einstellung(const char *feld, const String &label, std::function<String(float)> fmt) {
  const Grenze *g = grenze(feld);
  String f = feld;
  return zahlE(label, [f] { return feldWert(plcRegister(), f); }, [f](float v) { lokal(f, v); }, g->min, g->max, g->schritt, fmt);
}

static Menue menue(const String &id) {
  bool l = laeuft(P.zustand);
  auto nurAus = [] { return P.zustand == AUS ? String("") : String("Nur wenn die Sauna aus ist"); };
  auto min_ = [](float v) { return String((int)v) + " min"; };
  if (id == "haupt") return {"Menü", "", {
    unter("Saunaabend", "saunaabend", [] { return String(NAMEN[P.zustand]); }),
    unter("Meldungen", "meldungen", [] { return String(P.meldungen.size()); }),
    unter("Messwerte", "messwerte"),
    unter("Einstellungen", "einstellungen"),
    unter("Netzwerk", "netzwerk", [] { return N.link ? ipText(N.ip) : String("kein Kabel"); }),
    unter("Home Assistant", "ha", [] { return mqttStatus(); }),
    unter("PWA und API", "api", [] { return String(N.geraete.size()) + " Geräte"; }),
    unter("Uhrzeit", "zeit", [] { return uhr(P.zeit); }),
    unter("Service", "service"),
    unter("System", "system")}};
  if (id == "saunaabend") {
    Menue m{"Saunaabend", "", {zahlE("Solltemperatur", [] { return (float)P.soll; }, [](float v) { lokal("soll", v); }, 40, 110, 5, [](float v) { return String((int)v) + " °C"; })}};
    if (l) m.e.push_back(zahlE("Restzeit", [] { return roundf(P.rest); }, [](float v) { lokal("rest", v); }, 15, 360, 15, hm));
    else m.e.push_back(zahlE("Saunazeit ab Bereit", [] { return (float)P.dauer; }, [](float v) { lokal("dauer", v); }, 30, 360, 15, hm));
    m.e.push_back(aktionE("Stoßlüften", [] { lokal("stoss"); }, "", [l] { return l ? String("") : String("Nur während des Saunaabends"); }));
    if (l) m.e.push_back(aktionE("Saunaabend beenden", [] { lokal("stopp"); }, "Saunaabend beenden? Ofen aus, Trocknungslauf."));
    else m.e.push_back(aktionE("Saunaabend starten", [] { starten(); }, "", [] { return startGrund(); }));
    return m;
  }
  if (id == "meldungen") {
    Menue m{"Meldungen", "", {}};
    for (auto &x : P.meldungen) {
      String mid = x.id;
      m.e.push_back(aktionE(String(artName(x.art)) + ": " + x.text, [mid] { lokal("quittieren", 0, mid); }, "Quittieren?"));
    }
    m.e.push_back(unter("Protokoll", "seite:protokoll", [] { return String(protokoll.size()) + " Einträge"; }));
    return m;
  }
  if (id == "messwerte") {
    Reg r = plcRegister();
    auto t = [](float v, const char *e) { return ok(v) ? zahl(v, 0) + e : String("–"); };
    return {"Messwerte", "", {
      infoT("Über dem Ofen (Pt1000)", t(r.ofen, " °C")), infoT("Oberste Bank (SHT40)", t(r.sitz, " °C")),
      infoT("Feuchte Bank", t(r.sitzRF, " %")), infoT("Boden", t(r.boden, " °C")), infoT("Feuchte Boden", t(r.bodenRF, " %")),
      infoT("CO₂", t(r.co2, " ppm")), infoT("Ofenleistung", t(r.leistung, " kW")), infoT("Energie Saunaabend", zahl(r.energie) + " kWh")}};
  }
  if (id == "einstellungen") {
    auto ein = [](const char *e) { return [e](float v) { return zahl(v) + e; }; };
    return {"Einstellungen", "", {
      wahlE("Regelfühler", [] { return (float)P.fuehler; }, [](float v) { lokal("fuehler", v); }, {"SHT40 Bank", "Pt1000 Ofen"},
            [l] { return l ? String("Nur ohne Heizen") : String(""); }),
      einstellung("hystOben", "Ofen aus bei", [](float v) { return "+" + zahl(v) + " °C"; }),
      einstellung("hystUnten", "Ofen wieder ein bei", [](float v) { return "−" + zahl(v) + " °C"; }),
      einstellung("co2Stufe1", "CO₂ ab hier Stufe 1", ein(" ppm")), einstellung("co2Stufe2", "CO₂ ab hier Stufe 2", ein(" ppm")),
      einstellung("probe", "CO₂-Probe alle", ein(" min")), einstellung("stossDauer", "Stoßlüften dauert", ein(" min")),
      einstellung("abschalt", "Spätestens aus um", [](float v) { return uhrText(fmodf(v + 720, 1440)); }),
      einstellung("tuerWarnung", "Tür offen: Warnton nach", ein(" min")), einstellung("tuerAus", "Tür offen: Ofen aus nach", ein(" min")),
      einstellung("preis", "Strompreis", ein(" ct/kWh")),
      einstellung("lautstaerke", "Lautstärke am Dial", [](float v) { return String(LAUT[(int)v]); }),
      einstellung("tonart", "Tonart", [](float v) { return String(TONARTEN[(int)v]); })}};
  }
  if (id == "netzwerk") {
    auto dhcpGrund = [] { return N.dhcp ? String("Vom DHCP – erst „Adresse: fest“ wählen") : String(""); };
    return {"Netzwerk", "", {
      info("Ethernet (PoE-Modul)", [] { return N.link ? String("100 Mbit/s") : String("kein Kabel"); }),
      wahlE("Adresse", [] { return N.dhcp ? 0.0f : 1.0f; }, [](float v) {
        N.dhcp = v == 0;
        if (N.dhcp) { uint8_t a[4] = {192, 168, 1, 40}; memcpy(N.ip, a, 4); }
      }, {"automatisch (DHCP)", "fest"}),
      ipE("IP-Adresse", N.ip, dhcpGrund), ipE("Netzmaske", N.maske, dhcpGrund), ipE("Gateway", N.gw, dhcpGrund), ipE("DNS", N.dns, dhcpGrund),
      infoT("Name im Netz", "sauna.local"),
      wahlE("WLAN zur Einrichtung", [] { return N.hotspot ? 1.0f : 0.0f; }, [](float v) { N.hotspot = v == 1; N.hotspotRest = N.hotspot ? 15 : 0; }, {"aus", "an (15 min)"}),
      unter("PWA öffnen (QR-Code)", "seite:qr")}};
  }
  if (id == "ha") return {"Home Assistant", "", {
    wahlE("MQTT", [] { return N.mqttAn ? 0.0f : 1.0f; }, [](float v) { N.mqttAn = v == 0; }, {"an", "aus"}),
    info("Status", [] { return mqttStatus(); }),
    ipE("Broker", N.broker),
    info("Port", [] { return String(N.port); }),
    infoT("Benutzer / Passwort", "sauna / •••• (PWA)"),
    infoT("Discovery-Präfix", "homeassistant/"),
    aktionE("Geräte neu anmelden", [] { notiz(mqttStatus() == "verbunden" ? "Discovery an Home Assistant gesendet" : "Broker nicht erreichbar"); })}};
  if (id == "api") return {"PWA und API", "", {
    info("Adresse", [] { return "http://" + (N.link ? ipText(N.ip) : String("–")); }),
    unter("PWA öffnen (QR-Code)", "seite:qr"),
    aktionE("Neues Gerät koppeln", [] { N.kopplungMs = 120000; oeffne("seite:kopplung"); }),
    info("Gekoppelte Geräte", [] { String s; for (auto &g : N.geraete) s += (s.length() ? ", " : "") + g; return s.length() ? s : String("keine"); }),
    aktionE("Alle Geräte entkoppeln", [] { N.geraete.clear(); notiz("Alle Geräte entkoppelt"); }, "Alle Geräte entkoppeln? PWA und Home Assistant müssen neu gekoppelt werden.")}};
  if (id == "zeit") return {"Uhrzeit", "", {
    info("Uhrzeit", [] { return uhrText(P.zeit); }),
    wahlE("Quelle", [] { return N.ntp ? 0.0f : 1.0f; }, [](float v) { N.ntp = v == 0; }, {"Internet (NTP)", "von Hand"}),
    info("Abgleich", [] { return !N.ntp ? String("von Hand") : N.link ? String("synchron") : String("kein Netz – RTC"); }),
    zahlE("Uhr stellen", [] { return floorf(P.zeit); }, [](float v) { P.zeit = v; }, 0, 1435, 5, uhrText,
          [] { return N.ntp ? String("Erst „Quelle: von Hand“ wählen") : String(""); }),
    infoT("Zeitzone", "Europe/Vienna"),
    info("Dial", [] { return P.busOk ? String("zeigt diese Uhrzeit") : String("keine Verbindung"); })}};
  if (id == "service") return {"Service", "", {
    unter("Bus-Diagnose", "seite:bus", [] { return String(busOkZahl()) + "/5"; }),
    unter("Ein- und Ausgänge", "seite:io"),
    unter("Relaistest", "relais", [] { return N.relaisTest.length() ? N.relaisTest + " an" : String(""); }),
    zahlE("Abgleich Pt1000", [] { return N.offsetPt; }, [](float v) { N.offsetPt = v; }, -5, 5, 0.5, vorz),
    zahlE("Abgleich SHT40", [] { return N.offsetSht; }, [](float v) { N.offsetSht = v; }, -5, 5, 0.5, vorz),
    zahlE("Mindesttakt K2", [] { return (float)P.taktMin; }, [](float v) { P.taktMin = v; }, 5, 15, 1, min_),
    infoT("Heizzeitlimit", "6 h (fest)"),
    wahlE("Start am StampPLC", [] { return (float)N.startPlc; }, [](float v) { N.startPlc = v; }, {"gesperrt", "mit Rückfrage", "ohne Rückfrage"}),
    info("Schaltspiele K2", [] { return zahl(SCHALTSPIELE_BISHER + P.schaltspiele, 0); }),
    info("Betriebsstunden Ofen", [] { return zahl(N.betriebsstunden, 0) + " h"; }),
    unter("Meldungsprotokoll", "seite:protokoll", [] { return String(protokoll.size()); })}};
  if (id == "relais") {
    Menue m{"Relaistest", "", {}};
    static const char *R[][2] = {{"R1", "K1 Sicherheitsschütz"}, {"R2", "K2 Regelschütz"}, {"R3", "Lüfter 1"}, {"R4", "Lüfter 2"}};
    for (auto &r : R) {
      String rel = r[0];
      m.e.push_back(aktionE(rel + " " + r[1], [rel] { N.relaisTest = rel; N.relaisMs = 10000; notiz(rel + " für 10 s an (nur Anzeige)"); }, "", nurAus));
    }
    return m;
  }
  if (id == "system") return {"System", "", {
    infoT("Firmware", "0.1.0 (Prototyp)"),
    infoT("Update", "über die PWA"),
    zahlE("Display aus nach", [] { return (float)N.displayAus; }, [](float v) { N.displayAus = v; }, 1, 30, 1, min_),
    wahlE("Summer im Verteiler", [] { return (float)N.summer; }, [](float v) { N.summer = v; }, {"aus", "nur Störungen", "alle Meldungen"}),
    info("microSD-Karte", [] { return N.sd ? zahl(N.sdFrei) + " GB frei" : String("keine"); }),
    info("Messverlauf", [] { return N.sd ? String("auf SD-Karte") : String("nur im RAM"); }),
    infoT("Code am Dial", "fest in der Firmware"),
    aktionE("Neu starten", [] { U = Ui(); notiz("Neustart – alle Ausgänge aus, Einstellungen bleiben"); }, "StampPLC neu starten?",
            [l] { return l ? String("Nicht während des Saunaabends") : String(""); }),
    aktionE("Werkseinstellungen", [] { werkseinstellungen(); }, "Alle Einstellungen zurücksetzen? Netzwerk und Home Assistant bleiben.", nurAus)}};
  if (id == "seite:qr") return {"PWA öffnen", "qr", {}};
  if (id == "seite:bus") return {"Bus-Diagnose", "bus", {}};
  if (id == "seite:io") return {"Ein- und Ausgänge", "io", {}};
  if (id == "seite:protokoll") return {"Meldungsprotokoll", "protokoll", {}};
  if (id == "seite:kopplung") return {"Gerät koppeln", "kopplung", {}};
  return {"?", "", {}};
}

static Menue aktuelleListe() {
  Menue m = menue(U.pfad.back());
  if (m.seite.length()) return m;
  Eintrag z; z.typ = E_ZURUECK; z.label = "‹ Zurück";
  m.e.insert(m.e.begin(), z);
  return m;
}

static const Meldung *stampMeldung() {
  auto weg = [](const Meldung &m) { String k = m.id + ":" + m.art; for (auto &s : U.spaeter) if (s == k) return true; return false; };
  for (char a : {'s', 'f', 'w'})
    for (auto &m : P.meldungen) if (m.art == a && !weg(m)) return &m;
  return nullptr;
}

enum Kontext { K_AUS, K_FRAGE, K_MELDUNG, K_EDIT, K_LISTE, K_STATUS };
static Kontext kontext() {
  if (U.aus) return K_AUS;
  if (U.frage) return K_FRAGE;
  if (stampMeldung()) return K_MELDUNG;
  if (U.edit) return K_EDIT;
  if (U.pfad.size()) return K_LISTE;
  return K_STATUS;
}

/** Eine Taste am StampPLC: A/C wie Drehen am Dial, B wie Drücken; halten nur A (zum Status) und B (Start/Stopp). */
static void taste(char t, bool halten = false) {
  U.ruhe = 0; U.notizMs = 0;
  Kontext k = kontext();
  if (k == K_AUS) { U.aus = false; return; }
  if (halten && t == 'A') { zumStatus(); return; }
  if (k == K_FRAGE) {
    U.frage = false;
    if (t == 'B') U.frageJa(); else notiz("Abgebrochen");
    return;
  }
  if (k == K_MELDUNG) {
    const Meldung *m = stampMeldung();
    String id = m->id;
    if (m->art == 'f') lokal(t == 'B' ? "quittieren" : "ablehnen", 0, id);
    else if (t == 'B') lokal("quittieren", 0, id);
    else { U.spaeter.push_back(id + ":" + m->art); notiz("Später – bleibt unter Menü › Meldungen"); }
    return;
  }
  if (k == K_EDIT) {
    Eintrag &e = U.editE;
    if (t == 'B') {
      if (e.typ == E_IP && U.oktett < 3) { U.oktett++; return; }
      if (e.typ == E_IP) { memcpy(e.ip, U.editIp, 4); log("StampPLC: " + e.label + " = " + ipText(e.ip)); }
      else { e.set(U.editWert); log("StampPLC: " + e.label + " = " + e.wert()); }
      U.edit = false;
      return;
    }
    int r = t == 'C' ? 1 : -1;
    if (e.typ == E_ZAHL) U.editWert = constrain(roundf((U.editWert + r * e.schritt) * 10) / 10, e.lo, e.hi);
    else if (e.typ == E_WAHL) U.editWert = ((int)U.editWert + r + (int)e.namen.size()) % e.namen.size();
    else U.editIp[U.oktett] += r;
    return;
  }
  if (k == K_STATUS) {
    if (halten && t == 'B') { if (laeuft(P.zustand)) lokal("stopp"); else starten(); }
    else if (t == 'B') { U.pfad = {"haupt"}; U.stapel.clear(); U.idx = 1; }
    else U.statusSeite = (U.statusSeite + (t == 'C' ? 1 : -1) + 3) % 3;
    return;
  }
  Menue l = aktuelleListe();
  if (l.seite.length()) { if (t == 'B') zurueck(); return; }
  int n = l.e.size();
  if (t != 'B') { U.idx = (U.idx + (t == 'C' ? 1 : -1) + n) % n; return; }
  Eintrag &e = l.e[U.idx];
  String grund = e.gesperrt ? e.gesperrt() : "";
  if (e.typ == E_ZURUECK) zurueck();
  else if (grund.length()) notiz(grund);
  else if (e.typ == E_MENUE) oeffne(e.ziel);
  else if (e.typ == E_ZAHL || e.typ == E_WAHL) { U.edit = true; U.editE = e; U.editWert = e.get(); }
  else if (e.typ == E_IP) { U.edit = true; U.editE = e; memcpy(U.editIp, e.ip, 4); U.oktett = 0; }
  else if (e.typ == E_AKTION) {
    if (e.frage.length()) { U.frage = true; U.frageText = e.frage; U.frageJa = e.aktion; }
    else e.aktion();
  } else notiz("Nur Anzeige");
}

/** Zeit am StampPLC: Rücksprung, Display aus, Relaistest, Kopplung, Einrichtungs-WLAN. */
static void stampZeit(uint32_t ms, float simMin) {
  U.ruhe += ms;
  if (U.notizMs > 0) U.notizMs -= ms;
  if (U.ruhe >= 60000 && (U.pfad.size() || U.edit || U.statusSeite)) zumStatus();
  bool stoerung = false;
  for (auto &m : P.meldungen) if (m.art == 's') stoerung = true;
  if (!U.aus && U.ruhe >= (uint32_t)N.displayAus * 60000 && !stoerung) U.aus = true;
  if (stoerung) U.aus = false;
  for (size_t i = 0; i < U.spaeter.size();) {
    bool da = false;
    for (auto &m : P.meldungen) if (m.id + ":" + m.art == U.spaeter[i]) da = true;
    if (da) i++; else U.spaeter.erase(U.spaeter.begin() + i);
  }
  if (N.relaisTest.length()) { N.relaisMs -= ms; if (N.relaisMs <= 0) { log("StampPLC: Relaistest " + N.relaisTest + " aus"); N.relaisTest = ""; } }
  if (N.kopplungMs > 0) { N.kopplungMs -= ms; if (N.kopplungMs <= 0 && U.pfad.size() && U.pfad.back() == "seite:kopplung") zurueck(); }
  if (N.hotspotRest > 0) { N.hotspotRest -= simMin; if (N.hotspotRest <= 0) { N.hotspot = false; N.hotspotRest = 0; log("StampPLC: Einrichtungs-WLAN aus"); } }
  if (!P.busOk) N.fehlerDial++;
  if (!P.shtOk) N.fehlerSht++;
  if (laeuft(P.zustand) && P.k2) N.betriebsstunden += simMin / 60;
}

// ============================================================ Darstellung 240 × 135
M5Canvas cv;
static const uint8_t *aktFont = nullptr;
static void font(const uint8_t *f) {
  if (f == aktFont) return;
  if (aktFont) cv.unloadFont();
  cv.loadFont(f);
  aktFont = f;
}
static uint16_t C(uint32_t h) { return lgfx::color565((h >> 16) & 255, (h >> 8) & 255, h & 255); }

/** Kürzt Text mit „…“ auf maxB Pixel in der aktuellen Schrift. */
static String kuerze(String s, int maxB) {
  if (cv.textWidth(s) <= maxB) return s;
  while (s.length() && cv.textWidth(s + "…") > maxB) {
    int i = s.length() - 1;
    while (i > 0 && ((uint8_t)s[i] & 0xC0) == 0x80) i--;
    s.remove(i);
  }
  return s + "…";
}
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
static void text(const String &s, int x, int y, const uint8_t *f, uint32_t c, textdatum_t d = top_left) {
  font(f); cv.setTextColor(C(c)); cv.setTextDatum(d); cv.drawString(s, x, y);
}

static void flamme(int cx, int cy, bool an) {
  uint16_t aussen = C(an ? 0xE8742A : 0x555555);
  float t = millis() / 1000.0f;
  float h = an ? 11 + 2 * sinf(t * 13) + 1.2f * sinf(t * 7.3f) : 11, x = an ? 1 + 1.2f * sinf(t * 5.1f) : 1;
  cv.fillSmoothCircle(cx, cy + 4, 6, aussen);
  cv.fillTriangle(cx - 6, cy + 3, cx + 6, cy + 3, cx + x, cy - h, aussen);
  if (!an) return;
  uint16_t innen = C(0xFFD24A);
  cv.fillSmoothCircle(cx, cy + 6, 3, innen);
  cv.fillTriangle(cx - 3, cy + 6, cx + 3, cy + 6, cx + x * 0.6f, cy - 1 - 2 * sinf(t * 11), innen);
}
static void luefterSymbol(int cx, int cy, bool an, float umdrehungenProS) {
  uint16_t c = C(an ? 0x33CCCC : 0x555555);
  float dreh = an ? fmodf(millis() / 1000.0f * umdrehungenProS, 1) * 2 * PI : 0;
  for (int k = 0; k < 3; k++) {
    float w = k * 2 * PI / 3 - PI / 2 + dreh;
    cv.fillTriangle(cx, cy, cx + 7 * cosf(w - 0.3f), cy + 7 * sinf(w - 0.3f), cx + 7 * cosf(w + 0.6f), cy + 7 * sinf(w + 0.6f), c);
  }
  cv.fillSmoothCircle(cx, cy, 1.8, c);
}

static void kopf(const String &titel) {
  cv.fillRect(0, 0, 240, 17, C(0x202020));
  font(F_B14);
  text(kuerze(titel, 100), 4, 1, F_B14, 0xDDDDDD);
  int x = 236;
  text(uhr(P.zeit), x, 1, F_B14, 0xFFFFFF, top_right);
  font(F_B14); x -= cv.textWidth(uhr(P.zeit)) + 4;
  auto badge = [&](const String &s, uint32_t bg, uint32_t fg) {
    font(F_R11);
    int w = cv.textWidth(s) + 4;
    x -= w;
    cv.fillRoundRect(x, 2, w, 13, 2, C(bg));
    text(s, x + 2, 2, F_R11, fg);
    x -= 3;
  };
  int bus = busOkZahl();
  badge(bus == 5 ? String("Bus") : "Bus " + String(bus) + "/5", bus == 5 ? 0x1F6A3A : 0x9A2020, 0xFFFFFF);
  String ha = mqttStatus();
  badge("HA", ha == "verbunden" ? 0x1F6A3A : N.mqttAn ? 0x9A2020 : 0x444444, ha == "aus" ? 0x999999 : 0xFFFFFF);
  badge("LAN", N.link ? 0x1F6A3A : 0x9A2020, 0xFFFFFF);
  if (N.hotspot) badge("WLAN", 0x1F6A3A, 0xFFFFFF);
}

static void fuss(const String &a, const String &b, const String &c) {
  cv.fillRect(0, 118, 240, 17, C(0x101010));
  cv.drawFastHLine(0, 118, 240, C(0x444444));
  cv.drawFastVLine(60, 119, 16, C(0x444444));
  cv.drawFastVLine(180, 119, 16, C(0x444444));
  font(F_R12);
  text(kuerze(a, 56), 30, 126, F_R12, 0xCCCCCC, middle_center);
  text(kuerze(b, 116), 120, 126, F_R12, 0xFFFFFF, middle_center);
  text(kuerze(c, 56), 210, 126, F_R12, 0xCCCCCC, middle_center);
}

static void mittigerText(const String &t, const uint8_t *f, uint32_t c, int oben = 17, int unten = 118) {
  font(f);
  auto z = umbrechen(t, 224);
  int lh = cv.fontHeight() + 2, y = oben + (unten - oben - lh * (int)z.size()) / 2;
  for (auto &s : z) { text(s, 120, y, f, c, top_center); y += lh; }
}

static void toast() {
  if (U.notizMs <= 0) return;
  cv.fillRoundRect(6, 93, 228, 22, 4, C(0x333333));
  cv.drawRoundRect(6, 93, 228, 22, 4, C(0x777777));
  font(F_R12);
  text(kuerze(U.notiz, 220), 120, 104, F_R12, 0xFFFFFF, middle_center);
}

static void pseudoQr(int x0, int y0, const String &s, int z) {
  uint32_t h = 0;
  for (size_t i = 0; i < s.length(); i++) h = h * 31 + (uint8_t)s[i];
  const int n = 25;
  cv.fillRect(x0 - 2 * z, y0 - 2 * z, (n + 4) * z, (n + 4) * z, C(0xFFFFFF));
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      int fx = x < 7 ? 0 : x >= n - 7 ? n - 7 : -1, fy = y < 7 ? 0 : y >= n - 7 ? n - 7 : -1;
      bool an;
      if (fx >= 0 && fy >= 0 && !(fx == n - 7 && fy == n - 7)) {
        int dx = x - fx, dy = y - fy;
        an = dx == 0 || dx == 6 || dy == 0 || dy == 6 || (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4);
      } else { h = h * 1103515245u + 12345u; an = (h >> 16) & 1; }
      if (an) cv.fillRect(x0 + x * z, y0 + y * z, z, z, C(0x000000));
    }
}

static void sonderseite(const String &s) {
  if (s == "qr") {
    String url = N.hotspot ? "http://192.168.4.1" : "http://sauna.local";
    pseudoQr(10, 26, url, 3);
    font(F_B12);
    text(kuerze(url, 140), 96, 24, F_B12, 0xFFFFFF);
    text(N.hotspot ? "WLAN „Sauna-Einr.“" : N.link ? ipText(N.ip) : String("kein Netzwerk"), 96, 42, F_R12, 0xCCCCCC);
    if (N.hotspot) text("noch " + String((int)ceilf(N.hotspotRest)) + " min", 96, 58, F_R12, 0xCCCCCC);
    text("Mit dem Handy", 96, 80, F_R12, 0x999999);
    text("scannen.", 96, 95, F_R12, 0x999999);
  } else if (s == "kopplung") {
    text("In der PWA oder in", 120, 22, F_R12, 0x999999, top_center);
    text("Home Assistant eingeben:", 120, 37, F_R12, 0x999999, top_center);
    text(KOPPELCODE, 120, 70, F_B24, 0xE8742A, middle_center);
    text("gültig noch " + String((N.kopplungMs + 999) / 1000) + " s", 120, 94, F_R12, 0x999999, top_center);
  } else if (s == "bus") {
    int y = 20;
    for (auto &b : BUS) {
      bool da = busDa(b.adr);
      long f = b.adr == 2 ? N.fehlerSht : b.adr == 10 ? N.fehlerDial : 0;
      text(String(b.adr), 6, y, F_R12, 0x999999);
      text(b.name, 24, y, F_R12, 0xFFFFFF);
      text(da ? "OK" : "fehlt", 206, y, F_B14, da ? 0x55DD55 : 0xFF7777, top_right);
      if (f) text("×" + String(f), 236, y, F_R11, 0x999999, top_right);
      y += 19;
    }
  } else if (s == "io") {
    Relais r = relais();
    const char *en[] = {"I1 Kette", "I2 Tür", "I3–I8"};
    String ew[] = {P.kette ? "24 V" : "0 V", P.tuerOffen ? "offen" : "zu", "–"};
    for (int i = 0; i < 3; i++) { text(en[i], 6, 20 + i * 22, F_R12, 0x999999); text(ew[i], 112, 20 + i * 22, F_B14, 0xFFFFFF, top_right); }
    const char *an[] = {"R1 K1", "R2 K2", "R3 Lüfter 1", "R4 Lüfter 2"};
    bool aw[] = {r.r1, r.r2, r.r3, r.r4};
    for (int i = 0; i < 4; i++) {
      bool test = N.relaisTest.length() && String(an[i]).startsWith(N.relaisTest);
      text(an[i], 126, 20 + i * 22, F_R12, 0x999999);
      text(test ? String("Test") : String(aw[i] ? "an" : "aus"), 234, 20 + i * 22, F_B14, aw[i] ? 0x55DD55 : 0x777777, top_right);
    }
  } else if (s == "protokoll") {
    if (protokoll.empty()) { mittigerText("Noch keine Meldungen.", F_R13, 0x999999); return; }
    int y = 19;
    for (size_t i = 0; i < protokoll.size() && i < 5; i++) {
      auto &p = protokoll[i];
      text(uhr(p.zeit), 6, y, F_B14, 0xFFFFFF);
      font(F_R12);
      text(kuerze(String(artName(p.art)) + ": " + p.text, 182), 52, y + 1, F_R12, 0xCCCCCC);
      y += 20;
    }
  }
}

static void zeichne() {
  Kontext k = kontext();
  Reg r = plcRegister();
  uint32_t jetzt = millis();
  if (k == K_FRAGE) {
    cv.fillScreen(C(0x2A1240));
    kopf("Rückfrage"); mittigerText(U.frageText, F_R14, 0xFFFFFF); fuss("Nein", "Ja", "Nein");
    return;
  }
  if (k == K_MELDUNG) {
    const Meldung *m = stampMeldung();
    uint32_t bg = m->art == 's' ? ((jetzt / 500) % 2 ? 0xC41E1E : 0x5E0A0A) : m->art == 'w' ? ((jetzt / 1000) % 2 ? 0xC4720E : 0x6A3E04) : 0x2A1240;
    cv.fillScreen(C(bg));
    kopf(m->art == 's' ? "⚠ Störung" : m->art == 'w' ? "Warnung" : "Rückfrage");
    mittigerText(m->text, F_R14, 0xFFFFFF);
    if (m->art == 'f') fuss("Nein", "Ja", "Nein"); else fuss("später", "Quittieren", "später");
    toast();
    return;
  }
  if (k == K_EDIT) {
    cv.fillScreen(C(0x2C1505));
    Eintrag &e = U.editE;
    kopf(e.label);
    if (e.typ == E_IP) {
      font(F_B24);
      String teile[4]; int w = 0;
      for (int i = 0; i < 4; i++) { teile[i] = String(U.editIp[i]); w += cv.textWidth(teile[i]) + 6; }
      w += cv.textWidth(".") * 3;
      int x = 120 - w / 2;
      for (int i = 0; i < 4; i++) {
        int tw = cv.textWidth(teile[i]);
        if (i == U.oktett) cv.fillRoundRect(x, 40, tw + 6, 30, 3, C(0xE8742A));
        text(teile[i], x + 3, 43, F_B24, i == U.oktett ? 0x000000 : 0xE8742A);
        x += tw + 6;
        if (i < 3) { text(".", x, 43, F_B24, 0xE8742A); font(F_B24); x += cv.textWidth("."); }
      }
      text("A/C ändern · B nächster Block (" + String(U.oktett + 1) + "/4)", 120, 86, F_R12, 0xAAAAAA, top_center);
      fuss("−", U.oktett < 3 ? "weiter" : "OK", "+");
    } else {
      String w = e.typ == E_WAHL ? e.namen[(int)U.editWert] : e.fmt(U.editWert);
      font(F_B24);
      text(kuerze(w, 228), 120, 58, F_B24, 0xE8742A, middle_center);
      text("A/C ändern · B übernehmen", 120, 86, F_R12, 0xAAAAAA, top_center);
      fuss("−", "OK", "+");
    }
    toast();
    return;
  }
  cv.fillScreen(C(0x000000));
  if (k == K_LISTE) {
    Menue l = aktuelleListe();
    kopf(l.titel);
    if (l.seite.length()) { sonderseite(l.seite); fuss("", "Zurück", ""); toast(); return; }
    int n = l.e.size(), von = max(0, min(U.idx - 1, n - 4));
    for (int j = 0; j < 4 && von + j < n; j++) {
      int i = von + j, y = 17 + j * 25;
      Eintrag &e = l.e[i];
      bool an = i == U.idx, gesperrt = e.gesperrt && e.gesperrt().length();
      if (an) cv.fillRect(0, y, 236, 25, C(0x2F5F8F));
      String w = e.wert ? e.wert() : e.typ == E_MENUE ? String("›") : String("");
      font(F_R12);
      int wb = min(110, (int)cv.textWidth(w));
      if (w.length()) text(kuerze(w, 110), 230, y + 12, F_R12, an ? 0xFFFFFF : 0x99CCFF, middle_right);
      font(F_R13);
      text(kuerze(e.label, 222 - wb - (w.length() ? 8 : 0)), 6, y + 12, F_R13, gesperrt ? 0x777777 : 0xFFFFFF, middle_left);
    }
    cv.fillRect(237, 18, 3, 99, C(0x222222));
    cv.fillRect(237, 18 + 99 * von / n, 3, max(6, 100 * min(4, n) / n), C(0x888888));
    Eintrag &e = l.e[U.idx];
    String b = e.typ == E_ZURUECK ? "Zurück" : e.typ == E_MENUE ? "Öffnen" : e.typ == E_ZAHL || e.typ == E_WAHL || e.typ == E_IP ? "Ändern" : e.typ == E_AKTION ? "Ausführen" : "";
    fuss("▲", b, "▼");
    toast();
    return;
  }
  // Status
  bool l = laeuft(P.zustand);
  kopf(STATUSSEITEN[U.statusSeite]);
  for (int i = 0; i < 3; i++) cv.fillCircle(110 + i * 8, 7, i == U.statusSeite ? 2 : 1.5, C(i == U.statusSeite ? 0xFFFFFF : 0x666666));
  if (U.statusSeite == 0) {
    String t = ok(r.ist) ? String((int)r.ist) + "°" : String("–°");
    font(F_B34);
    int tw = cv.textWidth(t), x0 = max(24, 66 - tw / 2), cy = 64;
    flamme(x0 - 12, cy, r.leistung > 0);
    text(t, x0, cy, F_B34, 0xFFFFFF, middle_left);
    float tempo = P.stufe == 2 ? 1.6f : 0.9f;
    luefterSymbol(x0 + tw + 10, cy - 9, P.stufe >= 1, tempo);
    luefterSymbol(x0 + tw + 10, cy + 9, P.stufe == 2, tempo);
    static const uint32_t FZ[] = {0xFFFFFF, 0xE8742A, 0x44CC44, 0x66AAFF, 0xFF5555};
    String a, b;
    if (P.zustand == AUFHEIZEN) { a = "Auf " + String(P.soll) + " °C"; b = ok(r.ende) ? "Ende ca. " + uhr(r.ende) : ""; }
    else if (P.zustand == BEREIT) { a = "noch " + hm(r.rest); b = "bis " + uhrText(r.ende); }
    else if (P.zustand == TROCKNEN) { a = "Trocknen"; b = "noch " + String(r.trockenRest) + " min"; }
    else if (P.zustand == STOERUNG) { a = "Ofen aus"; b = "Lüften " + String(r.trockenRest) + " min"; }
    else { a = "Soll " + String(P.soll) + " °C"; b = "Zeit " + hm(P.dauer); }
    int x = 138, y = 20, bx = 100;
    font(F_B14); text(kuerze(NAMEN[P.zustand], bx), x, y, F_B14, FZ[P.zustand]); y += 18;
    font(F_R12);
    text(kuerze(a, bx), x, y, F_R12, 0xFFFFFF); y += 15;
    text(kuerze(b, bx), x, y, F_R12, 0xFFFFFF); y += 17;
    text("Feuchte " + (ok(r.feuchte) ? String((int)r.feuchte) : String("–")) + " %", x, y, F_R12, 0x999999); y += 15;
    text("CO₂ " + String((int)r.co2) + " ppm", x, y, F_R12, 0x999999); y += 17;
    text(kuerze(P.tuerOffen ? "Tür offen · " + String(r.tuerOffenMin) + " min" : String("Tür zu"), bx), x, y, F_R12, P.tuerOffen ? 0xFF7777 : 0x999999);
    const Meldung *banner = nullptr;
    for (auto &m : P.meldungen) {
      bool spaet = false;
      for (auto &s : U.spaeter) if (s == m.id + ":" + m.art) spaet = true;
      if (m.art == 'h' || spaet) banner = &m;
    }
    if (banner) {
      uint32_t bg = banner->art == 's' ? 0x5E0A0A : banner->art == 'w' ? 0x6A3E04 : 0x0A1A30;
      cv.fillRect(0, 103, 240, 15, C(bg));
      font(F_R11);
      text(kuerze(banner->text, 232), 4, 104, F_R11, banner->art == 'h' ? 0x99CCFF : 0xFFDDAA);
    }
  } else {
    String w[8][2];
    if (U.statusSeite == 1) {
      auto t = [](float v, const char *e) { return ok(v) ? String((int)roundf(v)) + e : String("–"); };
      String a[8][2] = {{"Ofen", t(r.ofen, " °C")}, {"Bank", t(r.sitz, " °C")}, {"Boden", t(r.boden, " °C")}, {"Feuchte", t(r.sitzRF, " %")},
                        {"CO₂", t(r.co2, " ppm")}, {"Leistung", t(r.leistung, " kW")}, {"Energie", zahl(r.energie) + " kWh"}, {"Lüftung", "Stufe " + String(P.stufe)}};
      for (int i = 0; i < 8; i++) { w[i][0] = a[i][0]; w[i][1] = a[i][1]; }
    } else {
      Relais rel = relais();
      String lf = String(rel.r3 ? "1 " : "") + (rel.r4 ? "2" : "");
      String a[8][2] = {{"Kette", P.kette ? "OK" : "OFFEN"}, {"K1", rel.r1 ? "an" : "aus"}, {"K2", rel.r2 ? "an" : "aus"}, {"Lüfter", lf.length() ? lf : "aus"},
                        {"Tür", P.tuerOffen ? "offen" : "zu"}, {"Bus", String(busOkZahl()) + "/5"}, {"LAN", N.link ? ipText(N.ip) : "kein Kabel"}, {"HA", mqttStatus()}};
      for (int i = 0; i < 8; i++) { w[i][0] = a[i][0]; w[i][1] = a[i][1]; }
    }
    for (int i = 0; i < 8; i++) {
      int x = i % 2 ? 124 : 6, y = 21 + (i / 2) * 24, b = 110;
      text(w[i][0], x, y, F_R12, 0x999999);
      font(F_B14);
      text(kuerze(w[i][1], 70), x + b, y, F_B14, w[i][1] == "OFFEN" ? 0xFF7777 : 0xFFFFFF, top_right);
      cv.drawFastHLine(x, y + 18, b, C(0x262626));
    }
  }
  fuss("◀", String("Menü · halten: ") + (l ? "Stopp" : "Start"), "▶");
  toast();
}


// ============================================================ Summer im Verteiler
static volatile int tonAnfrage = -1, tonAnfrageVar = 0;

/** Spielt Warn- und Meldungstöne je nach Einstellung „Summer im Verteiler“. */
static void spiele(int art) {
  if (art <= T_KEIN || art >= T_ANZAHL || N.summer == 0) return;
  if (N.summer == 1 && art != T_STOERUNG) return;
  log(String("♪ Summer: ") + TONNAME[art]);
  tonAnfrageVar = P.tonart; tonAnfrage = art;
}
static void tonTask(void *) {
  const Folge *folge = nullptr;
  size_t i = 0;
  uint32_t start = 0;
  auto note = [&]() {
    const Note &n = (*folge)[i];
    if (n.hz) M5.Speaker.tone(n.hz, n.ms + 20); else M5.Speaker.stop();
  };
  for (;;) {
    if (tonAnfrage >= 0) {
      folge = &TOENE[tonAnfrage][tonAnfrageVar];
      tonAnfrage = -1; i = 0; start = millis();
      note();
    }
    if (folge) {
      const Note &n = (*folge)[i];
      uint32_t t = millis() - start;
      if (t >= n.ms) {
        if (++i >= folge->size()) { folge = nullptr; M5.Speaker.stop(); }
        else { start = millis(); note(); }
      } else if (n.bis && n.hz) M5.Speaker.tone(n.hz + ((int)n.bis - (int)n.hz) * (float)t / n.ms, 30);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ============================================================ Ablauf
static bool angehalten = false, leise = false;
static int letztesSignal = 0;
static uint32_t alarmMs = 0;

static void abfrage(float simMin, uint32_t ms) {
  plcSchritt(simMin);
  stampZeit(ms, simMin);
  if (P.signalSeq != letztesSignal) { letztesSignal = P.signalSeq; if (!leise) spiele(P.signalArt); }
  Reg r = plcRegister();
  if (r.alarm && !leise) {
    alarmMs += ms;
    if (alarmMs >= 4000) { alarmMs = 0; spiele(r.alarm); }
  } else alarmMs = 4000;
}
static void vorspulen(int min) {
  leise = true;
  for (int i = 0; i < min * 2 - 1; i++) abfrage(0.5, 500);
  leise = false;
  abfrage(0.5, 500);
  log("— " + String(min) + " min vorgespult —");
}

// ============================================================ Konsole
static void hilfe() {
  Serial.println(
    "Sauna-O-Matic StampPLC-Testfirmware (PROTOTYP) – Simulation schaltet keine Relais\n"
    "  Tasten am Gerät: A/C blättern, B OK · B 2 s = Start/Stopp · A 2 s = zurück zum Status\n"
    "  t Tür   s STB   c CO₂ hoch   h SHT40   b Bus zum Dial   k Netzwerkkabel   m Home Assistant   d SD-Karte\n"
    "  1 +1 min   0 +10 min   6 +1 h   p Saunazeit anhalten/weiter   l Saunaabend läuft schon   z Uhrzeit 22:30\n"
    "  n alles zurücksetzen   v Zustand ausgeben\n"
    "  x Busprüfung (Tischaufbau: echter RS485-Bus, Eingänge, Relais)");
}
static void zustandAusgeben() {
  Serial.printf("%s · %s · Ist %.0f / Soll %d °C · Stufe %d · Tür %s · Meldungen %d · LAN %s · HA %s · Menü %s\n",
                uhrText(P.zeit).c_str(), NAMEN[P.zustand], P.ist, P.soll, P.stufe, P.tuerOffen ? "offen" : "zu", (int)P.meldungen.size(),
                N.link ? ipText(N.ip).c_str() : "aus", mqttStatus().c_str(), U.pfad.size() ? U.pfad.back().c_str() : "Status");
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
      case 'k': N.link = !N.link; log(N.link ? "Welt: Netzwerkkabel steckt" : "Welt: Netzwerkkabel gezogen"); break;
      case 'm': N.brokerDa = !N.brokerDa; log(N.brokerDa ? "Welt: Home Assistant wieder da" : "Welt: Home Assistant aus"); break;
      case 'd': N.sd = !N.sd; log(N.sd ? "Welt: SD-Karte steckt" : "Welt: SD-Karte gezogen – Verlauf nur im RAM"); break;
      case '1': vorspulen(1); break;
      case '0': vorspulen(10); break;
      case '6': vorspulen(60); break;
      case 'p': angehalten = !angehalten; log(angehalten ? "Saunazeit angehalten" : "Saunazeit läuft"); break;
      case 'l': P.zustand = BEREIT; P.ist = 103; P.soll = 80; P.rest = 120; P.aufheizEnde = 45; P.energieAufheizen = 8.3; log("Saunaabend läuft"); break;
      case 'z': P.zeit = 22 * 60 + 30; log("Uhrzeit 22:30"); break;
      case 'n': P = Plc(); N = Netz(); U = Ui(); protokoll.clear(); log("— zurückgesetzt —"); break;
      case 'v': zustandAusgeben(); break;
      case '?': hilfe(); break;
      case 'x': busPruefungStart(); return;
    }
  }
}

// ============================================================ Setup und Hauptschleife
struct TastenZustand { bool war = false, gehalten = false; uint32_t seit = 0; };
static TastenZustand tz[3];
static uint32_t letzteAbfrage = 0, letztesBild = 0;
static bool warAus = false;
static int ledFarbe = -1;

/** Wertet eine Taste aus: kurz beim Loslassen, halten nach 2 s (nur A und B). */
static void pruefeTaste(int i, bool gedrueckt) {
  TastenZustand &t = tz[i];
  char name = "ABC"[i];
  uint32_t jetzt = millis();
  if (gedrueckt && !t.war) { t.seit = jetzt; t.gehalten = false; }
  if (gedrueckt && !t.gehalten && i < 2 && jetzt - t.seit >= 2000) { t.gehalten = true; taste(name, true); }
  if (!gedrueckt && t.war && !t.gehalten) taste(name);
  t.war = gedrueckt;
}

static void statusLed() {
  bool s = false, w = false;
  for (auto &m : P.meldungen) { if (m.art == 's') s = true; if (m.art == 'w') w = true; }
  int f = s ? ((millis() / 500) % 2 ? 1 : 4) : w ? 2 : laeuft(P.zustand) ? 3 : 0;
  if (f == ledFarbe) return;
  ledFarbe = f;
  static const uint8_t RGB[][3] = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}, {0, 0, 0}};
  auto &io = M5.getIOExpander(0);
  const int PIN[3] = {6, 5, 4};
  for (int k = 0; k < 3; k++) {
    io.setHighImpedance(PIN[k], RGB[f][k] == 0);
    if (RGB[f][k]) io.digitalWrite(PIN[k], false);
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Speaker.setVolume(255);
  auto &d = M5.Display;
  if (d.width() < d.height()) d.setRotation(d.getRotation() ^ 1);
  cv.setColorDepth(16);
  cv.createSprite(240, 135);
  xTaskCreatePinnedToCore(tonTask, "ton", 4096, nullptr, 2, nullptr, 0);
  abfrage(0, 0);
  letzteAbfrage = millis();
  hilfe();
  Serial.printf("Display %d × %d\n", d.width(), d.height());
}

void loop() {
  M5.update();
  if (busPruefungAktiv()) busPruefungSchritt();
  else konsole();
  pruefeTaste(0, M5.BtnA.isPressed());
  pruefeTaste(1, M5.BtnB.isPressed());
  pruefeTaste(2, M5.BtnC.isPressed());
  uint32_t jetzt = millis();
  if (jetzt - letzteAbfrage >= 500) {
    letzteAbfrage += 500;
    abfrage(angehalten ? 0 : 0.5, 500);
  }
  statusLed();
  if (U.aus != warAus) {
    auto &io = M5.getIOExpander(0);
    io.digitalWrite(7, U.aus);  // Hintergrundlicht ist low-aktiv
    warAus = U.aus;
  }
  if (!U.aus && jetzt - letztesBild >= 60) {
    letztesBild = jetzt;
    zeichne();
    cv.pushSprite(&M5.Display, 0, 0);
  }
  delay(2);
}
