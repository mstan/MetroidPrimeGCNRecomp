/* SPDX-License-Identifier: MIT */
#include "gcnllr/native_mouse_look.h"

/* GM8E01_00 CActor, CPlayer and CStateManager offsets. */
enum {
    Basis = 0x34, Dirty = 0xe4, Mass = 0xe8, Velocity = 0x138,
    Surface = 0x2ac, Movement = 0x2b0, Morph = 0x2f8, Orbit = 0x304,
    FreeLook = 0x3dc, Yaw = 0x3e4, Pitch = 0x3ec, Frozen = 0x760,
    Player = 0x84c, Cameras = 0x870, PlayerState = 0x8b8,
    TweakPlayer = 0x805a8cd8u, VisorTable = 0x804579c8u
};

static u32 get(DrNativeCpu* cpu, u8* mem, u32 address, u32 size) {
    return dr_native_memory_read(cpu, mem, address, size, true, cpu->work);
}
static float number(DrNativeCpu* cpu, u8* mem, u32 address) {
    return dr_native_float32(get(cpu, mem, address, 4));
}
static void put(DrNativeCpu* cpu, u8* mem, u32 address, u32 size, u32 value) {
    dr_native_memory_write(cpu, mem, address, size, value, true, cpu->work);
}
static void scalar(DrNativeCpu* cpu, u8* mem, u32 address, float value) {
    put(cpu, mem, address, 4, dr_native_float32_bits(value));
}
static bool scripted(DrNativeCpu* cpu, u8* mem, u32 mgr, u32 player) {
    const u32 cameras = get(cpu, mem, mgr + Cameras, 4);
    return !cameras || get(cpu, mem, cameras + 8, 4) || get(cpu, mem, player + Frozen, 1);
}
static bool free_input(DrNativeCpu* cpu, u8* mem, u32 player, u32 flags,
                       GcnllrKeyboardMouseInput* mouse) {
    const bool ball = get(cpu, mem, player + Morph, 4) != 0;
    flags |= ball ? GCNLLR_MOUSE_MORPH_BALL : GCNLLR_MOUSE_COMBAT;
    return gcn_native_keyboard_mouse(cpu, 0, flags, mouse) &&
           !ball && !mouse->lock_on && !get(cpu, mem, player + Orbit, 4);
}

bool prime_aim(DrNativeCpu* cpu, u8* mem) {
    const u32 player = cpu->gpr[3];
    GcnllrKeyboardMouseInput mouse;
    if (cpu->lr != 0x800154d0u || scripted(cpu, mem, cpu->gpr[5], player) ||
        !free_input(cpu, mem, player, GCNLLR_MOUSE_TAKE_AIM, &mouse))
        return false;

    if (mouse.yaw != 0.f) {
        gcn_mouse_rotate_z(cpu, mem, player + Basis, mouse.yaw);
        put(cpu, mem, player + Dirty, 1, get(cpu, mem, player + Dirty, 1) | 0x1c);
    }
    const float pitch = number(cpu, mem, player + Pitch) + mouse.pitch;
    const float limit = 1.4f;
    const float angle = fmaxf(-limit, fminf(pitch, limit));
    scalar(cpu, mem, player + Yaw, 0.f);
    scalar(cpu, mem, player + Yaw + 4, 0.f);
    scalar(cpu, mem, player + Pitch, angle);
    scalar(cpu, mem, player + Pitch + 4, angle);
    return true;
}

/* Select the existing pitch-aware camera branch just for UpdateTransform.
 * The walking, firing, scanning and HUD code should not see a held R button. */
u32 prime_camera(DrNativeCpu* cpu, u8* mem) {
    const u32 mgr = cpu->gpr[4], player = get(cpu, mem, mgr + Player, 4);
    GcnllrKeyboardMouseInput sample;
    if (!player || scripted(cpu, mem, mgr, player) ||
        !free_input(cpu, mem, player, GCNLLR_MOUSE_NO_ACTIVATE, &sample) ||
        get(cpu, mem, player + FreeLook, 1)) return 0;
    put(cpu, mem, player + FreeLook, 1, 1);
    return player;
}
void prime_camera_end(DrNativeCpu* cpu, u8* mem, u32 player) {
    if (player) put(cpu, mem, player + FreeLook, 1, 0);
}

