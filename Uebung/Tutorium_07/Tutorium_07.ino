#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"
WebServer server(80);

void hallo() {
  Serial.println("Jemand hat /hallo aufgerufen");
  server.send(200, "text/plain", "Hallo von der IniK-Box");
}

void setup() {
  Serial.begin(115200);
  WiFi.begin("die Antwort auf alles", "zweiundvierzig");
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println(WiFi.localIP());
  server.on("/hallo", hallo);
  server.begin();

    if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }
}
void loop() { server.handleClient(); }
