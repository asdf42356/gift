"""外壳：白色一体式前壳 + 后盖（Echo Show / 小米智能屏 形体语言）。

相对 v0.1 的改动：
  - 正面从直角矩形改为 R12 大圆角，前缘再倒 R2.5，机身整体变圆润
  - 屏幕窗四周留白重新分配，屏幕成为正面视觉中心
  - 顶部额头：左侧 Ø14 低矮旋钮 + 中间一排 Ø1.6 传感器透气孔（原竖槽取消）
  - 前后壳螺钉柱从四角移到四边中点，避开四角大圆角
  - 后盖背面增加散热孔阵列
"""

import params as P
from build123d import (
    Axis,
    Box,
    Cylinder,
    Plane,
    Polygon,
    Pos,
    RectangleRounded,
    Rot,
    extrude,
    fillet,
)
from lib import strut_slot_ys, tilt

CX = P.CASE_X0 + P.CASE_W / 2
CY = P.CASE_Y0 + P.CASE_H / 2
X1 = P.CASE_X0 + P.CASE_W
Y1 = P.CASE_Y0 + P.CASE_H
PLAN_R = P.CORNER_R

# 前后壳螺钉柱：上下边中点 + 左右边同高处（y=64，右边避 USB 让位腔与 CN1，
# 左边取同一高度保持左右镜像对称；四角让给 R12 大圆角）
BOSS_D = 5.0
BOSS_PILOT = 1.7            # M2 自攻底孔
BOSS_SIDE_Y = 64.0
BOSSES = (
    (-2.5, BOSS_SIDE_Y),      # 左
    (X1 - 2.5, BOSS_SIDE_Y),  # 右（避 USB 让位腔 y39.7..54.7 与 CN1）
    (CX, Y1 - 2.5),           # 上中
    (CX, P.CASE_Y0 + 3.5),    # 下中
)


def _cyl(d, z0, z1, x, y):
    return Pos(x, y, (z0 + z1) / 2) * Cylinder(d / 2, z1 - z0)


def _column(z0, z1, inset=0.0, r=None):
    """正面圆角矩形（X-Y 平面）沿 Z 拉伸。"""
    r = PLAN_R if r is None else r
    w = P.CASE_W - 2 * inset
    h = P.CASE_H - 2 * inset
    return Pos(CX, CY, z0) * extrude(RectangleRounded(w, h, r), z1 - z0)


def _prism(w, h, r, z0, z1, x=None, y=None):
    """X-Y 平面上的圆角矩形，沿 Z 拉伸（用于槽、柱、腔）。"""
    return Pos(CX if x is None else x, CY if y is None else y, z0) * extrude(
        RectangleRounded(w, h, r), z1 - z0
    )


# ------------------------------------------------------------------ 前壳
def front_shell():
    outer = _column(0.0, P.Z_CAVITY_BACK)
    try:
        outer = fillet(outer.edges().group_by(Axis.Z)[0], P.FRONT_EDGE_R)
    except Exception:
        pass

    cavity = _column(P.FRAME_T, P.Z_CAVITY_BACK + 1.0,
                     inset=P.WALL, r=max(PLAN_R - P.WALL, 2.0))
    s = outer - cavity

    # 屏幕槽（从内侧面下沉 1.1，四周留 0.3 装配间隙）
    s -= _prism(P.DISP_W + 0.6, P.DISP_H + 0.6, 3.0,
                P.FRAME_T - P.DISP_T, P.FRAME_T,
                P.DISP_X0 + P.DISP_W / 2, P.DISP_Y0 + P.DISP_H / 2)
    # 可视窗
    s -= _prism(P.ACT_W + 0.4, P.ACT_H + 0.4, 2.0, -3.0, P.FRAME_T + 0.01,
                P.DISP_X0 + P.DISP_W / 2, P.DISP_Y0 + P.DISP_H / 2)
    # 旋钮：Ø8 通孔 + Ø14.6 浅沉孔
    s -= _cyl(8.0, -3.0, P.FRAME_T + 2, P.ENC_X, P.ENC_Y)
    s -= _cyl(P.KNOB_RECESS_D, -0.01, P.KNOB_RECESS_DEPTH, P.ENC_X, P.ENC_Y)

    # AHT10 透气孔：额头一排小圆孔
    n = P.VENT_SLOTS
    for i in range(n):
        x = P.AHT_X + (i - (n - 1) / 2) * P.VENT_PITCH
        s -= _cyl(P.VENT_HOLE_D, -3.0, P.FRAME_T + 0.01, x, P.VENT_Y)

    # 前后壳螺钉柱 + 自攻底孔（底部多伸 1mm 埋进前壁）
    for (x, y) in BOSSES:
        s += _cyl(BOSS_D, P.FRAME_T - 1.0, P.Z_CAVITY_BACK, x, y)
    for (x, y) in BOSSES:
        s -= _cyl(BOSS_PILOT, P.Z_CAVITY_BACK - 8, P.Z_CAVITY_BACK + 2, x, y)

    # PCB 支柱：从屏背伸到板正面。屏槽处前壁只剩 z0..1.4，柱底必须伸到 0
    # 才能嵌进实体（屏槽切割在先、支柱在后加，不会再被切掉）
    for (x, y) in P.MOUNT_HOLES:
        s += _cyl(6.0, 0.0, P.Z_PCB_FRONT, x, y)
    for (x, y) in P.MOUNT_HOLES:
        s -= _cyl(P.PILOT_PCB, P.Z_PCB_FRONT - 8, P.Z_PCB_FRONT + 0.01, x, y)

    # USB-C 开口（右侧壁）：外侧小口 + 内侧让位腔
    s -= Box(4.0, 10.0, 4.4).translate((X1 - 0.6, P.USB_Y, P.USB_Z))
    s -= Box(8.0, 15.0, 12.0).translate((X1 - 4.5, P.USB_Y, P.USB_Z))
    return s


