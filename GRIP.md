# Alpha 4 · Compare physical grip with your usual HIGGS grip

Requirements are Skyrim VR 1.4.15, SKSEVR 2.0.12 and HIGGS 1.10.10.
Use a copied MO2 profile and a disposable save. This build has passed
simulated checks only.

1. Exit Skyrim. Disable all earlier SVRPhysics versions. Keep the rest of
   the working profile as it was, including CHIM, OAR and combat mods.
2. Install the Alpha 4 ZIP in MO2. No installer menu or ESP is expected.
   Enable it on the left and start via SKSEVR.
3. Load a save. Wait a few seconds for "SVR Physics 4 ON". The plugin
   waits for 180 player updates. Keep your hands empty until then.
4. Use the HIGGS grip on a sword or dagger already on the floor. Leave
   the other hand empty. Look for "loose blade detected". If using a
   weapon from your own inventory, drop a spare plain one manually first.
   Do not equip it from Spell Wheel for this test.
5. Reverse direction quickly and gently press the flat against a solid
   wall or table. Look for more lag on reversal and resistance at contact.
   A blade held by HIGGS is still a loose world object.
6. Release it. With the Skyrim window focused on the PC, press F8 once.
   Check for "OFF" and grip the same sword again. Repeat the motion.
   If you already use physics grabs in HIGGS the difference may be smaller.
   F8 again enables the grip test. Re-grab after every change.
7. Optional throw comparison. Use an open, empty area, with no NPCs nearby.
   Throw the loose blade in each mode. The boost applies only above the
   existing HIGGS velocity threshold. Keep the same throw effort.

## Boundaries

HIGGS selects its grab mechanism before telling us what was grabbed.
While enabled, all new HIGGS grabs use its physics mode. Extra motor
limits apply to swords, daggers, greatswords and one-handed axes. If a
non-blade is already in the other hand the extra limits are skipped.
A held bow or crossbow is excluded from motor tuning and throw boosts.
No changes to equipped weapons, archery inputs, OAR files or PLANCK.
This build does not implement lodging, parrying or equipped blade inertia.

## Troubleshooting

- Press Win+R and enter %TEMP%\SVRPhysics-alpha4.log to see startup, grip
  and toggle events. If absent, look for SVRPhysics.dll in sksevr.log and
  check MO2's Data tab for SKSE/Plugins/SVRPhysics.dll.
- The INI in this mod controls StartEnabled, ShowHUD, BladeAcceleration,
  ThrowMode and ThrowPercent. Restart after editing. ThrowMode 0 keeps
  normal throws, 1 boosts blades, and 2 boosts loose items except bows
  and crossbows. The default factor is 2.5 or the existing higher value.
- Exit the game and disable this mod in MO2 to remove it. There are no
  scripts, dependencies bundled or changes to HIGGS files.
