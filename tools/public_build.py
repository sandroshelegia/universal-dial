"""Generate a credential-free USB image in an isolated work tree."""
from dial_boards import BOARDS
from build_notices import collect
import argparse, pathlib, shutil, subprocess, tempfile, json, hashlib
root = pathlib.Path(__file__).resolve().parents[1]
args = argparse.ArgumentParser()
args.add_argument('board', choices=BOARDS)
args.add_argument('--check', action='store_true')
board = (opt := args.parse_args()).board
def replace(text, old, new):
    if text.count(old)!=1:
        raise ValueError('Unexpected common.yaml format near '+old.splitlines()[0])
    return text.replace(old,new)
with tempfile.TemporaryDirectory(prefix='dial-public-') as work:
    base=pathlib.Path(work)
    for folder in ('boards','firmware'):
        shutil.copytree(root/folder,base/folder,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
    shared=(root/'common.yaml').read_text()
    shared=replace(shared,'  ssid: !secret wifi_ssid\n  password: !secret wifi_password\n','')
    shared=replace(shared,'    key: !secret api_key\n','')
    shared=replace(shared,'  name: ${dial_name}','  name: ${dial_name}\n  name_add_mac_suffix: true')
    shared=replace(shared,'logger:', 'improv_serial:\nlogger:')
    shared=replace(shared,'    timezone: ${dial_timezone}\n','')
    shared=replace(shared,'ota:\n  - platform: esphome\n    encryption:\n','')
    if '!secret' in shared: raise ValueError('Private configuration in public build')
    (base/'common.yaml').write_text(shared)
    config=board+'.yaml'
    (base/config).write_text('packages:\n  shared: !include common.yaml\n  hardware: !include boards/'+config+'\nsubstitutions:\n  dial_name: unified-dial\n  dial_title: Universal Dial\n')
    subprocess.run(['esphome','config' if opt.check else 'compile',config],cwd=base,check=True)
    if not opt.check:
        project=base/'.esphome/build'/board
        binary=base/'.esphome/build'/board/'build/firmware.factory.bin'
        dest=root/'build/site'/board
        dest.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(binary,dest/'firmware.factory.bin')
        collect(project,dest,base,root)
        (dest/'manifest.json').write_text(json.dumps(dict(name='Universal Dial · '+board.title(),version='0.1.0-preview',new_install_prompt_erase=True,home_assistant_domain="esphome",builds=[dict(chipFamily='ESP32-S3',parts=[dict(path='firmware.factory.bin',offset=0)])]),indent=2))
        (dest/'SHA256SUMS').write_text(hashlib.sha256(binary.read_bytes()).hexdigest()+'  firmware.factory.bin\n')
