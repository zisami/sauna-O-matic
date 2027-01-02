// Modus „Busprüfung“: Modbus-RTU-Master (eigene Implementierung, keine Bibliothek), IO-Expander AW9523.
// Pins und Register: sauna-research/pruefstand (stampplc-dial-hardware.md, busgeraete-register.md).
#include <M5Unified.h>
#include <vector>
#include <string.h>
#include "buspruefung.h"

namespace {

constexpr int PIN_RX = 39, PIN_TX = 0, PIN_DIR = 46;  // DIR = DE und /RE gemeinsam, High = Senden
constexpr uint8_t AW_ADR = 0x59;
constexpr uint32_t I2C_HZ = 400000;
constexpr uint8_t EINGANG_PIN[8] = {4, 5, 6, 7, 12, 13, 14, 15};  // I1–I8; R1–R4 = Pins 0–3

HardwareSerial &bus = Serial1;
bool aktiv = false, eingerichtet = false, awOk = false, roh = false, swRichtung = false;
uint32_t baud = 9600, format = SERIAL_8N1;
String formatName = "8N1";
uint32_t timeoutMs = 300;
uint32_t t0 = 0;
uint8_t relaisBits = 0;
String zeile;

// ------------------------------------------------------------ Ausgabe
void p(const String &s) { Serial.println(s); }

String hex2(uint8_t v) { char b[3]; snprintf(b, sizeof b, "%02X", v); return b; }
String hex4(uint16_t v) { char b[7]; snprintf(b, sizeof b, "0x%04X", v); return b; }

void dump(const char *richtung, const uint8_t *d, size_t n) {
  String s = richtung;
  for (size_t i = 0; i < n; i++) s += " " + hex2(d[i]);
  p(s);
}

/** Zahl mit Komma als Dezimaltrenner. */
String komma(float v, int stellen = 1) {
  String s = String(v, stellen);
  s.replace('.', ',');
  return s;
}

float sekunden() { return (millis() - t0) / 1000.0f; }

/** true, wenn auf der Konsole etwas angekommen ist (bricht laufende Befehle ab). */
bool abbruch() {
  bool taste = false;
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch != '\r' && ch != '\n') taste = true;  // Zeilenende vom Monitor ist keine Taste
  }
  if (taste) p("– abgebrochen –");
  return taste;
}

// ------------------------------------------------------------ AW9523: Eingänge und Relais
bool awSchreiben(uint8_t reg, uint8_t v) { return M5.In_I2C.writeRegister8(AW_ADR, reg, v, I2C_HZ); }
uint8_t awLesen(uint8_t reg) { return M5.In_I2C.readRegister8(AW_ADR, reg, I2C_HZ); }

/** Richtet den Expander ein: Relais aus, P0_0–3 Ausgang (Push-Pull), alle anderen Pins Eingang. */
bool awEinrichten() {
  if (awLesen(0x10) != 0x23) return false;  // Chip-ID
  relaisBits = 0;
  awSchreiben(0x02, 0x00);  // Ausgänge zuerst auf aus, dann erst Richtung setzen
  awSchreiben(0x03, 0x00);
  awSchreiben(0x11, awLesen(0x11) | 0x10);  // Port 0 Push-Pull
  awSchreiben(0x12, 0xFF);  // GPIO-Modus statt LED-Modus
  awSchreiben(0x13, 0xFF);
  awSchreiben(0x04, 0xF0);  // 1 = Eingang
  awSchreiben(0x05, 0xFF);
  awSchreiben(0x06, 0xFF);  // Interrupts aus, INT teilt sich G14
  awSchreiben(0x07, 0xFF);
  return true;
}

void relaisSetzen(int nr, bool an) {
  if (an) relaisBits |= 1 << (nr - 1);
  else relaisBits &= ~(1 << (nr - 1));
  awSchreiben(0x02, relaisBits);
}

void relaisAlleAus() {
  relaisBits = 0;
  if (awOk) awSchreiben(0x02, 0x00);
}

