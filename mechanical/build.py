"""导出最终零件：前壳、后盖、旋钮，以及整机参考装配体。"""

import os

import case
from build123d import Compound, export_step, export_stl
from knob import knob
from stand import stand, strut
from lib import finish
import asm

OUT = "out"
STL = dict(tolerance=0.05, angular_tolerance=0.2)


def main():
    os.makedirs(OUT, exist_ok=True)
    front, back = case.build()
    parts = {"front_shell": front, "back_cover": back,
             "knob": knob(), "stand": stand(), "strut": strut()}
    for name, shape in parts.items():
        export_stl(shape, f"{OUT}/{name}.stl", **STL)
        # 包一层单实体 Compound，去掉 build123d 默认的嵌套组名
        export_step(Compound(children=[shape]), f"{OUT}/{name}.step")
        bb = shape.bounding_box()
        print(f"{name:12s} {bb.size.X:6.1f} x {bb.size.Y:6.1f} x {bb.size.Z:6.1f} mm"
              f"   {shape.volume/1000:5.1f} cm3")

    # 装配姿态的支架/撑杆（供预览脚本直接打开，打印仍用上面的 stand/strut）
    import asm as _asm
    _asm.STAND_OPEN_DEG = 87.0
    from lib import finish as _finish
    for _name, _shape in (("stand_asm", _asm.stand_open()),
                          ("strut_asm", _asm.strut_open())):
        _s = _finish(_shape)
        export_step(Compound(children=[_s]), f"{OUT}/{_name}.step")

    parts_all = asm.all_parts()
    children = [front, back]
    for key in ("knob", "pcb", "display", "battery", "mcu", "driver", "encoder", "aht10", "stand", "strut"):
        children.append(finish(parts_all[key]))
    export_step(Compound(children=children), f"{OUT}/assembly_ref.step")
    ref = front + back
    for c in children[3:]:
        ref = ref + c
    export_stl(ref, f"{OUT}/assembly_ref.stl", **STL)
    print("assembly_ref.step/.stl 已导出（仅供预览，不是打印件）")


if __name__ == "__main__":
    main()
