## V2.0.0
- Breaking change: Callback signature changed from `void (*)(uint32_t)` to `void (*)(OpenTSS::Context&)`.
- Added `OpenTSS::Context` with `delta`, `count`, `state`, `id`, `wait()`, `setInterval()`, `getInterval()`, `stop()`, and `resetCount()`.
- Added `GetContext(int8_t _trigId)` to inspect or control a trigger externally.
- Added default `_trigTime = 0` to `AddTrig()`.
- Removed deprecated `Setup()` method and unused internal `_TrigWork` member.
- Added `examples/context_control.cpp`.

## V1.0.0
- Moved `Setup()` into the constructor.

## V0.9.2
- add update(_delta) method. Call this if you need to update with a different time interval.  

## V0.9.1
- add some comments to example.  

## V0.9.0
- 1st commit  
