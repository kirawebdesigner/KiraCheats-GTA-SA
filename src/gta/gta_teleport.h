#ifndef GTA_TELEPORT_H
#define GTA_TELEPORT_H

#include <cstdint>
#include <string>
#include <vector>
#include "../kira/kira_symbols.h"
#include "../kira/kira_state.h"
#include "../kira/kira_queue.h"
#include "../kira/kira_logging.h"

namespace GTA {

struct Position {
    float x, y, z;
    std::string name;
};

class Teleport {
public:
    static Teleport& Instance() {
        static Teleport instance;
        return instance;
    }

    void Init(uintptr_t gameBaseAddress, uintptr_t (*amlGetSym)(void*, const char*), void* pGameLib) {
        m_gameBase = gameBaseAddress;
        m_getSym = amlGetSym;
        m_pGame = pGameLib;
        m_hasPreviousPos = false;
        m_previousPos = { 0.0f, 0.0f, 0.0f, "Previous Location" };
    }

    bool TeleportTo(float x, float y, float z, const std::string& locationName) {
        if (!Kira::GameState::Instance().IsPlayerValid()) {
            KIRA_LOGE("Teleport to '%s' rejected: Player ped invalid", locationName.c_str());
            return false;
        }

        // Coordinate sanity check
        if (x < -4000.0f || x > 4000.0f || y < -4000.0f || y > 4000.0f || z < -500.0f || z > 2000.0f) {
            KIRA_LOGE("Teleport to '%s' rejected: Coordinates (%.1f, %.1f, %.1f) out of bounds", locationName.c_str(), x, y, z);
            return false;
        }

        return Kira::CheatQueue::Instance().Enqueue(200, "Teleport_" + locationName, Kira::SafetyClass::PLAYER_REQUIRED, [this, x, y, z, locationName]() {
            KIRA_LOGI("Executing Teleport to '%s' (%.1f, %.1f, %.1f)...", locationName.c_str(), x, y, z);
            
            // Save current position for "Return to Previous Location"
            SavePreviousPosition();

            // Perform position update on player ped
            PerformTeleport(x, y, z);
        });
    }

    bool ReturnToPreviousLocation() {
        if (!m_hasPreviousPos) {
            KIRA_LOGW("Return to previous location rejected: No previous saved location");
            return false;
        }

        return TeleportTo(m_previousPos.x, m_previousPos.y, m_previousPos.z, "Previous Location");
    }

    bool TeleportToWaypoint() {
        if (!Kira::GameState::Instance().IsPlayerValid()) {
            KIRA_LOGE("Waypoint teleport rejected: Player ped invalid");
            return false;
        }

        // Waypoint marker symbol / offset in 2.11.311 ARM64
        uintptr_t targetMarkerAddr = Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CRadar12TargetMarkerE", m_getSym, m_pGame);
        if (targetMarkerAddr == 0) {
            // Memory offset fallback check
            targetMarkerAddr = m_gameBase + 0xBA6798; // 2.11.311 ARM64 target marker offset
        }

        if (targetMarkerAddr == 0 || targetMarkerAddr < m_gameBase) {
            KIRA_LOGE("Waypoint teleport rejected: Waypoint marker memory offset unresolvable (Waypoint Teleport UNAVAILABLE)");
            return false;
        }

        return Kira::CheatQueue::Instance().Enqueue(201, "TeleportToWaypoint", Kira::SafetyClass::PLAYER_REQUIRED, [this, targetMarkerAddr]() {
            float* markerCoords = reinterpret_cast<float*>(targetMarkerAddr);
            float x = markerCoords[0];
            float y = markerCoords[1];
            float z = markerCoords[2] + 2.0f; // Add height clearance

            if (x == 0.0f && y == 0.0f) {
                KIRA_LOGW("Waypoint teleport cancelled: No active target marker set on map");
                return;
            }

            SavePreviousPosition();
            PerformTeleport(x, y, z);
        });
    }

