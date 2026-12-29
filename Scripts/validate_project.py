"""Lightweight source checks. Unreal compilation and automation are separate."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
project = json.loads((root / "ProceduralRPG.uproject").read_text(encoding="utf-8"))
assert project["EngineAssociation"] == "5.9"
for module in project["Modules"]:
    name = module["Name"]
    assert (root / "Source" / name / f"{name}.Build.cs").is_file()
    assert (root / "Source" / name / "Private").is_dir()
for target in ("ProceduralRPG.Target.cs", "ProceduralRPGEditor.Target.cs"):
    assert (root / "Source" / target).is_file()
engine = (root / "Config/DefaultEngine.ini").read_text(encoding="utf-8")
assert "/Script/ProceduralRPG.RpgGameMode" in engine
runtime = (root / "Source/ProceduralRPG/Public/RpgRuntime.h").read_text(encoding="utf-8")
assert runtime.index('#include "RpgRuntime.generated.h"') > runtime.index('#include "RpgRules.h"')
print("Project metadata and source layout checks passed.")