uint16_t eingaenge() { return awLesen(0x00) | (uint16_t)awLesen(0x01) << 8; }

// ------------------------------------------------------------ Modbus RTU
void busEinrichten() {
  bus.end();
  bus.begin(baud, format, PIN_RX, PIN_TX);
  if (swRichtung) {
    pinMode(PIN_DIR, OUTPUT);
    digitalWrite(PIN_DIR, LOW);
  } else {
    bus.setPins(PIN_RX, PIN_TX, -1, PIN_DIR);
    bus.setMode(UART_MODE_RS485_HALF_DUPLEX);
  }
}

uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

enum Erg { E_OK, E_KEINE, E_CRC, E_AUSNAHME, E_FALSCH };
struct Antwort {
  Erg erg = E_KEINE;
  uint8_t ausnahme = 0;
  uint8_t d[256];
  size_t n = 0;
  uint32_t ms = 0;
};

/** Erwartete Rahmenlänge aus den ersten Bytes, 0 = noch unbekannt. */
size_t erwartet(const uint8_t *d, size_t n) {
  if (n < 2) return 0;
  if (d[1] & 0x80) return 5;
  if (d[1] == 3 || d[1] == 4) return n >= 3 ? 5 + d[2] : 0;
  if (d[1] == 6 || d[1] == 16) return 8;
  return 0;
}

/** Sendet eine Anfrage (ohne CRC übergeben) und wartet auf die Antwort. */
Erg anfrage(const uint8_t *req, size_t len, Antwort &a, uint32_t tmo) {
  uint8_t f[264];
  memcpy(f, req, len);
  uint16_t c = crc16(f, len);
  f[len++] = c & 0xFF;
  f[len++] = c >> 8;
  while (bus.available()) bus.read();
  if (roh) dump(">", f, len);

  uint32_t start = millis();
  if (swRichtung) digitalWrite(PIN_DIR, HIGH);
  bus.write(f, len);
  bus.flush();
  if (swRichtung) digitalWrite(PIN_DIR, LOW);

  // Ende: erwartete Länge erreicht, sonst Pause von 50 ms nach dem letzten Byte, sonst Timeout.
  a = Antwort();
  uint32_t letztes = 0;
  while (true) {
    while (bus.available() && a.n < sizeof(a.d)) {
      a.d[a.n++] = bus.read();
      letztes = millis();
    }
    size_t soll = erwartet(a.d, a.n);
    if (soll && a.n >= soll) break;
    if (a.n && millis() - letztes > 50) break;
    if (!a.n && millis() - start > tmo) break;
    delay(1);
  }
  a.ms = millis() - start;
  if (roh && a.n) dump("<", a.d, a.n);

  if (a.n == 0) return a.erg = E_KEINE;
  if (a.n < 5) return a.erg = E_FALSCH;
  uint16_t rc = a.d[a.n - 2] | a.d[a.n - 1] << 8;
  if (crc16(a.d, a.n - 2) != rc) return a.erg = E_CRC;
  if (a.d[0] != req[0]) return a.erg = E_FALSCH;
  if (a.d[1] == (req[1] | 0x80)) {
    a.ausnahme = a.d[2];
    return a.erg = E_AUSNAHME;
  }
  if (a.d[1] != req[1]) return a.erg = E_FALSCH;
  return a.erg = E_OK;
}

String ergText(const Antwort &a) {
  switch (a.erg) {
    case E_OK: return "ok (" + String(a.ms) + " ms)";
    case E_KEINE: return "keine Antwort";
    case E_CRC: return "CRC-Fehler (Baudrate/Format? A/B vertauscht? Abschluss?)";
    case E_FALSCH: return "unerwartete Antwort";
    case E_AUSNAHME: {
      const char *t = a.ausnahme == 1 ? "Funktion nicht unterstützt" : a.ausnahme == 2 ? "Registeradresse ungültig"
                    : a.ausnahme == 3 ? "Wert ungültig" : a.ausnahme == 4 ? "Gerätefehler" : "";
      return "Ausnahme " + hex2(a.ausnahme) + " " + t;
    }
  }
  return "";
}

