/* AppRecipes.Menu.asi 1.6.0: an "App Recipes" page in the SleekConfig menu (F10) of GTA San Andreas 1.0 US.
 *
 * Each setting on the page is stored in the ini file of the plugin it belongs to, and that file is the only copy we use.
 * When the player changes a setting, we write it to the ini and call AppRecipes_ReadSettings in that plugin. When an ini
 * changes in another way, for example with the saturation key of HDR Output, we show the new value on the page.
 * Weapons on Straps has no AppRecipes_ReadSettings, but it reads its ini again within a second of a change.
 * SleekConfig can also save the page in a file of its own. We ignore the values it loads from that file at the start.
 *
 * The choice of bullets is in AppRecipes.Menu.ini. We apply it by writing one byte in Jolt Physics and one in BulletWorks,
 * and only when both are the builds we know.
 *
 * Dynamic Locomotion reads its ini only when the game starts. We write each new value into its settings in memory too, and
 * call the function in it that copies them to the running animation. We do this only in the build we know.
 *
 * AppRecipes.Menu.log, next to the .asi, contains the settings we added and each change. */

#include <windows.h>
#include "plugin_log.h"
#include "sleekconfig.h"
#include <stdint.h>
#include <stdlib.h>

#ifndef GAME_PROCESS_CALL
#define GAME_PROCESS_CALL 0x53E981u /* in Idle: call CGame::Process */
#endif
#define FRAMES_BETWEEN_CHECKS 60
#define FRAMES_TO_WAIT_FOR_MENU 600

typedef void(__cdecl *Function)(void);

typedef struct {
    const char *id, *label, *group, *description;
    ScType type;
    const char *plugin, *section, *key; /* the ini has the name of the plugin, next to it */
    double fallback, minimum, maximum;
    const char *options;
    uint32_t movement; /* where Dynamic Locomotion has this value, a float, or 0 for the other plugins */
} Setting;

#define HDR "AppRecipes.HdrOutput.asi"
#define AIM "AppRecipes.LockOnAim.asi"
#define DENTS "AppRecipes.DeformationGuard.asi"
#define RETRY "AppRecipes.RetryMission.asi"
#define STRAPS "G6BackGun.asi"
#define CHRISTMAS "AppRecipes.Christmas.asi"
#define MARKS "AppRecipes.BuildingMarks.asi"
#define REACH "AppRecipes.WeaponReach.asi"
#define SPEED "AppRecipes.MovementSpeed.asi"
#define MOVEMENT "DynamicLocomotion.asi"
#define MOVEMENT_BUILD 0x6B126B4Fu
#define APPLY_MOVEMENT 0x1420u /* void __cdecl ApplyCharacterSettings() */
#define MENU "AppRecipes.Menu.asi"

enum { BULLETWORKS, JOLT, BOTH };

