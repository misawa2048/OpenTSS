#ifndef __OPENTSS_H__
#define __OPENTSS_H__
#include <Arduino.h>

#define TSS_VERSION "2.0.0"

/** Class that returns callbacks at regular intervals */
class OpenTSS{
  public:
    static constexpr int8_t DEFAULT_MAX_TRIG = 8; // maximum number of triggers

    /// @brief Context passed to each trigger callback
    struct Context {
      uint32_t delta;   // Elapsed time since last invocation (ms)
      uint32_t count;   // Invocation count (0-based, incremented after each callback)
      int16_t  state;   // User-defined state variable (initial value: 0)
      int8_t   id;      // Trigger ID (0 .. maxTrig - 1)

      /// @brief Delay the next invocation by _ms milliseconds (one-shot, replaces delay())
      void wait(uint32_t _ms) {
        m_waitTime = _ms;
        m_hasWait = true;
        m_timer = 0;
      }

      /// @brief Permanently change the trigger interval in milliseconds
      void setInterval(uint32_t _ms) {
        m_trigTime = _ms;
      }

      /// @brief Get the current base trigger interval in milliseconds
      uint32_t getInterval() const {
        return m_trigTime;
      }

      /// @brief Stop and remove this trigger
      void stop() {
        m_stopped = true;
      }

      /// @brief Reset the invocation counter to 0
      void resetCount() {
        count = 0;
        m_countReset = true;
      }

    private:
      friend class OpenTSS;
      uint32_t m_trigTime;
      uint32_t m_timer;
      uint32_t m_waitTime;
      bool     m_hasWait;
      bool     m_stopped;
      bool     m_countReset;
      bool     m_inCallback;

      void reset() {
        delta = 0;
        count = 0;
        state = 0;
        id = -1;
        m_trigTime = 0;
        m_timer = 0;
        m_waitTime = 0;
        m_hasWait = false;
        m_stopped = false;
        m_countReset = false;
        m_inCallback = false;
      }
    };

    using Callback = void (*)(Context&);

    /// @brief Constructor with optional parameter for maximum number of triggers
    /// @param _maxTrig Maximum number of timer triggers (default: 8, max: 127)
    OpenTSS(int8_t _maxTrig = DEFAULT_MAX_TRIG)
      : m_trigWorkArr(nullptr), m_trigNum(0), m_currentMillis(0) {
      setup(_maxTrig);
    }

    OpenTSS(const OpenTSS&) = delete;
    OpenTSS& operator=(const OpenTSS&) = delete;

    ~OpenTSS() {
      if (m_trigWorkArr != nullptr) {
        free(m_trigWorkArr);
        m_trigWorkArr = nullptr;
      }
    }

    /// @brief Add a function to be called at regular intervals
    /// @param _pFunc Pointer to the callback function
    /// @param _trigTime Interval between callbacks in milliseconds (default: 0)
    /// @return Trigger ID on success, -1 on failure
    int8_t AddTrig(Callback _pFunc, uint32_t _trigTime = 0) {
      if (_pFunc == nullptr || m_trigWorkArr == nullptr) {
        return -1;
      }
      for (int8_t trigId = 0; trigId < m_trigNum; ++trigId) {
        if (m_trigWorkArr[trigId].func == nullptr) {
          m_trigWorkArr[trigId].reset();
          m_trigWorkArr[trigId].func = _pFunc;
          m_trigWorkArr[trigId].ctx.id = trigId;
          m_trigWorkArr[trigId].ctx.m_trigTime = _trigTime;
          return trigId;
        }
      }
      return -1;
    }

    /// @brief Remove a function from the trigger list
    /// @param _trigId ID of the trigger to remove
    /// @return True on success, false otherwise
    bool RemoveTrig(int8_t _trigId) {
      if (m_trigWorkArr == nullptr || _trigId < 0 || _trigId >= m_trigNum) {
        return false;
      }
      if (m_trigWorkArr[_trigId].func != nullptr) {
        m_trigWorkArr[_trigId].reset();
        return true;
      }
      return false;
    }