/** Liest anz Register mit FC03 (Holding) oder FC04 (Input). */
Erg lesen(uint8_t adr, uint8_t fc, uint16_t reg, uint16_t anz, uint16_t *werte, Antwort &a, uint32_t tmo = 0) {
  uint8_t q[6] = {adr, fc, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(anz >> 8), (uint8_t)anz};
  if (anfrage(q, 6, a, tmo ? tmo : timeoutMs) != E_OK) return a.erg;
  if (a.d[2] != anz * 2) return a.erg = E_FALSCH;
  for (int i = 0; i < anz; i++) werte[i] = a.d[3 + 2 * i] << 8 | a.d[4 + 2 * i];
  return E_OK;
}

/** Schreibt ein Register mit FC06. */
Erg schreiben(uint8_t adr, uint16_t reg, uint16_t wert, Antwort &a) {
  uint8_t q[6] = {adr, 6, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(wert >> 8), (uint8_t)wert};
  return anfrage(q, 6, a, timeoutMs);
}

float alsFloat(uint16_t hi, uint16_t lo) {
  uint32_t u = (uint32_t)hi << 16 | lo;
  float f;
  memcpy(&f, &u, 4);
  return f;
}

// ------------------------------------------------------------ Geräte
String ebyteKurz() {
  uint16_t w[4];
  Antwort a;
  if (lesen(1, 4, 0x0190, 4, w, a) != E_OK) return "Messmodul(1): " + ergText(a);
  String s = "Pt1000(1):";
  for (int i = 0; i < 4; i++) s += w[i] == 0x7FFE ? " offen" : " " + komma((int16_t)w[i] / 10.0f) + "°C";
  return s;
}

String md04Kurz() {
  uint16_t w[2];
  Antwort a;
  if (lesen(2, 4, 0x0001, 2, w, a) != E_OK) return "MD04(2): " + ergText(a);
  return "MD04(2): " + komma((int16_t)w[0] / 10.0f) + "°C " + komma(w[1] / 10.0f) + "%";
}

String co2Kurz() {
  uint16_t w[3];
  Antwort a;
  if (lesen(3, 3, 0x0000, 3, w, a) != E_OK) return "CO2(3): " + ergText(a);
  return "CO2(3): " + String(w[0]) + " ppm" + (w[0] == 0 ? " (Aufwärmen?)" : "") + " " + komma((int16_t)w[1] / 100.0f) + "°C " +
         komma(w[2] / 100.0f, 0) + "%";
}

String zaehlerKurz() {
  uint16_t u[6], i[6];
  Antwort a;
  if (lesen(4, 4, 0x0000, 6, u, a) != E_OK) return "Zähler(4): " + ergText(a);
  if (lesen(4, 4, 0x0008, 6, i, a) != E_OK) return "Zähler(4): U ok, I " + ergText(a);
  String s = "Zähler(4):";
  for (int k = 0; k < 3; k++) s += " L" + String(k + 1) + " " + komma(alsFloat(u[2 * k], u[2 * k + 1]), 0) + "V/" + komma(alsFloat(i[2 * k], i[2 * k + 1]), 2) + "A";
  return s;
}

String dialKurz() {
  uint16_t w[1];
  Antwort a;
  return "Dial(10): " + (lesen(10, 3, 0, 1, w, a) == E_OK ? "ok" : ergText(a));
}

