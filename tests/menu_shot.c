// Visuele test van de menu-browse met submappen. Stubt storage/mapper,
// laadt de BIOS-font, drijft menu_input en dumpt menu_render als PPM.
//   gcc -I . -I emu tests/menu_shot.c menu.c -o menu_shot && ./menu_shot bios.rom
#include "menu.h"
#include "mapper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- storage-stub: een vaste boomstructuur ---
static int list_for(const char *dir, storage_entry_t *out, int max)
{
    struct { const char *name; int dir; } root[] = {
        {"Konami", 1}, {"MSX", 1}, {"MSX2", 1}, {"NEMESIS3.ROM", 0}, {"SALAMAND.ROM", 0},
    };
    struct { const char *name; int dir; } msx2[] = {
        {"Quarth (1990)(Konami)(JP)[RC-769]", 1},
        {"Metal Gear 2 (1990)(Konami)", 1},
        {"Aleste 2 (1989)(Compile)", 1},
    };
    int n = 0;
    if (!strcmp(dir, "roms")) {
        for (unsigned i = 0; i < sizeof root / sizeof root[0] && n < max; i++) {
            snprintf(out[n].name, STORAGE_MAX_NAME, "%s", root[i].name);
            out[n].is_dir = root[i].dir; out[n++].size = 131072;
        }
    } else if (!strcmp(dir, "roms/MSX2")) {
        for (unsigned i = 0; i < sizeof msx2 / sizeof msx2[0] && n < max; i++) {
            snprintf(out[n].name, STORAGE_MAX_NAME, "%s", msx2[i].name);
            out[n].is_dir = msx2[i].dir; out[n++].size = 0;
        }
    }
    return n;
}
int storage_list(const char *dir, storage_entry_t *out, int max) { return list_for(dir, out, max); }
long storage_size(const char *d, const char *n) { (void)d; (void)n; return -1; }
long storage_read_at(const char *d, const char *n, uint32_t o, uint8_t *b, size_t l) { (void)d;(void)n;(void)o;(void)b;(void)l; return -1; }
mapper_type_t mapper_detect_stream(void *ctx, mapper_read_fn rd, uint32_t sz) { (void)ctx;(void)rd;(void)sz; return MAPPER_NONE; }
const char *mapper_name(mapper_type_t t) { (void)t; return "auto"; }

static void dump(const char *path, const uint16_t *fb)
{
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n256 192\n255\n");
    for (int i = 0; i < 256 * 192; i++) {
        uint16_t c = fb[i];
        uint8_t r = ((c >> 11) & 0x1F) << 3, g = ((c >> 5) & 0x3F) << 2, b = (c & 0x1F) << 3;
        uint8_t px[3] = { r, g, b }; fwrite(px, 1, 3, f);
    }
    fclose(f);
    printf("-> %s\n", path);
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s bios.rom\n", argv[0]); return 1; }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("bios"); return 1; }
    static uint8_t bios[32768];
    fread(bios, 1, sizeof bios, f); fclose(f);

    menu_config_t cfg; memset(&cfg, 0, sizeof cfg);
    menu_init(bios, &cfg);
    static uint16_t fb[256 * 192];

    menu_input(MENU_ENTER);            // slot 1 -> open browse (root van roms/)
    menu_render(fb); dump("menu_root.ppm", fb);

    menu_input(MENU_DOWN);             // naar "MSX"
    menu_input(MENU_DOWN);             // naar "MSX2"
    menu_input(MENU_ENTER);            // submap MSX2 in
    menu_render(fb); dump("menu_sub.ppm", fb);
    return 0;
}
