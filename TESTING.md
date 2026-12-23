# Skyrim VR Physics Overhaul v0.1.0-alpha.1

Experimental Windows SKSEVR plugin. No headset or live game test yet.
Use only a disposable character in a copied MO2 profile. Do not save.
The physical preset drops a real item. If a grab fails it can fall through
the world or be lost. Quit without saving and return to the untouched save.

## First launch

1. Exit Skyrim. In MO2, copy your usual profile, give the copy a clear test
   name, enable profile-specific saves and start a disposable character.
   Keep your original saves backed up. Leave your main profile untouched.
2. Keep SKSEVR, HIGGS 1.10.10, VRIK, PLANCK, SkyUI, VR Tools, VR Address
   Library, Spell Wheel VR, Skyrim VR ESL Support and their requirements.
   Leave your archery and dismemberment setup alone.
3. In the test profile only, uncheck these left-pane mods if present.
   These are candidates for overlapping behavior, not proven conflicts.
   - Weapon Throw VR
   - Grab And Throw
   - Swap Drop & Hold redux 3.0.1 and Swap Drop and Hold Add Spells
   - TrueWieldVR
   - Physical Collision VR
   - Pseudo Physical Weapon Collision and Parry AE SE VR
   - Immersive Weapon Penetration VR 1.8.0
   Check MO2 for missing masters. If a change breaks a dependency,
   restore that mod and its patches. Never launch with missing masters.
   Don't delete shared files. Keep Instant Equip VR enabled initially.
4. Launch through SKSEVR once without this plugin. Verify Spell Wheel can
   equip a plain Iron Sword, then unequip it. Check HIGGS can grab and
   release a loose object. Exit Skyrim. Use this as the baseline.
5. Click MO2's Install a new mod from archive, pick the ZIP, select
   Monitor only and enable the mod in the left pane. No ESP is expected.
6. Load a disposable save in an open, level interior. Have both hands
   empty. Wait five seconds. Use Spell Wheel to equip exactly one plain,
   unmodified Iron Sword or Iron Dagger in your right hand. Avoid stolen,
   named, poisoned, quest, enchanted or upgraded items. Don't dual wield.
   If necessary, on a disposable character with none, the console command
   player.additem 00012EB7 1 adds one Iron Sword.
7. Exit. Press Win+R, enter %TEMP% and open SVRPhysics-alpha1.log.
   Check the last session for HIGGS connected, Session started and
   "Monitor: eligible item". If absent, stop here. Send that log and
   Documents/My Games/Skyrim VR/SKSE/sksevr.log for diagnosis.

## Physical test

Only after the monitor passes, reinstall the ZIP in the test profile,
choose the physical preset matching Skyrim's left-handed mode and replace
the old test install. Keep only one copy enabled. Repeat step 6. The first
eligible equip from ANY source can trigger the test, including a holster.
It should leave inventory and move to the hand. Keep the HIGGS grip held
as the wheel closes. If the item falls, look at the floor. Do not repeat
the equip or save. If held, move slowly against a wall and release over
a clear floor. Check that exactly one sword remains and report its grip
orientation. The log should say "HIGGS confirmed the same physical reference."
There is one drop attempt per game load. No automatic inventory return.
Quit without saving. Compare the monitor and physical logs.

The two throw-only presets work on loose HIGGS objects without removing
anything from inventory. Throw toward a clear, empty area. The physical
presets also enable the blade boost. For custom settings use MO2's INI
editor for SKSE/Plugins/SVRPhysics.ini in this mod and restart the game.
ThrowMode 0 preserves HIGGS defaults, 1 covers swords, daggers, one-handed
axes and greatswords, 2 covers items except bows and crossbows. Mixed
eligible and excluded objects in opposite hands suppress the boost.
ThrowPercent 250 sets HIGGS's factor to 2.5 above its velocity threshold.
This does not guarantee a particular flight distance or combat damage.

## Remove, update, or report

Exit the game completely. Disable or remove this mod in MO2. To update,
install the new uniquely named ZIP and enable only the new version.
No additional dependencies are installed. Restore the original profile
or re-enable test exclusions individually. Do not uninstall shared FUS
dependencies. The temporary diagnostic log can be deleted after exit.
Removing the DLL cannot undo a drop written into a save.
Report which preset ran, the selected hand, headset/controllers, grip
behavior, and whether the sword remained equipped, appeared on the floor
or moved to the hand. Include both logs, with any private paths redacted.
