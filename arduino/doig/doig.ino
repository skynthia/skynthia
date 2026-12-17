#include "Util.h"
#include <Wire.h>

#define NUM_INPUTS 3
#define I2C_ADDR 0x69

// inputs
int fisting = 0;
int fisting_new = 0;
int fisting_pin = 53;

int vibe_pins[4] = {5, 4, 3, 2};
int hit_pins[4] = {8, 9, 10, 11};
int voice_pins[3] = {23, 25, 27};

int photo_threshold = 900;
int dyn_pin = A0;
int dyn_count = 0;
int last_dyn_value = 0;
bool dyn_changed = false;
unsigned long dyn_start;

int tempo_pin = A1;
double tempo = 0;
int last_tempo_value = 0;
int tempo_diffs[4];
int tempo_index = -1;
bool tempo_changed = false;
unsigned long tempo_start;

int *inputs[NUM_INPUTS] = {vibe_pins, hit_pins, voice_pins};
int input_values[NUM_INPUTS] = {0, 0, 0};            // Will be a binary number calculated from the input pins
int input_pin_count[NUM_INPUTS] = {4, 4, 3};
int input_counts[NUM_INPUTS] = {0, 0, 0};
char input_names[5] = {'B', 'H', 'V', 'D', 'T'};
String friendly_input_names[5] = {"vibe", "hits", "voice", "dynamism", "tempo"};

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);
  Serial.println("Booting Doig...");
  
  Wire.begin();

  for (int i = 0; i < NUM_INPUTS; i++) {
    int *input_pins = inputs[i];
    for (int j = 0; j < input_pin_count[i]; j++) {
      pinMode(input_pins[j], INPUT);
    }
  }
  
  setupHaptics();
  dyn_start = tempo_start = millis();
  
  randomSeed(analogRead(A15));
}

void loop() {
  checkInputs();
  doHaptics();
}

void checkInputs() {
  // Are we allowing programming?
  fisting_new = !digitalRead(fisting_pin);
  // Signal that we're reading to receive programming via a haptic signal
  if (fisting_new != fisting && fisting_new) {
    Serial.println("Accepting sensor input");
    fistingHaptic();
  }
  else if (fisting_new != fisting && !fisting_new) {
    if (dyn_changed) {
      Serial.print("dynamism set to ");
      Serial.println(dyn_count);
      dyn_changed = false;
      dyn_count = 0;
      sendToServer(3, dyn_count);
    }
    if (tempo_changed && tempo_index >= 4) {
      Serial.print("tempo set to ");
      Serial.println(tempo);
      tempo_changed = false;
      tempo_index = -1;
      sendTempoToServer(tempo);
    }
  }
  
  fisting = fisting_new;

  if (!fisting) {
    stopHaptics();
    return;
  }

  for (int i = 0; i < NUM_INPUTS; i++) {
    int *input_pins = inputs[i];
    int binary_value = 0;
    int count = 0;
  
    for (int j = 0; j < input_pin_count[i]; j++) {
      int reading = !digitalRead(input_pins[j]);
      /*Serial.print("Reading from pin ");
      Serial.print(pin);
      Serial.print(": ");
      Serial.println(reading);*/
      binary_value = binary_value | (reading << j);
      if (reading) {
        count++;
      }
    }

    input_values[i] = binary_value;
    // Value has changed since the last check
    if (count != input_counts[i]) {
      Serial.print("changed sensor ");
      Serial.print(friendly_input_names[i]);
      Serial.print(": ");
      Serial.println(binary_value);
      //Serial.println(input_counts[i]);
      inputHaptic(count + 1, input_pin_count[i], i);
      input_counts[i] = count;
      sendToServer(i, binary_value);
    }
  }

  checkDyn();
  checkTempo();
}

void checkDyn() {
  bool reading = analogRead(dyn_pin) >= photo_threshold;
  // if this is newly over the threshold, AND it's been at least 50ms since the last such reading
  if (reading != last_dyn_value && reading && millis() - dyn_start > 50) {
    Serial.println("dynamism change detected");
    dyn_changed = true; // Dynamism was changed
    dyn_count++;
    dyn_start = millis();
    inputHaptic(dyn_count, 4, 3);
  }
  
  last_dyn_value = reading;
}

void checkTempo() {
  bool reading = analogRead(tempo_pin) >= photo_threshold;
  long ms = millis();
  if (reading != last_tempo_value && reading && ms - tempo_start > 50) {
    Serial.println("beat detected");
    tempo_changed = true;

    // First time just set the start point and return
    if (tempo_index < 0) {
      tempo_start = ms;
      tempo_index++;
      return;
    }
    
    tempo_diffs[tempo_index % 4] = ms - tempo_start; // mod 4 in case there end up being more than five
    tempo_start = ms;

    if (tempo_index == 0) {
      inputHaptic(1, 4, 5);
    }
    else if (tempo_index == 3) {
      tempo = calculateTempo();
      pulse_lengths[6][0] = tempo * 0.75;
      pulse_lengths[6][1] = tempo * 0.25;
      inputHaptic(4, 4, 6);
    }

    tempo_index++;
  }

  last_tempo_value = reading;
}

double calculateTempo() {
  double tempo_sum = 0.0;
  for (int i = 0; i < 4; i++) {
    tempo_sum += tempo_diffs[i];
  }
  return tempo_sum / 4.0;
}

void sendToServer(int which, int val) {
  char input_name = input_names[which];
  if (which == 0) {
    // formerly known as root_voice, now vibe
    if (val > 7) {
      input_name = 'F';
    }
    val = val & 7;
  }
  
  Wire.beginTransmission(I2C_ADDR);
  Wire.write('D');
  Wire.write(input_name);
  Wire.write(val + 65); // val max is 15
  Wire.write('\n');
  uint8_t error = Wire.endTransmission(true);
  if (error) {
    Serial.print("error in endTransmission: ");
    Serial.println(error);
  }
}

void sendTempoToServer(float tempo) {
  int tempo_int = round(tempo);

  Wire.beginTransmission(I2C_ADDR);
  Wire.write('D');
  Wire.write('T');
  Wire.print(String(tempo_int)); // val max is 15
  Wire.write('\n');
  uint8_t error = Wire.endTransmission(true);
  if (error) {
    Serial.print("error in endTransmission: ");
    Serial.println(error);
  }
}
