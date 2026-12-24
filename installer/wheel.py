"""Create a direct-install MO2 archive for the Alpha 9 physical equip build."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
from zipfile import ZIP_DEFLATED, ZipFile

dll = Path("build/wheel/SVRPhysics.dll")
data = dll.read_bytes()
report = check_output(["objdump", "-p", dll], text=True)
for marker in ("pei-x86-64", "SKSEPlugin_Query", "SKSEPlugin_Load", "GetAsyncKeyState"):
    assert marker in report, marker
for key in (b"ForcePhysicsGrab", b"ThrowVelocityBoostFactor"):
    assert key not in data
for marker in (b"PLANCK", b"grabConstraintMaxForceToMassRatio", b"slowMovementMassProportion",
               b"grabConstraintCollidingAngularTau", b"Blade seated - tip", b"Slice - moving edge", b"Tracking loose HIGGS blade.", b"DismemberingFramework", b"AttackStop", b"physical weapon in hand",
               b"Enchanted weapon - kept equipped", b"Active infusion guard"):
    assert marker in data, marker
assert "SVRPhysics-alpha9.log".encode("utf-16-le") in data
ini = Path("installer/Wheel.ini").read_text().replace("\n","\r\n").encode()
config = ConfigParser()
config.read_string(ini.decode())
for name, default in dict(PhysicalEquips=1, Penetration=1, Blocking=1, Dismemberment=1,
                          ShowHUD=1, LodgeSeconds=0, Lodging=1, TipCheck=1,
                          GuideBlade=1, LightGrip=1, Diagnostics=1, LeftHandedMode=2,
                          Slicing=1, TrackPickups=1, WeaponHits=1, GuardSpellHand=1, GuardActiveEffects=1).items():
    assert config.getint("SVRPhysics", name) == default
    assert name.encode("utf-16-le") in data, name
files = {"SKSE/Plugins/SVRPhysics.dll":data, "SKSE/Plugins/SVRPhysics.ini":ini}
archive = Path("build/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.9.zip")
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as z:
    for name, content in files.items():
        z.writestr(name, content)
with ZipFile(archive) as z:
    assert z.testzip() is None and z.namelist()==list(files)
    for name, content in files.items():
        assert z.read(name)==content
print(archive, sha256(archive.read_bytes()).hexdigest())
