"""装配体预览：只看电子件之间的位置关系。"""

import os

import asm
import render
from build123d import export_stl

COLORS = {
    "pcb": (0.10, 0.42, 0.22),
    "display": (0.83, 0.83, 0.80),
    "driver": (0.15, 0.28, 0.55),
    "header": (0.12, 0.12, 0.12),
    "battery": (0.62, 0.64, 0.70),
    "mcu": (0.10, 0.10, 0.12),
    "encoder": (0.35, 0.35, 0.38),
    "knob": (0.10, 0.10, 0.11),
    "aht10": (0.90, 0.90, 0.88),
    "caps": (0.45, 0.30, 0.12),
}


def export_all(outdir="out/_tmp"):
    os.makedirs(outdir, exist_ok=True)
    items = []
    for name, shape in asm.all_parts().items():
        p = os.path.join(outdir, f"{name}.stl")
        export_stl(shape, p, tolerance=0.25, angular_tolerance=0.45)
        items.append((p, COLORS.get(name, (0.6, 0.6, 0.6))))
    return items


if __name__ == "__main__":
    items = export_all()
    render.render(items, "out/preview_asm.png", elev=22, azim=-68,
                  bg="#efefec", grid=False)
    render.render(items, "out/preview_asm_side.png", elev=6, azim=-90,
                  bg="#efefec", grid=False)
    print("ok")
