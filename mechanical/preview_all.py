"""整机预览：外壳 + 电子件，两个视角。"""

import os

import asm
import case
import render
from build123d import export_stl
from lib import finish

COLORS = {
    "front": (0.95, 0.95, 0.93),      # 白色哑光机身
    "back": (0.91, 0.91, 0.89),
    "pcb": (0.10, 0.42, 0.22),
    "display": (0.07, 0.07, 0.08),    # 熄屏：深色玻璃
    "driver": (0.15, 0.28, 0.55),
    "header": (0.12, 0.12, 0.12),
    "battery": (0.62, 0.64, 0.70),
    "mcu": (0.10, 0.10, 0.12),
    "encoder": (0.35, 0.35, 0.38),
    "knob": (0.93, 0.93, 0.91),       # 与机身同色系
    "aht10": (0.90, 0.90, 0.88),
    "caps": (0.45, 0.30, 0.12),
    "stand": (0.93, 0.93, 0.91),
    "strut": (0.88, 0.88, 0.86),
}


def build(outdir="out/_tmp"):
    os.makedirs(outdir, exist_ok=True)
    f, b = case.build()
    parts = {"front": f, "back": b}
    for k, v in asm.all_parts().items():
        parts[k] = finish(v)
    items = []
    for name, shape in parts.items():
        p = os.path.join(outdir, f"all_{name}.stl")
        export_stl(shape, p, tolerance=0.3, angular_tolerance=0.5)
        items.append((p, COLORS[name]))
    return items


if __name__ == "__main__":
    items = build()
    render.render(items, "out/all_iso.png", elev=22, azim=-118, bg="#f4f3f0", grid=False, size=(1600, 1200))
    render.render(items, "out/all_front.png", elev=1, azim=-90, bg="#f4f3f0", grid=False, size=(1200, 1400))
    render.render(items, "out/all_side.png", elev=1, azim=180, bg="#f4f3f0", grid=False, size=(1600, 1200))
    render.render(items, "out/all_back.png", elev=22, azim=62, bg="#f4f3f0", grid=False, size=(1600, 1200))
    print("ok")
