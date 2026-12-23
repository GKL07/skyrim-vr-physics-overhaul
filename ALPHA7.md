# Alpha 7 · Blade contact, lighter grips and performance

[Download the MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.7.zip?raw=true)
· [Development notes](HANDOFF.md)

**Use a disposable save, disable autosaves and exit without saving.**
The handoff removes the real item from your inventory. A missed grab
can leave it on the ground. This build has only run in simulated tests.

## First run

1. Quit Skyrim VR. Disable Alpha 6 and any other SVRPhysics version in
   MO2. Install the new ZIP directly and enable it. Let its DLL and INI
   win. Leave the rest of your working profile unchanged. No new mods,
   animation files or dependency changes are required.
2. Launch SKSEVR. Wait for “SVR Physics 7”. Start with empty hands
   and one plain, unenchanted iron sword. Stand still for ten seconds.
3. Equip through Spell Wheel. Wait for **physical weapon in hand**.
   Move and turn the sword in open air for ten seconds. Check how easily
   the tip follows you, how fast you walk, and whether the game stutters.
   A sword picked up from the floor gets the grip tuning. This build's
   stabbing and parry checks require a fresh physical handoff.
4. Use a one-handed grip. Stay in combat stance so PLANCK can register
   hits. On a lightly clothed opponent, try a sideways cut, then three
   straight point-first thrusts at the torso. Look for **Thrust - blade
   tip contact** or **Thrust - PLANCK contact**. Check actual depth,
   enemy health and whether the opponent gets pushed away. Pull back
   to withdraw. Try a heavy cuirass as a comparison.
5. Release after the blade sinks in. If **Blade lodged** appears, wait
   at least 20 seconds and move around. Press **F8** with the game
   focused to free all blades. Confirm they fall and can be recovered.
6. For a performance comparison, release the weapon, then press F8
   until the HUD says physical equips are off. Spend ten seconds in
   the same view. F8 stops future conversions and tracking. It cannot
   put a dropped weapon back into inventory. For a full baseline,
   restart with SVRPhysics disabled and reload the original test save.

## Logs after each test

- **Every time** send `SVRPhysics-alpha7.log`. Press **Win+R**, type
  `%TEMP%`, press Enter and find the file. It appends across launches.
  Wait at least five seconds after testing before quitting normally.
  Include the last HUD message, weapon and hand, and when the slowdown
  began. A SteamVR frame timing screenshot is useful if available.
- **First run, a crash, missing hits or continued lag** also send
  `sksevr.log`, `higgs_vr.log` and `activeragdoll.log` from
  `Documents\My Games\Skyrim VR\SKSE`. If present, include the
  newest matching crash log. Collect these before launching again.
  No save files or full mod list are needed.

## Settings and limits

- **LightGrip=1** speeds up constraint response and initial pickup,
  and reduces walking slowdown while holding melee weapons. It skips
  mixed weapon and non-weapon grips. It leaves world mass, throw
  velocity, grab mode and your HIGGS files unchanged. A keyframed grab
  already follows the hand directly. Frame drops can still cause lag.
- **TipCheck=1** checks for an actor's body along the moving blade tip.
  It works alongside PLANCK on swords, daggers and greatswords. The
  contact check estimates the point from model bounds. Unusual meshes,
  armor, shields or missing collision shapes can give different results.
  An insertion temporarily disables the blade's collision and advances
  the grip. It does not add a second damage hit. Damage and dismemberment
  still depend on game and PLANCK events and can differ from equipped
  weapon damage. Use the health comparison above.
- **Lodging=1** and **LodgeSeconds=0** allow up to four released blades
  without a countdown, plus one active insertion. Set LodgeSeconds to
  1–3600 for a timeout, or Lodging to 0 to disable lodging. The first
  F8 frees any active or lodged blades. With no blades embedded, F8
  toggles handoffs. Saving, reloading, changing cells, a missing bone,
  an invalid pose or a large position jump can release a blade. There
  is no saved attachment. For a stuck blade, exit without saving.
- **Blocking=1** uses a limited number of actor checks. Late attacks
  and crowded fights may get through. Set to 0 and restart to isolate
  the parry task if stutter persists. **Diagnostics=1** writes two
  summary lines about every five seconds. The timings cover plugin
  callbacks and tasks, not the renderer or overall headset FPS.
- [Alpha 6 enchantment protections](ENCHANTMENTS.md) remain enabled.
  Qualifying inventory and holster equips can also trigger a handoff.
  As before, direct Dismembering Framework requests bypass some of
  its chance rules. Set Dismemberment to 0 to leave decisions to DF.

To uninstall, exit without saving, disable Alpha 7 in MO2 and load the
pre-test save. The ZIP contains only SVRPhysics.dll and SVRPhysics.ini.
The temporary log can be deleted. No callbacks survive process exit.
