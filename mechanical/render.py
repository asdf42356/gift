"""把一组 STL 渲染成一张预览图（matplotlib，无需 OpenGL）。"""

import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import trimesh
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def _shade(mesh, color, base=0.30):
    tris = mesh.vertices[mesh.faces]
    n = mesh.face_normals
    light = np.array([-0.35, 0.55, 0.75])
    light /= np.linalg.norm(light)
    k = base + (1 - base) * np.abs(n @ light) ** 0.75
    rgb = np.array(color, dtype=float)
    rgba = np.empty((len(tris), 4))
    rgba[:, :3] = np.clip(rgb[None, :] * k[:, None], 0, 1)
    rgba[:, 3] = 1.0
    return tris, rgba


def _to_display(mesh):
    """模型用 Y 作竖直方向，matplotlib 用 Z 作竖直方向，绕 X 转 90°。"""
    m = mesh.copy()
    m.apply_transform(np.array([[1, 0, 0, 0],
                                [0, 0, -1, 0],
                                [0, 1, 0, 0],
                                [0, 0, 0, 1]], dtype=float))
    return m


def render(items, path, elev=18, azim=-62, dist=1.0, size=(1400, 1000),
           bg="#f2f2ef", title=None, grid=True):
    """items: [(stl_path 或 trimesh.Trimesh, (r,g,b)), ...]"""
    fig = plt.figure(figsize=(size[0] / 100, size[1] / 100), dpi=100)
    ax = fig.add_subplot(111, projection="3d")
    ax.set_facecolor(bg)
    fig.patch.set_facecolor(bg)

    pts = []
    for item, color in items:
        m = item if isinstance(item, trimesh.Trimesh) else trimesh.load(item)
        if isinstance(m, trimesh.Scene):
            m = trimesh.util.concatenate([g for g in m.geometry.values()])
        m = _to_display(m)
        tris, rgba = _shade(m, color)
        pc = Poly3DCollection(tris, facecolors=rgba, edgecolors="none")
        ax.add_collection3d(pc)
        pts.append(m.bounds)

    pts = np.vstack(pts)
    lo, hi = pts.min(0), pts.max(0)
    c = (lo + hi) / 2
    d = (hi - lo) / dist
    ax.set_xlim(c[0] - d[0] / 2, c[0] + d[0] / 2)
    ax.set_ylim(c[1] - d[1] / 2, c[1] + d[1] / 2)
    ax.set_zlim(c[2] - d[2] / 2, c[2] + d[2] / 2)
    ax.set_box_aspect(tuple(d))
    ax.view_init(elev=elev, azim=azim)
    ax.set_proj_type("ortho" if True else "persp")
    if not grid:
        ax.set_axis_off()
    if title:
        ax.set_title(title, fontsize=11)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fig.tight_layout()
    fig.savefig(path, facecolor=bg)
    plt.close(fig)
    return path
