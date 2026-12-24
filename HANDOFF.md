# Developer handoff

## Alpha 9

Build with `make wheel` and follow [ALPHA9.md](ALPHA9.md).
Alpha 8 logged 26 drives, 24 depth estimates, zero lodges, seven slices,
14 fallback hit submissions and four DF requests. The user reported
no visible penetration. The counters measure plugin state. They cannot
establish visual overlap, damage, or why a blade was released.

- `src/guide.h` reads VR 1.4.15 PlayerCharacter hand nodes at
  0x3F0 + 8 times index 52 or 53 during PreVrikPreHiggs. These are the
  first-person nodes used by HIGGS and PLANCK. Store the blade rotation,
  hilt position and hand origin in bone coordinates. Project subsequent
  hand travel onto the rotating entry axis, constrain sideways movement
  and convert the desired pose back to hand space for SetGrabTransform.
  Verify the current grip still belongs to this drive. Break on excessive
  separation or twist. Invalid initial tracking falls back to one push.
- `src/wheel.c` requires at least 4 units of forward depth with less
  than 8 units of lateral error to mark entry. A recent seated pose can
  survive up to 95 ms and under 14 units of drop drift during release.
  Check `guided`, `ms`, `peakDepth`, `slips` and `lodged` against video.
  A rigid target moving toward the blade can also produce relative depth.
- `src/combat.h` uses OBND when it agrees with the scene bounds or
  there is no usable sphere. `src/tip.h` retries a closest-hit cast once
  if the held rigid body itself was first. Check `selfHits` to measure
  that case. Two edge samples run independently. Follow-through on a
  side stroke lasts 185 ms. The whole blade changes collision layer.
- `src/feedback.h` raises normal and colliding HIGGS motor response
  and recovery speed only in the paired callbacks. Watch for jitter,
  particularly at the roughly 30 updates per second in the last log.
- DF checks the latest eligible contact for delayed death for up to
  450 ms. Confirm death, bone attachment and armor again on the task.
  Already-dead probe contacts need no damage submission. The log shows
  the exact bone and DF's immediate IsDismemberedNode result. A missing
  marker can also mean delayed processing or a removed node. There is
  one candidate slot and a different attacker may land the final blow.
- Host tests cover axial control, lateral motion, withdrawal, conflicting
  grip edits, tracking jumps, obstruction, glancing strikes, release drift,
  delayed deaths and expiry. Native game behavior remains unverified.

## Alpha 8

Use `make wheel` and [ALPHA8.md](ALPHA8.md). The Alpha 7 session
recorded seven matching PLANCK events, 100 casts, four biped ray hits
and five grip shifts. Alpha 7 incremented `inserted` when it requested
a grip shift. It never measured entry and recorded zero lodges. A
drop ended tracking even though HIGGS subsequently grabbed loose swords.

- `src/wheel.c` can adopt a plain blade in an empty logical hand without
  another inventory operation. Contact changes the blade layer and calls
  bhkWorldObject_UpdateCollisionFilter (VR 0xDF88D0). HIGGS 001
  SetGrabTransform updates the desired node in hand space and HIGGS
  recalculates its constraint pivot. No actor transform is written.
- `src/tip.h` predicts short forward motion and subtracts any remaining
  gap when measuring depth. A drive has 350 ms to advance the contact
  point by at least 3 game units and the hilt by more than 1 relative
  to the struck bone. Only then does `inserted` increment. Check
  `drives`, `noDepth` and the per-drive `peakDepth` on release or
  extraction. Check visible depth independently in VR.
- Transverse movement at 53% and 87% of the estimated blade segment
  gets a closest-hit sweep when samples are within 100 ms. A matching
  PLANCK slash also starts follow-through. The whole blade loses
  collision for 155 ms during a slice. Test restoration near scenery.
- `src/damage.h` waits 85 ms for normal events on probe-only hits and
  remembers recent player melee hits for 550 ms per target. A game
  task checks the held blade, combat stance, actor, bone and protection
  again. A borrowed plain InventoryEntryData feeds HitData::Populate.
  Reject invalid, blocked, bash or wrong-weapon results before GetHit.
  `weaponHits` counts submissions. Check actual damage, delayed native
  hits and whether PLANCK still treats loose blades as unarmed.
- Runtime addresses follow PLANCK's RE/offsets.cpp for Skyrim VR 1.4.15.
  HitData ctor, Populate, GetHit and dtor use 0x76D000, 0x76D400,
  0x62F270 and 0x76D0F0 respectively. Host tests mock these calls.
  Verify them in-game before claiming support. `WeaponHits=0` isolates
  contact and grip behavior.
- Host tests cover a stalled motor, moving target, predicted gap, release,
  re-grab, wrist cut, save cancellation and duplicate hit suppression.
  They cannot validate Havok, native ABI calls or headset performance.

## Alpha 7

Use `make wheel` and [ALPHA7.md](ALPHA7.md). The Alpha 6 test log
confirmed three right-hand physical grabs and contained no insertion
or geometry rejection. It did not prove whether a PLANCK event arrived.

- src/tip.h performs a short TES::Pick (VR Address Library ID 13221)
  on forward motion relative to the player. The ray uses Havok scale,
  the projectile filter and the first collidable. Accept only biped
  layers, a same-cell actor, a node under its skeleton and a recognized,
  unprotected part. A matching blocked PLANCK event can veto pending
  contact. The probe never fabricates a hit or a DF event.
