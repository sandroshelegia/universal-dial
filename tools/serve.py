"""Open the prebuilt site from a loopback-only server."""
from functools import partial
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
import subprocess, sys, webbrowser
base=Path(__file__).resolve().parents[1]/'build/site'
if not (base/'index.html').exists():
    raise SystemExit('Build the installer first. See docs/publish.md.')
with ThreadingHTTPServer(('127.0.0.1',0),partial(SimpleHTTPRequestHandler,directory=str(base))) as http:
    url='http://127.0.0.1:%d/'%http.server_port
    print('Open in Chrome or Edge',url,'— press Control-C to stop.',flush=True)
    try:
        if sys.platform=="darwin" and Path('/Applications/Google Chrome.app').exists():
            subprocess.Popen(['open','-a','Google Chrome',url])
        else:
            webbrowser.open(url)
        http.serve_forever()
    except KeyboardInterrupt:
        pass