static const Setting SETTINGS[] = {
    {"bullets", "Bullets", "Shooting",
     "BulletWorks: chips fly off what you hit. Jolt: bullets with flight time, tracers, ricochets and shots through thin "
     "walls. Shell casings, muzzle smoke and reloading stay on with every choice.",
     SC_ENUM, MENU, "Bullets", "Mode", BULLETWORKS, BULLETWORKS, BOTH, "BulletWorks|Jolt|Both", 0},
    {"aim-speed", "Lock-on aim speed", "Shooting", "How fast the right stick moves the aim around a locked target, in metres per second.",
     SC_FLOAT, AIM, "LockOnAim", "MaxSpeed", 1.5, 0.1, 5, NULL, 0},
    {"aim-crosshair", "Crosshair while locked on", "Shooting", "", SC_BOOL, AIM, "LockOnAim", "Crosshair", 1, 0, 1, NULL, 0},
    {"body-weapons", "Weapons on the body", "Shooting", "Weapons on Straps: shows the weapons that CJ carries on his back, hip and leg.",
     SC_BOOL, STRAPS, "Body", "Enabled", 1, 0, 1, NULL, 0},
    {"reach", "Take guns from the body", "Shooting",
     "CJ's hand goes to the gun on his back or hip and takes it, and puts the old one back. Aiming or shooting skips it.", SC_BOOL,
     REACH, "Reach", "Enabled", 1, 0, 1, NULL, 0},
    {"reach-speed", "Speed of taking a gun", "Shooting", "1 is normal, about half a second. 2 is twice as fast.", SC_FLOAT, REACH,
     "Reach", "Speed", 1, 0.3, 3, NULL, 0},
    {"hdr-mode", "HDR mode", "HDR",
     "Real: highlights from the light in the scene. Stretched: every bright area is raised. Off: the picture without HDR.",
     SC_ENUM, HDR, "HDR", "Mode", 1, 0, 2, "Stretched|Real|Off", 0},
    {"hdr-white", "Brightness of white", "HDR", "In nits.", SC_FLOAT, HDR, "HDR", "PaperWhiteNits", 203, 80, 500, NULL, 0},
    {"hdr-peak", "Brightest highlights", "HDR", "In nits, up to what your screen can show.", SC_FLOAT, HDR, "HDR", "PeakNits",
     1000, 200, 4000, NULL, 0},
    {"hdr-saturation", "Extra saturation", "HDR", "0 is none and 1 is the most.", SC_FLOAT, HDR, "HDR", "Saturation", 0.2, 0, 1, NULL, 0},
    {"retry", "Offer to retry a failed mission", "Missions", "", SC_BOOL, RETRY, "Retry", "Enabled", 1, 0, 1, NULL, 0},
    {"retry-delay", "Seconds before the offer", "Missions", "", SC_FLOAT, RETRY, "Retry", "PromptDelaySeconds", 3, 0, 15, NULL, 0},
    {"dent-width", "Smallest width of a dented car", "Car damage", "In percent of the undamaged car.", SC_INT, DENTS, "Guard",
     "MinWidth", 75, 30, 100, NULL, 0},
    {"dent-length", "Smallest length of a dented car", "Car damage", "In percent of the undamaged car.", SC_INT, DENTS, "Guard",
     "MinLength", 70, 30, 100, NULL, 0},
    {"dent-height", "Smallest height of a dented car", "Car damage", "In percent of the undamaged car.", SC_INT, DENTS, "Guard",
     "MinHeight", 75, 30, 100, NULL, 0},
    {"christmas", "Christmas decorations", "World", "The trees, lights and presents of Open San Andreas.", SC_BOOL, CHRISTMAS,
     "Christmas", "Enabled", 0, 0, 1, NULL, 0},
    {"marks", "Buildings on the minimap", "World", "Small, faint marks at the buildings that you can walk into.", SC_BOOL, MARKS,
     "Marks", "Enabled", 1, 0, 1, NULL, 0},
    {"marks-strength", "Strength of the marks", "World", "0 is invisible and 1 is solid.", SC_FLOAT, MARKS, "Marks", "Strength", 0.85, 0.05, 1, NULL, 0},
    {"move-speed", "Time to change speed", "CJ's movement",
     "In seconds. Lower is quicker. This is how fast CJ follows the stick. The author's value is 0.27.",
     SC_FLOAT, MOVEMENT, "Matching", "VelocityHalflife", 0.27, 0.02, 0.6, NULL, 0x6437C},
    {"move-direction", "Time to change direction", "CJ's movement", "In seconds. Lower is quicker. The author's value is 0.20.",
     SC_FLOAT, MOVEMENT, "Matching", "TurnHalflife", 0.20, 0.02, 0.6, NULL, 0x64394},
    {"move-facing", "Time to turn his body", "CJ's movement", "In seconds. Lower is quicker. The author's value is 0.20.",
     SC_FLOAT, MOVEMENT, "Matching", "FacingHalflife", 0.20, 0.02, 0.6, NULL, 0x64398},
    {"move-heading", "Time to line up with the stick", "CJ's movement", "In seconds. Lower is quicker. The author's value is 0.20.",
     SC_FLOAT, MOVEMENT, "Matching", "HeadingAdjustHalflife", 0.20, 0.02, 0.6, NULL, 0x6439C},
    {"move-heading-limit", "Strongest turn towards the stick", "CJ's movement",
     "Higher lets him turn more sharply. The author's value is 4.", SC_FLOAT, MOVEMENT, "Matching", "MaxHeadingAdjust", 4, 1, 20,
     NULL, 0x643A0},
    {"move-stop", "Wait before he stops", "CJ's movement",
     "In seconds, after you let go of the stick. The author's value is 0.12.", SC_FLOAT, MOVEMENT, "Matching", "StopDelay", 0.12, 0,
     0.5, NULL, 0x64288},
    {"move-run-speed", "Running and sprinting speed", "CJ's movement", "1 is the speed of the default game. 0.8 is the author's running speed.",
     SC_FLOAT, SPEED, "Speed", "RunAndSprint", 1, 0.6, 1.6, NULL, 0},
    {"move-steps", "Longer steps in a sprint", "CJ's movement", "1: he takes longer steps. 0: he only moves his legs faster.",
     SC_FLOAT, SPEED, "Speed", "LongerSteps", 1, 0, 1, NULL, 0},
};
#define SETTING_COUNT ((int)(sizeof SETTINGS / sizeof SETTINGS[0]))

