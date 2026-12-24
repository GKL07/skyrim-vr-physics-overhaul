# Alpha 9 · Guided thrusts and lighter handling

[Download the Alpha 9 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.9.zip?raw=true)
· [Developer notes](HANDOFF.md)

**Use a disposable save with autosaves off. Quit without saving.**
The mod drops the real item from your inventory. A missed grab can
leave it on the ground. This build passed simulations and still needs
testing in Skyrim VR.

## Install

1. Quit Skyrim VR. Disable Alpha 8 and any older SVRPhysics builds in MO2.
2. Install the ZIP directly. Enable it and let its DLL and INI win.
   Keep the other mods from the last test enabled. No dependency changes,
   animation generation or OAR edits are needed.
3. Launch SKSEVR and load the test save. Start empty-handed. Wait for
   **SVR Physics 9** and equip one plain iron sword with Spell Wheel.
   Look for **physical weapon in hand**. Leave the other hand empty.

## What to test

Use a one-handed grip in combat stance. A lightly clothed hostile
humanoid with their guard down makes a good first target.

1. **Weight.** Rotate your wrist, stop sharply and reverse direction.
   Check for lag, shaking or overshoot in the air and after contact.
2. **Stab.** Thrust straight into the torso. Pause briefly, then push in
   and pull straight back. Does the point go inside and track the same spot
   when the enemy moves? **Blade seated** is a depth estimate. Report
   whether it matches what you see. A heavy cuirass should stop entry.
3. **Leave it in.** Thrust again and release the HIGGS grip while the
   point is inside. Look for **Blade lodged**. The blade should stay
   attached as the target moves. Press **F8** with Skyrim focused to
   free active blades. When none are active F8 toggles the mod.
4. **Cut.** Pick the sword back up and swing sideways across an exposed
   arm. Check for **Slice**, follow-through and health loss. Compare a
   killing stroke on a limb with a strike on the same limb of a corpse.
   Dismembering Framework decides whether the specific bone is supported.

Wait at least five seconds, then quit without saving. Press **Win+R**,
enter `%TEMP%` and attach **SVRPhysics-alpha9.log**. Tell me what you saw
for the stab, release, weight and killing stroke. A short side-view clip
of a failed stab is useful if available. If Skyrim crashes, also collect
the matching crash log, `sksevr.log`, `activeragdoll.log` and `higgs_vr.log`
from `Documents\My Games\Skyrim VR\SKSE` before relaunching.

## Settings and limits

Defaults are in this mod's `SKSE/Plugins/SVRPhysics.ini`. Restart after edits.

- `GuideBlade=1` continually adjusts the HIGGS grip relative to the struck
  bone. Pulling back, twisting far enough or losing tracking can release
  the blade. The hilt may shift in the hand. Set to 0 for the single push
  used previously. A missing or mismatched hand pose uses this fallback.
- `LightGrip=1` tunes follow speed during movement and collision. Set to
  0 for your normal HIGGS settings if it becomes jittery. Loose item mass
  and throw strength are unchanged.
- `LodgeSeconds=0` leaves up to four released blades in the loaded cell
  without a timer. A save, load, invalid bone or sudden pose change can
  release them. F8 cannot return items to inventory.
- `Slicing=1` starts follow-through earlier. A cut briefly disables the
  whole blade's collision. A thrust can do so until extraction. The sword
  may pass through nearby objects. Cuts do not create new wound meshes.
- `WeaponHits=1` tries a native weapon hit on otherwise unreported
  contacts with hostiles. A late normal hit could double damage. Set to
  0 if this occurs. The fallback requires you to keep holding the sword
  through its short delay.
- `Dismemberment=1` allows direct requests for confirmed deaths and corpses
  on unprotected parts. The mod watches briefly for a delayed death. Another
  source of damage during that window could contribute to the kill. These
  requests bypass chance rules. Set to 0 for DF's own handling only.
- Test plain swords, daggers and greatswords. Enchanted equips stay
  equipped. For a Conduit infusion ready the spell before the weapon.
  Shared grips, bows and throwing penetration are outside this test.

To remove, quit Skyrim, disable the mod in MO2 and reload the untouched
save. This ZIP installs only the DLL and INI.