- src/wheel.c advances the grip on the next update. Only the held
  weapon's standard clutter or weapon layer can be temporarily muted.
  Check actual penetration, hit damage and layer restoration in VR.
  Lodging transfers retained references to one of four independent
  slots and skips stationary pose writes. No timer runs by default.
  F8, save, load, cell and bone invalidation release affected slots.
- src/feedback.h applies temporary HIGGS 001 tuning between the paired
  pre/post callbacks. It restores only settings still holding the applied
  value. Settings are shared during that interval. Check motion 4
  (keyframed) versus dynamic motion when evaluating grip feedback.
- The Sample line reports per-update callback, guard task and HIGGS
  interval timings in microseconds as average/peak. The HIGGS interval
  includes any other callbacks in that interval. Gaps count updates
  separated by over 25 ms. Compare held, idle and disabled samples.
  Contacts counts all hit events while tracking, live PLANCK events,
  matched hands, usable model segments, tip casts, hits, biped contacts,
  armor or unknown part skips, insertion and lodging.
- tests/wheel.c uses a mock collision query. It covers a thrust without
  a hit event, lateral motion, obstruction, armor, an hour of simulated
  time, overlapping lodges and release paths. A 100-handle list with
  no parries at 14 ms per update produced 80 actor resolutions over
  20 updates. VR call overhead, body geometry, animation latency and
  actual frame rate need testing in the game.

## Alpha 6 · Enchantment protection

See [ENCHANTMENTS.md](ENCHANTMENTS.md)
for the in-game comparison. The earlier physical path is described below.

- src/enchant.h checks the base TESEnchantableForm pointer at weapon
  offset 0x90, SPEL in the other hand, and the worn list presence bits
  for ExtraEnchantment (0x9B) and ExtraCharge (0x28). Empty and full
  charges are both protected. Unknown extras and ambiguous stacks
  continue to fail the original plain-item checks.
- src/wheel.c consumes a protected equip once. A later change to the
  spell hand or expiry of a buff does not schedule a drop. The SKSE task
  checks again before RemoveItem, including changes after scheduling.
- MagicTarget::ForEachActiveEffect (VR 0x558580) visits the player's
  effects on the task thread. It checks the source weapon and timed
  effects originating from Conduit.esp through the spell or base effect
  TESFileArray. This is a heuristic. No Conduit script or plugin data
  was available to establish which effects represent an infusion.
  Permanent helper abilities alone should not suppress plain handoffs.
- tests/wheel.c exercises both hands, charge and enchantment markers,
  effects in combination, delayed changes and the plain handoff. These
  checks establish that protected items never reach the removal call
  in the simulation. The equipped path delegates hits to the game.
  A physical grip with both effects remains open work. Verify the
  infusion's equip and unequip events and charge consumption before
  attempting to forward an on-hit effect. Avoid duplicate casting.

## Alpha 5 physical path retained in Alpha 6

Run `make test` for the host suites or `make wheel` for tests, the Windows
x64 DLL and the direct MO2 archive. Use Zig 0.13.0, GNU objdump, Python 3
and a C11 host compiler. See [WHEEL.md](WHEEL.md) for the headset test.

- src/wheel.c is a separate plugin entry point. The SKSE post-load
  handshake and HIGGS callbacks do not write any HIGGS settings. The
  initial 150 updates record the equipped slots. A new stable melee
  equip schedules one SKSE task. Revalidation checks the form, count,
  worn extra list and free hand. The real drop handle is resolved and
  compared to the reference held by HIGGS. There is no retry that
  removes another item. See src/vr.h and src/higgs.h.
- src/strike.h and src/wheel.c check TESHitEvent against PLANCK 001's
  current event, the matching hand, recent weapon travel, impact point,
  velocity, skeleton and armor. This infers contact from hand and motion.
  PLANCK does not identify the exact collider in its event. A thrust
  shifts the desired hand-relative transform. A release during insertion
  can temporarily keyframe the dropped weapon and follow a bone in local
  space. Only one wound is tracked. Verify motion and layer restoration,
  actual depth, regrabs, cell changes, death and equipment loss in VR.
- src/combat.h tests a segment from the loose model's bound against a
  swinging NPC's WEAPON node using live animation poses. It checks the
  NPC's target and queues graph events through an SKSE task. The result
  needs a health comparison with an unblocked swing. There is no patch
  to the melee hit routine and no fixed OAR animation time window.
- [Dismembering Framework 1.2.3](https://github.com/Seb263/SkyrimSE_DismemberingFramework/blob/eacedd8c4bcae4a7d915fd36f492d27d7e38be89/src/API.cpp)
  receives a named node through API 1.0.2 after the event. The task
  rechecks death, armor and bone ownership. Its null parameter overload
  forces execution and ignores the Framework armor and probability checks.
  Avoid passing compiler-specific std::string objects across the DLL boundary.
  Test this separately from native DF processing and keep the option off
  if you want DF's ordinary chance and MCM rules.
- tests/wheel.c simulates runtime and callback behavior. Its synthetic
  memory cannot verify Windows calling conventions, game pointer offsets,
  SKSE task order, physics, damage, animation graphs, DF or save safety.
  Verify against the [SKSEVR mirror](https://github.com/SkyrimAlternativeDevelopers/sksevr-mirror/tree/76e8afaf2253851ca22a209e456620430df16fc2)
  and [PLANCK source](https://github.com/adamhynek/activeragdoll/tree/e5f62cc055f9e3d7be64066e40b31c6fca697f5b).
  See the upstream links below for HIGGS and WeaponCollision.

The following sections document earlier builds.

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
