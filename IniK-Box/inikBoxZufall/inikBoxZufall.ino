/*
  IniK-Box - Zufall auf dem C3 Mini
  Informatik im Kontext, WiSe 26/27 - Uebungszettel 07, Zusatzaufgabe

  Der Sketch gibt drei Bloecke mit je fuenf Zahlen zwischen 0 und 99 aus.
  Danach passiert nichts mehr. Fuer einen neuen Durchlauf drueckst du die
  Reset-Taste (RST) am C3 Mini.

  Serieller Monitor: 115200 Baud.
  Das WLAN wird nur eingeschaltet, es muss sich mit keinem Netz verbinden.
*/

#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(2000);   // Zeit, damit sich der serielle Monitor verbindet

  Serial.println("--- neuer Durchlauf ---");

  // Block A: rand() mit festem Startwert
  Serial.print("A  rand(), Startwert 42:      ");
  srand(42);
  for (int i = 0; i < 5; i++) {
    Serial.print(rand() % 100);
    Serial.print(" ");
  }
  Serial.println();

  // Block B: Zufallsgenerator des Chips, WLAN aus
  Serial.print("B  esp_random(), WLAN aus:    ");
  for (int i = 0; i < 5; i++) {
    Serial.print(esp_random() % 100);
    Serial.print(" ");
  }
  Serial.println();

  // WLAN einschalten, ohne sich zu verbinden
  WiFi.mode(WIFI_STA);
  delay(100);

  // Block C: Zufallsgenerator des Chips, WLAN an
  Serial.print("C  esp_random(), WLAN an:     ");
  for (int i = 0; i < 5; i++) {
    Serial.print(esp_random() % 100);
    Serial.print(" ");
  }
  Serial.println();
}

void loop() {
}
