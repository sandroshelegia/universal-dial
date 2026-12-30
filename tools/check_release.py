"""Check the source-only release. Run from a clean checkout before tagging."""
from pathlib import Path
import hashlib, subprocess, sys, re, zipfile
root=Path(__file__).resolve().parents[1]
def run(*args):
    return subprocess.check_output(args,cwd=root)
def require(value,message):
    if not value:sys.exit(message)
run(sys.executable,'tools/licenses.py','--check')
run(sys.executable,'tools/catalog.py','--check')
license_files=['LICENSE','LICENSES/MIT.txt','LICENSES/GPL-3.0-only.txt','NOTICE.md',
               'assets/Improv-LICENSE.txt','assets/Dial-Builder-MIT.txt','assets/Roboto-OFL.txt','assets/LUCIDE-LICENSE.txt',
               'assets/MDI-LICENSE.txt','assets/Apache-2.0.txt','boards/components/cst816/LICENSE']
for image in ('home','clock','thermostat','temperature','clock-thermostat','clock-arc'):
    name='docs/waveshare-'+image+'.png'
    require(name in (root/'README.md').read_text() and (root/name).is_file(),'Missing Waveshare example '+image)
for f in license_files:
    require((root/f).stat().st_size>200,'Missing notice '+f)
require((root/'boards/components/cst816/LICENSE').read_bytes().endswith(
        (root/'LICENSES/GPL-3.0-only.txt').read_bytes()),'GPL text differs from upstream')
for suffix in ('h','cpp'):
    p=root/('boards/components/cst816/touchscreen/cst816_touchscreen.'+suffix)
    require('SPDX-License-Identifier: GPL-3.0-only' in p.read_text() and
            re.search(r'Modified \d{4}-\d{2}-\d{2}',p.read_text()),'Missing driver change notice')
for p in (root/'assets/icons').rglob('*.svg'):
    require(p.stem=='radiator' or 'Adapted for Universal Dial' in p.read_text(),'Missing icon notice '+p.name)
for p in (root/'.github/workflows').glob('*.yml'):
    require(not re.search(r'upload-artifact|upload-pages-artifact|deploy-pages|gh release upload',p.read_text()),'Review public distribution before enabling uploads')
names=run('git','ls-files','-z').decode().strip('\0').split('\0')
for name in names:
    path=root/name
    require(not path.is_symlink() and path.is_file(),'Unexpected file '+name)
    require(not re.search(r'(^|/)(build|local|\.secrets|\.esphome|\.env[^/]*|secrets[^/]*\.ya?ml)(/|$)|\.(bin|elf|key|pem|pfx|zip|local\.json|local\.yaml)$',name,re.I),'Private or compiled file '+name)
    raw=path.read_bytes()
    if path.suffix in ('.ttf','.png'):continue
    require(not re.search(rb'-----BEGIN [A-Z ]*PRIVATE KEY-----|gh[pousr]_[a-zA-Z0-9]{30,}|github_pat_[a-zA-Z0-9_]{30,}|eyJhbGciOi[A-Za-z0-9._-]{32,}|/(?:Users|home)/[^/\s]+/',raw),'Review possible personal data in '+name)
print('PASS source release, third-party notices and public workflow checks')
if '--archive' in sys.argv:
    require(not run('git','status','--porcelain'),'Commit reviewed changes before making a release')
    dest=root/'build/universal-dial-source.zip'
    dest.parent.mkdir(exist_ok=True)
    run('git','archive','--format=zip','--prefix=universal-dial/','-o',str(dest),'HEAD')
    with zipfile.ZipFile(dest) as z:
        require(z.testzip() is None,'Corrupt source archive')
        require(sorted(n[len('universal-dial/'):] for n in z.namelist() if not n.endswith('/'))==sorted(names),'Unexpected source archive contents')
    checksum=hashlib.sha256(dest.read_bytes()).hexdigest()
    dest.with_suffix('.zip.sha256').write_text(checksum+'  '+dest.name+'\n')
    print('Verified',len(names),'files at',run('git','rev-parse','--short','HEAD').decode().strip())