# ------------------------------------------------------------------ 底座
def _table_fill():
    """楔形底座：补在倾斜机身前方，让整机平放桌面。"""
    tri = (
        (P.CASE_Y0, 0.0),
        (P.CASE_Y0, P.Z_BODY_BACK),
        (P.CASE_Y0 - P.Z_BODY_BACK * P.TAN_TILT, 0.0),
    )
    wedge = extrude(Plane.YZ * Polygon(*tri), P.CASE_W * 3)
    bb = wedge.bounding_box()
    wedge = Pos(CX - (bb.min.X + bb.max.X) / 2, 0, 0) * wedge

    # 与机身同宽的正面轮廓，向前延伸，圆角与机身对齐
    y_lo = P.CASE_Y0 - 40.0
    prof = Pos(CX, (y_lo + Y1) / 2, 0.0) * extrude(
        RectangleRounded(P.CASE_W, Y1 - y_lo, PLAN_R), P.Z_BODY_BACK
    )
    return tilt(wedge & prof)


def build():
    f = tilt(front_shell())
    b = tilt(back_cover())
    return f.mirror(Plane.XY), b.mirror(Plane.XY)


def front_body():
    return build()[0]


def back_body():
    return build()[1]


# ------------------------------------------------------------------ 后盖
def back_cover():
    full = _column(0.0, P.Z_BODY_BACK)
    try:
        full = fillet(full.edges().group_by(Axis.Z)[-1], P.BACK_EDGE_R)
    except Exception:
        pass

    b = full & Pos(CX, CY, P.Z_BODY_BACK - 2.0) * Box(P.CASE_W * 2, P.CASE_H * 2, 4.0)

    # 支架收纳槽（背面，深 STAND_RECESS）
    sy = P.STAND_L + 2 * P.STAND_GAP
    sx = P.STAND_W + 2 * P.STAND_GAP
    b -= Pos(CX, P.STAND_HINGE_Y + sy / 2 - P.STAND_GAP,
             P.Z_BODY_BACK - P.STAND_RECESS - 0.02) * extrude(
        RectangleRounded(sx, sy, P.STAND_R + 0.3), P.STAND_RECESS + 0.04)
    # 铰链轴孔（槽左右端壁，沿 X 向内）
    for s in (-1, 1):
        x_wall = CX + s * (P.STAND_W / 2 + P.STAND_GAP)
        b -= Pos(x_wall + s * 1.75, P.STAND_HINGE_Y, P.STAND_HINGE_Z) * Rot(
            0, 90, 0) * Cylinder(P.HINGE_HOLE_D / 2, 3.5)

    # 螺钉过孔 + 沉头（M2：过孔 2.4，沉头 Ø4.2×1.3）
    for (x, y) in BOSSES:
        b -= _cyl(2.4, P.Z_CAVITY_BACK - 1, P.Z_BODY_BACK + 1, x, y)
        b -= _cyl(4.2, P.Z_BODY_BACK - 1.3, P.Z_BODY_BACK + 1, x, y)

    # 电池仓围边
    bx, by = P.BAT_X + P.BAT_W / 2, P.BAT_Y + P.BAT_H / 2
    rim = (_prism(P.BAT_W + 4.0, P.BAT_H + 4.0, 3.0,
                  P.Z_CAVITY_BACK - 9.0, P.Z_CAVITY_BACK, bx, by) -
           _prism(P.BAT_W + 0.8, P.BAT_H + 0.8, 3.0,
                  P.Z_CAVITY_BACK - 10.0, P.Z_CAVITY_BACK + 1, bx, by))
    b += rim

    # 电池出线口（朝 CN1 一侧）
    b -= Box(12.0, 10.0, 10.0).translate(
        (P.BAT_X + P.BAT_W - 2.0, P.BAT_Y + P.BAT_H - 2.0,
         P.Z_CAVITY_BACK - 5.0))

    # 背面散热孔阵列（电池仓上方）
    for i in range(6):
        b -= _cyl(2.2, P.Z_CAVITY_BACK - 1, P.Z_BODY_BACK + 1,
                  CX - 15.0 + i * 6.0, 72.0)

    # 撑杆三档卡槽（背面，沿撑杆末端弧线分布）
    for y_slot in strut_slot_ys():
        b -= Pos(CX, y_slot, P.Z_BODY_BACK - P.STRUT_SLOT_H / 2 - 0.02) * extrude(
            RectangleRounded(P.STRUT_SLOT_W, P.STRUT_SLOT_H + 0.4, 1.5),
            P.STRUT_SLOT_H / 2 + 0.02)
    return b
