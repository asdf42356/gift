"""旋钮：Ø14 × 6.5，顶缘大倒角 + 顶面同心浅槽，D 轴孔 + Ø2 紧定孔。

造型参考 Echo Show / 智能屏的白色塑料旋钮：低矮、无滚花、靠倒角反光。
"""

import params as P
from build123d import Axis, Box, Cylinder, Pos, Rot, fillet


def knob():
    """局部坐标：轴心在原点，Z 为轴向，实体在 Z -h/2..+h/2。"""
    r, h = P.KNOB_D / 2, P.KNOB_H
    body = Cylinder(r, h)
    body = fillet(body.edges().group_by(Axis.Z)[-1], P.KNOB_TOP_FILLET)
    body = fillet(body.edges().group_by(Axis.Z)[0], 0.5)

    # 顶面同心浅槽（0.7 深）
    body -= Pos(0, 0, h / 2 - 0.35) * (Cylinder(5.4, 0.7) - Cylinder(4.0, 0.7))

    # D 轴孔：Ø6.2，从背面进 6.0
    bore = Pos(0, 0, 1.0) * Cylinder(3.1, 6.0)
    bore -= Pos(0, 2.4 + 6.0, 1.0) * Box(13, 12, 7)   # 单边平面
    body -= bore

    # Ø2 紧定螺纹孔（径向，从 +Y 侧进）
    body -= Pos(0, r - 2.0, 0) * Rot(90, 0, 0) * Cylinder(1.0, 5.0)
    return body
