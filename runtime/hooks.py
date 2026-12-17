# SPDX-License-Identifier: MIT
"""GM8E01 revision 0. Bind the title hooks to verified retail instructions."""
import struct

from native_hook_codegen import wrap_bodies


# These checks cover the instructions used to identify the callers and fields
# in addition to the engine's revision hash and native body entry checks.
SITES = {
    0x800914B8: 0x50802EB4,  # SetIsFusionEnabled inserts r4 into the player flag
    0x8000E530: 0x881E03DC,  # first-person camera free look
    0x8000EA10: 0x881E03DC,
    0x800154CC: 0x48001A19,  # ProcessInput -> UpdateFreeLookState
    0x8001866C: 0x4BFF4165,  # per-unlocked-visor GetPressInput
    0x802875B8: 0x4BE94B8D,  # movement force, before torque
    0x800471CC: 0x4E800421,  # SetupViewForDraw
    0x80045F0C: 0x4E800421,  # ResetViewAfterDraw
    0x800BCCDC: 0x4E800421,  # targeting
    0x800BC428: 0x4E800421,
    0x80112124: 0x4E800421,  # scan indicators
}


def after_dol(output, profile, options):
    if profile["disc_id"] != "GM8E01" or profile["revision"] != 0:
        raise ValueError("Unsupported Prime input and camera layout")
    hooks = {}
    guards = dict(SITES)

    def bind(pc, word, name, mode="call"):
        guards[pc] = word
        fn = "prime_" + name
        leave = ""
        if mode == "scope":
            entry = (f"    extern u32 {fn}(DrNativeCpu*, u8*);\n"
                     f"    extern void {fn}_end(DrNativeCpu*, u8*, u32);\n"
                     f"    const u32 prime_token = {fn}(cpu,mem);")
            leave = f"{fn}_end(cpu,mem,prime_token);"
        elif mode == "replace":
            entry = (f"    extern bool {fn}(DrNativeCpu*, u8*);\n"
                     f"    if ({fn}(cpu,mem)) return;")
        else:
            entry = f"    extern void {fn}(DrNativeCpu*, u8*);\n    {fn}(cpu,mem);"
        hooks[hex(pc)] = entry, leave

    bind(0x800914B4, 0x88030000, "fusion_suit")
    bind(0x80016EE4, 0x9421FFA0, "aim", "replace")
    bind(0x80286A7C, 0x9421FFB0, "turn", "replace")
    bind(0x8011C144, 0x9421FFC0, "strafe")
    bind(0x8000E3D0, 0x9421F6E0, "camera", "scope")
    bind(0x80018530, 0x9421FFC0, "visor", "scope")
    bind(0x8000C7D0, 0x9421FFF0, "visor_press", "replace")

    bind(0x802BCAC4, 0x9421FFF0, "perspective")
    bind(0x80345254, 0x9421FE80, "frustum")
    bind(0x80065964, 0x9421FF80, "hud", "scope")
    bind(0x80099004, 0x9421F740, "map", "scope")
    bind(0x801921D4, 0x9421F510, "radar", "scope")
    bind(0x802C2734, 0x9421FFE0, "frame", "scope")
    bind(0x802C40D8, 0x9421FF80, "widget", "scope")
    bind(0x802C5724, 0x9421FF60, "widget", "scope")
    bind(0x802C770C, 0x9421FE60, "widget", "scope")
    bind(0x802CB1F8, 0x9421FEF0, "widget", "scope")
    bind(0x802CC834, 0x9421FF30, "widget", "scope")
    bind(0x80027F44, 0x9421FF60, "center", "scope")
    bind(0x8001C174, 0x9421FF00, "center", "scope")
    bind(0x800731B0, 0x9421FFC0, "center", "scope")
    bind(0x80172C40, 0x9421FFC0, "center", "scope")

    with (output.parents[2] / "main.dol").open("rb") as dol:
        header = struct.unpack(">54I", dol.read(216))
        for pc, word in guards.items():
            for i in range(7):
                delta = pc - header[18+i]
                if 0 <= delta <= header[36+i] - 4:
                    dol.seek(header[i] + delta)
                    if dol.read(4) == struct.pack(">I", word):
                        break
            else:
                raise ValueError(f"Unexpected Prime instruction at {pc:08x}")
    wrap_bodies(output, hooks)


def after_rel(output, original, profile):
    # All input and presentation bindings live in the main executable.
    pass
