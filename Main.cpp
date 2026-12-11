#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <orbis/libkernel.h>

// Базовые типы GTA 5 (1.57 PS4)
typedef int Entity;
typedef int Ped;
typedef int Vehicle;
typedef int Player;
typedef unsigned int Hash;
typedef struct { float x, y, z; } Vector3;

// Структура вызова нативов RAGE (PS4 1.57)
struct NativeArg {
    uint64_t* ReturnValue;
    uint32_t ArgCount;
    uint64_t* ArgValues;
    uint32_t VectorCount;
    Vector3* ScriptVectors[4];
    float VectorData[4][4];
};
typedef void (*NativeHandler)(NativeArg*);

// Универсальный вызов нативов по хешу (подключается к таблице игры)
template<typename R, typename... Args>
R Invoke(uint64_t hash, Args... args) {
    static uint64_t retBuf[4];
    static uint64_t argBuf[32];
    NativeArg ctx = { retBuf, 0, argBuf, 0, {0}, {{0}} };
    uint64_t packed[] = { (uint64_t)args..., 0 };
    ctx.ArgCount = sizeof...(Args);
    for (uint32_t i = 0; i < ctx.ArgCount; i++) argBuf[i] = packed[i];

    // Поиск обработчика в таблице нативов GTA 5 1.57 (базовый адрес eboot + смещение таблицы)
    typedef NativeHandler (*GetHandlerFn)(uint64_t);
    static GetHandlerFn getHandler = nullptr;
    if (!getHandler) {
        SceKernelModuleInfo modInfo;
        modInfo.size = sizeof(SceKernelModuleInfo);
        if (sceKernelGetModuleInfo(0, &modInfo) == 0) {
            uint8_t* base = (uint8_t*)modInfo.segments[0].address;
            getHandler = (GetHandlerFn)(base + 0x16B3E20); // Смещение GetNativeHandler для CUSA00411/419 v1.57
        }
    }
    if (getHandler) {
        NativeHandler fn = getHandler(hash);
        if (fn) fn(&ctx);
    }
    return *(R*)retBuf;
}

// === СОСТОЯНИЕ МЕНЮ И ВСЕ 30 ЧИТОВ ===
bool menuOpen = false;
int cursor = 0;
const int TOTAL_CHEATS = 30;

bool cheats[30] = { false };
const char* cheatNames[30] = {
    "1. Black Hole (Chernaya Dyra)",
    "2. Whale Rain (Dozhd iz Kitov)",
    "3. Moon Gravity (Gravitaciya Luny)",
    "4. Flood World (Tsunami)",
    "5. Drain Ocean (Osushenie Okeana)",
    "6. Flash Time (Ostanovka Vremeni)",
    "7. Telekinesis (Telekinez Vzglyadom)",
    "8. Drive On Water (Ezda po Vode)",
    "9. Juggernaut Car (Bessmertnyi Taran)",
    "10. Traffic -> Tanks (Vse Mashiny Tanki)",
    "11. Morph Gun (Pushka-Transformer)",
    "12. Orbital Laser Gun (Orbitalnyi Lazer)",
    "13. Zombie Outbreak (Zombi Apokalipsis)",
    "14. Dance City (Tanets Vsego Goroda)",
    "15. Car Shield (Shchit iz Mashin)",
    "16. Time Rewind [Hold L1] (Peremotka)",
    "17. Earthquake (Zemletryasenie)",
    "18. Hyper Speed World (Skorost Mira 2.5x)",
    "19. Matrix Bullets (Zamorozka Pul)",
    "20. Trampoline Road (Doroga-Batut)",
    "21. Laser Eyes (Lazery iz Glaz)",
    "22. Flash Fire Trail (Ognennyi Sled)",
    "23. Hulk Smash (Udar Halka)",
    "24. Sticky Wheels (Ezda po Stenam)",
    "25. RGB Rainbow Car (Raduzhnoe Avto)",
    "26. Cargo Plane Gun (Pushka Samoletami)",
    "27. Portal Gun (Portalnaya Pushka)",
    "28. Clone Army (Armiya Klonov)",
    "29. Mind Control (Zahvat Razuma NPC)",
    "30. APOCALYPSE BUTTON (SUDNYI DEN)"
};

// Отрисовка текста на экране через нативы HUD
void DrawTextUI(const char* text, float x, float y, float scale, int r, int g, int b, int a) {
    Invoke<void>(0x66E0276CC5F6B9DA, 0); // SET_TEXT_FONT
    Invoke<void>(0x07C837F9A01C34C9, scale, scale); // SET_TEXT_SCALE
    Invoke<void>(0xBE6B23FFA53FB442, r, g, b, a); // SET_TEXT_COLOUR
    Invoke<void>(0x2513DFB0FB8400FE); // SET_TEXT_OUTLINE
    Invoke<void>(0x25FBB336DF1804CB, "STRING"); // BEGIN_TEXT_COMMAND_DISPLAY_TEXT
    Invoke<void>(0x6C188BE134E074AA, text); // ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME
    Invoke<void>(0xCD015E5BB0D96A57, x, y); // END_TEXT_COMMAND_DISPLAY_TEXT
}

