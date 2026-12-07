"""建模公共函数：变换、外形、导出。"""

import os

import params as P
from build123d import (
    Plane,
    Pos,
    RectangleRounded,
    Rot,
    extrude,
    export_step,
    export_stl,
)


# ------------------------------------------------------------------ 变换
def tilt(shape, axis_y=P.CASE_Y0, axis_z=0.0):
    """整体后仰 TILT_DEG 度，绕 (Y=axis_y, Z=axis_z) 这条 X 向轴。"""
    return (
        Pos(0, axis_y, axis_z)
        * Rot(P.TILT_DEG, 0, 0)
        * Pos(0, -axis_y, -axis_z)
        * shape
    )


def finish(shape):
    """器件坐标系 → 整机坐标系：先后仰，再按 Z 镜像。

    EDA 里 PCB 顶层朝 +Z，建模时按「正面朝 -Z」推导，最后镜像回正确朝向，
    否则整机会左右反。
    """
    return tilt(shape).mirror(Plane.XY)


# ------------------------------------------------------------------ 外形
def rounded_prism(w, h, r, t, at=(0, 0, 0)):
    """XY 平面上的圆角矩形，沿 +Z 拉伸 t。"""
    return Pos(*at) * extrude(RectangleRounded(w, h, r), t)


def strut_slot_ys():
    """三档卡槽中心 Y：撑杆末端（长 STRUT_L）绕各档翻板角旋转时，
    在背面 z=Z_BODY_BACK 平面上的落点。"""
    from math import cos, sin, radians, sqrt
    z_slot = P.Z_BODY_BACK - P.STRUT_SLOT_H / 2   # 卡头中心插进槽里
    out = []
    for a in P.STAND_OPEN_DEGS:
        ra = radians(a)
        oy, oz = P.STRUT_HINGE_D, P.STAND_T / 2
        py = P.STAND_HINGE_Y + oy * cos(ra) - oz * sin(ra)
        pz = P.STAND_HINGE_Z + oy * sin(ra) + oz * cos(ra)
        dz = z_slot - pz
        out.append(py + sqrt(P.STRUT_L ** 2 - dz * dz))
    return out


# ------------------------------------------------------------------ 导出
def save(shape, name, outdir="out"):
    os.makedirs(outdir, exist_ok=True)
    step_path = os.path.join(outdir, f"{name}.step")
    stl_path = os.path.join(outdir, f"{name}.stl")
    export_step(shape, step_path)
    export_stl(shape, stl_path, tolerance=0.08, angular_tolerance=0.25)
    return step_path, stl_path
