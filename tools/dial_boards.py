"""Explicit public build targets. Preview-only profiles never enter this list."""
import json
from pathlib import Path
import sys

BOARDS = {"elecrow": "tested", "waveshare": "tested", "m5stack": "untested"}


def validate():
    root = Path(__file__).resolve().parents[1]
    for name, status in BOARDS.items():
        if not name.isalnum() or status not in {"tested", "untested"}:
            raise ValueError(f"Invalid public board entry {name}")
        for directory in (root, root / "boards"):
            if not (directory / (name + ".yaml")).is_file():
                raise ValueError(f"Missing board configuration for {name}")


if __name__ == "__main__":
    validate()
    print(json.dumps(list(BOARDS)) if "--json" in sys.argv else " ".join(BOARDS))
