from pathlib import Path
import shutil
import sys


target = Path(sys.argv[1])

for relative in (
    "assets/objects",
    "assets/audio",
):
    source = Path(relative)
    destination = target / relative
    if not source.exists():
        raise SystemExit("Missing required asset directory: " + str(source))
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists():
        shutil.rmtree(destination)
    shutil.copytree(source, destination)
