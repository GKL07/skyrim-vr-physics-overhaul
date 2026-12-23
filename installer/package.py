"""Build a MO2 FOMOD archive. Run from repository root."""
import configparser
from hashlib import sha256
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET
from zipfile import ZipFile, ZIP_DEFLATED

version = "0.1.0-alpha.2"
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
    ("Equipped combat + loose blade boost (recommended)",
     "Keep TrueWield, Immersive Weapon Penetration, WeaponCollision and OAR enabled. They handle equipped combat. Boost separate loose HIGGS blades only.",1,0,1,0),
    ("Equipped combat - log only",
     "Observe equipped slots and HIGGS grips without changing inventory or throw speed. Use this to compare combat.",1,0,0,0),
    ("Equipped combat + loose item boost",
     "Preserve equipped combat. Boost loose HIGGS items except bows and crossbows.",1,0,2,0),
    ("Isolated monitor - no companion combat mods",
     "Check one plain Iron Sword or Iron Dagger. No inventory changes or boost. See TESTING.txt first.",0,0,0,0),
    ("Isolated physical iron test - standard controls",
     "Separate test profile only. Drops ONE real iron sword or dagger on equip for HIGGS. Item loss possible. Do not save. Blocked with companion mods.",0,1,1,0),
    ("Isolated physical iron test - left-handed mode",
     "Same risk. Only for Skyrim left-handed mode. Do not save. Blocked with companion mods.",0,1,1,1)]
for index,(title,desc,combat,physical,mode,left) in enumerate(options):
    plugin = sub(plugins,"plugin",name=title)
    sub(plugin,"description").text = desc
    source = f"preset{index}/SVRPhysics.ini"
    sub(sub(plugin,"files"),"file",source=source,destination="SKSE/Plugins/SVRPhysics.ini")
    sub(sub(plugin,"typeDescriptor"),"type",name="Optional" if index else "Recommended")
    files[source] = f"""[SVRPhysics]
; 1 leaves equipped blades to combat mods. Loaded companions always take priority.
EquippedCombat={combat}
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
    choices = config.findall(".//plugin")
    assert len(choices)==len(options)
    for index,choice in enumerate(choices):
        installation = {f.get("destination"):z.read(f.get("source"))
                        for f in config.findall("./requiredInstallFiles/file")+choice.findall("./files/file")}
        assert set(installation)=={"SKSE/Plugins/SVRPhysics.dll","SKSE/Plugins/SVRPhysics.ini"}
        assert installation["SKSE/Plugins/SVRPhysics.dll"]==dll.read_bytes()
        ini = configparser.ConfigParser()
        ini.read_string(installation["SKSE/Plugins/SVRPhysics.ini"].decode())
        values = tuple(ini.getint("SVRPhysics",key) for key in
                       ("EquippedCombat","PhysicalIron","ThrowMode","LeftHandedMode"))
        assert values==options[index][2:]
        assert not (values[0] and values[1])
        assert (choice.find("typeDescriptor/type").get("name")=="Recommended") == (index==0)
        if index==0:
            assert values==(1,0,1,0)
print(archive,sha256(archive.read_bytes()).hexdigest())
