/*
 * FINAL OPTIMIZED NODE (DHT11 ONLY)
 * Hardware: Arduino Uno + DHT11 (Direct Connection)
 * Output: Clean JSON for Python Edge Gateway
 */

#include <DHT.h>

// --- Configuration ---
#define DHTPIN 7        // Ensure your Signal wire is on Pin 7
#define DHTTYPE DHT11
#define LED_ALERT_PIN 13

// --- Settings ---
// DHT11 is slow. We take 5 samples with delays to get a stable average.
#define SAMPLES_PER_BATCH 5 

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  
  // SENSOR WARMUP: Crucial for DHT11 to stop "0.00" errors on startup
  delay(1500); 
  
  dht.begin();
  pinMode(LED_ALERT_PIN, OUTPUT);

  // Handshake
  Serial.println(F("{\"status\": \"Sensor Node Ready\"}"));
}

void loop() {
  float tempSum = 0;
  float humSum = 0;
  int validSamples = 0;

  // --- STEP 1: Aggregate Samples ---
  for (int i = 0; i < SAMPLES_PER_BATCH; i++) {
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    
    // Filter Bad Readings (NaN)
    if (!isnan(h) && !isnan(t)) {
      tempSum += t;
      humSum += h;
      validSamples++;
    }
    
    // DHT11 needs time between reads (Minimum 500ms, ideal 1s)
    delay(500); 
  }

  // --- STEP 2: Calculate Averages ---
  float avgTemp = 0.0; 
  float avgHum = 0.0; 

  // Only process if we got at least one good reading
  if (validSamples > 0) {
    avgTemp = tempSum / validSamples;
    avgHum = humSum / validSamples;
  }

  // --- STEP 3: Local Alert (Visual) ---
  if (avgTemp > 30.0) {
    digitalWrite(LED_ALERT_PIN, HIGH);
  } else {
    digitalWrite(LED_ALERT_PIN, LOW);
  }

  // --- STEP 4: Send JSON ---
  // If sensor failed entirely (0 samples), we don't send data to avoid corrupting the model
  if (validSamples > 0) {
    Serial.print(F("{\"id\": \"opt_node_01\", "));
    Serial.print(F("\"avg_t\": ")); Serial.print(avgTemp); Serial.print(F(", "));
    Serial.print(F("\"avg_h\": ")); Serial.print(avgHum);
    Serial.println(F("}"));
  }

  // Wait before starting next batch
  delay(1000); 
}