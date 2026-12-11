#include <Arduino.h>
// One piezo sensor tuning fork detector
// Requires sustained vibration before lighting an LED

const int piezoPin = A0;

// LED pins for 128, 136.1, 256, 384 Hz
const int ledPins[] = {2, 3, 4, 5};

float targetFreqs[] = {128.0, 136.1, 256.0, 384.0};
const int numFreqs = 4;

// Sampling
const int sampleRate = 2000;
const int numSamples = 400;
const int sampleDelayMicros = 1000000 / sampleRate;

int samples[numSamples];

// Detection tuning
const int minStrength = 60;             // raise if false triggers
const float minRatio = 1.8;             // best frequency must be 1.8x stronger than second best
const int requiredStableHits = 3;       // must detect same frequency 3 times in a row
const unsigned long lingerTime = 1000;  // LED stays on for 1 second

int lastBestIndex = -1;
int stableCount = 0;

int confirmedIndex = -1;
unsigned long lastConfirmedTime = 0;

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < numFreqs; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  collectSamples();

  int baseline = getAverage();
  int strength = getStrength();

  float powers[numFreqs];

  int bestIndex = -1;
  float bestPower = 0;
  float secondPower = 0;

  for (int i = 0; i < numFreqs; i++) {
    powers[i] = goertzelPower(targetFreqs[i], baseline);

    if (powers[i] > bestPower) {
      secondPower = bestPower;
      bestPower = powers[i];
      bestIndex = i;
    } else if (powers[i] > secondPower) {
      secondPower = powers[i];
    }
  }

  float ratio = bestPower / max(secondPower, 1.0);

  bool strongEnough = strength >= minStrength;
  bool clearWinner = ratio >= minRatio;

  if (strongEnough && clearWinner) {
    if (bestIndex == lastBestIndex) {
      stableCount++;
    } else {
      stableCount = 1;
      lastBestIndex = bestIndex;
    }

    if (stableCount >= requiredStableHits) {
      confirmedIndex = bestIndex;
      lastConfirmedTime = millis();
    }
  } else {
    stableCount = 0;
    lastBestIndex = -1;
  }

  // Turn all LEDs off
  for (int i = 0; i < numFreqs; i++) {
    digitalWrite(ledPins[i], LOW);
  }

  // Turn on confirmed LED only
  if (confirmedIndex != -1 && millis() - lastConfirmedTime < lingerTime) {
    digitalWrite(ledPins[confirmedIndex], HIGH);
  }

  // Debug output
  Serial.print("Strength: ");
  Serial.print(strength);
  Serial.print(" | Ratio: ");
  Serial.print(ratio, 2);
  Serial.print(" | Stable: ");
  Serial.print(stableCount);

  Serial.print(" | Powers: ");
  for (int i = 0; i < numFreqs; i++) {
    Serial.print(targetFreqs[i]);
    Serial.print("Hz=");
    Serial.print(powers[i], 0);
    Serial.print(" ");
  }

  if (confirmedIndex != -1 && millis() - lastConfirmedTime < lingerTime) {
    Serial.print("| CONFIRMED: ");
    Serial.print(targetFreqs[confirmedIndex]);
    Serial.println(" Hz");
  } else {
    Serial.println("| NO STABLE TONE");
  }

  delay(50);
}

void collectSamples() {
  unsigned long nextSampleTime = micros();

  for (int i = 0; i < numSamples; i++) {
    while (micros() < nextSampleTime) {
      // wait
    }

    samples[i] = analogRead(piezoPin);
    nextSampleTime += sampleDelayMicros;
  }
}

int getAverage() {
  long sum = 0;

  for (int i = 0; i < numSamples; i++) {
    sum += samples[i];
  }

  return sum / numSamples;
}

int getStrength() {
  int maxRaw = 0;
  int minRaw = 1023;

  for (int i = 0; i < numSamples; i++) {
    if (samples[i] > maxRaw) maxRaw = samples[i];
    if (samples[i] < minRaw) minRaw = samples[i];
  }

  return maxRaw - minRaw;
}

float goertzelPower(float targetFreq, int baseline) {
  float omega = 2.0 * PI * targetFreq / sampleRate;
  float coeff = 2.0 * cos(omega);

  float s_prev = 0;
  float s_prev2 = 0;

  for (int i = 0; i < numSamples; i++) {
    float x = samples[i] - baseline;

    float s = x + coeff * s_prev - s_prev2;
    s_prev2 = s_prev;
    s_prev = s;
  }

  float power = s_prev2 * s_prev2 + s_prev * s_prev - coeff * s_prev * s_prev2;
  return power;
}