bool prime_turn(DrNativeCpu* cpu, u8* mem) {
    GcnllrKeyboardMouseInput mouse;
    if (cpu->lr != 0x80286fe4u ||
        !free_input(cpu, mem, cpu->gpr[3], GCNLLR_MOUSE_NO_ACTIVATE, &mouse))
        return false;
    cpu->fpr[1].lane[0] = cpu->fpr[1].lane[1] = 0;
    return true;
}

/* Free movement only supplies Y and Z to ApplyForceOR. Apply its speed,
 * material friction and force bounds to X too. Let retail integration and
 * collision response handle the resulting vector. Dash uses a separate call. */
void prime_strafe(DrNativeCpu* cpu, u8* mem) {
    if (cpu->lr != 0x802875bcu) return;
    const u32 p = cpu->gpr[3];
    GcnllrKeyboardMouseInput mouse;
    if (get(cpu, mem, p + Frozen, 1) ||
        !free_input(cpu, mem, p, GCNLLR_MOUSE_NO_ACTIVATE, &mouse) ||
        mouse.strafe == 0.f) return;
    const u32 type = get(cpu, mem, p + Movement, 4) == 2 ? get(cpu, mem, p + Surface, 4) : 4;
    const u32 tweak = get(cpu, mem, TweakPlayer, 4) + (type < 8 ? type * 4 : 0);
    const float speed = number(cpu, mem, tweak + 0xa4);
    const float force = number(cpu, mem, tweak + 4);
    if (!(speed > 0.f && force > 0.f)) return;
    const float resistance = number(cpu, mem, tweak + 0x44) * number(cpu, mem, p + Mass);
    const float sign = copysignf(1.f, mouse.strafe);
    float local = 0.f;
    for (u32 row = 0; row < 3; ++row)
        local += number(cpu, mem, p + Basis + 16*row) * number(cpu, mem, p + Velocity + 4*row);
    const float error = (mouse.strafe - local / speed) * force + (sign - mouse.strafe) * resistance;
    scalar(cpu, mem, cpu->gpr[4], fmaxf(-force, fminf(force, error)));
}

/* Synthesize only the requested press inside the game's four-entry loop.
 * The retail availability, transition, grapple and scanning checks still run. */
static _Thread_local u32 visor_command;
u32 prime_visor(DrNativeCpu* cpu, u8* mem) {
    const u32 saved = visor_command, mgr = cpu->gpr[5], player = cpu->gpr[3];
    visor_command = 0;
    GcnllrKeyboardMouseInput mouse;
    if (scripted(cpu, mem, mgr, player) ||
        !gcn_native_keyboard_mouse(cpu, 0, GCNLLR_MOUSE_TAKE_VISOR, &mouse) ||
        !mouse.visor_step || get(cpu, mem, player + Morph, 4)) return saved;
    const u32 state = get(cpu, mem, get(cpu, mem, mgr + PlayerState, 4), 4);
    const u32 current = get(cpu, mem, state + 0x18, 4);
    static const u32 order[] = {0, 2, 3, 1}; /* Combat, Scan, Thermal, X-Ray */
    unsigned pos = 0;
    while (pos < 4 && order[pos] != current) ++pos;
    if (pos == 4) return saved;
    for (unsigned i = 1; i < 4; ++i) {
        const u32 index = order[(pos + (mouse.visor_step > 0 ? i : 4-i)) % 4];
        const u32 entry = VisorTable + 8*index;
        const u32 item = get(cpu, mem, entry, 4);
        if (item <= 40 && get(cpu, mem, state + 0x2c + item*8, 4)) {
            visor_command = get(cpu, mem, entry + 4, 4);
            break;
        }
    }
    return saved;
}
void prime_visor_end(DrNativeCpu* cpu, u8* mem, u32 saved) {
    (void)cpu; (void)mem;
    visor_command = saved;
}
bool prime_visor_press(DrNativeCpu* cpu, u8* mem) {
    (void)mem;
    if (cpu->lr != 0x80018670u || !visor_command || cpu->gpr[3] != visor_command) return false;
    cpu->gpr[3] = 1;
    return true;
}
