# Skyrim VR Physics Overhaul v0.1.0-alpha.2

Experimental Windows SKSEVR plugin. No live game or headset test yet.
Use a copied MO2 profile and a disposable save with a backup. Do not save
the test session. Skip alpha.1 because it rejected the VR runtime.

## Recommended test with your combat mods

1. Exit Skyrim completely. Copy your usual MO2 profile and select the copy.
   Keep SKSEVR 2.0.12, HIGGS 1.10.10, PLANCK 0.8.3, VRIK, Spell Wheel,
   Open Animation Replacer (OAR) and your animation packs enabled. Keep
   Immersive Weapon Penetration VR, TrueWieldVR, and Pseudo Physical Weapon
   Collision and Parry enabled. Leave archery and dismemberment alone.
   Restore these if you followed the isolated alpha.1 instructions.
2. Without SVRPhysics, check that the usual Spell Wheel sword equip, stab,
   release while lodged, retrieval and enemy parry work in this profile.
   Check an actual incoming swing with and without intercepting it. Note
   whether you took damage. Use the same opponent and OAR setup each time.
3. Exit. In MO2 remove the previous SVRPhysics test install. Install the new
   ZIP from archive and select "Equipped combat + loose blade boost".
   Enable it in the left pane. There is no ESP. Do not run Pandora or Nemesis
   for this DLL. Do not change other mods' INIs or MCM settings.
4. Start through SKSEVR. Load the same test save. Repeat step 2. Have one
   plain sword only. Check for duplicate weapons, a second damage event,
   a missing weapon, or a hand that stays locked. Stop if any occurs.
   Repeat a parry with a different OAR attack animation if available.
5. In a clear area, separately try a loose, never-equipped dagger picked
   up with HIGGS. Throw at an empty patch of floor. Compare with "Equipped
   combat - log only" using the same movement. The boost is for loose
   objects. This test does not give loose daggers the equipped combat mods'
   penetration or parry support.
6. Exit. Press Win+R and enter %TEMP%. Open SVRPhysics-alpha2.log. Look
   for "HIGGS 1.10.10 connected", "Equipped combat session started" and a
   blade slot message. A slot change during release may be normal. The log
   does not identify an actual stab or a successful parry. Compare the
   visible behavior before and after. Send the last session and sksevr.log
   with private paths redacted if help is needed.

If releases or throws misbehave, compare the log-only preset first. For
further isolation, disable Weapon Throw VR, then Swap Drop & Hold redux
and its add-on one group at a time in the copied profile. Restore any mod
whose removal breaks a dependency. Never launch with missing masters.

## Isolated physical experiment only

This is a separate inventory test. Do not use it to test parries or
penetration. Disable the following in a separate copied MO2 profile only.

- Weapon Throw VR
- Swap Drop & Hold redux and Swap Drop and Hold Add Spells
- TrueWieldVR
- Physical Collision VR
- Pseudo Physical Weapon Collision and Parry AE SE VR
- Immersive Weapon Penetration VR

Keep OAR, PLANCK, VRIK, Spell Wheel and HIGGS enabled. Start with the
isolated monitor preset, both hands empty. Wait five seconds after
loading. Equip one plain Iron Sword or Iron Dagger using Spell Wheel.
Avoid stolen, enchanted, named, modified or quest items. Exit and check
the log for "Monitor: eligible item". If the handoff was blocked, look
at the module names. Do not bypass the guard.

Only after monitor success, replace the test installation with the isolated
physical preset matching Skyrim's left-handed setting. Repeat the equip
while keeping the grip held. Any equip source can trigger the one drop
attempt per load. Check for "HIGGS confirmed the same physical reference".
The item can fall on the floor or be lost. Quit without saving.

## Settings and removal

In this mod's SKSE/Plugins/SVRPhysics.ini, ThrowMode 0 preserves HIGGS,
1 boosts swords, daggers, one-handed axes and greatswords, and 2 covers
items except bows and crossbows. ThrowPercent 250 sets the HIGGS velocity
factor to 2.5 over its threshold. Restart after changing presets or INIs.
Both hands retain normal velocity if one is excluded or protected.

Exit Skyrim before removal. Disable or remove SVRPhysics in MO2. Restore
the original profile. No third-party dependencies are bundled. Do not
remove shared FUS mods. The temporary diagnostic log can be deleted.
Removing a DLL cannot undo a drop written into a save.
