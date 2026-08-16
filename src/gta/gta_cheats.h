#ifndef GTA_CHEATS_H
#define GTA_CHEATS_H

#include <cstdint>
#include <string>
#include "../kira/kira_symbols.h"
#include "../kira/kira_state.h"
#include "../kira/kira_queue.h"
#include "../kira/kira_logging.h"

namespace GTA {

class Cheats {
public:
    static Cheats& Instance() {
        static Cheats instance;
        return instance;
    }

    void Init(uintptr_t gameBaseAddress, uintptr_t (*amlGetSym)(void*, const char*), void* pGameLib) {
        m_gameBase = gameBaseAddress;
        m_getSym = amlGetSym;
        m_pGame = pGameLib;

        ResolveCheatSymbols();
    }

    // Individual Cheats with Symbol Guard
    bool TriggerHealthMoneyArmor() {
        return ExecuteCheat(1, "MoneyArmourHealth", "_ZN6CCheat22MoneyArmourHealthCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerFastTime() {
        return ExecuteCheat(90, "FastTime", "_ZN6CCheat13FastTimeCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerSlowTime() {
        return ExecuteCheat(91, "SlowTime", "_ZN6CCheat13SlowTimeCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerApache() {
        return ExecuteCheat(41, "Apache", "_ZN6CCheat11ApacheCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerRhino() {
        return ExecuteCheat(42, "Rhino", "_ZN6CCheat9TankCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerHydra() {
        return ExecuteCheat(43, "Hydra", "_ZN6CCheat11FlyboyCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWeaponSet1() {
        return ExecuteCheat(10, "WeaponSet1", "_ZN6CCheat12WeaponCheat1Ev", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWeaponSet2() {
        return ExecuteCheat(11, "WeaponSet2", "_ZN6CCheat12WeaponCheat2Ev", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWeaponSet3() {
        return ExecuteCheat(12, "WeaponSet3", "_ZN6CCheat12WeaponCheat3Ev", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerNeverWanted() {
        return ExecuteCheat(20, "NeverWanted", "_ZN6CCheat14NotWantedCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWantedLevelUp() {
        return ExecuteCheat(21, "WantedLevelUp", "_ZN6CCheat18WantedLevelUpCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWantedLevelDown() {
        return ExecuteCheat(22, "WantedLevelDown", "_ZN6CCheat20WantedLevelDownCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerJetpack() {
        return ExecuteCheat(30, "Jetpack", "_ZN6CCheat12JetpackCheatEv", Kira::SafetyClass::GAMEPLAY_ONLY);
    }

    bool TriggerWeatherExtraSunny() {
        return ExecuteCheat(50, "WeatherExtraSunny", "_ZN6CCheat22ExtraSunnyWeatherCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerWeatherSunny() {
        return ExecuteCheat(51, "WeatherSunny", "_ZN6CCheat17SunnyWeatherCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerWeatherCloudy() {
        return ExecuteCheat(52, "WeatherCloudy", "_ZN6CCheat18CloudyWeatherCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerWeatherRainy() {
        return ExecuteCheat(53, "WeatherRainy", "_ZN6CCheat17RainyWeatherCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool TriggerWeatherFoggy() {
        return ExecuteCheat(54, "WeatherFoggy", "_ZN6CCheat17FoggyWeatherCheatEv", Kira::SafetyClass::SAFE_ANYTIME);
    }

    bool IsSymbolAvailable(const std::string& symbolMangled) const {
        return Kira::SymbolResolver::Instance().IsSymbolResolved(symbolMangled);
    }

private:
    Cheats() : m_gameBase(0), m_getSym(nullptr), m_pGame(nullptr) {}

    void ResolveCheatSymbols() {
        if (!m_getSym || !m_pGame) return;

        // Resolve symbols silently for guard check
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat22MoneyArmourHealthCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat13FastTimeCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat13SlowTimeCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat11ApacheCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat10RhinoCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat10HydraCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat12WeaponSet1Ev", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat12WeaponSet2Ev", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat12WeaponSet3Ev", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat16NeverWantedCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat14WantedLevelUpEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat16WantedLevelDownEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat12JetpackCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat20ExtraSunnyWeatherCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat15SunnyWeatherCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat16CloudyWeatherCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat15RainyWeatherCheatEv", m_getSym, m_pGame);
        Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CCheat15FoggyWeatherCheatEv", m_getSym, m_pGame);
    }

    bool ExecuteCheat(int cheatId, const std::string& name, const std::string& symbol, Kira::SafetyClass safetyClass) {
        uintptr_t addr = Kira::SymbolResolver::Instance().ResolveSymbol(symbol, m_getSym, m_pGame);
        
        bool isSymbolValid = (addr != 0);
        if (!Kira::GameState::Instance().CanExecuteCheat(safetyClass, isSymbolValid)) {
            KIRA_LOGE("Cheat '%s' rejected by GameState / Symbol Guard", name.c_str());
            return false;
        }

        using CheatFn = void(*)();
        CheatFn fn = reinterpret_cast<CheatFn>(addr);

        return Kira::CheatQueue::Instance().Enqueue(cheatId, name, safetyClass, [fn, name]() {
            KIRA_LOGI("Executing direct CCheat function for '%s'...", name.c_str());
            fn();
        });
    }

    uintptr_t m_gameBase;
    uintptr_t (*m_getSym)(void*, const char*);
    void* m_pGame;
};

} // namespace GTA

#endif // GTA_CHEATS_H
