#ifndef KIRA_STATE_H
#define KIRA_STATE_H

#include <cstdint>
#include <dlfcn.h>
#include "kira_symbols.h"
#include "kira_logging.h"

namespace Kira {

enum class SafetyClass {
    SAFE_ANYTIME,
    GAMEPLAY_ONLY,
    PLAYER_REQUIRED,
    VEHICLE_REQUIRED,
    WORLD_REQUIRED,
    DANGEROUS_DIRECT_NATIVE
};

class GameState {
public:
    static GameState& Instance() {
        static GameState instance;
        return instance;
    }

    void Init(uintptr_t gameBaseAddress) {
        m_gameBase = gameBaseAddress;
        m_safeMode = true; // Enabled by default
    }

    void SetSafeMode(bool enabled) {
        m_safeMode = enabled;
        KIRA_LOGI("Safe Mode set to: %s", enabled ? "ENABLED" : "DISABLED");
    }

    bool IsSafeMode() const { return m_safeMode; }

    bool IsGameReady() const {
        if (!m_gameBase) return false;
        return true;
    }

    bool IsPlayerValid() const {
        if (!m_gameBase) return false;
        using FnFindPlayerPed = void* (*)(int);
        FnFindPlayerPed fnFind = reinterpret_cast<FnFindPlayerPed>(dlsym(RTLD_DEFAULT, "_Z13FindPlayerPedi"));
        if (!fnFind) {
            fnFind = reinterpret_cast<FnFindPlayerPed>(m_gameBase + 0x4af7d4);
        }
        if (fnFind) {
            void* player = fnFind(-1);
            return (player != nullptr);
        }
        return false;
    }

    bool IsVehicleValid() const {
        return IsPlayerValid();
    }

    bool CanExecuteCheat(SafetyClass safetyClass, bool isSymbolValid) const {
        if (!isSymbolValid) {
            KIRA_LOGW("Cheat execution rejected: Symbol invalid");
            return false;
        }

        if (m_safeMode && safetyClass == SafetyClass::DANGEROUS_DIRECT_NATIVE) {
            KIRA_LOGW("Cheat execution rejected: Safe Mode active for dangerous cheat");
            return false;
        }

        switch (safetyClass) {
            case SafetyClass::SAFE_ANYTIME:
                return true;
            case SafetyClass::GAMEPLAY_ONLY:
            case SafetyClass::WORLD_REQUIRED:
                return IsGameReady();
            case SafetyClass::PLAYER_REQUIRED:
                return IsPlayerValid();
            case SafetyClass::VEHICLE_REQUIRED:
                return IsVehicleValid();
            case SafetyClass::DANGEROUS_DIRECT_NATIVE:
                return IsGameReady() && IsPlayerValid();
            default:
                return false;
        }
    }

private:
    GameState() : m_gameBase(0), m_safeMode(true) {}
    uintptr_t m_gameBase;
    bool m_safeMode;
};

} // namespace Kira

#endif // KIRA_STATE_H
