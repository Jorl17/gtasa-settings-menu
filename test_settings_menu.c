/* Tests the App Recipes page with the settings code of SleekConfig, built as a DLL that exports Tick. Run it in a folder with
 * that DLL as SleekConfig.asi, stand-ins for our plugins and copies of their inis. */
#include <math.h>
#include <stdio.h>
#define SETTINGS_MENU_TEST
#include "settings_menu.c"

static int failures;
static void nothing(void) {}
static Function tick = nothing;
static int menu_first; /* SleekConfig can run before or after our update */
static void check(const char *what, int ok) { printf("%s: %s\n", ok ? "ok" : "FAILED", what); failures += !ok; }
static void frames(int n) { while (n--) { if (menu_first) { tick(); update(); } else { update(); tick(); } } }
static ScValue get(const char *id) { ScValue v = {0}; g_api->get_value(g_mod, id, &v); return v; }
static void set(const char *id, ScType type, double x) {
    ScValue v = {.type = type}; if (type == SC_FLOAT) v.real = (float)x; else v.integer = (int)x;
    if (g_api->set_value(g_mod, id, &v) != SC_OK) check(id, 0);
    frames(3);
}
static double ini(const char *plugin, const char *section, const char *key) {
    char path[MAX_PATH], text[64];
    path_next_to(GetModuleHandleA(plugin), ".ini", path);
    GetPrivateProfileStringA(section, key, "-1", text, sizeof text, path);
    return atof(text);
}
static int reads(const char *plugin) { return *(int *)(void *)GetProcAddress(GetModuleHandleA(plugin), "reads"); }

/* Load the real Dynamic Locomotion without running its DllMain, which changes the code of the game, and let it read the ini
 * next to it with its own code. */
static uint8_t *load_movement(void) {
    uint8_t *module = (uint8_t *)LoadLibraryExA(MOVEMENT, NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!module) return NULL;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(module + ((const IMAGE_DOS_HEADER *)module)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != MOVEMENT_BUILD) return NULL;
    const IMAGE_IMPORT_DESCRIPTOR *from = (const void *)(module + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; from->Name; from++) {
        HMODULE dll = LoadLibraryA((const char *)module + from->Name);
        const IMAGE_THUNK_DATA32 *name = (const void *)(module + from->OriginalFirstThunk);
        IMAGE_THUNK_DATA32 *function = (void *)(module + from->FirstThunk);
        DWORD old;
        for (; name->u1.AddressOfData; name++, function++) {
            VirtualProtect(function, sizeof *function, PAGE_READWRITE, &old);
            function->u1.Function = (DWORD)(uintptr_t)GetProcAddress(dll, (const char *)module + name->u1.AddressOfData + 2);
        }
    }
    static char folder[MAX_PATH];
    GetModuleFileNameA((HMODULE)module, folder, MAX_PATH);
    strrchr(folder, '\\')[1] = 0;
    *(char **)(module + 0x64418) = folder; /* the std::string with the folder of the mod */
    *(uint32_t *)(module + 0x6441C) = (uint32_t)strlen(folder);
    ((Function)(void *)(module + 0xC3F0))(); /* LoadConfig() */
    ((Function)(void *)(module + APPLY_MOVEMENT))();
    return module;
}

