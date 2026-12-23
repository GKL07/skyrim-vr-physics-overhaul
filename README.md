# Skyrim VR Physics Overhaul

**For save-loading issues, test with SVRPhysics disabled first.**
[Alpha 3 diagnostic ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.3-diagnostic.zip?raw=true)
· [Diagnostic instructions](DIAGNOSTIC.md)

Alpha 3 records SKSE events only. Build it with `make diagnostic`.

## Alpha 2 gameplay experiment (on hold)

[Testing](TESTING.md) · [Developer handoff](HANDOFF.md)

**Experimental. Use a disposable profile.** The Windows DLL has been
cross-compiled and tested against simulated interfaces only. Alpha 1 is
superseded because it rejected Skyrim VR's runtime identifier.

## Which mode should I use?

Choose **Equipped combat + loose blade boost** with SKSEVR 2.0.12,
Skyrim VR 1.4.15 and HIGGS 1.10.10. Keep these existing mods enabled.

| Component | Role |
| --- | --- |
| PLANCK 0.8.3 | Recognizes thrusts from equipped swords, daggers and greatswords |
| Immersive Weapon Penetration VR and TrueWieldVR | Existing penetration, lodged weapon and release behavior |
| Pseudo Physical Weapon Collision and Parry | Interception of enemy attacks using equipped weapon positions |
| Spell Wheel VR and VRIK | Existing equipment selection and tracking |
| Open Animation Replacer | Existing animation selection. No animation files, graph edits or OAR overrides ship here |
| SVRPhysics | Preserves equipped slots, guards release transitions and can boost loose HIGGS throws |

This preset keeps an equipped sword equipped. It cannot make other plugins
treat an arbitrary HIGGS object as an equipped blade. Native loose-object
stabbing, lodging, parrying, thrown penetration and dismemberment are still
open. Compatibility with individual OAR animation packs and removal during
a playthrough remain unverified.

The separate **isolated physical** experiment drops a single plain iron
weapon and requests a real HIGGS grab. It intentionally gives up equipped
combat. Do not use that preset on an active character.

## Build and test

Use Linux with GCC, Make, Python 3, GNU binutils and Zig 0.13.0 on PATH.

    make test
    make package

Or install the ziglang==0.13.0 Python wheel and use
`make ZIG=/absolute/path/to/ziglang/zig package`. Generated files go in
build/. Only versioned MO2 archives belong in releases/. Each installer
choice installs just SVRPhysics.dll and SVRPhysics.ini under SKSE/Plugins.
No external dependencies, saves or user logs are bundled.

Use a new version and ZIP filename for each published build. Update the
installer, plugin info, log name, documentation and release links together.