void geraeteAusfuehrlich() {
  uint16_t w[16];
  Antwort a;

  p("Ofenfühler-Messmodul EBYTE MA01, Adr. 1");
  if (lesen(1, 4, 0x0190, 4, w, a) == E_OK) {
    for (int k = 0; k < 4; k++)
      p("  CH" + String(k + 1) + ": " + (w[k] == 0x7FFE ? String("Fühler offen (0x7FFE)") : komma((int16_t)w[k] / 10.0f) + " °C") + "  roh " + hex4(w[k]));
    if (lesen(1, 3, 0x04AF, 4, w, a) == E_OK)
      for (int k = 0; k < 4; k++) p("  CH" + String(k + 1) + " Typ: " + (w[k] == 1 ? "PT1000" : w[k] == 0 ? "PT100" : hex4(w[k])));
    else p("  Typregister 0x04AF: " + ergText(a));
  } else p("  " + ergText(a));

  p("Kabinenfühler XY-MD04, Adr. 2");
  if (lesen(2, 4, 0x0001, 2, w, a) == E_OK) {
    p("  T " + komma((int16_t)w[0] / 10.0f) + " °C, rF " + komma(w[1] / 10.0f) + " %  roh " + hex4(w[0]) + " " + hex4(w[1]));
    if (lesen(2, 3, 0x0101, 2, w, a) == E_OK) p("  Adresse " + String(w[0]) + ", Baudregister " + hex4(w[1]) + " (0x2580 = 9600 direkt, 0–2 = Code)");
  } else p("  " + ergText(a));

  p("CO₂-Fühler SenseCAP S-CO2-03, Adr. 3");
  if (lesen(3, 3, 0x0000, 3, w, a) == E_OK) {
    p("  CO₂ " + String(w[0]) + " ppm" + (w[0] == 0 ? " (0 = noch im Aufwärmen)" : "") + ", T " + komma((int16_t)w[1] / 100.0f, 2) + " °C, rF " + komma(w[2] / 100.0f, 2) + " %");
    if (lesen(3, 3, 0x0020, 2, w, a) == E_OK) p("  Antwortverzögerung " + String(w[0]) + " ms, Aufwärmzeit " + String(w[1]) + " s (+3 s)");
  } else p("  " + ergText(a));

  p("Energiezähler XTM024SD, Adr. 4 (Registerkarte nur Kandidat DDS024MR, float32 ABCD)");
  const char *namen[] = {"U L1", "U L2", "U L3", "", "I L1", "I L2", "I L3", "", "P ges", "P L1", "P L2", "P L3"};
  if (lesen(4, 4, 0x0000, 16, w, a) == E_OK) {
    for (int k = 0; k < 8; k++)
      if (*namen[k]) p("  " + String(namen[k]) + ": " + komma(alsFloat(w[2 * k], w[2 * k + 1]), 3));
    if (lesen(4, 4, 0x0010, 8, w, a) == E_OK)
      for (int k = 0; k < 4; k++) p("  " + String(namen[8 + k]) + ": " + komma(alsFloat(w[2 * k], w[2 * k + 1]), 3));
    if (lesen(4, 4, 0x0100, 2, w, a) == E_OK) p("  Energie: " + komma(alsFloat(w[0], w[1]), 3) + " kWh");
  } else p("  " + ergText(a));

  p("Bedieneinheit Dial, Adr. 10");
  if (lesen(10, 3, 0, 4, w, a) == E_OK) p("  Register 0–3: " + hex4(w[0]) + " " + hex4(w[1]) + " " + hex4(w[2]) + " " + hex4(w[3]));
  else p("  " + ergText(a));
}

// ------------------------------------------------------------ Befehle
std::vector<String> zerlegen(const String &s) {
  std::vector<String> t;
  int i = 0, n = s.length();
  while (i < n) {
    while (i < n && s[i] == ' ') i++;
    int j = i;
    while (j < n && s[j] != ' ') j++;
    if (j > i) t.push_back(s.substring(i, j));
    i = j;
  }
  return t;
}

long zahlArg(const std::vector<String> &t, size_t i, long vorgabe) { return i < t.size() ? strtol(t[i].c_str(), nullptr, 0) : vorgabe; }

