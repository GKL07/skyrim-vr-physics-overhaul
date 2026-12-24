# Skyrim VR Physics Overhaul

## Alpha 9 · Guided thrusts and lighter handling

[Download the Alpha 9 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.9.zip?raw=true)
· [Install and test](ALPHA9.md) · [Developer notes](HANDOFF.md)

**Experimental. Use a disposable save and quit without saving.**
Replace older SVRPhysics builds. This version guides the blade along
the entry angle as the target moves, tunes the grip during contact
and checks for delayed deaths after a strike. Watch for grip drift,
jitter and double damage. Headset verification is pending.

Build with `make wheel`. The following sections describe older builds.

## Historical Alpha 8 · Penetration and slicing test

[Download the Alpha 8 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.8.zip?raw=true)
· [Install and test](ALPHA8.md) · [Developer notes](HANDOFF.md)

**Experimental. Use a disposable save and quit without saving.**
Replace earlier SVRPhysics versions. Test a plain iron sword against a
hostile unarmored torso. Alpha 8 checks how far the blade advances
relative to the struck bone, tracks re-grabbed swords and tests moving
edge contact. The experimental damage fallback is enabled. Check for
double hits. Headset verification is pending.

## Historical Alpha 7 · Blade contact, lighter grips and performance

[Download the Alpha 7 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.7.zip?raw=true)
· [Test and log checklist](ALPHA7.md) · [Developer notes](HANDOFF.md)

**Experimental. Test on a disposable save and exit without saving.**
Replace earlier SVRPhysics versions. A converted sword can now detect
a thrust from its tip without a PLANCK hit event. Up to four released
blades can stay lodged in the loaded cell without a countdown. F8
frees them. This build also tunes grip response, budgets actor checks
and records performance counters. In-game verification is pending.

## Historical Alpha 6 · Enchantments and spell infusions

[Download the Alpha 6 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.6.zip?raw=true)
· [Install and test both effects](ENCHANTMENTS.md) · [Developer notes](HANDOFF.md)

**Experimental. Use a disposable save and exit without saving.**
Disable earlier versions. Enchanted weapons stay equipped for normal
charge use and temporary spell effects. For Conduit on a plain weapon,
ready the spell before equipping the sword. Only unprotected weapons get
the physical HIGGS handoff. Headset behavior remains unverified.

## Historical Alpha 5 · Physical melee test

[Download the Alpha 5 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.5.zip?raw=true)
· [Install and test](WHEEL.md) · [Developer handoff](HANDOFF.md)

**Experimental. Use a disposable save and exit without saving.** Disable
earlier SVRPhysics builds and restart Skyrim. Equip one plain sword via
Spell Wheel after the startup message. This build uses the real inventory
item and the normal HIGGS grip. It tests thrusts, temporary lodging,
weapon contact and recoil, and Dismembering Framework requests.
It also sees qualifying equips outside Spell Wheel. A missed grab can
leave the item on the floor. No headset test has been performed here.

## Historical Alpha 4 · Loose weapon grip test

[Download the Alpha 4 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.4.zip?raw=true)
· [Test and compare](GRIP.md) · [Developer handoff](HANDOFF.md)

This build tests the weight and collision response of real world objects
held through HIGGS. Install only Alpha 4. Pick up a loose sword from the
floor, move it against a wall, release, press F8 and pick it up again to
compare. The game HUD reports the mode and the first loose blade detected.
Spell Wheel equipment, inventory and combat are untouched. This is still
an experiment. The game and headset have not been tested here.

Build Alpha 4 with `make grip`. The older `make package` and
`make diagnostic` targets reproduce the older experiments below.

## Previous experiments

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
    make wheel

Or install the ziglang==0.13.0 Python wheel and use
`make ZIG=/absolute/path/to/ziglang/zig wheel`. Generated files go in
build/. Only versioned MO2 archives belong in releases/. Each installer
choice installs just SVRPhysics.dll and SVRPhysics.ini under SKSE/Plugins.
No external dependencies, saves or user logs are bundled.

Use a new version and ZIP filename for each published build. Update the
installer, plugin info, log name, documentation and release links together.
