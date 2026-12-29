// Modus „Busprüfung“ für den Tischaufbau: Modbus-RTU-Master über die serielle Konsole,
// dazu Eingänge I1–I8 lesen und Relais R1–R4 schalten. Siehe docs/pruefstand/.
#pragma once

/** Startet den Modus (RS485 und IO-Expander werden beim ersten Aufruf eingerichtet). */
void busPruefungStart();

/** true, solange der Modus aktiv ist; dann gehört die Konsole der Busprüfung. */
bool busPruefungAktiv();

/** Liest Konsolenzeilen und führt Befehle aus; in loop() aufrufen, solange aktiv. */
void busPruefungSchritt();
