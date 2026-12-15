#include <FastLED.h>
#define PIN       2
#define NUM_LEDS  6

CRGB leds[NUM_LEDS];

byte read_byte;
String read_buffer = "";
String read_from_node = "";
int pinged[3] = {0, 0, 0};

unsigned long led_clock;

void setup() {
  Serial.begin(9600);
  
  FastLED.addLeds<WS2812, PIN, GRB>(leds, NUM_LEDS).setRgbw(RgbwDefault());
  FastLED.setBrightness(1);
  led_clock = millis();
  
  leds[3] = CRGB(255, 0,0);
  leds[4] = CRGB(255, 0,0);
  leds[5] = CRGB(255, 0,0);
}

void loop() {
  checkSerialInput();
  if (millis() - led_clock > 256) {
    updateLEDs();
    led_clock = millis();
  }
}

void checkSerialInput() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    read_buffer += c;
    
    if (c == '\n') {
      if (read_buffer.startsWith("connected")) {
        leds[3] = CRGB(255, 255, 255);
        leds[4] = CRGB(255, 255, 255);
        leds[5] = CRGB(255, 255, 255);
      }

      if (read_buffer[0] == 'G') {
        int idx;
        if (read_buffer[1] == 'D') {
          idx = 0;
        }
        else if (read_buffer[1] == 'P') {
          idx = 1;
        }
        pinged[idx] = 255;
        //Serial.println((String) "Pinged by " + read_buffer[1]);
      }
      else {
        Serial.println(read_buffer);
        if (read_buffer[0] == 'D') {
          pinged[0] = 255;
        }
        else if (read_buffer[0] == 'P') {
          pinged[1] = 255;
        }
      }
      read_buffer = "";
    }
  }
}

void updateLEDs() {
  for (int i = 0; i < 3; i++) {
    if (pinged[i] > 0) {
      pinged[i]--;
      pinged[i] = max(0, pinged[i]);
      leds[i] = CRGB(0, pinged[i], 0);
      
    }
    if (pinged[i] == 0) {
      leds[i] = CRGB(255, 0, 0);
    }
  }
  FastLED.show();
}
