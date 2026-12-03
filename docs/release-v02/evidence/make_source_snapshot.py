"""Snapshot sha256 of the copied bambu_monitor project inputs (pre-build)."""
import hashlib
import json
from pathlib import Path

root = Path("C:/Users/zeroz/esp/work/bambu-v02-release/projects/bambu_monitor")
snapshot = {}
for prefix in ("main", "ui", "pc", "tools"):
    for path in sorted((root / prefix).rglob("*")):
        if path.is_file() and "__pycache__" not in path.parts:
            snapshot[path.relative_to(root).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
for name in ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults", "sdkconfig.application.defaults", "README.md"):
    snapshot[name] = hashlib.sha256((root / name).read_bytes()).hexdigest()
out = Path("C:/Users/zeroz/esp/work/bambu-v02-release/evidence/source-snapshot.json")
out.write_text(json.dumps(snapshot, indent=2) + "\n", encoding="utf-8")
print("snapshot files:", len(snapshot))
