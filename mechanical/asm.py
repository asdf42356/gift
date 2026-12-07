"""整机装配模型：PCB、屏幕、驱动板、电池、ESP32、旋钮。

只建外形，不做电气细节；目的是检查干涉和出效果图。
坐标与 params.py 一致（板正面朝 +Z 的反方向，见 params 注释）。
"""

import params as P
from build123d import Box, Cylinder, Pos, RectangleRounded, Rot, extrude
from lib import rounded_prism


def board():
    b = rounded_prism(
        P.BOARD_W, P.BOARD_H, P.BOARD_R, P.BOARD_T,
        at=(P.BOARD_W / 2, P.BOARD_H / 2, P.Z_PCB_FRONT),
    )
    for (x, y) in P.MOUNT_HOLES:
        b -= Pos(x, y, P.Z_PCB_FRONT + P.BOARD_T / 2) * Cylinder(
            P.MOUNT_HOLE_D / 2, P.BOARD_T + 2
        )
    return b


def display():
    return rounded_prism(
        P.DISP_W, P.DISP_H, 1.0, P.DISP_T,
        at=(P.DISP_X0 + P.DISP_W / 2, P.DISP_Y0 + P.DISP_H / 2,
            P.Z_DISP_BACK - P.DISP_T),
    )


def display_fpc():
    """24P FPC：从屏幕底边出线，兜到驱动板。"""
    w, t = 24.0, 0.15
    y0, z0 = P.DISP_Y0 + 1.0, P.Z_DISP_BACK - 0.25
    y1, z1 = P.DRV_Y, 6.0
    return rounded_prism(w, y1 - y0, 0.4, t, at=(P.DRV_X, (y0 + y1) / 2, z0)) + \
        rounded_prism(w, 1.0, 0.3, 0.15, at=(P.DRV_X, y1, z1))


def driver():
    """驱动板：直插 H3，竖直立在板上。"""
    return Box(P.DRV_W, P.DRV_T, P.DRV_H).translate(
        (P.DRV_X, P.DRV_Y, P.Z_PCB_FRONT - P.DRV_H / 2)
    )


def header(margin=0.0):
    """H3 排针本体。"""
    return Box(20.32 + margin, 2.54 + margin, P.DRV_HEADER_Z).translate(
        (P.DRV_X, P.DRV_Y, P.Z_PCB_FRONT - P.DRV_HEADER_Z / 2)
    )


def battery():
    return rounded_prism(
        P.BAT_W, P.BAT_H, 3.0, P.BAT_T,
        at=(P.BAT_X + P.BAT_W / 2, P.BAT_Y + P.BAT_H / 2, P.BAT_Z0),
    )


def mcu():
    """ESP32-S3 SuperMini（含排针高度）。"""
    return Box(P.MCU_W, P.MCU_H, P.MCU_H_STACK).translate(
        (P.MCU_X, P.MCU_Y, P.Z_PCB_FRONT - P.MCU_H_STACK / 2)
    )


def encoder():
    body = Box(P.ENC_BODY, P.ENC_BODY, 7.0).translate(
        (P.ENC_X, P.ENC_Y, P.Z_PCB_FRONT - 3.5)
    )
    shaft = Pos(P.ENC_X, P.ENC_Y, P.Z_PCB_FRONT - P.ENC_HEIGHT + 7.5) * Cylinder(
        P.ENC_SHAFT_D / 2, P.ENC_HEIGHT - 7.0
    )
    return body + shaft


def knob():
    from knob import knob as knob_geo
    return Pos(P.ENC_X, P.ENC_Y, 1.0 - P.KNOB_H / 2) * knob_geo()


def aht10():
    return Box(P.AHT_W, P.AHT_H, P.AHT_D).translate(
        (P.AHT_X, P.AHT_Y, P.Z_PCB_FRONT - P.AHT_D / 2)
    )


def small_parts():
    """电容之类的简化块，只为渲染像样。"""
    out = None
    for (x, y, d) in (
        (81.28, 65.15, 6.3), (87.50, 27.69, 6.3), (60.96, 21.59, 6.3),
        (40.89, 39.88, 6.3), (40.89, 45.59, 5.0),
    ):
        c = Pos(x, y, P.Z_PCB_FRONT - d / 2) * Cylinder(2.5, d)
        out = c if out is None else out + c
    return out


def stand_open():
    """折叠支架：装配在背面铰链轴上，按 STAND_OPEN_DEG 展开。"""
    from stand import stand as stand_part
    cx = P.CASE_X0 + P.CASE_W / 2
    return Pos(cx, P.STAND_HINGE_Y, P.STAND_HINGE_Z) * Rot(
        P.STAND_OPEN_DEG, 0, 0) * stand_part()


def strut_open():
    """撑杆：铰接在翻板耳上，另一端卡进背面卡槽（按几何反算角度）。"""
    from math import cos, sin, radians, degrees, atan2, hypot
    from stand import strut as strut_part
    from lib import strut_slot_ys
    cx = P.CASE_X0 + P.CASE_W / 2
    a = radians(P.STAND_OPEN_DEG)
    oy, oz = P.STRUT_HINGE_D, P.STAND_T / 2
    py = P.STAND_HINGE_Y + oy * cos(a) - oz * sin(a)
    pz = P.STAND_HINGE_Z + oy * sin(a) + oz * cos(a)
    sy = strut_slot_ys()[P.STAND_OPEN_DEGS.index(P.STAND_OPEN_DEG)]
    sz = P.Z_BODY_BACK - P.STRUT_SLOT_H / 2
    ang = degrees(atan2(sz - pz, sy - py))   # 器件坐标 +Y 转向卡槽（z 向下为正转）
    L = hypot(sy - py, sz - pz)
    print(f"strut: hinge=({py:.1f},{pz:.1f})  slot=({sy:.1f},{sz:.1f})"
          f"  angle={ang:.1f} deg  L={L:.1f} mm")
    return Pos(cx, py, pz) * Rot(ang, 0, 0) * strut_part()


def all_parts():
    return {
        "pcb": board(),
        "display": display(),
        "driver": driver(),
        "header": header(),
        "battery": battery(),
        "mcu": mcu(),
        "encoder": encoder(),
        "knob": knob(),
        "aht10": aht10(),
        "caps": small_parts(),
        "stand": stand_open(),
        "strut": strut_open(),
    }