void hilfe() {
  p("");
  p("=== Busprüfung (Modbus-RTU-Master, " + String(baud) + " " + formatName + ") ===");
  p("Zahlen dezimal oder mit 0x. Jede Taste bricht laufende Befehle ab.");
  p("  scan [von] [bis]          Adressen abfragen und Gerät erkennen, Standard 1–247");
  p("  probiere <adr>            eine Adresse mit 2400–19200 Bd und 8N1/8E1/8O1 versuchen");
  p("  r <adr> <reg> [anz]       Holding-Register lesen (FC03)");
  p("  i <adr> <reg> [anz]       Input-Register lesen (FC04)");
  p("  f <adr> <3|4> <reg> [anz] float32 lesen, Wortfolge ABCD und CDAB");
  p("  w <adr> <reg> <wert>      Register schreiben (FC06)");
  p("  geraete                   alle bekannten Geräte ausführlich lesen");
  p("  beob [sek]                alle Geräte zyklisch (Standard 2 s), Zeit ab 'null'");
  p("  aufwaermen [adr]          CO₂-Fühler (Standard 3): Zeit bis Antwort und bis Wert > 0");
  p("  antwortzeit <adr> [relais] Zeit bis zur ersten Antwort, optional Relais dabei einschalten");
  p("  adresse <alt> <neu>       Adresse setzen, Gerät wird erkannt (nur dieses Gerät am Bus!)");
  p("  adresse ebyte|md04|co2 <alt> <neu>   dasselbe mit festem Gerätetyp");
  p("  io                        Eingänge I1–I8 und Relais R1–R4 anzeigen");
  p("  relais <1-4> an|aus       Relais schalten · relais aus = alle aus");
  p("  baud <rate> [8N1|8E1|8O1|8N2]   Schnittstelle umstellen");
  p("  timeout <ms>              Antwort-Timeout (jetzt " + String(timeoutMs) + " ms)");
  p("  richtung hw|sw            DE/RE per UART-Hardware (Standard) oder per Software");
  p("  roh                       Telegramme hex anzeigen an/aus");
  p("  null                      Zeitnullpunkt setzen");
  p("  ende                      zurück zur Bedien-Simulation (Relais gehen aus)");
}

String erkennen(uint8_t adr) {
  uint16_t w;
  Antwort a;
  if (lesen(adr, 3, 0x07E8, 1, &w, a, 150) == E_OK && w == adr) return "ebyte";
  if (lesen(adr, 3, 0x0101, 1, &w, a, 150) == E_OK && w == adr) return "md04";
  if (lesen(adr, 3, 0x0010, 1, &w, a, 150) == E_OK && w == adr) return "co2";
  return "";
}

String geraeteName(const String &g) {
  if (g == "ebyte") return "Ofenfühler-Messmodul EBYTE MA01";
  if (g == "md04") return "Kabinenfühler XY-MD04";
  if (g == "co2") return "CO2-Fühler SenseCAP";
  return "unbekanntes Gerät (Zähler? Dial?)";
}

void scan(long von, long bis) {
  p("Scan " + String(von) + "–" + String(bis) + " mit " + String(baud) + " " + formatName + " …");
  int gefunden = 0, gestoert = 0;
  for (long adr = von; adr <= bis; adr++) {
    if (abbruch()) return;
    uint16_t w;
    Antwort a;
    Erg e = lesen(adr, 3, 0, 1, &w, a, 150);
    if (e == E_KEINE) e = lesen(adr, 4, 1, 1, &w, a, 150);
    if (e == E_OK || e == E_AUSNAHME) {
      p("  Adresse " + String(adr) + ": " + geraeteName(erkennen(adr)));
      gefunden++;
    } else if (e == E_CRC || e == E_FALSCH) {
      p("  Adresse " + String(adr) + ": " + ergText(a));
      gestoert++;
    }
    if (adr % 25 == 0) Serial.print(".");
  }
  p("\n" + String(gefunden) + " Gerät(e) gefunden" + (gestoert ? ", " + String(gestoert) + " gestörte Antworten" : ""));
}

bool formatSetzen(const String &f) {
  String g = f;
  g.toUpperCase();
  if (g == "8N1") format = SERIAL_8N1;
  else if (g == "8E1") format = SERIAL_8E1;
  else if (g == "8O1") format = SERIAL_8O1;
  else if (g == "8N2") format = SERIAL_8N2;
  else return false;
  formatName = g;
  return true;
}

