"""外壳预览。"""

import os

import case
import render
from build123d import export_stl

PARTS = {
    "front": (case.front_body, (0.86, 0.86, 0.84)),
    "back": (case.back_body, (0.55, 0.62, 0.70)),
}


def main():
    os.makedirs("out/_tmp", exist_ok=True)
    items = []
    for name, (fn, color) in PARTS.items():
        p = f"out/_tmp/{name}.stl"
        export_stl(fn(), p, tolerance=0.25, angular_tolerance=0.5)
        items.append((p, color))
    render.render(items, "out/preview_case.png", elev=16, azim=-58,
                  bg="#eceae4", grid=False)
    render.render(items, "out/preview_case_side.png", elev=4, azim=-90,
                  bg="#eceae4", grid=False)
    render.render(items, "out/preview_case_front.png", elev=0, azim=-90,
                  bg="#eceae4", grid=False)
    print("ok")


if __name__ == "__main__":
    main()
