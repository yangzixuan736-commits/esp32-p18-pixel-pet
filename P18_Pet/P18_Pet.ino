#include "Sprout.h"

Sprout pet;

void setup() {
  Serial.begin(115200);
  pet.begin();
}

void loop() {
  pet.update();
  delay(2);
}
