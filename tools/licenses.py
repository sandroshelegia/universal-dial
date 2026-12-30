"""Refresh license text carried by stand-alone dashboard downloads."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
files = ['LICENSES/MIT.txt','assets/MDI-LICENSE.txt','assets/Apache-2.0.txt','assets/LUCIDE-LICENSE.txt']
marker = '/* Universal Dial redistribution notices'
card = ROOT/'home-assistant/unified-dial.js'
text = card.read_text().split(marker)[0].rstrip()
notice = '\n\n'.join((ROOT/f).read_text().strip() for f in files)
if '*/' in notice:
    raise ValueError('Invalid block comment in license')
output = (text+'\n\n'+marker+'\n'
          'Icon paths adapted and centered by Unified Dial contributors. Includes modified\n'
          'Pictogrammers glyphs and Lucide air-vent. See the individual terms below.\n\n'
          + notice+'\n*/\n')
for path in (card, ROOT/'dist/unified-dial.js'):
    if '--check' in sys.argv:
        if path.read_text()!=output:
            sys.exit('Run python tools/licenses.py to refresh the dashboard notices.')
    else:
        path.write_text(output)