static struct {
    char ini[MAX_PATH]; /* empty when the plugin is not loaded */
    FILETIME written;
} g_state[SETTING_COUNT];

static struct {
    volatile uint8_t *jolt;       /* 1: Jolt simulates bullets */
    volatile uint8_t *debris;     /* 1: BulletWorks adds chips and dust where a bullet hits */
    uint8_t debris_at_start;
    int mode;
} g_bullets;

static uint8_t *g_movement; /* Dynamic Locomotion, when it is the build we know */
static HMODULE g_self;
static const ScApi *g_api;
static ScMod g_mod;
static int g_ready; /* SleekConfig has loaded its own file, so a change now comes from the player */
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

/* Write the path of the file next to `module` with the same name and another extension. */
static int path_next_to(HMODULE module, const char *extension, char path[MAX_PATH]) {
    DWORD n = GetModuleFileNameA(module, path, MAX_PATH);
    char *dot = strrchr(path, '.');
    if (!n || n >= MAX_PATH || !dot || strlen(dot) < strlen(extension)) return 0;
    strcpy(dot, extension);
    return 1;
}

static ScValue value_of(const Setting *setting, double number) {
    ScValue value = {.type = setting->type};
    if (number < setting->minimum) number = setting->minimum;
    if (number > setting->maximum) number = setting->maximum;
    if (setting->type == SC_FLOAT) value.real = (float)number;
    else value.integer = (int32_t)number;
    return value;
}

static ScValue read_value(int i) {
    char text[64];
    GetPrivateProfileStringA(SETTINGS[i].section, SETTINGS[i].key, "", text, sizeof text, g_state[i].ini);
    return value_of(&SETTINGS[i], text[0] ? atof(text) : SETTINGS[i].fallback);
}

static FILETIME write_time(const char *path) {
    WIN32_FILE_ATTRIBUTE_DATA data = {0};
    GetFileAttributesExA(path, GetFileExInfoStandard, &data);
    return data.ftLastWriteTime;
}

static void apply_movement(int i, float value) {
    if (!g_movement || !SETTINGS[i].movement) return;
    volatile float *setting = (volatile float *)(g_movement + SETTINGS[i].movement);
    if (*setting == value) return;
    *setting = value;
    ((Function)(void *)(g_movement + APPLY_MOVEMENT))();
}

/* Write a value to the ini and keep the comment that is after the old value on the same line. */
static int save_value(int i, const char *value) {
    char text[512], old[400];
    GetPrivateProfileStringA(SETTINGS[i].section, SETTINGS[i].key, "", old, sizeof old, g_state[i].ini);
    const char *comment = strchr(old, ';');
    snprintf(text, sizeof text, "%s%s%s", value, comment ? "    " : "", comment ? comment : "");
    return WritePrivateProfileStringA(SETTINGS[i].section, SETTINGS[i].key, text, g_state[i].ini);
}

