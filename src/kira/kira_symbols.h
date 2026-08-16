#ifndef KIRA_SYMBOLS_H
#define KIRA_SYMBOLS_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <mutex>
#include <dlfcn.h>
#include "kira_logging.h"

namespace Kira {

enum class SymbolStatus {
    UNTESTED,
    RESOLVED,
    FAILED
};

struct SymbolEntry {
    std::string name;
    uintptr_t address;
    SymbolStatus status;
};

class SymbolResolver {
public:
    static SymbolResolver& Instance() {
        static SymbolResolver instance;
        return instance;
    }

    void Init(uintptr_t gameBaseAddress, void* amlInterface) {
        m_gameBase = gameBaseAddress;
        m_aml = amlInterface;
        KIRA_LOGI("SymbolResolver initialized with libGame base: 0x%lX", (unsigned long)m_gameBase);
    }

    uintptr_t ResolveSymbol(const std::string& name, uintptr_t (*amlGetSym)(void*, const char*), void* pGameLib) {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        auto it = m_symbols.find(name);
        if (it != m_symbols.end()) {
            return it->second.address;
        }

        uintptr_t addr = 0;
        if (amlGetSym && pGameLib) {
            addr = amlGetSym(pGameLib, name.c_str());
        }
        if (addr == 0 && pGameLib) {
            addr = reinterpret_cast<uintptr_t>(dlsym(pGameLib, name.c_str()));
        }
        if (addr == 0) {
            addr = reinterpret_cast<uintptr_t>(dlsym(RTLD_DEFAULT, name.c_str()));
        }

        // Hardcoded offset fallback map for GTA SA 2.11.311 ARM64 (libGame.so)
        if (addr == 0 && m_gameBase != 0) {
            static const std::unordered_map<std::string, uintptr_t> s_offsetMap = {
                { "_ZN6CCheat22MoneyArmourHealthCheatEv", 0x3df5d4 },
                { "_ZN6CCheat12WeaponCheat1Ev",          0x3decb8 },
                { "_ZN6CCheat12WeaponCheat2Ev",          0x3def78 },
                { "_ZN6CCheat12WeaponCheat3Ev",          0x3df1fc },
                { "_ZN6CCheat14NotWantedCheatEv",        0x3e07dc },
                { "_ZN6CCheat18WantedLevelUpCheatEv",     0x3df630 },
                { "_ZN6CCheat20WantedLevelDownCheatEv",   0x3df6a0 },
                { "_ZN6CCheat12JetpackCheatEv",          0x3e06f4 },
                { "_ZN6CCheat9TankCheatEv",              0x3dfcc0 },
                { "_ZN6CCheat11FlyboyCheatEv",           0x3e05c8 },
                { "_ZN6CCheat11ApacheCheatEv",           0x3e0d1c },
                { "_ZN6CCheat13FastTimeCheatEv",         0x3df6e4 },
                { "_ZN6CCheat13SlowTimeCheatEv",         0x3df708 },
                { "_ZN6CCheat17SunnyWeatherCheatEv",     0x3df6bc },
                { "_ZN6CCheat22ExtraSunnyWeatherCheatEv", 0x3df6c4 },
                { "_ZN6CCheat18CloudyWeatherCheatEv",    0x3df6cc },
                { "_ZN6CCheat17RainyWeatherCheatEv",     0x3df6d4 },
                { "_ZN6CCheat17FoggyWeatherCheatEv",     0x3df6dc },
                { "_ZN6CCheat12StaminaCheatEv",          0x3e0bfc },
                { "_ZN6CCheat14ParachuteCheatEv",        0x3e06ac },
                { "_ZN6CCheat15AdrenalineCheatEv",       0x3e0a04 },
                { "_ZN6CCheat25TogglePlayerInvincibilityEv", 0x3df520 },
                { "_ZN4CPed8TeleportE7CVectorh",          0x590378 },
                { "_Z13FindPlayerPedi",                  0x4af7d4 }
            };

            auto offsetIt = s_offsetMap.find(name);
            if (offsetIt != s_offsetMap.end()) {
                addr = m_gameBase + offsetIt->second;
                KIRA_LOGI("Resolved symbol '%s' via verified offset 0x%lX -> 0x%lX", name.c_str(), (unsigned long)offsetIt->second, (unsigned long)addr);
            }
        }

        SymbolEntry entry;
        entry.name = name;
        entry.address = addr;
        if (addr != 0) {
            entry.status = SymbolStatus::RESOLVED;
            m_resolvedCount++;
            KIRA_LOGI("Resolved symbol '%s' -> 0x%lX", name.c_str(), (unsigned long)addr);
        } else {
            entry.status = SymbolStatus::FAILED;
            m_failedCount++;
            KIRA_LOGE("Failed to resolve symbol '%s'", name.c_str());
        }

        m_symbols[name] = entry;
        return addr;
    }

    bool IsSymbolResolved(const std::string& name) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_symbols.find(name);
        return (it != m_symbols.end() && it->second.status == SymbolStatus::RESOLVED);
    }

    size_t GetResolvedCount() const { return m_resolvedCount; }
    size_t GetFailedCount() const { return m_failedCount; }
    uintptr_t GetGameBase() const { return m_gameBase; }

    std::string GetFailedSymbolsList() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::string list;
        for (const auto& pair : m_symbols) {
            if (pair.second.status == SymbolStatus::FAILED) {
                if (!list.empty()) list += ", ";
                list += pair.first;
            }
        }
        return list.empty() ? "None" : list;
    }

private:
    SymbolResolver() : m_gameBase(0), m_aml(nullptr), m_resolvedCount(0), m_failedCount(0) {}
    uintptr_t m_gameBase;
    void* m_aml;
    size_t m_resolvedCount;
    size_t m_failedCount;
    std::unordered_map<std::string, SymbolEntry> m_symbols;
    mutable std::mutex m_mutex;
};

} // namespace Kira

#endif // KIRA_SYMBOLS_H
