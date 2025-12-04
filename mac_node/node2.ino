/*
 * FINAL NODE 03 (MAC)
 * Hardware: Arduino Uno + DHT11
 * PIN: Signal on PIN 2
 * ID: opt_node_03
 */

#include <DHT.h>

#define DHTPIN 2       // Signal on Pin 2
#define DHTTYPE DHT11
#define LED_ALERT_PIN 13
#define SAMPLES_PER_BATCH 5 

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  delay(1500); 
  dht.begin();
  pinMode(LED_ALERT_PIN, OUTPUT);
  Serial.println(F("{\"status\": \"Node 03 Ready\"}"));
}

void loop() {
  float tempSum = 0; float humSum = 0; int validSamples = 0;

  for (int i = 0; i < SAMPLES_PER_BATCH; i++) {
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {
      tempSum += t; humSum += h; validSamples++;
    }
    delay(500); 
  }

  if (validSamples > 0) {
     float avgTemp = tempSum / validSamples;
     float avgHum = humSum / validSamples;
     
     if (avgTemp > 30.0) digitalWrite(LED_ALERT_PIN, HIGH);
     else digitalWrite(LED_ALERT_PIN, LOW);

     // UNIQUE ID FOR MAC NODE
     Serial.print(F("{\"id\": \"opt_node_03\", "));
     Serial.print(F("\"avg_t\": ")); Serial.print(avgTemp); Serial.print(F(", "));
     Serial.print(F("\"avg_h\": ")); Serial.print(avgHum);
     Serial.println(F("}"));
  }
  delay(1000); 
}