    /// @brief Get the Context pointer for an active trigger
    /// @param _trigId ID of the trigger
    /// @return Pointer to Context, or nullptr if invalid or inactive
    Context* GetContext(int8_t _trigId) {
      if (m_trigWorkArr == nullptr || _trigId < 0 || _trigId >= m_trigNum) {
        return nullptr;
      }
      if (m_trigWorkArr[_trigId].func == nullptr) {
        return nullptr;
      }
      return &m_trigWorkArr[_trigId].ctx;
    }

    /// @brief Call this in loop()
    /// @return Time elapsed since the last call in milliseconds
    uint32_t Update() {
      uint32_t nowMillis = millis();
      uint32_t deltaMillis = nowMillis - m_currentMillis;
      m_currentMillis = nowMillis;
      return Update(deltaMillis);
    }

    /// @brief Call this if you need to update TSS with a different time interval
    /// @param _deltaMillis Time elapsed since the last call in milliseconds
    /// @return The same time interval passed as input
    uint32_t Update(uint32_t _deltaMillis) {
      if (m_trigWorkArr == nullptr) {
        return _deltaMillis;
      }
      for (int8_t i = 0; i < m_trigNum; ++i) {
        TrigWork& work = m_trigWorkArr[i];
        if (work.func != nullptr) {
          Context& ctx = work.ctx;
          ctx.m_timer += _deltaMillis;
          uint32_t targetTime = ctx.m_hasWait ? ctx.m_waitTime : ctx.m_trigTime;
          if (ctx.m_timer >= targetTime) {
            ctx.delta = ctx.m_timer;
            ctx.m_hasWait = false;
            ctx.m_countReset = false;
            ctx.m_inCallback = true;

            work.func(ctx);

            if (!ctx.m_inCallback) {
              // Trigger was removed (and possibly replaced) during callback
              continue;
            }
            ctx.m_inCallback = false;

            if (ctx.m_stopped || work.func == nullptr) {
              work.reset();
            } else {
              if (ctx.m_hasWait) {
                ctx.m_timer = 0;
              } else if (targetTime > 0) {
                ctx.m_timer -= targetTime;
              } else {
                ctx.m_timer = 0;
              }
              if (!ctx.m_countReset) {
                ctx.count++;
              }
            }
          }
        }
      }
      return _deltaMillis;
    }

    /// @brief Get the number of available trigger slots
    /// @return Number of remaining triggers
    int8_t GetRemainTrigNum() {
      if (m_trigWorkArr == nullptr) {
        return 0;
      }
      int8_t cnt = 0;
      for (int8_t i = 0; i < m_trigNum; ++i) {
        if (m_trigWorkArr[i].func == nullptr) {
          cnt++;
        }
      }
      return cnt;
    }

  private:
    struct TrigWork {
      Callback func;
      Context  ctx;
      void reset() {
        func = nullptr;
        ctx.reset();
      }
    };

    /// @brief Setup timer system.
    /// @param _maxTrig Maximum number of timer triggers (default: 8, max: 127)
    void setup(int8_t _maxTrig = DEFAULT_MAX_TRIG) {
      m_trigNum = (_maxTrig > 0) ? _maxTrig : 1;
      m_trigWorkArr = (TrigWork*)malloc(sizeof(TrigWork) * m_trigNum);
      if (m_trigWorkArr != nullptr) {
        for (int8_t i = 0; i < m_trigNum; ++i) {
          m_trigWorkArr[i].reset();
        }
      } else {
        m_trigNum = 0;
      }
      m_currentMillis = millis();
    }

    TrigWork* m_trigWorkArr;
    int8_t m_trigNum;
    uint32_t m_currentMillis;
};
#endif // __OPENTSS_H__
