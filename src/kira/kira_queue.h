#ifndef KIRA_QUEUE_H
#define KIRA_QUEUE_H

#include <cstdint>
#include <string>
#include <queue>
#include <mutex>
#include <chrono>
#include <unordered_map>
#include <functional>
#include "kira_logging.h"
#include "kira_state.h"

namespace Kira {

struct CheatRequest {
    int cheatId;
    std::string name;
    SafetyClass safetyClass;
    std::function<void()> action;
    std::chrono::steady_clock::time_point timestamp;
};

class CheatQueue {
public:
    static CheatQueue& Instance() {
        static CheatQueue instance;
        return instance;
    }

    void Init(uint32_t debounceMs = 500) {
        m_debounceMs = debounceMs;
        m_lastExecutedCheatId = -1;
        m_lastExecutionResult = "NONE";
        KIRA_LOGI("CheatQueue initialized with %u ms debounce window", debounceMs);
    }

    bool Enqueue(int cheatId, const std::string& name, SafetyClass safetyClass, std::function<void()> action) {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto now = std::chrono::steady_clock::now();

        // Cooldown / Debounce check per cheat ID
        auto it = m_lastTriggerTime.find(cheatId);
        if (it != m_lastTriggerTime.end()) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second).count();
            if (elapsed < m_debounceMs) {
                KIRA_LOGW("Cheat request '%s' (ID %d) debounced (%lld ms < %u ms)", name.c_str(), cheatId, (long long)elapsed, m_debounceMs);
                return false;
            }
        }

        m_lastTriggerTime[cheatId] = now;

        CheatRequest req;
        req.cheatId = cheatId;
        req.name = name;
        req.safetyClass = safetyClass;
        req.action = action;
        req.timestamp = now;

        m_queue.push(req);
        KIRA_LOGI("Queued cheat request '%s' (ID %d). Queue size: %zu", name.c_str(), cheatId, m_queue.size());

        // Execute action immediately on caller thread
        if (req.action) {
            try {
                req.action();
                m_lastExecutedCheatId = req.cheatId;
                m_lastExecutionResult = "OK";
                KIRA_LOGI("Cheat '%s' (ID %d) executed IMMEDIATELY OK!", name.c_str(), cheatId);
            } catch (...) {
                m_lastExecutionResult = "FAILED_EXCEPTION";
                KIRA_LOGE("Cheat '%s' (ID %d) threw exception during execution", name.c_str(), cheatId);
            }
        }
        return true;
    }

    // Called on the native game loop tick (OnFrame)
    void ProcessQueueOnGameTick() {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (m_queue.empty()) return;

        CheatRequest req = m_queue.front();
        m_queue.pop();

        KIRA_LOGI("Executing queued cheat '%s' (ID %d) on game thread...", req.name.c_str(), req.cheatId);
        m_lastExecutedCheatId = req.cheatId;

        if (req.action) {
            try {
                req.action();
                m_lastExecutionResult = "OK";
                KIRA_LOGI("Cheat '%s' (ID %d) executed successfully", req.name.c_str(), req.cheatId);
            } catch (...) {
                m_lastExecutionResult = "FAILED_EXCEPTION";
                KIRA_LOGE("Cheat '%s' (ID %d) threw exception during execution", req.name.c_str(), req.cheatId);
            }
        } else {
            m_lastExecutionResult = "FAILED_NULL_ACTION";
            KIRA_LOGE("Cheat '%s' (ID %d) action was null", req.name.c_str(), req.cheatId);
        }
    }

    size_t GetQueueSize() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.size();
    }

    int GetLastExecutedCheatId() const { return m_lastExecutedCheatId; }
    std::string GetLastExecutionResult() const { return m_lastExecutionResult; }

private:
    CheatQueue() : m_debounceMs(500), m_lastExecutedCheatId(-1), m_lastExecutionResult("NONE") {}
    uint32_t m_debounceMs;
    int m_lastExecutedCheatId;
    std::string m_lastExecutionResult;
    std::queue<CheatRequest> m_queue;
    std::unordered_map<int, std::chrono::steady_clock::time_point> m_lastTriggerTime;
    mutable std::mutex m_mutex;
};

} // namespace Kira

#endif // KIRA_QUEUE_H
