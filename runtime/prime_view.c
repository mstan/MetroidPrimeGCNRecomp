/* SPDX-License-Identifier: MIT */
#include "backend/native_function_fp.h"
#include "gcnllr/native_ui_view.h"
#include <math.h>
#include <string.h>

extern int gcnllr_title_mod_enabled(const char* id);

/* Reset, load and refresh all set this transient CPlayerState flag.
 * Leave the card's CSystemState link and bonus preferences untouched. */
void prime_fusion_suit(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    if (gcnllr_title_mod_enabled("title.prime.fusion-suit"))
        cpu->gpr[4] = 1;
}

static float width_ratio(void) {
    const float ratio = dr_native_ui_view_pixel_aspect(4, 3);
    return isfinite(ratio) && ratio > 0.f ? ratio : 1.f;
}

/* Scale viewport width before CCubeRenderer divides it by height. GUI
 * cameras, shadow maps, text and texture-copy passes retain their extents. */
void prime_perspective(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    switch (cpu->lr) {
    case 0x800471d0: case 0x80045f10: /* world and restored world */
    case 0x800bc42c: case 0x800bcce0: /* targeting */
    case 0x80112128:                  /* scan indicators */
        break;
    default: return;
    }
    const float ratio = width_ratio();
    if (ratio != 1.f)
        cpu->fpr[2].lane[1] = cpu->fpr[2].lane[0] = (float)cpu->fpr[2].lane[0] * ratio;
}

void prime_frustum(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    switch (cpu->lr) {
    case 0x80045e98: case 0x800471f0: case 0x8004748c:
    case 0x800bc3b4: case 0x800bcc68: case 0x801120b0:
        break;
    default: return;
    }
    const float ratio = width_ratio(), vertical = (float)cpu->fpr[1].lane[0] * .5f;
    const float aspect = (float)cpu->fpr[2].lane[0];
    if (ratio == 1.f || !(vertical > 0.f && vertical < 1.57079f && aspect > 0.f)) return;
    /* The original constructor multiplies two angles. Supply the factor
     * that yields the expanded projection's horizontal half-angle instead. */
    float half = atanf(tanf(vertical) * aspect * ratio);
    cpu->fpr[2].lane[1] = cpu->fpr[2].lane[0] = half / vertical;
}

static u32 read_at(DrNativeCpu* cpu, u8* mem, u32 addr, u32 size) {
    return dr_native_memory_read(cpu, mem, addr, size, true, cpu->work);
}
static bool object(u32 p) { return p >= 0x80003100u && p < 0x817fff00u; }
/* Local centers on the original visor, in normalized screen coordinates.
 * The shell fills the window. Pin the instruments to the same points on
 * that shell while leaving their local dimensions proportional. */
static const float radar_x = -.66f, map_x = .60f, selector_x = .72f, gauge_x = .76f;
static _Thread_local u32 in_hud;
u32 prime_hud(DrNativeCpu* cpu, u8* mem) {
    (void)cpu; (void)mem;
    return in_hud++;
}
void prime_hud_end(DrNativeCpu* cpu, u8* mem, u32 saved) {
    (void)cpu; (void)mem;
    in_hud = saved;
}

/* Resolve the actual CGuiFrame name table. IDs are local to a frame and
 * change with the visor, suit and Morph Ball transitions. */
static float anchor_for(DrNativeCpu* cpu, u8* mem, u32 widget, bool* stretch) {
    const u32 frame = read_at(cpu, mem, widget + 0xb0, 4);
    if (!object(frame)) return 0.f;
    const u32 count = read_at(cpu, mem, frame + 0x1c, 4);
    const u32 names = read_at(cpu, mem, frame + 0x24, 4);
    if (!object(names) || count > 4096) return 0.f;
    for (unsigned depth = 0; depth < 12 && object(widget); ++depth) {
        const u32 id = read_at(cpu, mem, widget + 0x70, 2);
        if (id < count && object(names + 16*id)) {
            const u32 str = read_at(cpu, mem, names + 16*id, 4);
            if (object(str)) {
                char name[64];
                unsigned n = 0;
                for (; n < sizeof(name)-1; ++n) {
                    char ch = (char)read_at(cpu, mem, str + n, 1);
                    if (!ch) break;
                    name[n] = ch >= 'A' && ch <= 'Z' ? (char)(ch + 32) : ch;
                }
                name[n] = 0;
                if (strstr(name, "radar")) return radar_x;
                if (strstr(name, "threat")) return -gauge_x;
                if (strstr(name, "visorselect") || strstr(name, "visormenu")) return -selector_x;
                if (strstr(name, "missile")) return gauge_x;
                if (strstr(name, "beam")) return selector_x;
                if (strstr(name, "automap") || strstr(name, "minimap")) return map_x;
                if (strstr(name, "helmet") || strstr(name, "deco") || strstr(name, "visorframe")) {
                    *stretch = true;
                    break;
                }
            }
        }
        widget = read_at(cpu, mem, widget + 0x64, 4);
    }
    return 0.f;
}

u32 prime_widget(DrNativeCpu* cpu, u8* mem) {
    if (!in_hud) return UINT32_MAX;
    const float ratio = width_ratio();
    if (ratio == 1.f) return UINT32_MAX;
    bool stretch = false;
    const float anchor = anchor_for(cpu, mem, cpu->gpr[3], &stretch);
    if (!stretch && anchor == 0.f) return UINT32_MAX;
    return dr_native_ui_view_begin(cpu, stretch ? 1.f : ratio, anchor);
}
u32 prime_center(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    return dr_native_ui_view_begin(cpu, width_ratio(), 0.f);
}
u32 prime_frame(DrNativeCpu* cpu, u8* mem) {
    /* DrawHelmet is a screen border and should extend to the new corners. */
    if (cpu->lr == 0x80065e58u) return UINT32_MAX;
    return prime_center(cpu, mem);
}
u32 prime_radar(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    return dr_native_ui_view_begin(cpu, width_ratio(), radar_x);
}
u32 prime_map(DrNativeCpu* cpu, u8* mem) {
    const u32 map = cpu->gpr[3];
    const bool mini = !read_at(cpu, mem, map+0x1bc, 4) && !read_at(cpu, mem, map+0x1c0, 4);
    return dr_native_ui_view_begin(cpu, width_ratio(), mini ? map_x : 0.f);
}
#define END_SCOPE(name) \
    void prime_##name##_end(DrNativeCpu* cpu, u8* mem, u32 token) { \
        (void)mem; dr_native_ui_view_end(cpu, token); \
    }
END_SCOPE(widget)
END_SCOPE(center)
END_SCOPE(frame)
END_SCOPE(radar)
END_SCOPE(map)
