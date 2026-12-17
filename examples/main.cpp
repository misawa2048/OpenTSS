#include <Arduino.h>
#include <OpenTSS.hpp>

OpenTSS tss(2); // time sharing system with 2 triggers (default=8)
//uint32_t m_currentMillis;

void Fnc1(OpenTSS::Context& ctx){
  Serial.printf("Trig1 calls each %lums\n", (unsigned long)ctx.delta);
  delay(10); // delay() can only be used for a time shorter than any trigger interval
}

void setup() {
  Serial.begin(115200); // initialize serial
  tss.AddTrig(Fnc1, 1000); // add trigger1
  tss.AddTrig([](OpenTSS::Context& ctx){
    Serial.printf("Trig2 calls each %lums\n", (unsigned long)ctx.delta);
  }, 2500); // add trigger2

  //m_currentMillis=millis();
  Serial.print(TSS_VERSION);
  Serial.println(" Start");
}

void loop() {
  tss.Update(); // call this in loop()
  delay(1); // delay() can only be used for a time shorter than any trigger interval
}
