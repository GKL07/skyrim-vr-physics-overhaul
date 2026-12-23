# Developer handoff

## Alpha 4 grip experiment

Build with `make grip` and test with [GRIP.md](GRIP.md). Keep this build
separate from the isolated drop path. src/grip.c links neither plugin.c
nor startup.c. It uses the shared HIGGS interface declarations in higgs.h.
The one direct game call is ShowHUDMessage via VR Address Library ID 52050
(0x908170) from a main-thread SKSE task, guarded by the exact VR runtime.

HIGGS decides between its legacy and constraint-based grab in
Hand::ShouldUsePhysicsBasedGrab before it fires the grabbed callback.
ForcePhysicsGrab therefore applies to all new grabs while the mode is on.
The other overrides are conditional on held references before HIGGS Update.
Hand::Update caps motor force by object mass times grabConstraintMaxForceToMassRatio.
Lowering that cap and the linear/angular tau targets changes how rapidly
the blade follows. A slower-moving sword should be able to press into a
wall with less force. Verify this at different refresh rates. Restore
settings after each update and check for side effects on another hand.
Shared setting changes can affect both hands if a second grab begins
inside the same HIGGS update. No save records or third-party INI writes.

The equipment-to-physical handoff and independent combat are still open.
This experiment tests loose grips without reviving the unverified drop
path. Do not interpret a successful Alpha 3 load as a gameplay test.

**Alpha 3 diagnostic.** A crash was reported before the save finished loading.
The cause is unknown. The subsequent crash report and SKSE log did
not list SVRPhysics and cannot establish a plugin failure. Follow [the diagnostic instructions](DIAGNOSTIC.md).
The old log-only setting still ran HIGGS and equipment reads. The 90-update
warmup only gated isolated inventory tasks. No gameplay code links into
the diagnostic. Keep the Alpha 2 files for comparison with the test below.

## Alpha 2 gameplay build

## Design goal

Allow a player to equip through Spell Wheel, hold a physically responsive
weapon, thrust a blade into an enemy, release it in place, pull it out,
and parry a moving weapon. Preserve VRIK, HIGGS, PLANCK and OAR. Treat
held and thrown penetration as separate requirements. Keep bows and
crossbows out of the first integration. The remaining goals include
armor-aware thrown impacts, optional dismemberment and a reversible
upgrade path without permanent patches or third-party uninstalls.

## Where the two modes diverge

- In equipped combat, Skyrim retains its equipped item. PLANCK checks
  GetEquippedObject and the direction of the weapon offset node when it
  classifies a stab. WeaponCollision uses equipment, SHIELD and WEAPON
  bone transforms. Its parry logic depends on the equipped weapon path.
- Immersive Weapon Penetration VR 1.8.0 can measure thrusts from the hilt
  with bThrustFromWeapon. That option alone establishes neither loose
  object support nor an API for handing over a lodged weapon. MCM Helper
  can override INI settings. Stab effort can change PLANCK settings. Leave
  those controls to the existing mods. TrueWieldVR's release behavior and
  the parry result must be verified in-game.
- In the physical test, one real inventory item is dropped and passed
  to HIGGS. Once the slot clears, a contact with the loose reference does
  not imply a PLANCK equipped stab or a weapon parry. No interface has
  been verified that supplies the missing equipped identity to both mods.
  Duplicating the weapon would risk double hits and inventory corruption.
- Alpha 2 chooses the equipped path at SKSE PostPostLoad if any DLL in
  the veto mask is present. Presence does not prove initialization or
  gameplay success. PLANCK interface 001 is read only. OAR and PLANCK
  alone do not veto the isolated experiments. No OAR files are installed.
- In combat mode the boost ignores a HIGGS reference whose base form
  matches either equipped slot or the last item removed from either slot
  in the previous 45 player updates. Protection follows a direct hand swap
  and lasts through the grip. It is a heuristic. Another identical sword
  may also be protected. Delayed transfers or multiple rapid changes may
  be missed. The per-update HIGGS velocity factor affects both hands, so
  mixed eligibility suppresses boosting. A stronger existing factor wins.

## Code and checks

- src/vr.h defines the x64 adapters and inventory operations. Runtime is
  0x010400F1 for SKSEVR 2.0.12. Alpha 1 checked the wrong final nibble.
- src/plugin.c handles messages, hand observation, throw factor restoration
  and the isolated one-shot drop task. src/compat.h contains the module
  guards, PLANCK inspection and equipment transition history.
- tests/simulation.c uses a synthetic memory layout and mocked interfaces.
  make package runs these tests, cross-compiles the DLL and checks exports,
  archive integrity and all FOMOD selections. See README.md for tools.
  No automated test proves the game offsets, real HIGGS timing, MO2 INI
  resolution, animation contact timing, inventory safety or save safety.
- Keep third-party source, DLLs, user logs, mod lists and saves out of
  release archives. No live processes or external build services required.

## Next validation

Run TESTING.md from a disposable save. Compare companion-only, log-only
and boost modes with the same OAR attack. Check that releasing a lodged
weapon leaves exactly one retrievable item. Record slot and HIGGS grip
changes around that release. Identify whether TrueWield exposes an
equipped-to-world transition API before attempting an independent bridge.
For loose physics, establish a hit's actual source reference, struck actor,
bone, contact, armor coverage and attack direction before attaching anything.
PLANCK's last hit alone can be stale or from another hand. Verify cleanup
on regrab, cell change, ragdoll, death, load and shutdown. A standalone
parry needs a way to cancel one verified incoming strike without doubling
the companion's block. Avoid fixed animation time windows with OAR.

## Upstream references

- [HIGGS](https://github.com/adamhynek/higgs/tree/93bf67b1bc4c4a11a20ccaef0d5012781d0d7eee)
  interface 001, src/hand.cpp, src/pluginapi.cpp and src/hooks.cpp.
- [PLANCK](https://github.com/adamhynek/activeragdoll/tree/e5f62cc055f9e3d7be64066e40b31c6fca697f5b)
  include/planckinterface001.h, include/utils.h and src/main.cpp.
- [WeaponCollisionVR](https://github.com/ijwzac/WeaponCollisionVR/tree/fc2f42f29e5834fd88b070c01fe1bd8a80bc4f5e)
  src/OnFrame.cpp and src/OnMeleeHit.cpp.
- [CommonLibVR](https://github.com/alandtse/CommonLibVR/tree/67a9b37beb0c5c1af7159b75cea860991c4a077f)
  SKSE stubs, RE inventory structures and ExtraContainerChanges vtable.
- [Skyrim VR Address Library](https://github.com/alandtse/skyrim_vr_address_library/tree/61b08a501f95aaca575d23483684989c48f25d26)
  database.csv IDs 517014 (player), 15868 (count), 12204 (handle lookup).
