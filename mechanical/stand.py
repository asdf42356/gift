"""折叠支架：一块圆角支腿，两端凸轴卡进后盖收纳槽的轴孔。

局部坐标：铰链轴中心在原点，轴沿 X 向；板从 Y=0 向 +Y 伸出，厚度沿 Z。
"""

import params as P
from build123d import Box, Cylinder, Pos, RectangleRounded, Rot, extrude


def stand():
    w, l, t = P.STAND_W, P.STAND_L, P.STAND_T
    plate = Pos(0, l / 2, -t / 2) * extrude(RectangleRounded(w, l, P.STAND_R), t)

    # 末端手指扣（便于从收纳槽里抠出来）
    plate -= Pos(0, l - 16, -t) * extrude(RectangleRounded(26, 9, 3.5), 2 * t)

    # 末端防滑脚：向背面外侧凸 1.0
    plate += Pos(0, l - 4.0, -t / 2 - 0.5) * extrude(
        RectangleRounded(w - 22, 8.0, 2.0), 1.0
    )

    # 两端凸轴（内端埋进板 1mm，避免面接触游离）
    for sx in (-1, 1):
        plate += Pos(sx * (w / 2 + (P.HINGE_PIN_L - 1.0) / 2), 0, 0) * Rot(
            0, 90, 0) * Cylinder(P.HINGE_PIN_D / 2, P.HINGE_PIN_L + 1.0)

    # 撑杆铰接耳：背面中部两块小块，带 Ø3.2 沿 X 通孔
    hy, hz = P.STRUT_HINGE_D, t / 2 + 2.0
    for sx in (-1, 1):
        plate += Pos(sx * P.STRUT_EAR_X, hy, t / 2 + 2.0) * Box(6.0, 8.0, 4.0)
        plate -= Pos(sx * P.STRUT_EAR_X, hy, hz) * Rot(0, 90, 0) * Cylinder(
            P.HINGE_HOLE_D / 2, 6.2
        )
    return plate


def strut():
    """撑杆：局部坐标，铰接点在原点，杆沿 +Y 伸出，末端卡头。"""
    w, t, l = P.STRUT_W, P.STRUT_T, P.STRUT_L
    body = Pos(0, l / 2, 0) * extrude(RectangleRounded(w, l, 2.0), t)

    # 末端卡头：横向小板，插进背面卡槽
    body += Pos(0, l + P.STRUT_SLOT_H / 2 - 1.0, 0) * extrude(
        RectangleRounded(P.STRUT_SLOT_W, P.STRUT_SLOT_H, 1.5), t
    )

    # 铰接凸轴（内端伸进杆 1.2mm，避免与 Ø8 杆面接触游离）
    for sx in (-1, 1):
        body += Pos(sx * P.STRUT_EAR_X - sx * 1.2, 0, 0) * Rot(0, 90, 0) * Cylinder(
            P.HINGE_PIN_D / 2, P.HINGE_PIN_L + 2.4
        )
    return body
