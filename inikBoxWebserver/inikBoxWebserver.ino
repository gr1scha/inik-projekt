/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten
const int PIN_LED  = 7;  // RGB-LED
Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte
float druck      = 0;        // Hektopascal
String nachricht="";

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

//Messwerte der Sensoren - Eingabe 
void messen() {
  temperatur = bmp.readTemperature();
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;
  druck = bmp.readPressure() * 0.01;

  if (feuchte < 30 || feuchte > 60) {
    led.setPixelColor(0, led.Color(255, 0, 0));
  } else {
    led.clear();
  }

  led.show();

  
}
//IP-Adresse unten auf dem Display in Methode ausgelagert, die jede Displayseite aufruft
void zeigeIPAdresse() {
  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());
}



void zeigeAufDisplay0() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);

  display.print(temperatur, 1);
  display.print("°C");

  zeigeIPAdresse();

  display.sendBuffer();
}


void zeigeAufDisplay1() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);

  display.print(feuchte, 1);
  display.print("% rF");

  zeigeIPAdresse();

  display.sendBuffer();
}


void zeigeAufDisplay2() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);

  display.print(druck, 1);
  display.print(" hPa");

  zeigeIPAdresse();

  display.sendBuffer();
}


void nachrichtenSeite() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);

  display.print(nachricht);

  zeigeIPAdresse();

  display.sendBuffer();
}



//Website
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='10'>";   // alle 10 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchtigkeit: " + String(feuchte, 1) + "% rF</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  seite += "<h2>Nachricht</h2>";
  seite += "<p>"+ String(nachricht) +"</p>";
  seite += "<p><a href='/weiter'>Weiter</a></p>";
  seite += "<p><a href='/start'>Zurueck zum Start</a></p>";
  seite += "<p><a href='/ueber'>Über diese Box</a></p>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'><button>Senden</button></form>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

//Über-Seite
void sendeUeber() {
  String seite2 = "<!DOCTYPE html><html><head>";
  seite2 += "<meta charset='utf-8'>";
  seite2 += "<meta name='viewport' content='width=device-width'>";
  seite2 += R"(<h1>Über diese Box</h1><p>In meinem Arbeitszimmer ist die Luft häufig schlecht. Außerdem vergesse ich häufig, die Heizung auszuschalten, was meinen Vater ärgert. Die IniK-Box hilft mir mit dem Messung der Temperatur, Luftfeuchtigkeit und dem CO2-Gehalt und der Weiterleitung der Daten an ein Dashboard und einem akustischen Signal bei Abweichung sowie mit seinem Display dabei, dass ich mich in meinem Zimmer besser konzentrieren kann und mein Vater überprüfen kann, ob ich erneut vergessen habe, die Heizung herunterzuregulieren. Die handelsübliche Wetterstation hat kein Dashboard, welches von überall aufgerufen werden kann, und auch kein Buzzer, sodass meine Box hier zwei entscheidende Vorteile besitzt</p>)";
  seite2 += "<h2>Ziele</h2>";
  seite2 += "<ul>
    <li>Luftfeuchte und Temperatur anzeigen</li>
    <li>Akustische Warnung schicken</li>
    <li>Dashboard mit Temperatruverlauf</li>
    <li>Co2-Gehalt messen</li>
</ul>"
  seite2 += "<p><a href='/start'>Zurueck zum Start</a></p>";
  seite2 += "</body></html>";
  server.send(200, "text/html", seite2);
}

const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck


int menuIndex   = 0;
int letzterIndex = -1;

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.enableUTF8Print();
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x76)");

  //eigenes Box-Wlan 
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASSWORT);

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", weiter);
  server.on("/start", zurueckZuStart);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();

  messen();
  zeigeAufDisplay0();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeWert(menuIndex);
    letzterIndex = menuIndex;
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeWert(menuIndex);
  }
}

void zeigeWert(int i) {
    Serial.println(i);
    if(i == 0) {
      zeigeAufDisplay0();
    } else if(i == 1) {
      zeigeAufDisplay1();
    } else if(i == 2) {
      zeigeAufDisplay2();
    } else if(i == 3) {
      nachrichtenSeite();
    }
}

void weiter() {
  menuIndex = (menuIndex + 1) % 4;
  server.sendHeader("Location", "/");
  server.send(303);
}

void zurueckZuStart() {
  menuIndex = 0;
  server.sendHeader("Location", "/");
  server.send(303);
}

//Verarbeitung der Websitenachrichten
void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  zeigeWert(menuIndex);

  server.sendHeader("Location", "/");
  server.send(303);
}
