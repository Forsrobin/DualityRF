"""Pack the actual tessellated reference solids into one offline WebGL viewer."""

import base64
import gzip
import json
from pathlib import Path
import struct
import sys

source = Path(sys.argv[1])
root = Path(__file__).parent
manifest = json.loads((source / "scene.json").read_text())
rows = []
geometry = bytearray()
for key, name, color, filename in manifest["items"]:
    data = (source / filename).read_bytes()
    count = struct.unpack_from("<I", data, 80)[0]
    assert len(data) == 84 + 50 * count
    xyz = [[], [], []]
    offset = len(geometry) // 12
    for facet in struct.iter_unpack("<12f2x", data[84:]):
        normal = tuple(round(n * 32767) for n in facet[:3])
        for i in [3, 6, 9]:
            pt = facet[i : i + 3]
            for axis, coord in zip(xyz, pt):
                axis.append(coord)
            geometry.extend(struct.pack("<6h", *(round(v * 100) for v in pt), *normal))
    bounds = [[round(fn(axis), 2) for axis in xyz] for fn in (min, max)]
    rows.append([key, name, color, offset, count * 3, *bounds])


def encode(data):
    return base64.b64encode(data).decode("ascii")


html = (root / "viewer.template").read_text()
if manifest.get("variant") == "V3":
    html = html.replace("V2.2", "V3 · 4.3″ DSI")
html = html.replace("__ITEMS__", json.dumps(rows)).replace(
    "__EXPLODE__", json.dumps(manifest["views"]["Exploded"])
)
html = html.replace("__ACTIVE_CENTER__", ",".join(map(str, manifest["screen"][:2])))
html = html.replace("__ACTIVE_SIZE__", ",".join(map(str, manifest["active_size"])))
html = html.replace("__CARD_CENTER__", json.dumps(manifest["card"]))
html = html.replace("__CARD_TRAVEL__", str(manifest["card_travel"]))
height = manifest["height"]
html = html.replace("__STACKED_MM__", f"{height:.1f}")
html = html.replace("__POCKET_MM__", f"{height - manifest['base']:.1f}")
html = html.replace("__MESH__", encode(gzip.compress(geometry, mtime=0)))
html = html.replace("__SCREEN__", encode((root / "refs" / "screen.png").read_bytes()))
Path(sys.argv[2]).write_text(html)
