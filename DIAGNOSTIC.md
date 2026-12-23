# Save loading diagnostic (Alpha 3)

This is a standalone SKSEVR listener. No physics, INI, HIGGS callbacks,
PLANCK API, actor memory access, inventory changes or log of save names.
It appends and flushes one line per startup or game-load event. It is
not a crash logger and cannot determine which module caused a crash.

1. Before another launch, copy the failed run's logs if available.
   - %TEMP%\SVRPhysics-alpha2.log
   - Documents\My Games\Skyrim VR\SKSE\sksevr.log
2. Disable only SVRPhysics in your copied MO2 profile. Do not change
   other mods. Check for missing masters. Launch via SKSEVR and try
   the same save without saving over it.
3. If that still crashes, skip the diagnostic. Return to your original
   working profile with SVRPhysics disabled. If that works, check the
   differences between profiles, including any mods removed for the test.
4. If the save opens without SVRPhysics, exit, install Alpha 3 via MO2
   as its own mod and enable only this version of SVRPhysics. Leave
   Alpha 1 and Alpha 2 disabled. There is no installer menu. Repeat the
   same launch and load without changing the rest of the profile.
5. Press Win+R and enter %TEMP%. Copy SVRPhysics-alpha3.log and the new
   sksevr.log. Report whether the main menu appeared, whether loading
   started, and whether you reached gameplay. Exit and disable Alpha 3.

The latest section starts with Query. PreLoadGame means SKSE announced a
load. PostLoadGame records SKSE's completion notification. A final line
only identifies the last callback seen by the listener. Other plugins may
still run after that point. No log could mean the DLL never loaded or
the temporary directory was unavailable. Check sksevr.log for SVRPhysics.

Developers can build with make diagnostic. The DLL comes exclusively from
src/startup.c and src/skse.h. The older make package target builds Alpha 2.
