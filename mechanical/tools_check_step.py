import FreeCAD, Import, Part
p = r"D:\Gift\mechanical\out\assembly_ref.step"
doc = FreeCAD.newDocument("chk")
Import.insert(p, doc.Name)
doc.recompute()
solids = 0
for o in doc.Objects:
    if hasattr(o, "Shape") and o.Shape.Solids:
        solids += len(o.Shape.Solids)
        bb = o.Shape.BoundBox
        print(f"{o.Label:22s} solids={len(o.Shape.Solids):2d} "
              f"vol={o.Shape.Volume/1000:7.1f}ml "
              f"bbox=({bb.XLength:.1f},{bb.YLength:.1f},{bb.ZLength:.1f}) valid={o.Shape.isValid()}")
print("总实体数", solids)
