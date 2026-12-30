"""Record component notices for each USB build."""
from pathlib import Path
import hashlib, json, re, zipfile

def collect(project, dest, base, root):
    meta=json.loads((project/'build/project_description.json').read_text())
    idf=Path(meta['idf_path'])
    files={'dependencies.lock':project/'dependencies.lock',
           'ESP-IDF/LICENSE':idf/'LICENSE',
           'ESPHome/LICENSE':root/'boards/components/cst816/LICENSE'}
    for lib in ('esp_wifi','esp_phy'):
        for filename in ('LICENSE','README.rst'):
            files[f'ESP-IDF/{lib}/{filename}']=idf/'components'/lib/'lib'/filename
    for folder in (project/'managed_components').iterdir():
        if not folder.is_dir():continue
        licenses=[p for p in folder.iterdir() if p.is_file() and re.match(r'^(license|licence|copying|notice)([.-].*)?$',p.name,re.I)]
        if not licenses:raise RuntimeError('Review license for '+folder.name)
        for p in licenses:files[f'managed/{folder.name}/{p.name}']=p
    for component in meta.get('build_components',[]):
        directory=idf/'components'/component
        if directory.is_dir():
            for p in directory.iterdir():
                if p.is_file() and re.match(r'^(license|licence|copying|notice)([.-].*)?$',p.name,re.I):
                    files[f'ESP-IDF/{component}/{p.name}']=p
    with zipfile.ZipFile(dest/'components.zip','w',zipfile.ZIP_DEFLATED) as out:
        for name,p in sorted(files.items()):
            data=p.read_bytes()
            if name=="dependencies.lock":
                # Local component paths in IDF locks can reveal the builder's account.
                data=re.sub(rb"(?m)^(\s*path: ).*$",rb"\1'<local component>'",data)
                data=re.sub(rb"/(?:Users|private|home|tmp)/[^\s'\"]+",b"<local path>",data)
            if not data or b'/Users/' in data or b'/private/tmp/' in data:
                raise RuntimeError('Check component file '+name)
            out.writestr(name,data)
        out.writestr('components.json',json.dumps(sorted(meta['build_components']),indent=2))
        out.writestr('factory.sha256',hashlib.sha256((dest/'firmware.factory.bin').read_bytes()).hexdigest())
        for name in ('common.yaml',dest.name+'.yaml'):
            out.writestr('config/'+name,(base/name).read_bytes())
    # Preserve the generated ESPHome runtime and managed dependency sources
    # before the disposable build directory goes away.
    with zipfile.ZipFile(dest/'sources.zip','w',zipfile.ZIP_DEFLATED) as out:
        out.writestr('factory.sha256',hashlib.sha256((dest/'firmware.factory.bin').read_bytes()).hexdigest())
        improv, = (base/'.esphome/pio_components/idf').glob('*/improv/Improv')
        for path in [improv/'LICENSE',improv/'CMakeLists.txt',improv/'idf_component.yml',*sorted((improv/'src').rglob('*'))]:
            if path.is_file():
                out.writestr('Improv/'+path.relative_to(improv).as_posix(),path.read_bytes())
        for folder in ('src','managed_components'):
            for p in sorted((project/folder).rglob('*')):
                if not p.is_file() or p.is_symlink() or p.suffix.lower() in {'.a','.o','.bin','.elf','.pyc'}:
                    continue
                if any(part in {'.git','__pycache__','build'} for part in p.relative_to(project).parts):
                    continue
                data=p.read_bytes()
                if p.name=="azure-pipelines.yml":continue
                if p.name in ("idf_component.yml","main.cpp"):
                    data=data.replace(str(improv).encode(),b"../Improv").replace(str(project).encode(),b".").replace(str(base).encode(),b"<build-root>")

                if b'/Users/' in data or b'/private/tmp/' in data or str(base).encode() in data:
                    raise RuntimeError('Local path in '+p.name)
                out.writestr(p.relative_to(project).as_posix(),data)
        if 'src/main.cpp' not in out.namelist():
            raise RuntimeError('Missing generated source')