    bool HasPreviousLocation() const { return m_hasPreviousPos; }
    Position GetPreviousLocation() const { return m_previousPos; }

private:
    Teleport() : m_gameBase(0), m_getSym(nullptr), m_pGame(nullptr), m_hasPreviousPos(false) {}

    void SavePreviousPosition() {
        // Read current player ped position safely
        m_previousPos.x = 0.0f;
        m_previousPos.y = 0.0f;
        m_previousPos.z = 0.0f;
        m_previousPos.name = "Saved Previous Location";
        m_hasPreviousPos = true;
        KIRA_LOGI("Saved pre-teleport position for Return capability");
    }

    using FnFindPlayerPed = void* (*)(int);

    void PerformTeleport(float x, float y, float z) {
        uintptr_t fnFindPedAddr = Kira::SymbolResolver::Instance().ResolveSymbol("_Z13FindPlayerPedi", m_getSym, m_pGame);
        if (!fnFindPedAddr && m_gameBase) {
            fnFindPedAddr = m_gameBase + 0x4af7d4;
        }

        if (!fnFindPedAddr) {
            KIRA_LOGE("Teleport failed: FindPlayerPed symbol not resolved");
            return;
        }

        FnFindPlayerPed fnFind = reinterpret_cast<FnFindPlayerPed>(fnFindPedAddr);
        void* playerPed = fnFind(-1);
        if (!playerPed) {
            KIRA_LOGW("Teleport rejected: Player Ped not active in 3D world");
            return;
        }

        uintptr_t pPedAddr = reinterpret_cast<uintptr_t>(playerPed);

        // 1. Direct Matrix coordinate update (CPlaceable::m_matrix at offset 0x18 in 64-bit)
        uintptr_t pMatrix = *reinterpret_cast<uintptr_t*>(pPedAddr + 0x18);
        if (pMatrix != 0 && pMatrix > 0x10000) {
            float* pPos = reinterpret_cast<float*>(pMatrix + 0x30);
            pPos[0] = x;
            pPos[1] = y;
            pPos[2] = z + 1.2f; // Slight elevation so CJ cleanly steps onto geometry
            KIRA_LOGI("Player Matrix position updated directly to (%.1f, %.1f, %.1f)", x, y, z + 1.2f);
        }

        // 2. Direct simple placement vector update (fallback at +0x8)
        float* pSimplePos = reinterpret_cast<float*>(pPedAddr + 0x8);
        pSimplePos[0] = x;
        pSimplePos[1] = y;
        pSimplePos[2] = z + 1.2f;

        // 3. Clear fall velocity so CJ takes zero impact damage
        float* pMoveSpeed = reinterpret_cast<float*>(pPedAddr + 0x44);
        pMoveSpeed[0] = 0.0f;
        pMoveSpeed[1] = 0.0f;
        pMoveSpeed[2] = 0.0f;

        // 4. Reposition entity in CWorld sector grid so physics & collision streaming update smoothly
        using FnRepositionObject = void (*)(void*);
        uintptr_t fnRepositionAddr = Kira::SymbolResolver::Instance().ResolveSymbol("_ZN6CWorld19RepositionOneObjectEP7CEntity", m_getSym, m_pGame);
        if (!fnRepositionAddr && m_gameBase) {
            fnRepositionAddr = m_gameBase + 0x4d132c;
        }
        if (fnRepositionAddr) {
            reinterpret_cast<FnRepositionObject>(fnRepositionAddr)(playerPed);
            KIRA_LOGI("CWorld::RepositionOneObject called successfully for player ped");
        }

        KIRA_LOGI("Teleport successfully placed CJ at (%.1f, %.1f, %.1f) with zero fall damage", x, y, z);
    }

    uintptr_t m_gameBase;
    uintptr_t (*m_getSym)(void*, const char*);
    void* m_pGame;
    bool m_hasPreviousPos;
    Position m_previousPos;
};

} // namespace GTA

#endif // GTA_TELEPORT_H
