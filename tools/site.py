"""Assemble an offline-capable static site. Serve the result over HTTPS or localhost."""
from pathlib import Path
import base64, hashlib, io, json, os, re, shutil, sys, tarfile, urllib.request, zipfile
root=Path(__file__).resolve().parents[1]
site=root/'build/site'
pkg='https://registry.npmjs.org/esp-web-tools/-/esp-web-tools-10.5.2.tgz'
digest='i5qsHv1bnrb/9gmKEN7qIaDTMOMy6OctrgFVXStrU2s79erY2Z7IKydveNk0eDhQTarfwyR4eXspOUIF6kYawg=='
for board in ('waveshare','elecrow','m5stack'):
    folder=site/board
    manifest=json.loads((folder/'manifest.json').read_text())
    binary=folder/'firmware.factory.bin'
    with zipfile.ZipFile(folder/'components.zip') as deps:
        if deps.read('factory.sha256').decode()!=hashlib.sha256(binary.read_bytes()).hexdigest():
            sys.exit('Component record mismatch for '+board)
        for file in ('dependencies.lock','components.json','ESPHome/LICENSE','ESP-IDF/LICENSE','ESP-IDF/esp_wifi/LICENSE','ESP-IDF/esp_phy/LICENSE'):
            if not deps.read(file):sys.exit('Missing component record '+file)
    if manifest['builds']!=[dict(chipFamily='ESP32-S3',parts=[dict(path=binary.name,offset=0)])] or binary.read_bytes()[0]!=0xe9:
        sys.exit('Invalid firmware for '+board)
    if hashlib.sha256(binary.read_bytes()).hexdigest()!=(folder/'SHA256SUMS').read_text().split()[0]:
        sys.exit('Checksum mismatch for '+board)
card='unified-dial.js'
if (root/'dist'/card).read_bytes()!=(root/'home-assistant'/card).read_bytes():
    sys.exit('Refresh dist/unified-dial.js from home-assistant first.')
blob=Path(sys.argv[1]).read_bytes() if len(sys.argv)>1 else urllib.request.urlopen(pkg,timeout=60).read()
if base64.b64encode(hashlib.sha512(blob).digest()).decode()!=digest:
    sys.exit('ESP Web Tools checksum mismatch')
web=site/'web'
web.mkdir(exist_ok=True)
with tarfile.open(fileobj=io.BytesIO(blob),mode='r:gz') as archive:
    for entry in archive:
        if entry.isfile() and (entry.name=='package/LICENSE' or re.fullmatch(r'package/dist/web/[A-Za-z0-9_.-]+\.js',entry.name)):
            (web/Path(entry.name).name).write_bytes(archive.extractfile(entry).read())
if not (web/'install-button.js').exists():sys.exit('Missing USB installer')
for item in ('index.html','install.js'):
    shutil.copyfile(root/'installer'/item,site/item)
repo=os.getenv('GITHUB_REPOSITORY','')
if re.fullmatch('[a-zA-Z0-9_.-]+/[a-zA-Z0-9_.-]+',repo):
    page=site/'index.html'
    page.write_text(page.read_text().replace('<head>',f'<head><meta name="project" content="{repo}">'))
for item in ('dial-studio.html','dial-preview.html'):
    shutil.copyfile(root/'build'/item,site/item)
for image in (root/'docs').glob('screens-*.png'):shutil.copyfile(image,site/image.name)
(site/'demo').mkdir(exist_ok=True)
for name in ('index.html',card):shutil.copyfile(root/'home-assistant'/name,site/'demo'/name)
with zipfile.ZipFile(site/'notices.zip','w',zipfile.ZIP_DEFLATED) as z:
    for name in ['LICENSE','LICENSES/MIT.txt','LICENSES/GPL-3.0-only.txt','NOTICE.md','boards/components/cst816/LICENSE',*sorted((root/'assets').glob('*.txt'))]:
        p=root/name
        z.writestr(str(p.relative_to(root)),p.read_bytes())
    for board in ('waveshare','elecrow','m5stack'):
        z.writestr(board+'/components.zip',(site/board/'components.zip').read_bytes())
    z.writestr('esp-web-tools-LICENSE.txt',(web/'LICENSE').read_bytes())
from release import package
package(root,site)
print("Installer ready in build/site")
