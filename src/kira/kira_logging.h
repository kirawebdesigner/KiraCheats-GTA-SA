#ifndef KIRA_LOGGING_H
#define KIRA_LOGGING_H

#include <android/log.h>
#include <string>
#include <vector>
#include <mutex>
#include <sstream>

#define LOG_TAG "KiraCheats"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)

namespace Kira {

struct LogEntry {
    std::string timestamp;
    std::string level;
    std::string message;
};

class Logger {
public:
    static Logger& Instance() {
        static Logger instance;
        return instance;
    }

    void Log(const char* level, const std::string& msg) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_buffer.size() >= MAX_ENTRIES) {
            m_buffer.erase(m_buffer.begin());
        }
        m_buffer.push_back({ "", level, msg });
        
        if (std::string(level) == "ERROR") {
            LOGE("%s", msg.c_str());
        } else if (std::string(level) == "WARN") {
            LOGW("%s", msg.c_str());
        } else {
            LOGI("%s", msg.c_str());
        }
        m_lastMessage = msg;
    }

    std::string GetDump() {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::stringstream ss;
        for (const auto& entry : m_buffer) {
            ss << "[" << entry.level << "] " << entry.message << "\n";
        }
        return ss.str();
    }

    std::string GetLastMessage() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_lastMessage;
    }

private:
    Logger() = default;
    static constexpr size_t MAX_ENTRIES = 50;
    std::vector<LogEntry> m_buffer;
    std::string m_lastMessage;
    mutable std::mutex m_mutex;
};

} // namespace Kira

#define KIRA_LOGI(fmt, ...) do { \
    char buf[512]; \
    snprintf(buf, sizeof(buf), fmt, ##__VA_ARGS__); \
    Kira::Logger::Instance().Log("INFO", buf); \
} while(0)

#define KIRA_LOGE(fmt, ...) do { \
    char buf[512]; \
    snprintf(buf, sizeof(buf), fmt, ##__VA_ARGS__); \
    Kira::Logger::Instance().Log("ERROR", buf); \
} while(0)

#define KIRA_LOGW(fmt, ...) do { \
    char buf[512]; \
    snprintf(buf, sizeof(buf), fmt, ##__VA_ARGS__); \
    Kira::Logger::Instance().Log("WARN", buf); \
} while(0)

#endif // KIRA_LOGGING_H