static void show_value(int i) {
    ScValue value = read_value(i);
    apply_movement(i, value.real);
    g_state[i].written = write_time(g_state[i].ini);
    if (g_api->publish_value(g_mod, SETTINGS[i].id, &value) != SC_OK)
        log_line("%s is not shown: %s", SETTINGS[i].id, g_api->last_error(g_mod));
}

/* Return the byte at `offset` in a module when it is the build with this time stamp, or NULL. */
static volatile uint8_t *byte_in(const char *name, DWORD time_stamp, uint32_t offset) {
    uint8_t *base = (uint8_t *)GetModuleHandleA(name);
    if (!base) return NULL;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == time_stamp) return base + offset;
    log_line("%s is another build, so its settings are not on the page.", name);
    return NULL;
}

static void find_bullets(void) {
    volatile uint8_t *jolt = byte_in("JoltPhysics.SA.asi", 0x6ADF12BE, 0x3B23C0);
    volatile uint8_t *debris = byte_in("BulletWorks.asi", 0x6B1C8136, 0xFC2EC);
    if (!jolt || !debris) return;
    g_bullets.jolt = jolt;
    g_bullets.debris = debris;
    g_bullets.debris_at_start = *debris;
}

/* Jolt can read its own ini again while the game runs, so we call this in every frame. */
static void apply_bullets(void) {
    if (!g_bullets.jolt) return;
    uint8_t jolt = g_bullets.mode != BULLETWORKS, debris = g_bullets.mode == JOLT ? 0 : g_bullets.debris_at_start;
    if (*g_bullets.jolt != jolt) *g_bullets.jolt = jolt;
    if (*g_bullets.debris != debris) *g_bullets.debris = debris;
}

static int SC_CALL on_change(void *user, const char *id, const ScValue *value) {
    (void)user;
    if (!g_ready) return 1;
    for (int i = 0; i < SETTING_COUNT; i++) {
        const Setting *s = &SETTINGS[i];
        if (strcmp(id, s->id)) continue;
        char text[32];
        if (s->type == SC_FLOAT) snprintf(text, sizeof text, "%.2f", value->real);
        else snprintf(text, sizeof text, "%d", (int)value->integer);
        if (!save_value(i, text)) {
            log_line("%s was not saved in %s: error %lu.", id, g_state[i].ini, GetLastError());
            return 0;
        }
        if (!strcmp(s->plugin, MENU)) {
            g_bullets.mode = value->integer;
        } else if (s->movement) {
            apply_movement(i, value->real);
        } else {
            Function read_settings = (Function)(void *)GetProcAddress(GetModuleHandleA(s->plugin), "AppRecipes_ReadSettings");
            if (read_settings) read_settings();
        }
        log_line("%s = %s", s->key, text);
        return 1;
    }
    return 1;
}

static void add_text(const char *id, const char *label, const char *text) {
    ScSettingDesc desc = {.size = sizeof desc, .id = id, .label = label, .group = "Keys", .type = SC_INFO};
    snprintf(desc.default_value.text, SC_TEXT_CAP, "%s", text);
    g_api->register_setting(g_mod, &desc);
}

/* Show the key that pauses the game, from the ini of Freeze Frame. */
static void add_pause_key(void) {
    char ini[MAX_PATH], name[64] = "";
    HMODULE plugin = GetModuleHandleA("AppRecipes.FreezeFrame.asi");
    if (!plugin || !path_next_to(plugin, ".ini", ini)) return;
    UINT key = GetPrivateProfileIntA("FreezeFrame", "Key", VK_F6, ini);
    if (key >= VK_F1 && key <= VK_F24) snprintf(name, sizeof name, "F%u", key - VK_F1 + 1);
    else GetKeyNameTextA((LONG)(MapVirtualKeyA(key, MAPVK_VK_TO_VSC) << 16), name, sizeof name);
    if (name[0]) add_text("pause-key", "Pause the game", name);
}

