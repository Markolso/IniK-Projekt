#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);

const int TASTER_SCHWARZ = 5;
const int TASTER_ROT     = 4;

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
sensors_event_t f;                        //feuchtigkeit
sensors_event_t t;                        //temperatur

float temperatur = 0;                     //Messwerte
float feuchte = 0;
float druck = 0;
bool wahrnungFeuchte;

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;  //messesn all 2s

int menuIndex   = 0;                      //Seiten wechsel
int letzterIndex = -1;


void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);
  
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);


  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();
  bmp.begin(0x77);

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x76)) Serial.println("BMP280 meldet sich nicht (0x76)");

  // ---------- ins WLAN ----------
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", seiteWeiter);   // Adresse "/weiter" -> naechste Seite
  server.on("/start", seiteStart);     // Adresse "/start"  -> zurueck zu Seite 0
  server.begin();

  messen();
  zeigeAufDisplay(menuIndex);
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay(menuIndex);
  }
  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 3;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeWerte(menuIndex);
    zeigeAufDisplay(menuIndex);
    letzterIndex = menuIndex;
  }
}

void messen() {
  aht.getEvent(&f, &t);
  temperatur = bmp.readTemperature();
  feuchte = f.relative_humidity;
  druck = (bmp.readPressure() / 100);
}

void zeigeWerte(int i){
  switch (i) {
    case 0:
      Serial.print("Seite Temperatur: ");
      Serial.print(temperatur);
      Serial.println(" C");
      break;
    case 1:
      Serial.print("Seite Druck: ");
      Serial.print(druck);
      Serial.println(" hPa");
      break;
    case 2:
      Serial.print("Seite Feuchtigkeit: ");
      Serial.print(feuchte);
      Serial.println("%");
      break;
  }
}

void seiteWeiter() {
  menuIndex = (menuIndex + 1) % 3;           // genau wie der schwarze Taster
  server.sendHeader("Location", "/");        // Browser zurueck auf die Startseite schicken
  server.send(303);
}

void seiteStart() {
  menuIndex = 0;                             // genau wie der rote Taster
  server.sendHeader("Location", "/");
  server.send(303);
}

void zeigeAufDisplay(int i){
  switch (i) {
    case 0:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( temperatur );
      display.print(" C");
      break;
    case 1:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( druck );
      display.print(" hPa");
      break;
    case 2:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( feuchte );
      display.print("%");
      break;
  }
  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='10'>";                            // alle 10 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String( temperatur, 1) + " &deg;C</p>";
  seite += "<p>Druck: " + String( druck, 1) + " hPa</p>";
  seite += "<p>Feuchtigkeit: " + String( feuchte, 1) + " %</p>";
  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a></p>";    //buttons
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}