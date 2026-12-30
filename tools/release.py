"""Package only known installer files from a clean checkout."""
import hashlib, json, os, re, shutil, subprocess, zipfile
from pathlib import Path

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def package(root, site):
    def git(*args):
        return subprocess.check_output(['git',*args],cwd=root).decode().strip()
    rev=git('rev-parse','HEAD')
    if git('status','--porcelain'):
        raise ValueError('Commit changes before packaging')
    source=root/'build/universal-dial-source.zip'
    with zipfile.ZipFile(source) as z:
        if z.comment.decode()!=rev or z.testzip():
            raise ValueError('Rebuild the source archive for this revision')
    tag=os.getenv('GITHUB_REF_NAME') if os.getenv('GITHUB_REF_TYPE')=='tag' else 'dev-'+rev[:10]
    if not re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+(?:-[a-zA-Z0-9.-]+)?|dev-[a-f0-9]{10}',tag):
        raise ValueError('Expected a version tag')
    out=root/'build/release'
    out.mkdir(exist_ok=True)
    if any(out.iterdir()):
        raise ValueError('Move the previous build/release aside first')
    page=site/'index.html'
    page.write_text(page.read_text().replace('BUILD_VERSION',tag))
    shutil.copyfile(source,site/source.name)
    for name in (source.name,'notices.zip'):
        shutil.copyfile(site/name,out/name)
    for board in ('elecrow','waveshare','m5stack'):
        folder=site/board
        image=folder/'firmware.factory.bin'
        manifest=folder/'manifest.json'
        data=json.loads(manifest.read_text())
        data['version']=tag
        manifest.write_text(json.dumps(data,indent=2))
        for name in ('sources.zip','components.zip'):
            with zipfile.ZipFile(folder/name) as z:
                if z.testzip() or z.read('factory.sha256').decode()!=digest(image):
                    raise ValueError('Mismatched '+board+' '+name)
            shutil.copyfile(folder/name,out/(board+'-'+name))
        filename=board+'.factory.bin'
        shutil.copyfile(image,out/filename)
        data['builds'][0]['parts'][0]['path']=filename
        (out/(board+'-manifest.json')).write_text(json.dumps(data,indent=2))
    (site/'revision.txt').write_text(rev+'\n')
    def checksums(folder):
        files=sorted(p for p in folder.rglob('*') if p.is_file() and p!=folder/'SHA256SUMS')
        (folder/'SHA256SUMS').write_text(''.join(digest(p)+'  '+p.relative_to(folder).as_posix()+'\n' for p in files))
    allowed={'index.html','install.js','notices.zip',source.name,'revision.txt','SHA256SUMS',
             'dial-studio.html','dial-preview.html','demo/index.html','demo/unified-dial.js',
             'screens-240.png','screens-360.png','screens-480.png','web/LICENSE'}
    for board in ('elecrow','waveshare','m5stack'):
        allowed.update(board+'/'+f for f in ('manifest.json','SHA256SUMS','firmware.factory.bin','components.zip','sources.zip'))
    for p in site.rglob('*'):
        name=p.relative_to(site).as_posix()
        if p.is_symlink() or (p.is_file() and name not in allowed and not re.fullmatch(r'web/[a-zA-Z0-9_.-]+\.js',name)):
            raise ValueError('Unexpected site entry '+name)
    checksums(site)
    shutil.make_archive(str(out/'installer'),'zip',site)
    checksums(out)
