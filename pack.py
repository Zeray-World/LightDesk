import base64, json, struct, zlib
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import pefile

build = Path("build")
sdk = build/"sdk"
exe = (build/"LightDesk.exe").read_bytes()
pe = pefile.PE(data=exe)
icons = []
for r in pe.DIRECTORY_ENTRY_RESOURCE.entries:
    if r.id == 3:
        for item in r.directory.entries:
            data = item.directory.entries[0].data.struct
            pos = pe.get_offset_from_rva(data.OffsetToData)
            head, n, h, planes, depth = struct.unpack_from("<IiiHH",exe,pos)
            assert head==40 and h==n*2 and depth==32 and data.Size==40+n*n*4+4*((n+31)//32)*n
            icons.append([pos+40,n])
assert sorted(n for _,n in icons)==[16,24,32,48,64,128]
def encode(binary):
    return base64.b64encode(binary).decode("ascii")
dll = (sdk/"build/native/x64/WebView2Loader.dll").read_bytes()
license = (sdk/"LICENSE.txt").read_bytes() + b"\r\n\r\n" + (sdk/"NOTICE.txt").read_bytes()
payload = dict(icons=icons, exe=encode(exe), exeCRC=zlib.crc32(exe), dll=encode(dll), dllCRC=zlib.crc32(dll), license=encode(license))
# Include only project sources. Keep the bundle reproducible and independent of Git.
sources = (".gitignore", "LICENSE", "README.md", "app.manifest", "app.rc", "compile.sh",
           "frame.h", "makeicon.py", "maker.js", "modes.h", "pack.py",
           "template.html", "test.py", "window.cpp", "一键构建.py")
archive = build/"LightDesk-v2-source.zip"
with ZipFile(archive, "w") as bundle:
    for path in sources:
        entry = ZipInfo("LightDesk/" + path)
        entry.external_attr = 0o100644 << 16
        bundle.writestr(entry, Path(path).read_bytes(), compress_type=ZIP_DEFLATED)
template = Path("template.html").read_text().replace("__SOURCE__",encode(archive.read_bytes()))
html = template.replace("__PAYLOAD__",json.dumps(payload)).replace("__SCRIPT__",Path("maker.js").read_text())
for ext in ("html","txt"):
    (build/("LightDesk."+ext)).write_text(html,encoding="utf-8")
print("HTML bytes:",len(html.encode()),"icon locations:",icons)
