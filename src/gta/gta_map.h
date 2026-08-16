#ifndef GTA_MAP_H
#define GTA_MAP_H

#include <cstdint>
#include <cstring>
#include "../kira/kira_symbols.h"
#include "../kira/kira_state.h"
#include "../kira/kira_queue.h"
#include "../kira/kira_logging.h"

namespace GTA {

class Map {
public:
    static Map& Instance() {
        static Map instance;
        return instance;
    }

    void Init(uintptr_t gameBaseAddress, uintptr_t (*amlGetSym)(void*, const char*), void* pGameLib) {
        m_gameBase = gameBaseAddress;
        m_getSym = amlGetSym;
        m_pGame = pGameLib;
        m_runtimeVerifiedVisually = false; // Strict Rule: Only true after visual in-game radar confirmation
    }

    bool RevealFullMap() {
        if (!Kira::GameState::Instance().IsGameReady()) {
            KIRA_LOGE("Map reveal rejected: Game state not ready");
            return false;
        }

        uint8_t* pZonesVisited = reinterpret_cast<uint8_t*>(dlsym(RTLD_DEFAULT, "_ZN9CTheZones12ZonesVisitedE"));
        uint32_t* pZonesRevealed = reinterpret_cast<uint32_t*>(dlsym(RTLD_DEFAULT, "_ZN9CTheZones13ZonesRevealedE"));

        if (!pZonesVisited && m_gameBase) {
            pZonesVisited = reinterpret_cast<uint8_t*>(m_gameBase + 0xA59D7A);
        }
        if (!pZonesRevealed && m_gameBase) {
            pZonesRevealed = reinterpret_cast<uint32_t*>(m_gameBase + 0xA59DE0);
        }

        if (pZonesVisited && pZonesRevealed) {
            std::memset(pZonesVisited, 1, 100);
            *pZonesRevealed = 100;
            KIRA_LOGI("Full map revealed successfully via CTheZones");
            return true;
        }

        KIRA_LOGW("Map reveal symbols not available in current game state");
        return false;
    }

    bool IsRuntimeVerifiedVisually() const { return m_runtimeVerifiedVisually; }
    void SetRuntimeVerifiedVisually(bool verified) { m_runtimeVerifiedVisually = verified; }

private:
    Map() : m_gameBase(0), m_getSym(nullptr), m_pGame(nullptr), m_runtimeVerifiedVisually(false) {}
    uintptr_t m_gameBase;
    uintptr_t (*m_getSym)(void*, const char*);
    void* m_pGame;
    bool m_runtimeVerifiedVisually;
};

} // namespace GTA

#endif // GTA_MAP_H
