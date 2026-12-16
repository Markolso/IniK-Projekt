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

  //WIFI der Box selber
  WiFi.mode(WIFI_AP);
  WiFi.softAP(BOX_WIFI, BOX_WIFI_PASSWORT);

  /*WIFI über normales WLAN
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
  */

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
        display.setCursor(0, 25);
        display.print(nachricht);
      }
      break;
    case 1:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( "Temperatur" );
      display.setCursor(0, 25);
      display.print( temperatur );
      display.print(" C");
      break;
    case 2:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( "Luftdruck" );
      display.setCursor(0, 25);
      display.print( druck );
      display.setCursor(46, 25);
      display.print("hPa");
      break;
    case 3:
      display.clearBuffer();
      display.setFont(u8g2_font_6x10_tf);
      display.setCursor(0, 10);
      display.print( "Feuchtig-" );
      display.setCursor(40, 20);
      display.print( "keit" );
      display.setCursor(0, 25);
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
      background: #282828;
      background: linear-gradient(180deg, #282828 0%, #555555 100%);
      color: #000000;
      font-family: Arial, sans-serif;
    }

    h1 {
      color: #9900ff;
      text-align: center;
    }

    h2 {
      color: #c800ff;
      border-bottom: 2px solid #c800ff;
      padding-bottom: 5px;
    }

    p, li {
      font-size: 16px;
      line-height: 1.6;
    }

    .container {
      max-width: 700px;
      margin: auto;
      background: #00c8ff;
      background: linear-gradient(180deg, #00c8ff 0%, #00ffff 100%);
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
      border: 2px solid #9900ff;
    }

    a {
      display: inline-block;
      background: #ffffff;
      text-decoration: none;
      padding: 12px 20px;
      border-radius: 8px;
      margin-top: 15px;
    }

    a:hover {
      background: #ff8200;
    }
  </style>
  )";
  seite += "</head><body>";
  seite += "<div class='container'>";
  seite += "<h1>Über diese Box</h1>";
  seite += R"(                          
  <img src="data:image/jpeg;base64,/9j/2wBDAAYEBQYFBAYGBQYHBwYIChAKCgkJChQODwwQFxQYGBcUFhYaHSUfGhsjHBYWICwgIyYnKSopGR8tMC0oMCUoKSj/2wBDAQcHBwoIChMKChMoGhYaKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCgoKCj/wAARCAEAAQADASIAAhEBAxEB/8QAHAAAAQQDAQAAAAAAAAAAAAAAAwIEBQYAAQcI/8QATxAAAQMCAwQGBAkIBgkFAAAAAQACAwQRBRIhBjFBUQcTImFxkTJSgaEUFSNigpKxwdEWFyRCQ1Ny0ggzNKLh8TVERVRVc5Oy8CZjZIPC/8QAGgEBAQADAQEAAAAAAAAAAAAAAAECAwQFBv/EAC0RAAICAQMDAgYCAgMAAAAAAAABAhEDBBIhFDFRUpETIjJBYXEFMyOBJEJ
  i/9oADAMBAAIRAxEAPwC2taE5jYCE2a5OYTdbCBGxhFbGFgCI0Kg2yMI7IxdJYEZqANEwKjdLDLbQUT7aPpxf2K+R8FTOlpv6Vg0o4xlvkVCM5VtA3JIxzdHg3B70GocJYYquMWzaPHIqS2hiOaI8CVDUkgilkppP6qXd3FYMG435Zfmu1R3OTHUFzOLTonDXZmgqA29yiqg/KBSDyo2q9MIUUXaILzolE6ITyhATygPKK9BcsggTihuRHJDkKIKG5FIQ3BADckHUhEISQCXBQAJj2kAo8jSXFJEDzwKFBt3ol9FjYnX3Igge4aBUg1JuUprS7cE4bRPtcpfUSMbvyhUABER6RstPAG43WSb/AEiUmygPVoKdU+9NRrqNyc0+8LID9oRGhJZuRGhUC2BGAQ2BFCEHEXBVPpWZmoMIk9WRzVa49wVd6TWB+ztG8/qVA96jBzLH470sTragqq4hHrcXvvBV2xWPPhx7tVU6tt9Co
  wR7ZMzmvIsdxTiMi5A3JpJGbkNSo8zQL71jQHD0wqxrcI8jnc02kvY6pQAGThZCe9EcO9DLb8VSAnOQ3FHMfeklg5oUaklJN06LBzWsgQo3ynks6u6eBg5reQKAZdQCiRU7S43ITkMalxtblcUA1jpIgbl4TgQQFtswRWwsI3pQjY3isbKNo6OAE2cPJE6iFjSMycMLRxCHM9tt480KAJhaOzZNJ7SC19E4fI0HcgulHIIUafBo770oU0Z4oxmbyWuuB4IQ9G4fLnZkce0FJQCxUMQYpWvbu4qapyHNa4LYYkhFuCKAhw7gjALIgtgS1jQtncgDR7gofb9mfZKQ2vkmY73peKY9QYS21VMOstfq26utz7lS9pekXDqnCpaJzGtjksS7MSRY+Flux6XLlVxXBCOrWZqRwI4Kn4i3I9Sku1+FFoDpjltr2d/vUVV47gE5+Umm+jZbehyfdr3KNIWh04uFuraA8gBHhxXZ0PzNkqL
  jdchEkxXZ17tXVB+kE6Gfle5CGkCbS7ipx1fs6d/wg/SCFJX7N21ZUfXToZepe4IA3SSpk1+zfCKe/Dtf4obsQ2ev2YJvrp0UvUvcERZJKl34js+N1PKfpFIdieA20pZSf4inRP1L3BErBvUm7EsD1tSyfWKH8ZYNmFqaT6xU6N+te5RpZasnxxLCLf2Z/wBYobsSwu5tTvt4lTo//a9yjYDRb3QE8yjHEsM/cO8yhzYlh3Ui0JAPeVOkfqXuBEZCU6xTKTFaEehGQfFIGJQPdZh96wekf2kvcyJENFkGVgzALUdS0jVN5q+n603fay0SxSg6kgG6k8UN8aT8Z040z3QpMRpydH+5YUxZj2WK0AguxCA8T5JBr4BxPklEPTjm52EJ5hT7tyHeE2YNEujd1dT4rMxJ+HcjhBiR2qgI1Re1eLtwPAqmucA57BaNp4uOgUq1c56bZ3MwOiha6zXzEnvs3/FbcUd81FkKDgdDi+2+M
  Pjge43dmmmdqBf7117Buh3CIoGmvZ8Jl4mQn7EfoCwmOj2LhrLDrap7pCba7yB7gF0mvqYaCikqqqURwxi7iVr1WqnOTinSRuhBLkpsXRjs41oaMLpXEfMulP6NNnwf9F0f/SCkPy4pZ6hseDUElbGNH1Ek7IGX5NDgSfJJxLbb4vfE2vwyamDtS98jHMy82uG892i4nKXk27WlbQxb0d4A3dh1IPCEJR2BwJu6hpf+iFbI5mzxMkifmY8BzSLWIK2HHh9qbmQqX5DYG3dRU+v/ALQSXbFYJvFHB49W1W1wPFqE4XuC0KOT8iiqu2Kwa9xRwAf8sfgkO2OwgC4pIf8AphWkjusUNwHEWHgsdzKVj8kMJsf0WEfQCG7ZPCwHfosVxwDArK8WvvCA55OgvqFNzKVwbK4WN9PGdeEYSTsrhtyRTx5f4ArERoe1Y951QzvGtgsbZSvu2Ywyw/R2H6ASPyXww3/R2G3zArA/jY6DfZC
  eSbkEgXS2UgRsthltKeM//UEVuxuHusDSxEf8sKehAeATnbbdZNekPaSDZSJlLT2q8ULOsdCwWbEzm9xOiJSl2DaXcgqrYzCg/K6jp91/6sKOrej7AauMh9FAb8erA+xUTEekzFocSfUVVTFE0axwsDXRv5h2l/aCuo7KbR0W1GGCsoXMD22E0OYF0bvZvHI/4o4zjyFJS4OM7f7BO2bgFbh5e+hJDXtOvV33EHlfRUPDdmcT2gqp24TTunfEAZAOF932L1DthTR1mzuIwOAcHU7wBv1sbLgGxeMS4Hi0s8cr4hNDlJabX1BC9TSTllwzUudvJoyxSZGu6NdqR/suX3Ibujjagb8KmXTfy/nB/tk1v4gtHpBqB/rkv1gtO80nMD0d7Tj/AGVP5JB6Pdpv+E1HkuonpDqB/rcvmEk9IlR/vcv1gm8pfo9yRfLUApTTZqaukvVMaOLlmQtsB0HgnATWn9FvgnbVQLaubdNzL4Zhz
  zubK8e4LpQXPempl9n6N3Kot5tP4Lfp/wCxERfOhqQHo6wbTQRkf3ioDphxaolqThzHBtLTxMlc25Bkc4uF9OAA96lOhB+fo5w30dDIP77ky6Y8O/QqfFMt2Q/JTZfUO4+w/avPyfU1+zsxNRlGUuxyCWols0B7gBoNdyW/FJ+oZDPK90Nw2xN7ck3xGWCkLeslaGuF2k8QoWsxSmMkLI3GTtguIGjQPtPguTHikp9j6XXazBPTtJpt9j0b0R403EMEloJSPhNC7IQTrkOrVeHW3Zre1cN6EHVUmM11UARFLo6/HkPYu2uLjwbot8nT4PmELc020KA8cXLbpNdQ1DkcTrdvmsGy0Y4i5sQgl2pOh9qySQ69q48UB7yBfKSO4rGy0Lc6+nNDzNB36+KH1hs45QPahySjeQCfFSy0blcG3Op13JGY29m4pJlDrXFh/EhdabkhrfG6ligrjfhfvQ3tJt2ANeaE6V51BbbiAltkeLX
  19iNlob7VYi3BdmpqoAMeLZTfjdcexTa+mpcIMtXSsq8QqAX9ZM64Mju0XkcTuAvuV36WGy4lgUUOrY2SB2m643X7lwLHZJI6ZscsQ66MjQm504juIK34kmjXNtEBtDi9TjNd19SQA0ZWMb6LR3farN0N11ZSbd4eyklc2OYlkzeDmWJII9l/Gypb8r3Et7F/1TwXSehDDxLtBJV2uIW5cxGlzy9i35GtrNUE9x3fayTqtncTl3FtNIb/AESvMNYLCG2nYC9JbezGPY3Fybf2V4Fu8WXmrEHEuY31QF0fx/GDKzZmBfTWfTQgFlloo5whHz0m3z0ktWiEoHpgnSya0besxIcmoszxHESTqiYHES4yu3lbAWSDgnrNyZQHcn8eoVIKAVF6Zo77Jxu9Wob9jlfWhUvpiZfYqY+rNGffb71twP8AyR/YRLdAkxd0d0jdOxNM3++VfcTpoa6hmpqhrXxyNIIcLhcy6Bq6Gk6PJJamR
  kcMVXKC9xsBqD96tFXtEK8mOnqoqGm/fSWMjv4GcPE+S83UzUckl+TshByRxPbrZZ+GVboWRMkjuerYxxzgeCpFBSRzV0UIY5kr3Bo6w7r8l6MrzhsFJMaGkq6mRzSX1DonOLu8udZU7DsLwuWGF1XQSOlYLOcIi4D2i61R1D7M2PGu5etgcMiwuiiihA0A4b+9XazSOa5pQV0WGFpo6yOWJv7Cd2Vw/hJ+9XbBcZpsUj+Qk+UA7UZ9IIsifBhKDXJJlrdBl9qE5rSO1YjdqUaxI3ad4QZ5I2Cz3NbfTUrJmAAtbbs2t3IT2XaBuKLnhy6Pba3BybSVUDHWfMwd+ZYsyNWFjpZAc3Qg3se9ENTTEE9fH9dBNdTN3VEdj85QprqhexBACGWAXFgQUh1fSgkmqhsPnhEhmZOwuhkbIL72uBUAJzGixOg5apNiXaOcAOCcPsTYG3eSoLGsZiw+QQ5utncLhjPtJ4BYye0yirHmIRR
  TwOjnc3K4a8LLg/SLgLWukloojUQxn049zO6+4juXVo521rg+sFTUjhBTQvMf0nW7X2JntXNUVFBHAMLkijuA3PlYLDXQXvwWpZpJ2jb8NPhnnB1AYJcs8D2POtnhds6KcPFJhjZctnSHMdEOvooq1jTVYTNk3hzWhw8wU6wuqkwqwi6x0I06uWNzXDwJ0K2z1G5GKw0WHpIl/wDQ2KHd8mG+bgPvXnat/riu49IleKrYGrfG42c+NhB0IOcaELhlUflj4r2NC/8Ai5H+jlz8MGFtaC2tdGg1ZaISlopRD0S50VW4BrwLcFNUTGxsABCr8NA6CTsm4UpAyXvQpPQvF1IQvbbeq9D1g3p2x7+ZVBOh45qo9LID9hK/m10Z/vhTDZXAbyq70ivdJsbiTTuytPk4LZi+tfshDdEmafYB0bWh3V4qSARfXICF2nCpoqiiiniijYXt7WVoGvELjHQgQdj6ocWYuwn2taunurIsCrK6K
  oOWlc34RF3ni0e1edqvlzyO2HMEhWPufiVXHhUJ7LvlKgj9VgOg9p+9R2JQHCcRZVMYRSSWjlAGjeTlNbO0jmUslXVgNras9ZJ80fqt9gRRTRS0U1NLmcwlzTnNyQTzK5e/LM7rgyGmjkYC6JrgeLgDcKFw2QS7VP6mOOOKNrom5AG3ItmOnebexbZiTsKoaukqCXTU7fkL/tAdG+/RFw2j+A12GROt1hhkc88S42JVvc0KpMsVzz8iuRf0h5JmbPUZic5hNQLlrrcDyXXPZouT/wBII32dpBY6VH/5K6sauaNEnSZ55bU172vLJ6lzWC7iHOIaO9CLq6YZs9Q8c7uKfYRismFvmfFFHIZA0ESXI0eHbr82hPH7WVfUPjFPTDOwse4NN3XtfjzF/aV6CUTkcpfYgXNq2wNmImELjYPscpPK6bOfLxe7zVmpNsa2moxTfB6SRucyFzo7XJAG4EDhy11vvKhcWxGTEqkTSxxRkNy
  2jFhvJ89VGo1wE5fcj80gIu46r0L0BtdFs1VZ2ud+ku14bgvPbdXDxXpLoUyDZ2pGgPwp9vILn1C+Q34nydBdI0N9C4Kq1ZK6m2k+EgfJ9iJw7iDb3q1vcLG4ACrdZTCrnxVhOpawNtwNrrzMqdHZjasl56sRxFztGgesoWgcKuSStnYCHNLYYydzeft/BRza44lFBSm4awD4Sbbrfq+37E8rS2aRwihDQ1hDXZLZtN11plOzao0NaT9DrpKVw+Sf8pEb3HeE9q5xBTySENNhoOJPAJnVta+l6yARwzRv6yJtwLW4EDmj01SMVqIAHB0UQ62QfO3Afb5KRl9itfcpPSO58exDmSOJfJVMDrjW97/cuNTayHxXYelt9tmqbX066/ducuW0OGyVkbpGtJGYjcvodEq0cv2cGofzEcAlAKaGBzeqUr4jm9UqHNZCWWi1TnxJL6pWHBJfVKA7pA9zqgttcKZiis0aI0FJFCOw3XmUa
  yhQbI0ZsaIxiM2NABEfcFBbeQh2x+K6boCfLVWhsaids4A/ZHGB/wDElPk0lZw4kgc+6FHvGymN5I3yGOtikysGu4X+xdQmoqjH4W1c74gyPWGnaQ4g/Odz03Dcuff0bX/JY5HvGeN3ud+C6/U4WxzzNRyGlqDvczc7+IbiuLW4280mdmOdKiOwzD8MrqfP1c7ZGnK9hqZLtcPpJ27BMOb+rKOf6RJ/MoTEZ6vCqoVktO5kgcGyOi1jmbz7iO9axzHWVgioqAyPM4BkdG27mt9UfOPuXHaS5XJspt8MQ3CKTFsRfJRt6unp9BUuc6QukHAZidAnlDPUz4/Cyfq5DAx7XTRG7STbeOB03JxQ4VUzUkcMw+B0TAA2niPbcPnO4eA81MwU8NLCIqeJscbdwaLKxg+5JT+xtwsDx71yfp/Bbs5ScR8IH/aV1p40018FyXp+YRs7TuBcSZxZp4dly6cf1o0S+lnnB+8oTlPbP4nhuHt
  qPjPCm4g55aWZpMuWwcCN3G4PsT+DaDZ+Gpq5HbNtkbLJmYx0wtG2zhYdnvB8R4W9Cl5OS34KcUk6K4Um0WC08s8r9nIpTLUGTK+QFrYyW9gDLpYA2Pf7EOh2jwWla8ybNw1EjpXSXklFmglhygZdwyut3O8bqXkW/BUotZWjvC9LdCgvspI6wN6mQ67+C82QuzVbSBYF4Nhw1XpboVZfY5riPSmeb+1c2o+g6MXcvkhPzRzVWrTM3FZojIymjnLbTSG4NhuA5q0vBAGrSeV01np454nsmjY9jtCx2t15047kdUHRWqigosPljdND8JpJT2pH+k1x4ki2hUgMHwstuKGAtOtzc/emtbhU1LHJ8DeJoCNaaV3D5p+4qKpMY+AwyU1SyRpYLRh7Td3ze8rR9L5Ru5a4Y+xWgwuMMjgw+ndUSHLGwN3nn4JtNRuwmJjqSpYyd3pxEHLKe4DUFboIKqeQzH5CSQWdNIDdrfVY37zZT
  VHBS0hLo88kpHamk1cfA8PAIo7mVvajlXS71keB4SyobkmdM5zm8uyfxTrozwYVWykM5jvnkeb+DrfcmvTnUtllwqNubTrCb+AVy6KI5WbBYYGNGUiR1+d5HL38C26Rfs8/M7kbOz4H7IeSQcBA/Ze5W14nvo0Afahv+EE6MAb9qws00VQ4EP3Y8kk4GP3Y8laX/CCb5AG/ahuE5N8gDftSyEllSg1OPg0g/Zv+qs6iX92/6pVKJjCMB4pTIJP3b/JFEEnGN3kgEMBTDaVnWbOYoz1qWUf3CpYQyeo7yTbFaeSTC6xmR3aheN3zSqu4OV/0cpQytxuN3FkTh5vXdi9lhlsF5+/o9Otj2KsJIvA0+Tj+K74Nf1vetWs/ukdEOwR5a9pa/K5pFiE2paakpC808EcbjqS0b0YjxKS5jeLWjxXI0Zm3SAOGtvApBmbmIN787pOVhNrNsEktY06ZbqcgWZRbeuU9P0jn7N0ojLmuNSA
  D9ErqUl3MABHkqT0k7MVW0eFwU1GYmyMmEhznQ6HRWLqSZGrR5bOZrSS25B1JCEZObQT4ldgl6JMUkPbMGltQ4fggP6HsQc65cwX3WeB9y61ngafhSOR9Z80JBeDe7feV1sdDeIAm8kduB6wfgtfmcxAF3ysYtzeDf3J8eHkfCkckhaXTNDLg3XpDof6z8iqchz7OleT9ZUiDomxWJ5ex1MbHc9w/BdO2JwWowLZ+GiqMrntc5xyajUk9y05skZxpG3HBxdsnZHA77gDmUISC9g7Q8jqlluU3J9haT96G8sFru8m2XLRusDK5rRaxPfZN3iJzg7qszh6JLb2R53xG4BvbchBrgbneOF7KOJUzHPuQC0AjfdK1y3uDfkVlyR2gQD7VhJY02LrfwqpEs4z0zPvitAzlE91r8yPwXQ+jqSOHYzCWE1H9SD2d2pJ+9cz6YpS7aGFrv1aYe9xXQ9koKluzeFtZG/KKaO2nzQvZiq00V
  +Tkyv5i5MqIHbxU+aU6SnP6tV5qGZBWfunozaeu/dvWkwJB0lP+7qvrITpYP3VV9YIApK5w/qnpDqKu/dPQh0fMea3mPNDDbOJubnvSlSi8x5rec8ykLYQCw93MpE5c+F7bntNIW1ioPO/QE8xbXVzLXzUzrjwe38V6BBB3AeC8+dDN4ukWqjA/YzN8ntXoIHXdqsNav8rN0HwKLQB6CSQCBwHJKGm9De5w1DgbcL3XIzIxxb63vSXHQlr9eSSXutx+qhufYHdrzChRbpNNNPFIc+43hIzakk7wkSSC+h137rrEGOBLbt1QySBbW62SDqHCySTnvYke9KKaubnXVALnAm6W51wQCPJCJI9Ij3qFMu4aWFikOAsC4gW3JBc3W50PcUlhY4aHThooUTIe0O1r3hNg4gEOF/EJ05jTqxna/hH4IDrjsuJ07goUA03cCSPqpRk19IeG5KLtBZ+X2JNha7XaIDQufRsNf/OK1rcggX8
  Fhe7RodmutPzNabjQ8rBAcH6XZA7ayUD9SFg+0rt+zzTDg1DHqMkDG+TQuC9JrhNtjWtYbi8bBr80L0BRtyQRtG4NAXsvjBBHJPuSDHHmUZrjzTdiM1aDEcsceZSiTzKExFsgLBZbsuafnOkHpYLOPafwWfnSA9LCZh9JZ7WS0dMAWWXMvzrRD0sMlH0lv868H/DpPrhNrFo6asK5n+daD/h0n1wsd0qwAf6Ok+um1i0UHo5Bh6XKuMA3ElSy30v8F6BDtP8ANec9g6v4X0smpY0xipqJ3ht9RmDnWXocaNF3E87rHW/2f6Ruh2COOvM9yDINdb+S3lB7VyAO4JDntFxfz4riZsEk5eBv4JBuG7jbxSS8cALjuSHSaW49xWIoUZHAagW5kpD7E3dYJLpSbA2170gyngR79VLKLLgBYJOZvK5SC/MeXnZDc4jflA8UsCntadCy4PghOIGjWNA9n4JTnty6kDxKE4geqfH/ACUKC
  c8gkAsv4rG2tdzx4ALC5pzWIHgVgcHMF9LcihTTicxsRfyQpJLAizd+utkt+bffT2FCDn7gVAJJIIuBbfvQ3vNxZgF+N0svdaxDXErRzOBHYChTQ1tu9pWpXWZdwbp/5ySmg8QwrUzfkzo3Tkqgee9rT8L28nAsc9YyP3gL0NA3sBecMYqjHto+qLc5ZXmTLfflfu9y6bF0ivyi1CPrL2cirHBfg45Pk6awIzQuYjpIlG6hb9ZLHSVP/uLPrLRRjZ1GMao1lypvSbUDdQM+stnpPqv9xj+slC0Wg7Z4VJ6dC8fRCQdp8Ek9KlePohV04fId0YHsSfimZ25o8lnZiWVuL7OzenHbxYiNj2Uq9D1IJ5tsqt8Sznh7lhwScf5JZC2HYrAq8XpJ2tJ3ZH/cofFOjasiaXUU7Jh6rtCo6Kgrad14nuaRyKmKLH8YoLBzjKwcHaq2KOdbH082HdKlJTTNDJmVDmODuBLHL0cA4MFyD4B
  eeI601HTFBVvbkMlWwkcrst969CNf2b5Wk87LXrfqT/COjF2Mey+uZ/huQSwC47W71kt9rXcPI3QnluYC5txC4aNprKAdG3PndIe1g16u3gEu7LX0ty4oRNt3+KhRFgCdDbduQngXvlb9iLnPBpseJCQ94Nwbj2qAC9g39n3Idm822RswsRfW/NIc4bze+4XKUUCGC53exJexp0ABKK49rkk5dDdSkUbFoAy5QR46LCzTcB4XRX2J3a+xJFrf5JSKAc3S4t4G+qQ4ut6VvC6O7XWxIQ3AuBAb530UoAAZN2cm/itdskgP3cBdEIvwsO5JcwepxUotmNDzc5rHlqEOdrhE4ueQbX1KMAANRr5pvibhDRTSOAIawnfbgqkGzzlMevx0Hfnnc73kqzRQdncoPZuA1e01Kwi+jnHyK6bFhQA9EL2c/G1fg4JdypiDuShB3K4NwtvqIgwtnqLQYlMFP3LfwfuVzGFM9VK+KG+qlijp7
  MKpm/q3Rm0NON0bUcErYKpkCFJD+7b5LPgkJ/Zt8ke62CqBs6gp3b42+SbzYRSvHoWUjdYUB596RKZ2zvSLT1bWnq7w1LLcQ0gEf3Su60NZBVUsU0MrXRSNDmuGtweKq/Shso7aTBmyUbQcQpLviHrji33ad471y/Y7bLEcABoZYxNTscR1MvZdGeIB4eBW3JheeCcO6M4Sp8noDMDbcbckN9s17aDuVFj6RKHqc8lJUsF/1cpH2rc231ExwApay513N/mXC9Nl9LNykvJdS5p1y3KQ46Xyqju2+osv9lrDfddjfxWO27onelS1d+WRv8ynTZvSy7o+S6lzspvflZDce1a+/eqX+XdED/Y6z6jf5lh28w/Mf0StB/haPvU6bN6WXcvJcb6kG10hxsfS1VLO3tCdfgldblZv4pB29oQP7JWD6Lf5k6XN6WN0fJdcxv6RsszDmbKjfl9Ra/odZfwb/MkfnApiQPgVXb6P8ydLm9L
  Luj5L0TzzeKS9wvv+5UU7f0YlB+B1Wg32b/MtO6QaI/6pVnxDfxTpc3oY3x8l3JG7QJLnN5j2BUZ/SDTA9mhqSDzsPvQ/zh017mgqD9Ifip0mb0Mb4+S9NfvsSbLV76u081QZOkWAejQT+1wSHdI8Ybph0nteFVo8/oZd8fJ0IgEWBv4BVfb3FGYbs9U3cRLMwxRg7yTp7gq47pGmklDY6VkDDvc+TNb2KC2tqmY3LC2llkqqx5sB48huAXTg/j8spXNUjXPKkuBp0X0hn2inqSLxwQ5b2/WcdPcCuvRNZb0Qqvsjg7cEwxsFw6Z5zyuHF34KxxuK25pKUuOxzDtrGeqEVscfqhN2OKOwlagHjhjJ9EJy2CID0AhQgoxeQlFLKGrdkqyxZA1lWWSllkIJAKzKlrRKAxoVR2x2DwraHNUEGkrz+3iHpfxDcft71bmlCqn5Y1lGTg7iwcMrujvHaQ5YJqaqiDrtIdkPkfxVMxWuq
  MOrpaKrnyTxOyvA1sfYvRdTIblecNuqUSbT4pNfU1D/AHL0tPqsk20yNUCZjBfLlFX2jfgUqTF7Oyuqzcc2lViMfpQ7k6lgDxoq9bNPsiFgbiEkxGWqB9lkt01USLzAi2m9VPtxO1vZSVCJZyBHLb2rHrcnhAlo31UkrY2SZnuNg1Oq+ixKkibLVZY2u0aSQbnwBUlgsVFhUfwmsma6S269yVDY/jT8Uqs/oxN0YzkFOuyeEBt184taRvfvWnTzcHt96ZmXvSHSlOuyeEUe9dNbV7T5rOtkygZm+Ov4qPdKeaQZTzTrcnhAc1Fe2J2SSRod3AlCdiEbt0nuKiq8ZrO4hDjFwso6uchZJTYhGLXfYcNCnsEck8TJAWljhe25QUsQcwEjcVP4aclHG3lp71cmpyRjaKPsKwc1UpD5GM10NrkLoGAYTSYbH+jsu8+lI7VxVMwSUisaBxXQ6BhLBdcOXUZMipvghIRhO4moETU8iau
  coWNqdQxXO5IiZchSMEeVtyhRIjsEktTghIIUBY1tIzLMyyAslaukZll0Au60SkXWXQC7ptW+gj3SJGZ47XQEDUAklcJ2yjHw/EX2uTUyfafwXfqmBzSbhefNsXE4nXtuP7VJ/wBxC7dH3l+iMpcETpKwtYLlTcWGSvsOJT7ZTDeu62dzb9qwVxw/DM8os1aZy5MSlu2bleLkrItmpmOuHELqPxaALZUn4u+asNwo5wcBmO9xPik/k9IeJXSvi8eqtfF/zU3Fo5t+Tr+ZWDZtx3krpPxeOS18X/NTcKOcjZm+8lKGy4PFy6KKDuSxQ9ybhRzd2yDH3BLtVVKzD5KCrlp5R2mG3iF3dlDruVL6ScELGwYhG3Q/JyaeRW3FL5qYo501gyOPJWvZ/DGVlPndqM3+KrMrSyNxV+6PWGXD5b72yDyyhdWevgf7KSmG4HFTvD2t1VnpYrNAsjUtLeMGydx05G4LzBQmNidRMS4oDyT6n
  pSdSLBCmqaG5TyyW1gaLBYQgBkJOVEstWUBJdYszoGZZmVAfMthyb5tVsPQDjMt5k3DkoOQDgOSsybhyUHIArmtdvAK8ybVvDsUrT61XJ/3lemA7VeXdoH5q6Y661Dz/eXbo/8At+iMuuw9A1+Dw3Fi8l3mV0fCsBjhhDnntO7lCbB4Zahpg5tmRsaD42V5vYLkk7YRHHCYua18URc1JEpJcsQR/wAUxc0k4TFzUjmSS5Ckf8Uxc1r4pi9ZPy9JL0Ay+Kouaz4ri5p3n71mbvQDYYZFzTXHNnocTwiqpCe1Iw5DydvHvUnnS2S2VToHlnFqd1O6aN7bOYS1wPAjerx0Phk8NbGSey5h8wfwSOmPCfgONvqo22hrG9Zfk8ekPsPtQehV5GJVsWvbaxw77F34r0Jvfp2yHb6bDomwtBPBFFHE1LD7NA5JJevNKKEcbPRASrjggl6TnQBiUkkXQ860Xd6AJdaQy5azqA//2Q=="
  width="240"
  alt="Meine IniK-Box"
  >)";                                        //Foto der Box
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
  seite += "</div>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}