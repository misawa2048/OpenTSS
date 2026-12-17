# OpenTSS
+ **OpenTSS** is a tiny but useful thread-like system for Arduino.
+ Each callback receives an `OpenTSS::Context&` so you can replace blocking `delay()` with `ctx.wait(ms)`, branch by invocation count (`ctx.count`) or state (`ctx.state`), dynamically change intervals, or stop triggers cleanly.
+ If `delay(ms)` in a task is longer than a task interval, callbacks may not come around correctly. Prefer `ctx.wait(ms)` instead.

## Basic Sample
```cpp
#include <Arduino.h>
#include <OpenTSS.hpp>

OpenTSS tss; // time sharing system

void Fnc1(OpenTSS::Context& ctx){
  Serial.printf("Trig1 calls each %lums\n", (unsigned long)ctx.delta);
  delay(10); // delay() can be used only for a time shorter than the task interval
}

void setup() {
  Serial.begin(115200); // initialize serial
  tss.AddTrig(Fnc1, 1000); // add trigger1
  tss.AddTrig([](OpenTSS::Context& ctx){
    Serial.printf("Trig2 calls each %lums\n", (unsigned long)ctx.delta);
  }, 2000); // add trigger2
  Serial.println("Start");
}

void loop() {
  tss.Update(); // call this in loop()
  delay(1); // delay() can be used only for a time shorter than the task interval
}
```

## Context Control Sample
See [examples/context_control.cpp](examples/context_control.cpp) for a full example using `ctx.count`, `ctx.wait()`, `ctx.state`, and `ctx.stop()`.

```cpp
void Fnc1(OpenTSS::Context& ctx) {
  if (ctx.count >= 5) {
    ctx.stop(); // remove this trigger automatically
    return;
  }
  if (ctx.count % 2 == 0) {
    ctx.wait(500); // non-blocking one-shot delay(500)
  }
}
```

## `OpenTSS::Context` Reference
| Member / Method | Description |
| --- | --- |
| `uint32_t delta` | Elapsed time since the previous invocation (ms) |
| `uint32_t count` | 0-based invocation counter (auto-incremented after each callback) |
| `int16_t state` | User-defined state variable for branching / state machines (initial value: `0`) |
| `int8_t id` | Trigger ID (`0` .. `maxTrig - 1`) |
| `void wait(uint32_t ms)` | Delay the next invocation by `ms` milliseconds (one-shot; resumes base interval afterward) |
| `void setInterval(uint32_t ms)` | Permanently change the base interval (ms) |
| `uint32_t getInterval() const` | Get the current base interval (ms) |
| `void stop()` | Stop and remove this trigger |
| `void resetCount()` | Reset `count` to `0` |
