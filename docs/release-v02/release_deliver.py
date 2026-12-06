"""Publish already-validated local artifacts to the requested release paths."""
from pathlib import Path
import hashlib
import json
import shutil
import zipfile
ROOT = Path(__file__).resolve().parent
PROJECT = ROOT / "projects/bambu_monitor"
ZROOT = Path("Z:/BaiduNetdiskWorkspace/myagent-work/zcode/esp-mosaico-zax")
DEST = ZROOT / "projects/bambu_monitor/docs/release-v02"
BUNDLE = PROJECT / "build/bambu_monitor-v0.2-system-update.irisfw"
TARGET = ZROOT / "firmware/bambu_monitor-v0.2-system-update.irisfw"
validation = json.loads((ROOT / "evidence/validation.json").read_text())
assert validation["status"] == "PASS"
assert hashlib.sha256(BUNDLE.read_bytes()).hexdigest() == validation["sha256"]
assert not TARGET.exists(), "Refuse to overwrite a release artifact"
DEST.mkdir(parents=True, exist_ok=True)
shutil.copy2(BUNDLE, TARGET)
shutil.copytree(ROOT / "evidence", DEST / "evidence", dirs_exist_ok=True)
runner_records = PROJECT / ".codex-runs/idf-low-noise-build"
if runner_records.is_dir():
    shutil.copytree(runner_records, DEST / "idf-low-noise-build", dirs_exist_ok=True)
for name in ("release_build.py", "release_package.py", "release_verify.py", "release_deliver.py"):
    shutil.copy2(ROOT / name, DEST / name)
for name in ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults", "sdkconfig.application.defaults", "dependencies.lock"):
    path = DEST / "migrated-inputs" / name
    path.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(PROJECT / name, path)
shutil.copy2(PROJECT / "build/sdkconfig", DEST / "effective-sdkconfig")
shutil.copy2(PROJECT / "build/project_description.json", DEST / "project_description.json")
with zipfile.ZipFile(DEST / "bambu-v02-build-source.zip", "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for prefix in ("main", "ui", "pc", "tools"):
        for path in sorted((PROJECT / prefix).rglob("*")):
            if path.is_file() and "__pycache__" not in path.parts:
                archive.write(path, str(path.relative_to(PROJECT)))
    for name in ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults", "sdkconfig.application.defaults", "dependencies.lock"):
        archive.write(PROJECT / name, name)
reproduction = dict(build_source=str(ROOT), authoritative_source=str(ZROOT / "projects/bambu_monitor"), utils_commit="be151ae047014e79a9c7ae0092dd203844499003", bsp_commit="a2c985ad698b3f04a21c63e006b43e7e948bc1d7", bsp_local_patch="evidence/bsp-existing-key-fix.patch (same existing-key fix the WordQuest 0.2 release used)", idf_path="C:/Users/zeroz/esp/esp-idf", idf_commit="7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe", idf_tools="C:/es/.espressif", idf_python="C:/es/.espressif/python_env/idf6.2_py3.12_env/Scripts/python.exe", iris_python=str(ROOT / ".venv-iris/Scripts/python.exe"), gsp="1.5.1", gspc="C:/Users/zeroz/esp/tools/gspc-0.7.0/gspc.exe", commands=["python release_build.py doctor", "python release_build.py build", "python release_package.py", str(ROOT / ".venv-iris/Scripts/python.exe") + " release_verify.py"], reproduction_notes=["Copy the Z workspace projects/bambu_monitor source (main/, pc/, ui/, tools/ plus root build inputs) into projects/bambu_monitor of a separate workspace; never build inside the authoritative workspace", "Reuse the pinned utils checkout be151ae047014e79a9c7ae0092dd203844499003 (0.2) and BSP a2c985ad698b3f04a21c63e006b43e7e948bc1d7 with evidence/bsp-existing-key-fix.patch applied", "managed_components + dependencies.lock were seeded from an earlier bambu_monitor IDF build of the same dependency manifest; esp_iris resolves locally to 0.2.0 from the pinned utils checkout", "Install Iris host requirements.lock into an isolated .venv-iris (copied from the WordQuest 0.2 release root on this PC)", "ui/main.json was regenerated with tools/gen_ui.py in the copy and is byte-identical to the authoritative scene (211 objects)", "Scripts sanitize MSYSTEM/MINGW_PREFIX and set tool paths only in Python child environments", "The Z workspace and the user's 0.1 device were not touched; no device operation, upload, login, commit or push was performed"], bundle=str(TARGET), sha256=validation["sha256"], size=validation["size"])
(DEST / "reproduction.json").write_text(json.dumps(reproduction, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
print(json.dumps(dict(bundle=str(TARGET), evidence=str(DEST), sha256=validation["sha256"], size=validation["size"]), indent=2))
