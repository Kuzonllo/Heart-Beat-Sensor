/*
 * Heartbeat Sensor with Absorbance & OLED Display
 * Adapted from: Hackaday DIY Oximeter Project
 * Merged with button toggle and absorbance-based detection
 * Author: MRINW
 */

// --- Hardware Setup ---
// Red LED --> Pin 10
// Photocell voltage divider output --> A1

// --- Heartbeat Sensor using Photocell + Red LED ---

const int sensorPin = A1;       // Photocell input
const int REDLed = 10;          // Red LED output for sensing

unsigned long pulseCounter = 0;
unsigned long firstPulseStartTime = 0;
unsigned long secondPulseStartTime = 0;
unsigned long time_between_pulses = 0;

const unsigned long refractoryPeriod = 500;          // Minimum time between valid beats (ms)
const double threshold = 1.0;                        // Absorbance threshold for heartbeat detection
const double minutes_in_milliseconds = 60000.0;      // ms per minute for BPM calculation

// Smoothing variables
const int numReadings = 5;      // Number of readings to average
int bpmReadings[numReadings];   // Array to store BPM readings
int bpmIndex = 0;               // Current array index
int totalBPM = 0;               // Sum of BPM readings
int averageBPM = 0;             // Smoothed BPM result

void setup() {
  Serial.begin(9600);
  pinMode(sensorPin, INPUT);
  pinMode(REDLed, OUTPUT);

  for (int i = 0; i < numReadings; i++) {
    bpmReadings[i] = 0;
  }

  Serial.println("Heartbeat Sensor Running...");
  delay(1000);
}

void loop() {
  // Turn on Red LED briefly and read photocell
  digitalWrite(REDLed, HIGH);
  int sensorVal = analogRead(sensorPin);
  digitalWrite(REDLed, LOW);

  double voltage = convertToVoltage(sensorVal);
  double absorbance = calculateAbsorbance(voltage);

  detectThreshold(absorbance);
  int pulseRate = calculatePulseRate(time_between_pulses);

  totalBPM = totalBPM - bpmReadings[bpmIndex];
  bpmReadings[bpmIndex] = pulseRate;
  totalBPM = totalBPM + bpmReadings[bpmIndex];
  bpmIndex = (bpmIndex + 1) % numReadings;
  averageBPM = totalBPM / numReadings;

  // --- Dual Output ---
  // 1. For Serial Plotter (numbers only)
  Serial.print(averageBPM);
  Serial.print("\t");
  Serial.println(absorbance, 2);

  // 2. For Serial Monitor (human-readable)
  Serial.print("BPM: ");
  Serial.print(averageBPM);
  Serial.print("  Abs: ");
  Serial.println(absorbance, 2);

  delay(25);  // ~40Hz sampling
}

// --- Helper Functions ---

double convertToVoltage(int ADC_Val) {
  return 5.0 * (ADC_Val / 1023.0);
}

double calculateAbsorbance(double volt) {
  if (volt <= 0.01) volt = 0.01; // Prevent log(0)
  return log10(5.0 / volt);
}

void detectThreshold(double absorbance) {
  if (millis() - firstPulseStartTime >= refractoryPeriod && absorbance >= threshold) {
    if (pulseCounter == 0) {
      pulseCounter++;
      firstPulseStartTime = millis();
    } else if (pulseCounter == 1) {
      secondPulseStartTime = millis();
      time_between_pulses = secondPulseStartTime - firstPulseStartTime;
      firstPulseStartTime = secondPulseStartTime;
    }
  }
}

int calculatePulseRate(long time_between_pulses) {
  if (time_between_pulses == 0) return 0;
  return minutes_in_milliseconds / time_between_pulses;
}