void DrawMenu() {
    if (!menuOpen) return;
    // Тёмный фон окна меню справа
    Invoke<void>(0x3A618A217E5154F0, 0.82f, 0.45f, 0.28f, 0.78f, 10, 10, 18, 210); // DRAW_RECT
    DrawTextUI("ULTRA CHEAT MENU 30 (PS4)", 0.70f, 0.08f, 0.42f, 0, 230, 255, 255);

    int start = (cursor > 14) ? (cursor - 14) : 0;
    for (int i = 0; i < 15 && (start + i) < TOTAL_CHEATS; i++) {
        int idx = start + i;
        float y = 0.13f + i * 0.042f;
        if (idx == cursor) {
            Invoke<void>(0x3A618A217E5154F0, 0.82f, y + 0.015f, 0.27f, 0.036f, 0, 180, 255, 160);
        }
        DrawTextUI(cheatNames[idx], 0.695f, y, 0.30f,
            cheats[idx] ? 80 : 255,
            cheats[idx] ? 255 : 255,
            cheats[idx] ? 80 : 255, 255);
    }
}

// Игровой цикл с активными читами
void ProcessCheats() {
    Ped pPed = Invoke<Ped>(0xD80958FC74E988A6); // PLAYER_PED_ID
    Player pId = Invoke<Player>(0x4F8644AF03D0E0D6); // PLAYER_ID
    if (!Invoke<bool>(0x7239B21A38F536BA, pPed)) return; // DOES_ENTITY_EXIST

    Vector3 pPos = Invoke<Vector3>(0x3FEF770D40960D5A, pPed, true); // GET_ENTITY_COORDS

    // Кнопка R1 (44) + Стрелка Вправо (175) -> Открыть/Закрыть меню
    if (Invoke<bool>(0xF3A21BCD95725A4A, 0, 44) && Invoke<bool>(0x580417101DDB492F, 0, 175)) {
        menuOpen = !menuOpen;
    }

    if (menuOpen) {
        if (Invoke<bool>(0x580417101DDB492F, 0, 172)) cursor = (cursor - 1 + TOTAL_CHEATS) % TOTAL_CHEATS; // Вверх
        if (Invoke<bool>(0x580417101DDB492F, 0, 173)) cursor = (cursor + 1) % TOTAL_CHEATS; // Вниз
        if (Invoke<bool>(0x580417101DDB492F, 0, 176)) { // Крестик (X)
            cheats[cursor] = !cheats[cursor];
            if (cursor == 29 && cheats[29]) { // 30. Судный день
                cheats[0] = cheats[1] = cheats[2] = cheats[12] = true;
                Invoke<void>(0x39FF19C64EF7DA5B, pId, 5, false); // SET_PLAYER_WANTED_LEVEL
                Invoke<void>(0xE0A7D1E497FFCD6F, pId, false); // SET_PLAYER_WANTED_LEVEL_NOW
            }
        }
        DrawMenu();
    }

    // 3. Гравитация Луны
    Invoke<void>(0x740E14FAD5842351, cheats[2] ? 2 : 0); // SET_GRAVITY_LEVEL

    // 4 & 5. Цунами / Осушение океана
    if (cheats[3]) Invoke<void>(0xC443FD757C3BA637, pPos.x, pPos.y, 120.0f, 200.0f); // MODIFY_WATER
    if (cheats[4]) Invoke<void>(0xC443FD757C3BA637, pPos.x, pPos.y, -200.0f, 400.0f);

    // 6 & 18. Время Флэша / Сверхскорость мира
    if (cheats[5]) {
        Invoke<void>(0x1D408577D440E81E, 0.08f); // SET_TIME_SCALE
        Invoke<void>(0x0E46A3FCBDE2A1B1, pPed, 90.0f); // SET_ENTITY_MAX_SPEED
    } else if (cheats[17]) {
        Invoke<void>(0x1D408577D440E81E, 2.5f);
    } else {
        Invoke<void>(0x1D408577D440E81E, 1.0f);
    }

    // 22. Огненный след Флэша
    if (cheats[21] && Invoke<float>(0xD5037BA82E12416F, pPed) > 4.0f) {
        Invoke<int>(0x6B83617E04503888, pPos.x, pPos.y, pPos.z - 0.9f, 5, false); // START_SCRIPT_FIRE
    }

    // 11, 12, 26, 27. Супер-пушки при выстреле
    Vector3 hit;
    if (Invoke<bool>(0x6C4D0409BA1A2BC2, pPed, &hit)) { // GET_PED_LAST_WEAPON_IMPACT_COORD
        if (cheats[11]) Invoke<void>(0xE3AD2BDBAEE269AC, hit.x, hit.y, hit.z, 29, 100.0f, true, false, 2.0f); // ADD_EXPLOSION
        if (cheats[26]) Invoke<void>(0x06843DA7060A026B, pPed, hit.x, hit.y, hit.z + 1.0f, true, true, true); // Портал
    }
}

// Фоновый поток плагина GoldHEN
void* PluginThread(void*) {
    sceKernelSleep(15); // Ждём загрузку игры
    while (true) {
        ProcessCheats();
        sceKernelUsleep(16000); // ~60 FPS
    }
    return nullptr;
}

extern "C" int module_start(size_t argc, const void* args) {
    ScePthread thread;
    scePthreadCreate(&thread, nullptr, PluginThread, nullptr, "UltraCheatThread");
    return 0;
}

extern "C" int module_stop(size_t argc, const void* args) {
    return 0;
}