void probiere(long adr) {
  uint32_t altBaud = baud, altFormat = format;
  String altName = formatName;
  const uint32_t raten[] = {2400, 4800, 9600, 19200};
  const char *formate[] = {"8N1", "8E1", "8O1"};
  for (uint32_t r : raten)
    for (const char *f : formate) {
      if (abbruch()) goto fertig;
      baud = r;
      formatSetzen(f);
      busEinrichten();
      uint16_t w;
      Antwort a;
      Erg e = lesen(adr, 3, 0, 1, &w, a, 200);
      if (e == E_KEINE) e = lesen(adr, 4, 0, 1, &w, a, 200);
      p("  " + String(r) + " " + f + ": " + ergText(a));
    }
fertig:
  baud = altBaud;
  format = altFormat;
  formatName = altName;
  busEinrichten();
  p("Schnittstelle zurück auf " + String(baud) + " " + formatName);
}

void registerAusgeben(uint8_t adr, uint8_t fc, uint16_t reg, uint16_t anz) {
  if (anz < 1 || anz > 120) { p("anz 1–120"); return; }
  uint16_t w[120];
  Antwort a;
  if (lesen(adr, fc, reg, anz, w, a) != E_OK) { p(ergText(a)); return; }
  for (int k = 0; k < anz; k++)
    p("  " + hex4(reg + k) + " (" + String(reg + k) + "): " + hex4(w[k]) + "  " + String(w[k]) + "  " + String((int16_t)w[k]));
  p(ergText(a));
}

void floatAusgeben(uint8_t adr, uint8_t fc, uint16_t reg, uint16_t anz) {
  if (anz < 1 || anz > 30) { p("anz 1–30"); return; }
  uint16_t w[60];
  Antwort a;
  if (lesen(adr, fc, reg, anz * 2, w, a) != E_OK) { p(ergText(a)); return; }
  for (int k = 0; k < anz; k++)
    p("  " + hex4(reg + 2 * k) + ": ABCD " + String(alsFloat(w[2 * k], w[2 * k + 1]), 4) + "   CDAB " + String(alsFloat(w[2 * k + 1], w[2 * k]), 4));
}

void beobachten(long sek) {
  p("Beobachten alle " + String(sek) + " s, Taste = Ende");
  uint32_t naechste = millis();
  while (true) {
    if (abbruch()) return;
    if ((int32_t)(millis() - naechste) < 0) { delay(10); continue; }
    naechste += sek * 1000;
    String s = komma(sekunden()) + " s | " + ebyteKurz() + " | " + md04Kurz() + " | " + co2Kurz() + " | " + zaehlerKurz() + " | " + dialKurz();
    if (awOk) {
      uint16_t e = eingaenge();
      s += " | I1 " + String((e >> EINGANG_PIN[0]) & 1) + " I2 " + String((e >> EINGANG_PIN[1]) & 1);
    }
    p(s);
  }
}

void aufwaermen(long adr) {
  p("Jetzt Feldversorgung (F2) einschalten. Zeit läuft ab sofort, Taste = Ende.");
  t0 = millis();
  bool antwortete = false;
  while (sekunden() < 600) {
    if (abbruch()) return;
    uint16_t w;
    Antwort a;
    if (lesen(adr, 3, 0, 1, &w, a, 200) == E_OK) {
      if (!antwortete) { p("  antwortet nach " + komma(sekunden()) + " s, CO₂ " + String(w)); antwortete = true; }
      if (w > 0) { p("  CO₂ > 0 nach " + komma(sekunden()) + " s: " + String(w) + " ppm"); return; }
    }
    delay(500);
  }
  p("  nach 600 s kein Wert > 0");
}

