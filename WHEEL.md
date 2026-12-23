# Alpha 5 · Physical melee test

[Download the Alpha 5 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.5.zip?raw=true)
· [Source and development notes](HANDOFF.md)

**Use a disposable save. Do not save during the test.** This experiment
removes the real weapon from inventory. It can land on the ground, become
inaccessible, or lose a favorite assignment. A failed grab never creates a
replacement. The DLL was cross-compiled and tested with simulated game
interfaces. In-game behavior, crashes and save safety remain unverified.

## Install

1. Exit Skyrim VR completely. Copy your MO2 profile, use separate saves
   and disable autosaves for the test. Disable all earlier SVRPhysics
   versions, including Alpha 4. Leave your working setup including CHIM
   unchanged for the first run.
2. Use MO2's **Install a new mod from an archive**. Select the ZIP as-is
   and enable it. In the Data tab, check that both SVRPhysics.dll and
   SVRPhysics.ini under SKSE/Plugins come from Alpha 5.
3. Launch SKSEVR through MO2. This build targets Skyrim VR 1.4.15,
   SKSEVR 2.0.12, HIGGS 1.10.10 and PLANCK 0.8.3. Keep Spell Wheel VR,
   VRIK and OAR enabled. Dismembering Framework 1.2.3 is optional.
   No new mod, animation files, plugin list entry or MCM setup is required
   for the existing profile. Alpha 5 leaves HIGGS weight and throws alone.

## What to try

1. **Handoff.** Stand over a clear floor with both hands empty. Carry
   exactly one plain iron sword. Use a cheap, unenchanted, untempered
   weapon without a custom name or poison. Wait for “SVR Physics 5 -
   equip a plain sword”. Select it in Spell Wheel. Expect “SVR Physics -
   physical weapon in hand”. Skyrim should have removed the sword from
   inventory. You should be able to release it like a bottle and find
   one sword on the floor. A HUD message confirms the HIGGS reference,
   not the quality of the grip. Check the floor and inventory if it misses.
2. **Start again with a fresh handoff** for combat. Reload the test save
   if needed. A sword picked up from the floor doesn't get the combat
   features. Keep your hands in combat stance. PLANCK can suppress hits
   while sheathed.
3. **Stab.** With a one-handed grip, make a quick straight thrust into
   an unarmored opponent's torso. Try pulling back. On another thrust,
   release while the point is still in, within five seconds. Expect
   “Blade lodged - F8 releases it”. A supported loose weapon should
   follow the struck bone for up to 12 seconds and then fall. Compare
   with a sideways slash and a heavy cuirass. Neither should trigger
   insertion. The effect advances the HIGGS grip on a PLANCK hit.
   Actual depth depends on collision response.
4. **Block.** Face a human enemy with a sword in their right hand.
   Cross the incoming blade early in the swing. Compare with a deliberate
   miss. “Blade contact - recoil requested” means an animation request
   was accepted. Check whether the enemy recoils and whether you still
   lose health. Late hits can land. The experiment cannot cancel damage
   that has already been processed.
5. **Dismemberment.** Try a killing thrust or quick cut to an exposed
   limb on an enemy supported by your installed Framework data. The
   plugin requests the exact struck bone only on a confirmed dead actor
   and skips a node the Framework already marked. A corpse still needs
   a PLANCK hit event. A request does not guarantee a severed limb.
   The direct Framework call bypasses its normal chance and some MCM
   conditions. Alpha 5 applies its own coarse heavy armor check first.
   Set Dismemberment=0 to leave all decisions to the Framework.

## Scope and controls

- **F8** with Skyrim focused frees an active insertion or lodged blade.
  Otherwise it toggles future handoffs and stops tracking existing grips.
  It does not return gear to inventory. The INI controls startup. Set
  Blocking, Penetration or Dismemberment individually to 0 to isolate
  an issue. LodgeSeconds accepts 0 to 30. Zero disables lodging.
- The plugin watches new weapon slot changes. Inventory and holster
  equips can also trigger it. It skips weapons already equipped on load,
  duplicate stacks, unsupported extra data, bound weapons, bows,
  crossbows, staves and spells. Avoid quest items and valuable gear.
  Weapons with a shared two-hand grip are outside the combat test.
- Swords, daggers and greatswords can trigger the blade tests. Other
  ordinary melee weapons can be handed over and used for the block test.
  The block check estimates weapon lengths. It covers right-hand enemy
  melee swings aimed at you. There is no projectile defense or damage
  immunity. Armor coverage uses body regions and equipment slots.
- Skyrim sees an empty weapon slot. PLANCK damage may be unarmed.
  Equipped weapon perks and companion mods such as TrueWieldVR,
  Immersive Weapon Penetration VR and WeaponCollision may behave
  differently. OAR animations and mod combinations need headset tests.
  Alpha 5 adds no thrown penetration, throw boost or permanent weld.

## Feedback and removal

If a step fails, note the last HUD message and which hand you used.
Press **Win+R**, paste `%TEMP%` and press Enter. Attach
`SVRPhysics-alpha5.log` along with the latest sksevr.log. The Alpha 5
file appends on each launch. If missing, check the winning files in MO2.
Stop the test after any crash, missing item or stuck blade.

Exit without saving. Disable or remove Alpha 5 in MO2 and load the
pre-test save. The ZIP installs only the DLL and INI. Callbacks end on
process exit. The temporary log can be deleted. No dependencies are
installed or removed. Removing the DLL cannot undo inventory or
Framework changes written into a save.