int main(int argc, char **argv) {
    static uint8_t jolt, debris = 1;
    setvbuf(stdout, NULL, _IONBF, 0);
    menu_first = argc > 1;
    (void)argv;
    g_self = GetModuleHandleA(NULL);
    path_next_to(g_self, ".log", g_log);
    frames(3);
    check("no page without SleekConfig", !g_api);
    const char *plugins[] = {HDR, AIM, DENTS, RETRY, "AppRecipes.FreezeFrame.asi", STRAPS, CHRISTMAS, REACH, SPEED};
    for (int i = 0; i < 9; i++) if (!LoadLibraryA(plugins[i])) check(plugins[i], 0);
    load_movement();
    tick = (Function)(void *)GetProcAddress(LoadLibraryA("SleekConfig.asi"), "Tick");
    g_bullets.jolt = &jolt; g_bullets.debris = &debris; g_bullets.debris_at_start = 1;
    double saved = ini(HDR, "HDR", "Saturation");
    frames(5);
    check("the page is there", g_api && g_ready);
    check("the pause key is F5", !strcmp(get("pause-key").text, "F5"));
    printf("   saturation on the page %g, in the ini %g\n", get("hdr-saturation").real, saved);
    check("the page shows the ini", fabs(get("hdr-saturation").real - saved) < 0.001 && get("hdr-peak").real == ini(HDR, "HDR", "PeakNits") &&
          get("dent-length").integer == 70 && get("retry").integer == 1 && get("aim-crosshair").integer == 1);
    check("nothing was written at the start", reads(HDR) == 0 && ini(HDR, "HDR", "Saturation") == saved);

    set("hdr-saturation", SC_FLOAT, 0.45);
    check("a change is in the ini, and the plugin reads it", ini(HDR, "HDR", "Saturation") == 0.45 && reads(HDR) == 1 && reads(AIM) == 0);
    set("aim-speed", SC_FLOAT, 2.5); set("dent-width", SC_INT, 60); set("retry", SC_BOOL, 0);
    check("the other plugins", ini(AIM, "LockOnAim", "MaxSpeed") == 2.5 && reads(AIM) == 1 && ini(DENTS, "Guard", "MinWidth") == 60 &&
          reads(DENTS) == 1 && ini(RETRY, "Retry", "Enabled") == 0);
    char path[MAX_PATH], note[256];
    path_next_to(GetModuleHandleA(HDR), ".ini", path);
    FILE *f = fopen(path, "r"); int notes = 0;
    while (fgets(note, sizeof note, f)) notes += note[0] == ';';
    fclose(f);
    check("the notes in the ini are kept", notes > 10);

    check("the HDR mode starts as in the ini", get("hdr-mode").integer == 1);
    set("hdr-mode", SC_ENUM, 2);
    check("the HDR mode is saved, and the plugin reads it", ini(HDR, "HDR", "Mode") == 2 && reads(HDR) == 2);
    WritePrivateProfileStringA("HDR", "Mode", "0", path);
    frames(FRAMES_BETWEEN_CHECKS + 1);
    check("the page follows the F9 key", get("hdr-mode").integer == 0);

    set("bullets", SC_ENUM, JOLT); check("Jolt", jolt == 1 && debris == 0);
    set("bullets", SC_ENUM, BOTH); check("both", jolt == 1 && debris == 1);
    jolt = 0; frames(1); check("we set the byte again when Jolt reads its ini", jolt == 1);
    set("bullets", SC_ENUM, BULLETWORKS); check("BulletWorks", jolt == 0 && debris == 1);

    set("body-weapons", SC_BOOL, 0); check("weapons on the body", ini(STRAPS, "Body", "Enabled") == 0);
    int christmas_reads = reads(CHRISTMAS);
    set("christmas", SC_BOOL, 1);
    check("Christmas", ini(CHRISTMAS, "Christmas", "Enabled") == 1 && reads(CHRISTMAS) == christmas_reads + 1);

    set("move-run-speed", SC_FLOAT, 1.2);
    check("the running speed", ini(SPEED, "Speed", "RunAndSprint") == 1.2 && reads(SPEED) == 1);

    uint8_t *movement = (uint8_t *)GetModuleHandleA(MOVEMENT);
    check("Dynamic Locomotion is the build we know", movement && g_movement == movement);
    if (g_movement) {
        const uint32_t loaded = 0x64360, running = 0x63650; /* the settings it loads, and those of the running animation */
        for (int i = 0; i < SETTING_COUNT; i++) {
            const Setting *s = &SETTINGS[i];
            if (!s->movement) continue;
            float *place = (float *)(movement + s->movement);
            printf("   %s: in the ini %g, in memory %g\n", s->key, ini(MOVEMENT, s->section, s->key), *place);
            check(s->key, fabs(*place - ini(MOVEMENT, s->section, s->key)) < 0.0001);
            double value = s->minimum + 0.25 * (s->maximum - s->minimum);
            set(s->id, SC_FLOAT, value);
            check("  changed in memory and in the ini", fabs(*place - value) < 0.006 && fabs(ini(MOVEMENT, s->section, s->key) - value) < 0.006);
            if (s->movement > loaded) check("  the running animation has it", *(float *)(movement + s->movement - loaded + running) == *place);
        }
        char line[256];
        path_next_to((HMODULE)movement, ".ini", path);
        GetPrivateProfileStringA("Matching", "VelocityHalflife", "", line, sizeof line, path);
        check("the comment on the line is kept", strstr(line, "; input -> trajectory") != NULL);
        path_next_to(GetModuleHandleA(HDR), ".ini", path);
    }

    /* The player saves the page, then changes the saturation with F7 and starts the game again. */
    check("save", g_api->save(g_mod) == SC_OK);
    Sleep(20);
    WritePrivateProfileStringA("HDR", "Saturation", "0.10", path);
    frames(FRAMES_BETWEEN_CHECKS + 1);
    check("the page follows the F7 key", fabsf(get("hdr-saturation").real - 0.1f) < 0.001f);
    g_api->unregister_mod(g_mod);
    g_api = NULL; g_ready = 0;
    add_page(); tick(); tick();
    for (int i = 0; i < SETTING_COUNT; i++) if (g_state[i].ini[0]) show_value(i);
    g_ready = 1; frames(3);
    check("after a restart the ini wins over the file of SleekConfig", fabsf(get("hdr-saturation").real - 0.1f) < 0.001f &&
          ini(HDR, "HDR", "Saturation") == 0.1);
    printf("%d failed\n", failures);
    return failures;
}
