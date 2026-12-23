"""Create a direct-install MO2 archive for the HIGGS grip build."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
from zipfile import ZIP_DEFLATED, ZipFile

dll = Path("build/grip/SVRPhysics.dll")
data = dll.read_bytes()
report = check_output(["objdump", "-p", dll], text=True)
for marker in ("pei-x86-64", "SKSEPlugin_Query", "SKSEPlugin_Load", "GetAsyncKeyState"):
    assert marker in report, marker
for key in (b"ForcePhysicsGrab", b"grabConstraintMaxForceToMassRatio", b"ThrowVelocityBoostFactor"):
    assert key in data
assert b"PhysicalIron" not in data and b"PLANCK" not in data
assert "SVRPhysics-alpha4.log".encode("utf-16-le") in data
ini = Path("installer/SVRPhysics.ini").read_text().replace("\n","\r\n").encode()
config = ConfigParser()
config.read_string(ini.decode())
assert config.getint("SVRPhysics","StartEnabled")==config.getint("SVRPhysics","ShowHUD")==1
assert config.getint("SVRPhysics","ThrowMode")==1
files = {"SKSE/Plugins/SVRPhysics.dll":data, "SKSE/Plugins/SVRPhysics.ini":ini}
archive = Path("build/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.4.zip")
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as z:
    for name, content in files.items():
        z.writestr(name, content)
with ZipFile(archive) as z:
    assert z.testzip() is None and z.namelist()==list(files)
    for name, content in files.items():
        assert z.read(name)==content
print(archive, sha256(archive.read_bytes()).hexdigest())