void antwortzeit(long adr, long relais) {
  if (relais) {
    if (!awOk) { p("IO-Expander fehlt, Relais nicht schaltbar"); return; }
    relaisSetzen(relais, true);
    p("R" + String(relais) + " ein");
  }
  t0 = millis();
  while (sekunden() < 20) {
    if (abbruch()) return;
    uint16_t w;
    Antwort a;
    Erg e = lesen(adr, 3, 0, 1, &w, a, 80);
    if (e == E_KEINE) e = lesen(adr, 4, 0, 1, &w, a, 80);
    if (e == E_OK || e == E_AUSNAHME) {
      p("Adresse " + String(adr) + " antwortet nach " + String(millis() - t0) + " ms (" + ergText(a) + ")");
      return;
    }
  }
  p("Adresse " + String(adr) + ": nach 20 s keine Antwort");
}

void adresseSetzen(String geraet, long alt, long neu) {
  if (neu < 1 || neu > 247) { p("neue Adresse 1–247"); return; }
  if (geraet.isEmpty()) {
    geraet = erkennen(alt);
    if (geraet.isEmpty()) { p("Adresse " + String(alt) + ": Gerät nicht erkannt. Mit Typ: adresse ebyte|md04|co2 <alt> <neu>"); return; }
    p(geraeteName(geraet) + " erkannt");
  }
  Antwort a;
  uint16_t w[2];
  if (geraet == "ebyte") {
    if (schreiben(alt, 0x07E8, neu, a) != E_OK) { p("Schreiben 0x07E8: " + ergText(a)); return; }
    schreiben(alt, 0x07EA, 1, a);  // Neustart, antwortet oft nicht mehr
    p("geschrieben, Neustart ausgelöst …");
    delay(2000);
    p(lesen(neu, 3, 0x07E8, 1, w, a) == E_OK ? "Adresse " + String(neu) + " antwortet, Register 0x07E8 = " + String(w[0])
                                              : "Adresse " + String(neu) + ": " + ergText(a) + " – Versorgung kurz trennen, dann scan");
  } else if (geraet == "md04") {
    if (schreiben(alt, 0x0101, neu, a) != E_OK) { p("Schreiben 0x0101: " + ergText(a)); return; }
    delay(500);
    p(lesen(neu, 4, 0x0001, 1, w, a) == E_OK ? "Adresse " + String(neu) + " antwortet sofort"
                                              : "Adresse " + String(neu) + ": " + ergText(a) + " – Versorgung kurz trennen (F2), dann scan");
  } else if (geraet == "co2") {
    if (schreiben(alt, 0x0010, neu, a) != E_OK) { p("Schreiben 0x0010: " + ergText(a)); return; }
    p("geschrieben. Jetzt Versorgung aus/ein (F2), nach ca. 5 s: scan 1 50");
  } else p("Gerät: ebyte, md04 oder co2");
}

void io() {
  if (!awOk) { p("IO-Expander AW9523 (0x59) nicht gefunden"); return; }
  uint16_t e = eingaenge();
  String s = "Eingänge:";
  for (int k = 0; k < 8; k++) s += " I" + String(k + 1) + "=" + String((e >> EINGANG_PIN[k]) & 1);
  p(s + "   (I1 Kette OK, I2 Tür zu)");
  s = "Relais:  ";
  for (int k = 0; k < 4; k++) s += " R" + String(k + 1) + "=" + ((relaisBits >> k) & 1 ? "an" : "aus");
  p(s);
}