static int add_page(void) {
    HMODULE menu = GetModuleHandleA("SleekConfig.asi");
    ScGetApiFn get_api = menu ? (ScGetApiFn)(void *)GetProcAddress(menu, "SleekConfig_GetApi") : NULL;
    g_api = get_api ? get_api(SC_API_VERSION, sizeof(ScApi)) : NULL;
    if (!g_api) return 0;
    const ScModDesc mod = {.size = sizeof mod, .required_api = SC_API_VERSION, .id = "apprecipes.menu", .name = "App Recipes",
                           .author = "App Recipes", .description = "Changes apply at once and are saved.", .version = "1.6.0",
                           .category = "Gameplay", .persistence = SC_EXTERNAL, .on_change = on_change};
    if (g_api->register_mod(&mod, &g_mod) != SC_OK) {
        log_line("SleekConfig did not add the page.");
        g_api = NULL;
        return 1;
    }
    add_pause_key();
    find_bullets();
    g_movement = (uint8_t *)byte_in(MOVEMENT, MOVEMENT_BUILD, 0);
    int added = 0;
    for (int i = 0; i < SETTING_COUNT; i++) {
        const Setting *s = &SETTINGS[i];
        int ours = !strcmp(s->plugin, MENU);
        HMODULE plugin = ours ? g_self : GetModuleHandleA(s->plugin);
        if (!plugin || (ours && !g_bullets.jolt) || (s->movement && !g_movement) || !path_next_to(plugin, ".ini", g_state[i].ini)) continue;
        const ScSettingDesc desc = {.size = sizeof desc, .id = s->id, .label = s->label, .group = s->group,
                                    .description = s->description, .type = s->type, .default_value = value_of(s, s->fallback),
                                    .minimum = s->minimum, .maximum = s->maximum, .step = s->type == SC_FLOAT ? 0 : 1,
                                    .options = s->options};
        if (g_api->register_setting(g_mod, &desc) != SC_OK) {
            log_line("%s was not added.", s->id);
            g_state[i].ini[0] = 0;
            continue;
        }
        if (ours) g_bullets.mode = read_value(i).integer;
        show_value(i);
        added++;
    }
    log_line("1.6.0 on: %d settings on the page.", added);
    return 1;
}

static void update(void) {
    static int frame, added_at;
    frame++;
    if (!added_at) {
        if (frame <= FRAMES_TO_WAIT_FOR_MENU && add_page()) added_at = frame;
        else if (frame == FRAMES_TO_WAIT_FOR_MENU) log_line("SleekConfig is not loaded: no page.");
    }
    if (!g_api) return;
    apply_bullets();
    /* SleekConfig loads its own file in the frame of the registration or in the next one. */
    if (!g_ready && frame < added_at + 2) return;
    for (int i = 0; i < SETTING_COUNT; i++) {
        if (!g_state[i].ini[0] || (g_ready && frame % FRAMES_BETWEEN_CHECKS)) continue;
        FILETIME written = write_time(g_state[i].ini);
        if (!g_ready || CompareFileTime(&written, &g_state[i].written)) show_value(i);
    }
    g_ready = 1;
}

#ifndef SETTINGS_MENU_TEST
static Function g_game_process;

static void game_process_hook(void) {
    g_game_process();
    update();
}

/* Replace the target of the call instruction at `at`. Return the old target, or NULL if there is no call there. */
static void *replace_call(uintptr_t at, void *target) {
    uint8_t *code = (uint8_t *)at;
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        g_self = self;
        path_next_to(self, ".log", g_log);
        g_game_process = (Function)replace_call(GAME_PROCESS_CALL, (void *)game_process_hook);
        if (!g_game_process) log_line("The call to CGame::Process is not where we expect it: off.");
    }
    return TRUE;
}
#endif
