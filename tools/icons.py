"""The dashboard and firmware consume the same local 24-unit drawings."""
import json
import yaml
import os
from pathlib import Path
import re
import subprocess
import tempfile
from xml.etree import ElementTree as ET

root = Path(__file__).resolve().parents[1]
folder = root / 'assets/icons'
weather = json.loads((root / 'assets/weather.json').read_text())
masters = {p.stem: p for p in sorted(folder.rglob('*.svg'))}
aliases = dict(lamp='lights', music='media', scene='scenes',
               weather='partlycloudy', display='settings', morning='weather-sunset-up', snapshot='cameras', bell='gate', call_guard='door')
if len(masters) != len(list(folder.rglob('*.svg'))) or masters.keys() & aliases.keys():
    raise ValueError("Icon names must be unique across all directories and aliases")
if set(weather) != {p.stem for p in (folder/'weather').glob('*.svg')} or 'unknown' not in weather:
    raise ValueError("Match weather.json to the weather SVG filenames")
for key, color in weather.items():
    if color != 'weather' and not re.fullmatch('#[0-9a-fA-F]{6}', color):
        raise ValueError(f'Invalid color for {key}')


def light_icons(defaults):
    # Preserve existing profile keys and add every drawing in the shared library.
    return list(dict.fromkeys([*defaults, *sorted(masters)]))


def shapes(path):
    # The browser creates only these local vector primitives, never HTML.
    svg = ET.parse(path).getroot()
    if svg.get('viewBox') != '0 0 24 24':
        raise ValueError(f'{path} needs a 24-unit viewBox')
    parts = []
    allowed = {'transform', 'fill', 'stroke', 'stroke-width', 'stroke-linecap',
               'stroke-linejoin', 'd', 'x', 'y', 'width', 'height', 'rx', 'ry', 'fill-rule'}
    for item in svg:
        tag = item.tag.rsplit('}', 1)[-1]
        if tag == 'title':
            continue
        if tag not in ('path', 'rect') or len(item) or set(item.attrib)-allowed:
            raise ValueError(f'Unsupported shape in {path}')
        for attr in ('fill', 'stroke'):
            value = item.get(attr, 'none')
            if value in ('currentColor', 'none'):
                continue
            if path.parent == folder/'weather' and attr == 'fill' and re.fullmatch('#[0-9a-fA-F]{6}', value):
                continue
            raise ValueError(f'Invalid {attr} in {path}')
        parts.append([tag,item.attrib])
    if not parts:
        raise ValueError(f'No shapes in {path}')
    return parts


def weather_cloud():
    """Use the outer contour of the shortcut cloud under its selected outline."""
    sun, cloud = shapes(masters[aliases['weather']])
    outer, separator, hole = cloud[1]['d'].partition('ZM')
    if sun[0]!='path' or cloud[0]!='path' or not separator or 'M' in hole:
        raise ValueError("Expected a sun and a cloud with one closed inner contour")
    return outer + 'Z'


def panels(light_limit=None):
    # Use the same compiler and rounded geometry for both generated outputs.
    with tempfile.TemporaryDirectory() as tmp:
        program = Path(tmp)/'panels'
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-o', str(program),
                        str(root/'tools/panels.cpp')], check=True)
        for board in sorted((root/'boards').glob('*.yaml')):
            # Read substitutions without constructing ESPHome's custom tags.
            raw = yaml.load(board.read_text(), Loader=yaml.BaseLoader)['substitutions']
            props = {key: raw[key] for key in ('side','display_inches','press_button','darkness','grey_mix')}
            fields = {k: json.loads(v.lower()) for k,v in props.items()}
            if (raw['board_name'] != board.stem or type(fields['side']) is not int or
                    type(fields['press_button']) is not bool or not 0 < fields['display_inches'] < 100 or
                    any(type(fields[k]) is not int or not 0<=fields[k]<=100 for k in ('darkness','grey_mix'))):
                raise ValueError(f'Invalid panel substitutions in {board.name}')
            fields.update(json.loads(subprocess.check_output([str(program),props['side'],props['display_inches']])))
            if light_limit:
                fields.update(json.loads(subprocess.check_output(
                    [str(program),props['side'],props['display_inches'],str(light_limit if not fields['compact'] else 0)])))
            yield board.stem, fields
