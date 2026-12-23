# Skyrim VR Physics Overhaul

v0.1.0-alpha.1 is a Windows x64 SKSEVR experiment. See [the test guide](TESTING.md)
before use. No runtime verification in Skyrim has been performed.

## Scope

The monitor watches slot changes during HIGGS player updates, including
equips from Spell Wheel. It cannot determine which mod initiated an equip.
The opt-in physical preset queues a main-thread SKSE task, rechecks the slot,
item count, worn flags and extra data, and requests a single actual drop via
Actor::RemoveItem. The plugin resolves that handle, verifies the base form
and cell, and asks HIGGS to grab it. It waits for reference equality or times
out. It never creates a duplicate. There is no automatic rollback if a dropped
item is lost. HIGGS controls grip alignment and release. Conventional equipped
weapon damage, perks and holster behavior do not automatically apply to loose
objects. No custom inertia, held stabbing, thrown penetration, armor coverage,
dismemberment or archery integration is provided in this alpha.

The optional throw setting is scoped to HIGGS's update via paired callbacks.
HIGGS exposes one global factor. Two-handed axes and hammers share the same
animation type, so both are excluded from blade mode. No persistent INI changes
to other mods, Papyrus scripts, game-file patches, executable hooks or SKSE
serialization. SKSE and HIGGS callbacks last until process exit. Ordinary game
state (including drops) can still be saved. Mid-save removal is unverified.

## Build and verify on Linux

Install GCC, Make, Python 3, GNU binutils and Zig 0.13.0. With Zig on PATH:

    make test
    make package

Alternatively install the ziglang==0.13.0 Python wheel and use
`make ZIG=/absolute/path/to/ziglang/zig package`. The ZIP in build/ is for
MO2's FOMOD installer. Update the version, plugin log header and test guide
for each distributed build. The packaging check reads back the archive,
checks the x64 SKSE exports and resolves every preset's installed paths.
The host harness uses mock functions and synthetic game data. It does not
validate machine addresses, in-game timing, MO2 file virtualization or VR
physics. Prioritize a real monitor-mode test before inventory tests.

## ABI references

The adapter in src/vr.h targets Skyrim VR 1.4.15 and HIGGS build 1101000
only. Keep both gates. No game binaries or third-party plugins are bundled.
These source references were used to check signatures and layout:

- [HIGGS 1.10.10](https://github.com/adamhynek/higgs/tree/93bf67b1bc4c4a11a20ccaef0d5012781d0d7eee):
  include/higgsinterface001.h, src/higgsinterface001.cpp, src/hand.cpp,
  src/pluginapi.cpp, src/hooks.cpp and src/config.cpp.
- [CommonLibVR](https://github.com/alandtse/CommonLibVR/tree/67a9b37beb0c5c1af7159b75cea860991c4a077f):
  SKSE interfaces/stubs, RE Actor, AIProcess, TESObjectREFR, TESObjectWEAP,
  BSHandleRefObject, ExtraContainerChanges and inventory structures.
- [Skyrim VR Address Library](https://github.com/alandtse/skyrim_vr_address_library/tree/61b08a501f95aaca575d23483684989c48f25d26):
  database.csv IDs 517014 (player), 15868 (item count) and 12204 (handle lookup).
  ExtraContainerChanges vtable RVA is from CommonLibVR Offsets_VTABLE.h.
