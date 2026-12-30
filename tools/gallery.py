"""Build the README gallery from actual firmware RGB565 output, on a host."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    subprocess.run(["bash", "tools/test.sh", tmp], cwd=root, check=True)
    for side in (240,360,480):
        gap=side//20
        sheet=Image.new("RGBA",(3*side+2*gap,side))
        clip=Image.new("L",(side,side))
        ImageDraw.Draw(clip).ellipse((0,0,side-1,side-1),fill=255)
        for col,screen in enumerate(("clock","home","lights")):
            frame=Image.open(Path(tmp)/f"{side}{screen}.ppm")
            sheet.paste(frame,((side+gap)*col,0),clip)
        sheet.save(root/"docs"/f"screens-{side}.png")
