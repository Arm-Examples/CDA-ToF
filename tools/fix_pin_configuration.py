"""Keep the saved CubeMX2 source consistent with Arduino D15 wiring."""
import json
import re
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "Board" / "CDA-ToF.ioc2"
text = path.read_text(encoding="utf-8-sig")
pattern = r'("File: \.settings/pinout\.store\.json" = """\s*)(.*?)(""")'
match = re.search(pattern, text, re.S)
assert match, "CubeMX2 pinout store was not found"
store = json.loads(match.group(2))
cfg = store["pinout-configuration"]
for need in cfg["needConfigurations"]:
    if need["signal"]["name"] == "I2C1_SCL":
        need["pin"].update(name="PB6", position="58", index=6, port="B")
        need["signal"]["alternateFunctionId"] = "AF4"
        need["pinned"] = True
        need["ownedByUser"] = True
        users = cfg["userConfigurations"]
        users[:] = [u for u in users if u["signal"]["name"] != "I2C1_SCL"]
        users.append({"pin": need["pin"], "signal": need["signal"], "pinned": True})
        break
else:
    raise AssertionError("I2C1 SCL configuration missing")
text = text[:match.start(2)] + json.dumps(store, indent=2) + "\n" + text[match.end(2):]
path.write_text(text, encoding="utf-8")
