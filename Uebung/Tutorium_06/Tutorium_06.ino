#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
sensors_event_t feuchte;
sensors_event_t temperatur;


void setup() {

 Serial.begin(115200);
 Wire.begin(8, 10);
 aht.begin();
 bmp.begin(0x77);
 aht.getEvent(&feuchte, &temperatur);

}


void loop() {


 Serial.print("Temperatur: ");
 Serial.print(bmp.readTemperature());
 Serial.print(" C; ");
 Serial.print("Luftfeuchtigkeit: ");
 Serial.print(bmp.readPressure() / 100);
 Serial.print(" hPa; ");
 Serial.print("realtive Luftfeuchtigkeit: ");
 Serial.print( feuchte.relative_humidity);
 Serial.println("%");
 delay(1000);

}
