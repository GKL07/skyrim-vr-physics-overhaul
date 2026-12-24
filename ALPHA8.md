# Alpha 8 · Penetration and slicing test

[Download the Alpha 8 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.8.zip?raw=true)
· [Developer notes](HANDOFF.md)

**Use a disposable save, turn off autosaves and quit without saving.**
This build passed simulated tests. It still needs a headset test. The
handoff removes the real sword from inventory. A missed grab or a release
can leave it in the world.

## Install

1. Quit Skyrim VR. In MO2 disable Alpha 7 and any other SVRPhysics builds.
2. Install the ZIP directly, enable it and let both its DLL and INI win.
   Leave the rest of your working profile as it was for Alpha 7. No new
   dependencies or animation generation are needed.
3. Launch SKSEVR. Load the test save with empty hands and wait for
   **SVR Physics 8**. Equip one plain iron sword through Spell Wheel.
   Look for **physical weapon in hand**. Keep the other hand empty.

## First test

Use one hand, stay in combat stance and find a hostile humanoid with an
unarmored torso. Wait until they lower their guard.

1. **Stab.** Thrust point first, keep pushing briefly, then hold still.
   Watch the blade itself. Does it enter the torso, stop short or shove
   the target? **Blade advanced** means the blade moved far enough
   relative to the struck bone. Check the health bar separately.
2. **Withdraw and lodge.** Pull straight back. Thrust again and release
   while the blade is inside. Look for **Blade lodged** and check that
   the sword follows the target for at least 20 seconds. There is no
   default timer. With Skyrim focused, **F8** frees all active blades.
   When there are none to free, F8 toggles the mod.
3. **Pick up and slice.** Grab the loose sword again with HIGGS. Swing
   sideways across the torso. Look for **Slice - moving edge** or
   **Slice - PLANCK**. Check whether the blade follows through and how
   many times health drops. These messages indicate detected contact.
4. **Compare armor.** Try the same thrust against a heavy cuirass.
   Penetration should be blocked. Wait five seconds before quitting.

## What to send

Press **Win+R**, enter `%TEMP%` and attach **SVRPhysics-alpha8.log**.
Include which messages appeared, whether the point visibly went in,
whether it stayed after release and any health changes or stutter.
If the game crashes or the startup message never appears, also send
`sksevr.log`, `higgs_vr.log`, `activeragdoll.log` and any matching crash
log from `Documents\My Games\Skyrim VR\SKSE` before relaunching.

## Limits and settings

- This test covers held plain swords, daggers and greatswords. Enchanted
  equips stay equipped. For a Conduit infusion ready the spell first.
  Shared grips, bows and thrown penetration are outside this test.
- `Penetration=1` lets HIGGS drive the blade forward on eligible contact.
  The plugin estimates depth from model bounds and the moving bone.
  Visual overlap with the skin can differ. Up to four blades can stay
  lodged in the current cell. Saving, loading, losing the bone or a large
  pose jump can release them. F8 cannot return a sword to inventory.
- `Slicing=1` lets the blade pass through for about 155 ms on an eligible
  side stroke. Collision changes affect the whole weapon, so it can also
  pass through nearby objects during a cut or stab. This does not carve
  new wounds into meshes. Dismembering Framework handles eligible bones.
- `WeaponHits=1` enables an experimental damage fallback. If Skyrim and
  PLANCK have reported no recent player hit on that hostile target, the
  plugin can submit a weapon hit for a detected cut or measured entry.
  A late hit could double damage. If that happens, set `WeaponHits=0` in
  this mod's `SKSE/Plugins/SVRPhysics.ini` and restart. This leaves
  penetration and slicing enabled.
- `TrackPickups=1` includes eligible plain blades grabbed from the ground.
  Set it to 0 to restrict tracking to fresh equip handoffs.
- To remove this build, quit Skyrim, disable or remove it in MO2 and
  reload your untouched save. The ZIP includes only the DLL and INI.
  It installs no dependencies and changes no OAR files.
