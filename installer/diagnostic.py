"""Build an MO2 diagnostic archive from the standalone SKSE listener only."""
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
from zipfile import ZipFile, ZIP_DEFLATED

dll = Path("build/startup/SVRPhysics.dll")
report = check_output(["objdump", "-p", dll], text=True)
for marker in ("pei-x86-64", "SKSEPlugin_Query", "SKSEPlugin_Load", "FlushFileBuffers"):
    assert marker in report, marker
data = dll.read_bytes()
assert "SVRPhysics-alpha3.log".encode("utf-16-le") in data
for marker in (b"ThrowVelocityBoostFactor", b"HIGGS", b"PLANCK", b"PhysicalIron"):
    assert marker not in data
archive = Path("build/SkyrimVRPhysicsOverhaul-v0.1.0-alpha.3-diagnostic.zip")
target = "SKSE/Plugins/SVRPhysics.dll"
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as z:
    z.writestr(target, data)
with ZipFile(archive) as z:
    assert z.testzip() is None and z.namelist() == [target]
    assert z.read(target) == data
print(archive, sha256(archive.read_bytes()).hexdigest())
