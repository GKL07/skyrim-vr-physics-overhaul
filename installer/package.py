"""Build a MO2 FOMOD archive. Run from repository root."""
from hashlib import sha256
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET
from zipfile import ZipFile, ZIP_DEFLATED

version = "0.1.0-alpha.1"
name = "SkyrimVRPhysicsOverhaul"
dll = Path("build/SVRPhysics.dll")
report = subprocess.check_output(["objdump", "-p", dll], text=True)
for token in ["pei-x86-64", "SKSEPlugin_Load", "SKSEPlugin_Query"]:
    assert token in report, token
root = ET.Element("config", {
    "xmlns:xsi": "http://www.w3.org/2001/XMLSchema-instance",
    "xsi:noNamespaceSchemaLocation": "http://qconsulting.ca/fo3/ModConfig5.0.xsd"})
sub = ET.SubElement
sub(root,"moduleName").text = f"Skyrim VR Physics Overhaul {version}"
sub(sub(root,"requiredInstallFiles"), "file", source="core/SVRPhysics.dll",
    destination="SKSE/Plugins/SVRPhysics.dll")
steps = sub(root,"installSteps",order="Explicit")
step = sub(steps,"installStep",name="Choose a test for a disposable profile")
groups = sub(step,"optionalFileGroups",order="Explicit")
group = sub(groups,"group",name="Requires Skyrim VR 1.4.15 and HIGGS 1.10.10",type="SelectExactlyOne")
plugins = sub(group,"plugins",order="Explicit")
files = {"core/SVRPhysics.dll": dll.read_bytes()}
options = [
    ("Monitor only (start here)", "Logs an iron sword or dagger equip. No inventory changes or boost.",0,0,0),
    ("Throw boost only - blades", "Boost HIGGS throws of swords, daggers and one-handed axes. No inventory changes.",0,1,0),
    ("Throw boost only - all items", "Boost HIGGS objects except bows and crossbows. No inventory changes.",0,2,0),
    ("Physical iron test - standard controls", "Drops ONE real iron sword or dagger on equip and requests a HIGGS grab. Blade boost on. Item loss possible. Do not save.",1,1,0),
    ("Physical iron test - left-handed mode", "Same inventory risk and blade boost. Choose only if Skyrim left-handed mode is on. Do not save.",1,1,1)]
for index,(title,desc,physical,mode,left) in enumerate(options):
    plugin = sub(plugins,"plugin",name=title)
    sub(plugin,"description").text = desc
    source = f"preset{index}/SVRPhysics.ini"
    sub(sub(plugin,"files"),"file",source=source,destination="SKSE/Plugins/SVRPhysics.ini")
    sub(sub(plugin,"typeDescriptor"),"type",name="Optional" if index else "Recommended")
    files[source] = f"""[SVRPhysics]
; 1 enables one inventory drop attempt per game load. Disposable test saves only.
PhysicalIron={physical}
; Set to 1 if Skyrim left-handed mode is enabled.
LeftHandedMode={left}
; 0 original HIGGS, 1 blades, 2 all items except bows and crossbows
ThrowMode={mode}
; HIGGS velocity factor in percent, 100-400. Applies above its throw threshold.
ThrowPercent=250
""".replace("\n","\r\n").encode()
ET.indent(root)
files["fomod/ModuleConfig.xml"] = ET.tostring(root, encoding="utf-8", xml_declaration=True)
files["fomod/info.xml"] = f"<fomod><Name>{name}</Name><Version>{version}</Version></fomod>".encode()
files["TESTING.txt"] = Path("TESTING.md").read_bytes()
archive = Path(f"build/{name}-v{version}.zip")
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as z:
    for filename, data in files.items():
        z.writestr(filename,data)
with ZipFile(archive) as z:
    assert z.testzip() is None
    config = ET.fromstring(z.read("fomod/ModuleConfig.xml"))
    for choice in config.findall(".//plugin"):
        installation = {f.get("destination"):z.read(f.get("source"))
                        for f in config.findall("./requiredInstallFiles/file")+choice.findall("./files/file")}
        assert set(installation)=={"SKSE/Plugins/SVRPhysics.dll","SKSE/Plugins/SVRPhysics.ini"}
        assert installation["SKSE/Plugins/SVRPhysics.dll"]==dll.read_bytes()
print(archive,sha256(archive.read_bytes()).hexdigest())
