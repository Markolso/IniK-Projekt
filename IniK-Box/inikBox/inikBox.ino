#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);

const int TASTER_SCHWARZ = 5;             //taster
const int TASTER_ROT     = 4;

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
sensors_event_t f;                        //feuchtigkeit
sensors_event_t t;                        //temperatur

float temperatur = 0;                     //Messwerte
float feuchte = 0;
float druck = 0;

unsigned long letzteMessung = 0;          //Messung alle 2s
const unsigned long MESS_ABSTAND = 2000; 

int menuIndex   = 0;                      //Seiten wechsel
int letzterIndex = -1;
int seitenZahl = 4;                       //Anzahl der Seiten

String nachricht = "IniK-Box";                    //Nachricht speichern

void setup() {
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  Serial.begin(115200);
  Wire.begin(8, 10);

  aht.begin();
  bmp.begin(0x77);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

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
  server.on("/", sendeSeite);          // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", seiteWeiter);   // Adresse "/weiter" -> naechste Seite
  server.on("/start", seiteStart);     // Adresse "/start"  -> zurueck zu Seite 0
  server.on("/nachricht", HTTP_POST, nimmNachricht);       // Adresse "/nachricht"   -> Nachicht senden
  server.on("/ueber", sendeUeber);     // Adresse "/ueber" -> Steckbrief
  server.begin();

  messen();
  zeigeAufDisplay(menuIndex);
  //serialPrint(menuIndex);
}

void loop() {
  server.handleClient();

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay(menuIndex);
    //serialPrint(menuIndex);
  }
  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % seitenZahl;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeAufDisplay(menuIndex);
    //serialPrint(menuIndex);
    letzterIndex = menuIndex;
  }
}

void messen(){
  aht.getEvent(&f, &t);
  temperatur = bmp.readTemperature();
  druck = (bmp.readPressure() / 100);
  feuchte = f.relative_humidity;
}

/* Menu funktioniert nur bei aktiver Arduino IDE
void serialPrint(int i){
  switch (i){
    case 0:
      if (nachricht.length() > 10) {
        const int length = 10; 
        for (int i = 0; i + length <= nachricht.length(); i += length) {
          Serial.println(nachricht.substring(i, i + length));
        	}
    // Rest ausgeben, falls nicht glatt teilbar
        int rest = nachricht.length() % length;
        if (rest != 0) {
          Serial.println(nachricht.substring(nachricht.length() - rest));
      }
      } else {
        Serial.println(nachricht);
      }
      break;
    case 1:
      Serial.print("Temperatur: ");
      Serial.print(temperatur);
      Serial.println(" C; ");
      break;
    case 2:
      Serial.print("Luftdruck: ");
      Serial.print(druck);
      Serial.println(" hPa; ");
      break;
    case 3:
      Serial.print("realtive Luftfeuchtigkeit: ");
      Serial.print( feuchte );
      Serial.println("%");
      break;
  }
}
*/