void befehl(const String &eingabe) {
  auto t = zerlegen(eingabe);
  if (t.empty()) return;
  String c = t[0];
  c.toLowerCase();
  if (c == "?" || c == "hilfe") hilfe();
  else if (c == "scan") scan(constrain(zahlArg(t, 1, 1), 1, 247), constrain(zahlArg(t, 2, 247), 1, 247));
  else if (c == "probiere" && t.size() >= 2) probiere(zahlArg(t, 1, 1));
  else if (c == "r" && t.size() >= 3) registerAusgeben(zahlArg(t, 1, 0), 3, zahlArg(t, 2, 0), zahlArg(t, 3, 1));
  else if (c == "i" && t.size() >= 3) registerAusgeben(zahlArg(t, 1, 0), 4, zahlArg(t, 2, 0), zahlArg(t, 3, 1));
  else if (c == "f" && t.size() >= 4) floatAusgeben(zahlArg(t, 1, 0), zahlArg(t, 2, 4) == 3 ? 3 : 4, zahlArg(t, 3, 0), zahlArg(t, 4, 1));
  else if (c == "w" && t.size() >= 4) {
    Antwort a;
    schreiben(zahlArg(t, 1, 0), zahlArg(t, 2, 0), zahlArg(t, 3, 0), a);
    p(ergText(a));
  } else if (c == "geraete" || c == "geräte") geraeteAusfuehrlich();
  else if (c == "beob") beobachten(max(1L, zahlArg(t, 1, 2)));
  else if (c == "aufwaermen") aufwaermen(zahlArg(t, 1, 3));
  else if (c == "antwortzeit" && t.size() >= 2) antwortzeit(zahlArg(t, 1, 4), constrain(zahlArg(t, 2, 0), 0, 4));
  else if (c == "adresse" && t.size() == 3) adresseSetzen("", zahlArg(t, 1, 0), zahlArg(t, 2, 0));
  else if (c == "adresse" && t.size() >= 4) {
    String g = t[1];
    g.toLowerCase();
    adresseSetzen(g, zahlArg(t, 2, 0), zahlArg(t, 3, 0));
  } else if (c == "io") io();
  else if (c == "relais" && t.size() >= 2) {
    if (!awOk) p("IO-Expander fehlt");
    else if (t[1] == "aus") { relaisAlleAus(); p("alle Relais aus"); }
    else if (t.size() >= 3) {
      long n = zahlArg(t, 1, 0);
      if (n < 1 || n > 4) p("Relais 1–4");
      else { relaisSetzen(n, t[2] == "an"); io(); }
    } else p("relais <1-4> an|aus · relais aus");
  } else if (c == "baud" && t.size() >= 2) {
    baud = zahlArg(t, 1, 9600);
    if (t.size() >= 3 && !formatSetzen(t[2])) p("Format unbekannt, bleibt " + formatName);
    busEinrichten();
    p("Schnittstelle " + String(baud) + " " + formatName);
  } else if (c == "timeout" && t.size() >= 2) { timeoutMs = constrain(zahlArg(t, 1, 300), 20, 5000); p("Timeout " + String(timeoutMs) + " ms"); }
  else if (c == "richtung" && t.size() >= 2) {
    swRichtung = t[1] == "sw";
    busEinrichten();
    p(swRichtung ? "Richtung per Software (GPIO46)" : "Richtung per UART-Hardware (RTS = GPIO46)");
  } else if (c == "roh") { roh = !roh; p(roh ? "Telegramme an" : "Telegramme aus"); }
  else if (c == "null") { t0 = millis(); p("Zeitnullpunkt gesetzt"); }
  else if (c == "ende") {
    relaisAlleAus();
    aktiv = false;
    p("Busprüfung beendet, Relais aus. Zurück in der Bedien-Simulation ('?' = Hilfe, 'x' = Busprüfung).");
    return;
  } else p("unbekannt oder Argumente fehlen – 'hilfe'");
}

}  // namespace

void busPruefungStart() {
  if (!eingerichtet) {
    busEinrichten();
    awOk = awEinrichten();
    eingerichtet = true;
  }
  aktiv = true;
  t0 = millis();
  zeile = "";
  hilfe();
  p(awOk ? "IO-Expander AW9523 ok, alle Relais aus." : "IO-Expander AW9523 (0x59) nicht gefunden: io/relais gehen nicht.");
  Serial.print("bus> ");
}

bool busPruefungAktiv() { return aktiv; }

void busPruefungSchritt() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r' || ch == '\n') {
      if (!zeile.length()) continue;
      Serial.println();
      String z = zeile;
      zeile = "";
      befehl(z);
      if (aktiv) Serial.print("bus> ");
    } else if (ch == 8 || ch == 127) {
      if (zeile.length()) zeile.remove(zeile.length() - 1);
    } else {
      zeile += ch;
      Serial.print(ch);
    }
  }
}
