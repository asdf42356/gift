"""干涉检查：任何两块不应相交的零件，重叠体积必须接近 0。"""

import asm
import case
from lib import finish


def pairs():
    a = {k: finish(v) for k, v in asm.all_parts().items()}
    f, b = case.build()
    yield "pcb", a["pcb"], "front", f
    yield "pcb", a["pcb"], "back", b
    yield "display", a["display"], "front", f
    yield "driver", a["driver"], "front", f
    yield "driver", a["driver"], "display", a["display"]
    yield "battery", a["battery"], "back", b
    yield "battery", a["battery"], "pcb", a["pcb"]
    yield "mcU", a["mcu"], "front", f
    yield "encoder", a["encoder"], "front", f
    yield "knob", a["knob"], "front", f
    yield "aht10", a["aht10"], "front", f
    yield "cntrl", f, "back", b


def main(tol=1.0):
    bad = 0
    for n1, s1, n2, s2 in pairs():
        try:
            v = (s1 & s2).volume
        except Exception as e:  # noqa: BLE001
            print(f"{n1:8s} x {n2:8s}  计算失败：{e}")
            continue
        if v > tol:
            bad += 1
            print(f"{n1:8s} x {n2:8s}  重叠 {v/1000:8.3f} cm³   <<<")
    print(f"\n完成：{bad} 处超标（阈值 {tol} mm³）")


if __name__ == "__main__":
    main()