void zeigeAufDisplay(int i) {
  switch (i) {
    case 0:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
    //10 Zeiche/line maximum auf dem Display
      if (nachricht.length() > 10) {
        const int length = 10;        
        int cursorY = 10;                                    // erste Zeile 
        for (int i = 0; i + length <= nachricht.length(); i += length) {
          display.setCursor(0, cursorY);
          display.print(nachricht.substring(i, i + length));
          cursorY += 10;                                     // nächste Zeile
        	}
    // Rest ausgeben, falls nicht glatt teilbar
        int rest = nachricht.length() % length;
        if (rest != 0) {
          display.setCursor(0, cursorY);
          display.print(nachricht.substring(nachricht.length() - rest));
      }
      } else {
        display.setCursor(0, 10);
        display.print(nachricht);
      }
      break;
    case 1:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( temperatur );
      display.print(" C");
      break;
    case 2:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( druck );
      display.print(" hPa");
      break;
    case 3:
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
  //seite += "<meta http-equiv='refresh' content='10'>";                            // alle 10 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p><a href='/ueber'>Steckbrief</a>";    //Steckbrief button
  seite += "<p>Temperatur: " + String( temperatur, 1) + " &deg;C</p>";
  seite += "<p>Druck: " + String( druck, 1) + " hPa</p>";
  seite += "<p>Feuchtigkeit: " + String( feuchte, 1) + " %</p>";
  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a></p>";    //weiter/Start button
  seite += "<form action='/nachricht' method='post'><input name='text'maxlength='40'><button>Senden</button></form>"; //40 Zeichen Nachricht
  seite += "<p>Nachricht: " + nachricht + "</p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void seiteWeiter() {
  menuIndex = (menuIndex + 1) % seitenZahl;           // genau wie der schwarze Taster
  server.sendHeader("Location", "/");        // Browser zurueck auf die Startseite schicken
  server.send(303);
}

void seiteStart() {
  menuIndex = 0;                             // genau wie der rote Taster
  server.sendHeader("Location", "/");
  server.send(303);
}

void nimmNachricht() {
  if (server.arg("text") != ""){
    nachricht = server.arg("text");
    menuIndex = 0;
    //serialPrint(menuIndex);
    server.sendHeader("Location", "/");
    server.send(303);
  } else {
    nachricht = "IniK-Box";
    menuIndex = 0;
    //Serial.println(menuIndex);
    server.sendHeader("Location", "/");
    server.send(303);
  }
} 

void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";

  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";

  //CSS Style
  seite += R"(
  <style>
     body {
      background-color: #ffffff;
      color: #ecf0f1;
      font-family: Arial, sans-serif;
    }

    h1 {
      color: #2ecc71;
      text-align: center;
    }

    h2 {
      color: #1abc9c;
      border-bottom: 2px solid #1abc9c;
      padding-bottom: 5px;
    }

    p, li {
      font-size: 16px;
      line-height: 1.6;
    }

    .container {
      max-width: 700px;
      margin: auto;
      background: #ffae00;
      background: linear-gradient(180deg, #ffae00 0%, #fede9a 100%);
      padding: 20px;
      border: 5px solid #9900ff;
      border-radius: 25px;
    }

    img {
      width: 100%;
      max-width: 400px;
      display: block;
      margin: 20px auto;
      border-radius: 10px;
      border: 2px solid #2ecc71;
    }

    a {
      display: inline-block;
      background-color: #ffffff;
      text-decoration: none;
      padding: 12px 20px;
      border-radius: 8px;
      margin-top: 15px;
    }

    a:hover {
      background-color: #2ecc71;
    }
  </style>
  )";

  seite += "<h1>Über diese Box</h1>";
  seite += "<img src='/Box_small.jpg' alt='Foto meiner IniK-Box'>"
  seite += "<h2>Steckbrief</h2>";             // Steckbrief der Box
  seite += R"(
  <p>
    Meine IniK-Box soll helfen regelmäßig und vernünftig zu Lüften. <br>
    Da das aber eine Funktion ist, die fast alle modereneren Wetterstationen auf dem Markt auch schon können hilft diese Box noch dabei das Nerd Herz höher schlagen zu lassen. <br>
    Es ist möglich das die IniK-Box für mich würfeln kann.
  </p>
  )";
  seite += "<h2>Ziele</h2>";                  //Auflistung der Ziele
  seite += R"(
  <ul>
    <li>Messwerte auf dem Display zeigen</li>
    <li>Wahrnhinweis geben, wenn Grenzwerte überschritten werden</li>
    <li>die IniK-Box für mich würfel lassen</li>
    <li>...<br>Die Liste ist vermutlich noch nicht vollständig und kann erweitert werden</li>
  </ul>
  )";
  seite += "<p><a href='/'>Startseite</a>";    //Startseite button
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}