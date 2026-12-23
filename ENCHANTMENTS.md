# Alpha 6 · Enchantments and spell infusions

[Download the Alpha 6 MO2 ZIP](releases/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.6.zip?raw=true)
· [Developer notes](HANDOFF.md)

**Test on a disposable save and exit without saving.** Plain weapons
can still leave inventory. This build has passed simulated tests only.

## Install

1. Quit Skyrim VR. Disable every older SVRPhysics mod in MO2.
2. Install the ZIP directly in MO2 and enable it. Keep your existing
   HIGGS, PLANCK, Spell Wheel, Conduit, enchantment and combat mods.
   No new dependencies or animation files are included.
3. Launch through SKSEVR. Wait for the SVR Physics 6 message. If the
   old version still appears, check which mod supplies SVRPhysics.dll
   and SVRPhysics.ini under SKSE/Plugins in MO2's Data tab.

## Test both effects on one weapon

Use an inexpensive sword with an obvious permanent enchantment, such
as fire damage. Choose a different element for Conduit. Carry only one
copy of the base weapon for a clear comparison.

1. With SVRPhysics disabled, check that the enchantment works, Conduit
   can infuse that weapon, and both effects work together. Note the
   charge level and the effects on a target. Reload the same test save
   with Alpha 6 enabled.
2. Select the sword in Spell Wheel. Expect **Enchanted weapon - kept
   equipped**. With a spell already readied, **Spell in other hand -
   kept equipped** is also expected. The sword should stay in inventory.
3. Apply the Conduit infusion normally. Hit the same type of target.
   Compare both effects and the ordinary charge use with step 1.
   The HUD confirms the handoff was skipped. It cannot confirm damage.
4. Let the infusion expire. The original enchantment should still work
   if it has charge. Unequip and re-equip the sword. Check its name,
   enchantment and remaining charge. Repeat with a player-enchanted
   sword if available.
5. For a plain sword you want to infuse, **ready the spell first**,
   then select the sword in the opposite hand. For a plain sword you
   want to hold physically, clear the spell, let the infusion expire,
   then unequip and equip the sword again. Expect **physical weapon in
   hand**. A missed grab can leave the weapon on the floor.

## What changes

The physical handoff removes an item from Skyrim's equipped slot.
Alpha 6 keeps enchanted weapons in that slot so the game and your mods
retain control of effects, charge use and expiry. It does not add a
second copy, cast the enchantment itself, or make infusions permanent.
If the original combination fails with SVRPhysics disabled, this guard
cannot add compatibility between the two other mods.

Protected weapons use the equipped grip and existing combat mods.
SVRPhysics loose-object release, lodging, parry and Framework requests
apply only to successful physical handoffs. A sword already converted
to a loose HIGGS object cannot gain this protection mid-grip. Return
it to inventory before starting the spell-first sequence.

In SVRPhysics.ini both optional checks default to 1.

- GuardSpellHand keeps a weapon equipped when **any** spell is in the
  other hand. This can include spells unrelated to Conduit.
- GuardActiveEffects checks player effects sourced by the weapon and
  timed effects from Conduit.esp. It can protect an unrelated weapon
  during a timed effect or miss script-only infusions. It does not
  assume a fixed plugin number. A positive check displays **Active
  infusion guard - kept equipped**.

Setting either check to 0 disables just that check. Built-in and
item-specific enchantments and charge data remain protected. F8 toggles
future physical handoffs when no blade is embedded. No HIGGS weight or
throw settings change. The [Alpha 5 combat test](WHEEL.md) still applies
to physical grips with the Alpha 6 version number and log filename.

If anything goes wrong, note the last HUD message, which hand you used
and whether the weapon was found or player-enchanted. Press **Win+R**,
enter `%TEMP%` and attach `SVRPhysics-alpha6.log` with sksevr.log.
To remove the build, exit without saving, disable Alpha 6 in MO2 and
load the pre-test save. Only the DLL and INI are installed.
