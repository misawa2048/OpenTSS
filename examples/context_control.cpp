#include <Arduino.h>
#include <OpenTSS.hpp>

OpenTSS tss(2);

// Example 1: Branching by ctx.count, non-blocking wait(), and auto stop()
void Fnc1(OpenTSS::Context& ctx) {
  Serial.printf("[Fnc1] count=%lu, delta=%lums\n",
                (unsigned long)ctx.count, (unsigned long)ctx.delta);

  if (ctx.count >= 5) {
    Serial.println("[Fnc1] Reached 6 calls. Stopping this trigger.");
    ctx.stop(); // remove this trigger automatically
    return;
  }

  if (ctx.count % 2 == 0) {
    // Non-blocking delay(500) equivalent (one-shot)
    Serial.println("[Fnc1] Even count -> wait 500ms");
    ctx.wait(500);
  } else {
    // Next call uses the base interval (1000ms)
    Serial.println("[Fnc1] Odd count -> resume base interval (1000ms)");
  }
}

// Example 2: State machine using ctx.state and ctx.wait()
void StateMachineTask(OpenTSS::Context& ctx) {
  switch (ctx.state) {
    case 0: // IDLE -> START
      Serial.println("[State] 0: Prepare (wait 300ms)");
      ctx.state = 1;
      ctx.wait(300);
      break;

    case 1: // ACTIVE
      Serial.println("[State] 1: Running (wait 1200ms)");
      ctx.state = 2;
      ctx.wait(1200);
      break;

    case 2: // COOLDOWN
      Serial.println("[State] 2: Cooldown -> back to state 0 (wait 500ms)");
      ctx.state = 0;
      ctx.wait(500);
      break;
  }
}

void setup() {
  Serial.begin(115200);
  tss.AddTrig(Fnc1, 1000);         // base interval = 1000ms
  tss.AddTrig(StateMachineTask);   // default interval = 0 (starts immediately, controlled by wait())
  Serial.print("OpenTSS ");
  Serial.print(TSS_VERSION);
  Serial.println(" Context Control Example Start");
}

void loop() {
#if true
  tss.Update(); // call this in loop()
#else
  // If you need to update TSS with a different time interval,
  // call the overloaded Update() with the desired time interval in milliseconds
  static uint32_t currentMillis = millis();
  uint32_t nowMillis = millis();
  uint32_t deltaMillis = nowMillis - currentMillis;
  currentMillis = nowMillis;
  tss.Update(deltaMillis); // call this in loop()
#endif
  delay(1);
}
