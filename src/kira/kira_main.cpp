#include <jni.h>
#include <dlfcn.h>
#include <unistd.h>
#include "kira_logging.h"
#include "kira_symbols.h"
#include "kira_state.h"
#include "kira_queue.h"
#include "../gta/gta_cheats.h"
#include "../gta/gta_map.h"
#include "../gta/gta_teleport.h"

static uintptr_t g_libGameBase = 0;
static void* g_amlHandle = nullptr;
static void* g_pGameLib = nullptr;
typedef uintptr_t (*FnGetSym)(void*, const char*);
static FnGetSym g_amlGetSym = nullptr;

// AML Frame Callback called on main game thread loop
extern "C" void OnFrameTick() {
    Kira::CheatQueue::Instance().ProcessQueueOnGameTick();
}

#include <cstdio>
#include <cstring>

static uintptr_t GetModuleBase(const char* moduleName) {
    FILE* fp = fopen("/proc/self/maps", "r");
    if (!fp) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, moduleName)) {
            uintptr_t start = 0;
            if (sscanf(line, "%lx-", &start) == 1) {
                base = start;
                break;
            }
        }
    }
    fclose(fp);
    return base;
}

// JNI Bridge Functions
extern "C" JNIEXPORT jboolean JNICALL
Java_com_kira_cheats_KiraBridge_nativeResetGameSpeed(JNIEnv* env, jclass clazz) {
    float* pTimeScale = reinterpret_cast<float*>(dlsym(RTLD_DEFAULT, "_ZN6CTimer13ms_fTimeScaleE"));
    if (!pTimeScale && g_libGameBase) {
        pTimeScale = reinterpret_cast<float*>(g_libGameBase + 0xa1a35c);
    }
    if (pTimeScale) {
        *pTimeScale = 1.0f;
    }
    bool* pSlowMo = reinterpret_cast<bool*>(dlsym(RTLD_DEFAULT, "_ZN6CTimer17bSlowMotionActiveE"));
    if (!pSlowMo && g_libGameBase) {
        pSlowMo = reinterpret_cast<bool*>(g_libGameBase + 0xa1a37a);
    }
    if (pSlowMo) {
        *pSlowMo = false;
    }
    KIRA_LOGI("Game speed reset to normal (1.0x)");
    return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_kira_cheats_KiraBridge_nativeTriggerCheat(JNIEnv* env, jclass clazz, jint cheatId) {
    switch (cheatId) {
        case 1:  return GTA::Cheats::Instance().TriggerHealthMoneyArmor();
        case 10: return GTA::Cheats::Instance().TriggerWeaponSet1();
        case 11: return GTA::Cheats::Instance().TriggerWeaponSet2();
        case 12: return GTA::Cheats::Instance().TriggerWeaponSet3();
        case 20: return GTA::Cheats::Instance().TriggerNeverWanted();
        case 21: return GTA::Cheats::Instance().TriggerWantedLevelUp();
        case 22: return GTA::Cheats::Instance().TriggerWantedLevelDown();
        case 30: return GTA::Cheats::Instance().TriggerJetpack();
        case 41: return GTA::Cheats::Instance().TriggerApache();
        case 42: return GTA::Cheats::Instance().TriggerRhino();
        case 43: return GTA::Cheats::Instance().TriggerHydra();
        case 50: return GTA::Cheats::Instance().TriggerWeatherExtraSunny();
        case 51: return GTA::Cheats::Instance().TriggerWeatherSunny();
        case 52: return GTA::Cheats::Instance().TriggerWeatherCloudy();
        case 53: return GTA::Cheats::Instance().TriggerWeatherRainy();
        case 54: return GTA::Cheats::Instance().TriggerWeatherFoggy();
        case 90: return GTA::Cheats::Instance().TriggerFastTime();
        case 91: return GTA::Cheats::Instance().TriggerSlowTime();
        case 110: return GTA::Map::Instance().RevealFullMap();
        default:
            KIRA_LOGW("Unknown cheat ID %d requested from UI", cheatId);
            return false;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_kira_cheats_KiraBridge_nativeTeleportTo(JNIEnv* env, jclass clazz, jfloat x, jfloat y, jfloat z, jstring jname) {
    const char* name = env->GetStringUTFChars(jname, nullptr);
    bool result = GTA::Teleport::Instance().TeleportTo(x, y, z, name ? name : "Target");
    if (name) env->ReleaseStringUTFChars(jname, name);
    return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_kira_cheats_KiraBridge_nativeReturnToPreviousLocation(JNIEnv* env, jclass clazz) {
    return GTA::Teleport::Instance().ReturnToPreviousLocation();
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_kira_cheats_KiraBridge_nativeTeleportToWaypoint(JNIEnv* env, jclass clazz) {
    return GTA::Teleport::Instance().TeleportToWaypoint();
}

extern "C" JNIEXPORT void JNICALL
Java_com_kira_cheats_KiraBridge_nativeSetSafeMode(JNIEnv* env, jclass clazz, jboolean enabled) {
    Kira::GameState::Instance().SetSafeMode(enabled);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_kira_cheats_KiraBridge_nativeGetDebugDump(JNIEnv* env, jclass clazz) {
    std::string dump = "=== KiraCheats v1.3 Debug Info ===\n";
    dump += "Target Game: GTA SA 2.11.311 ARM64\n";
    dump += "libGame.so Base: 0x" + std::to_string(g_libGameBase) + "\n";
    dump += "Safe Mode: " + std::string(Kira::GameState::Instance().IsSafeMode() ? "ENABLED" : "DISABLED") + "\n";
    dump += "Resolved Symbols: " + std::to_string(Kira::SymbolResolver::Instance().GetResolvedCount()) + "\n";
    dump += "Failed Symbols: " + std::to_string(Kira::SymbolResolver::Instance().GetFailedCount()) + "\n";
    dump += "Failed Symbol Names: " + Kira::SymbolResolver::Instance().GetFailedSymbolsList() + "\n";
    dump += "Queue Size: " + std::to_string(Kira::CheatQueue::Instance().GetQueueSize()) + "\n";
    dump += "Last Cheat ID: " + std::to_string(Kira::CheatQueue::Instance().GetLastExecutedCheatId()) + "\n";
    dump += "Last Result: " + Kira::CheatQueue::Instance().GetLastExecutionResult() + "\n\n";
    dump += "=== Log Diagnostic Buffer ===\n";
    dump += Kira::Logger::Instance().GetDump();

    return env->NewStringUTF(dump.c_str());
}

// JNI Entry Point
JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* reserved) {
    KIRA_LOGI("KiraCheats: Bundled APK entry detected; starting KiraCheats v1.3.");

    // === 1. Resolve libGame.so base address FIRST ===
    g_libGameBase = GetModuleBase("libGame.so");
    g_pGameLib = dlopen("libGame.so", RTLD_LAZY | RTLD_NOLOAD);
    if (!g_pGameLib) {
        g_pGameLib = dlopen("libGame.so", RTLD_LAZY);
    }
    if (g_libGameBase == 0 && g_pGameLib) {
        g_libGameBase = reinterpret_cast<uintptr_t>(g_pGameLib);
    }

    if (g_libGameBase != 0) {
        KIRA_LOGI("KiraCheats: GTASA libGame.so found at 0x%lX", (unsigned long)g_libGameBase);
    } else {
        KIRA_LOGE("KiraCheats: Failed to locate libGame.so!");
    }

    // === 2. Resolve AML Interface ===
    g_amlHandle = dlopen("libAML.so", RTLD_LAZY | RTLD_NOLOAD);
    if (g_amlHandle) {
        g_amlGetSym = reinterpret_cast<FnGetSym>(dlsym(g_amlHandle, "AML_GetSym"));
    }

    // === 3. Initialize Engine Modules ===
    Kira::Logger::Instance().Log("INFO", "Initializing KiraCheats v1.3 native components...");
    Kira::SymbolResolver::Instance().Init(g_libGameBase, g_amlHandle);
    Kira::GameState::Instance().Init(g_libGameBase);
    Kira::CheatQueue::Instance().Init(500); // 500ms debounce
    GTA::Cheats::Instance().Init(g_libGameBase, g_amlGetSym, g_pGameLib);
    GTA::Map::Instance().Init(g_libGameBase, g_amlGetSym, g_pGameLib);
    GTA::Teleport::Instance().Init(g_libGameBase, g_amlGetSym, g_pGameLib);

    KIRA_LOGI("KiraCheats: Native modules initialized.");

    // === 4. Invoke KiraBridge.initAutoShow() to start UI overlay ===
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK && env) {
        KIRA_LOGI("KiraCheats: JNI env OK. Looking for com.kira.cheats.KiraBridge in classes4.dex...");
        jclass bridgeClazz = env->FindClass("com/kira/cheats/KiraBridge");
        if (env->ExceptionCheck()) {
            KIRA_LOGE("KiraCheats: EXCEPTION during FindClass('KiraBridge')! classes4.dex may not be loaded.");
            env->ExceptionDescribe();
            env->ExceptionClear();
            bridgeClazz = nullptr;
        }
        if (bridgeClazz) {
            KIRA_LOGI("KiraCheats: KiraBridge class FOUND. Getting initAutoShow()...");
            jmethodID autoShowMethod = env->GetStaticMethodID(bridgeClazz, "initAutoShow", "()V");
            if (env->ExceptionCheck()) {
                KIRA_LOGE("KiraCheats: EXCEPTION getting initAutoShow method!");
                env->ExceptionDescribe();
                env->ExceptionClear();
                autoShowMethod = nullptr;
            }
            if (autoShowMethod) {
                env->CallStaticVoidMethod(bridgeClazz, autoShowMethod);
                if (env->ExceptionCheck()) {
                    KIRA_LOGE("KiraCheats: EXCEPTION calling initAutoShow()!");
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                } else {
                    KIRA_LOGI("KiraCheats: initAutoShow() invoked OK. UI overlay will appear when Activity resumes.");
                }
            } else {
                KIRA_LOGE("KiraCheats: initAutoShow method NOT FOUND on KiraBridge!");
            }
        } else {
            KIRA_LOGE("KiraCheats: KiraBridge class NOT FOUND. classes4.dex is missing or not loaded!");
        }
    } else {
        KIRA_LOGE("KiraCheats: Failed to get JNI env in JNI_OnLoad!");
    }

    KIRA_LOGI("KiraCheats v1.3 bundled ARM64 loaded successfully.");
    return JNI_VERSION_1_6;
}
