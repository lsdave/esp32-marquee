"""Stage a freshly built PlatformIO application and its dashboard update metadata."""
import hashlib
import json
from pathlib import Path

root = Path(__file__).resolve().parent
version = int((root / "src/version.h").read_text().split("MARQUEE_BUILD ")[1].strip())
image = (root / ".pio/build/esp32dev/firmware.bin").read_bytes()
if not 10000 <= len(image) <= 0x1E0000 or image[0] != 0xE9:
    raise SystemExit("Unexpected application image")
manifest = dict(target="esp32-wroom-4mb-marquee", build=version,
                size=len(image), sha256=hashlib.sha256(image).hexdigest())
(root / "Marquee-Web.bin").write_bytes(image)
(root / "firmware.json").write_text(json.dumps(manifest, indent=2) + "\n")
