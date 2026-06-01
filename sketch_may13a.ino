#define BLYNK_TEMPLATE_ID "TMPL6LF_NNICP"
#define BLYNK_TEMPLATE_NAME "Agri Smart Control System"
#define BLYNK_AUTH_TOKEN "Bnj1gEC1-RkipKJLQvyXTinlzhPwBfGz"
#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
char ssid[] = "Nuhad";
char pass[] = "nuhad123";
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define SOIL_PIN   34
#define PIR_PIN    27
#define RELAY_PIN  26
#define BUTTON_PIN 25
#define DHTPIN     4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;
WidgetLED motionLED(V5);
int relayState = LOW;
int lastButtonState = HIGH;
int pirToggle = 0;
int autoMode = 1;
int soilThreshold = 40;
int tempThreshold = 35;
unsigned long lastPumpChange = 0;
const unsigned long pumpDelay = 10000; 
int soilBuffer[5] = {0};
int soilIndex = 0;
void readDHT(){
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) return;
  Blynk.virtualWrite(V0, t);
  Blynk.virtualWrite(V1, h);
  if (t > tempThreshold){
    Blynk.logEvent("overheat", "Temperature too high!");
    if (relayState == HIGH){
      relayState = LOW;
      digitalWrite(RELAY_PIN, relayState);
      Blynk.virtualWrite(V12, relayState);
    }
  }
  if (h < 30){
    Blynk.logEvent("low_humidity", "Humidity too low!");
  }
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(t);
  lcd.print((char)223);
  lcd.print("C ");
  lcd.setCursor(9, 0);
  lcd.print("H:");
  lcd.print(h);
  lcd.print("% ");
}
void readSoil(){
  int raw = analogRead(SOIL_PIN);
  raw = map(raw, 4095, 0, 0, 100);
  raw = constrain(raw, 0, 100);
  soilBuffer[soilIndex] = raw;
  soilIndex = (soilIndex + 1) % 5;
  int sum = 0;
  for (int i = 0; i < 5; i++) sum += soilBuffer[i];
  int value = sum / 5;
  Blynk.virtualWrite(V3, value);
  lcd.setCursor(0, 1);
  lcd.print("S:");
  lcd.print(value);
  lcd.print("% ");
  if (autoMode == 1){
    unsigned long now = millis();
    if (value < soilThreshold &&
        relayState == LOW &&
        (now - lastPumpChange > pumpDelay)){
      relayState = HIGH;
      digitalWrite(RELAY_PIN, relayState);
      Blynk.virtualWrite(V12, relayState);
      lastPumpChange = now;
      Blynk.logEvent("soil_dry", "Pump ON");
    }
    else if (value > soilThreshold + 8 &&
             relayState == HIGH &&
             (now - lastPumpChange > pumpDelay))
    {
      relayState = LOW;
      digitalWrite(RELAY_PIN, relayState);
      Blynk.virtualWrite(V12, relayState);
      lastPumpChange = now;
    }
  }
} 
void checkPIR(){
  if (pirToggle == 1){
    bool motion = digitalRead(PIR_PIN);
    if (motion){
      motionLED.on();
      Blynk.logEvent("pirmotion", "Motion Detected!");
    }
    else{
      motionLED.off();
    }
  }
  else{
    motionLED.off();
  }
}
void checkButton(){
  int current = digitalRead(BUTTON_PIN);
  if (current == LOW && lastButtonState == HIGH){
    relayState = !relayState;
    digitalWrite(RELAY_PIN, relayState);
    Blynk.virtualWrite(V12, relayState);
    delay(200);
  }
  lastButtonState = current;
}
BLYNK_WRITE(V12){
  relayState = param.asInt();
  digitalWrite(RELAY_PIN, relayState);
}
BLYNK_WRITE(V6){
  pirToggle = param.asInt();
}
BLYNK_WRITE(V7){
  autoMode = param.asInt();
}
BLYNK_CONNECTED(){
  Blynk.syncVirtual(V12);
  Blynk.syncVirtual(V6);
  Blynk.syncVirtual(V7);
}
void setup(){
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SMART FARM");
  lcd.setCursor(0, 1);
  lcd.print("Loading...");
  delay(2000);
  lcd.clear();
  pinMode(PIR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(RELAY_PIN, relayState);
  dht.begin();
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, readDHT);
  timer.setInterval(1000L, readSoil);
  timer.setInterval(1000L, checkPIR);
  timer.setInterval(200L, checkButton);
}
void loop(){
  Blynk.run();
  timer.run();
  lcd.setCursor(10, 1);
  lcd.print(relayState ? "W:ON " : "W:OFF");
}