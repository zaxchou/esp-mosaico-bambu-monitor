# Bambu Monitor 社区 0.2 发布包

社区上传请选择根工作区 `firmware/bambu_monitor-v0.2-system-update.irisfw`。

| 项目 | 值 |
| --- | --- |
| 文件大小 | 1,957,734 字节 |
| SHA-256 | `dca53d4c12dd54c738f8ad6b4a3fcc9f0736aaa6905950690a6d75b46567243f` |
| schema | `esp-iris-system-update/0.2` |
| release | `1.0.0` |
| 最低 Vibe Mode | `0.2.0` |
| 契约 | `esp-mosaico/v2` / `mosaico-retained-test-2m-v2` / ABI 2 |
| utils revision | `be151ae047014e79a9c7ae0092dd203844499003` |
| ESP-IDF revision | `7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe` |
| BSP revision | `a2c985ad698b3f04a21c63e006b43e7e948bc1d7` + `evidence/bsp-existing-key-fix.patch` |
| 刷新 | 2026-12-03 i18n 刷新，覆盖 2026-11-21 首包（1,950,862 字节 / `ee7b2030…94bc5d`） |

独立构建源：`C:/Users/zeroz/esp/work/bambu-v02-release`。原 0.1 开发工作区、0.1 设备与所有在线服务保持不变。迁移遵循官方 0.2 说明（utils `mosaico-tools/docs/migration-0.2.md`、`esp-mosaico-vibe-mode/docs/migration-0.2.md`，对应 `be151ae` 检出），重新编译应用，没有仅改旧 ZIP 的 schema。

**设备与账号声明：本次发布全程只在本机进行。用户的 Mosaico 设备仍在 0.1 固件上执行真实打印任务，从未连接、烧录或更新；未执行任何社区上传或服务登录。**

## 2026-12-03 i18n 刷新内容

从权威工作区 `projects/bambu_monitor` 复制 `main/`、`pc/`、`ui/`、`tools/` 覆盖独立副本后重建：

- 新增多语言模块 `main/bmb_lang.c/h` 与生成的 `main/bmb_lang_strings.h`：84 组 zh/en 字符串（`tools/gen_lang.py` 从 `tools/ui_strings.json` 生成；在副本中重新运行，输出与权威文件逐字节一致）。当前语言是 UI 任务进程级状态，默认 zh，可经设置持久化到 NVS `bambu` 命名空间的 `lang` 键（0=zh，1=en，`bmb_config_lang_load/save`）。
- `tools/ui_strings.json` 与更新后的 `tools/gen_ui.py`；在副本中重新生成 `ui/main.json`（213 个对象，较上一包多 2 个，含语言切换入口），与权威场景逐字节一致；`ui_apps.bin` 由 gspc 0.7.0 重新烘焙为 1,346,384 字节（较上一包 +13,184，英文字形增量在约 15KB 的预估内），距 `ui_apps` 分区上限 1,572,864 字节仍有 226,480 字节余量。
- 应用侧 `main/bmb_ui.c`、`bmb_config.c/h` 等随整目录更新（标签改经 `bmb_lang_str()` 取本地化文本）；`CMakeLists.txt`、`partitions.csv`、`sdkconfig*.defaults` 等迁移输入不变，应用仍不含 OTA writer。
- `pc/tests` 新增 `test_bmb_lang.c`，`run_native_tests.py` 用例表新增 `lang`。

原 2026-11-21 迁移内容（0.2 契约/构建级适配：`esp-mosaico-vibe-mode` 路径、`vibe_mode`/`main_app` 分区、双 CDC 等）保持不变，详见 git 历史或首包发布说明。

## 校验结果

- 官方 `esp_iris.py bundle --json inspect` 与 Ideas `validate_firmware()` 均通过（`evidence/new-bundle-inspect.json`、`evidence/validation.json`）。
- 三个组件与 SHA-256 核对通过：分区表 4,096 字节（写入 `0x8000`）；应用 2,004,480 字节（写入 `main_app`/`0x210000`，较上一包 +4,464）；UI 数据 1,346,384 字节（写入 `0xE80000`，+13,184）。
- 包内只有 `manifest.json`、`partition-table.bin`、`ota_0.bin`、`ui_apps.bin`；没有 Bootloader、Vibe Mode 固件或 NVS 镜像，无 `manifest.sig`。
- 有效 sdkconfig 符合官方 v2 契约、ABI 2、双 CDC、QIO，应用不含 OTA writer（`effective-sdkconfig`）。
- 50 个 `main/ui/pc` 源文件与构建前快照哈希一致（`evidence/source-snapshot.json`）；构建前与构建后全目录 grep 两台测试打印机的真实 LAN 访问码字面量均为 0 处（本 README 亦不记录该字面量），`BMB_DEFAULT_IP_STR`/`BMB_DEFAULT_CODE_STR` 保持为空。
- 便携原生回归 5 组全部通过（report / command / rx / lang / transport_policy；lang 用例 353 项检查 0 失败；`evidence/native-tests-i18n`）。
- 完整 low-noise build 成功，346.8 秒，runner 计数 2 warnings：IDF 将应用与较小的 `vibe_mode`/test 分区比较产生的尺寸提示（应用实际写入容量充足的 `main_app`，官方产品校验通过），以及 IDF 对 `esp_iris` 组件扩展的“未受信来源”提示；其他提示为上游固有且不计入 runner 计数：IDF `esp_wifi`/`wpa_supplicant` 私有 include 检查、上游 `gsp_bundle.cmake` 的 CMP0175 dev 提示（见 `idf-low-noise-build` 记录）。

**验证范围：本地构建与官方校验通过；尚未在 Vibe Mode 0.2 设备上实测，也没有执行社区上传。** 旧 0.1 设备迁移到 0.2 基础固件属于单独操作，本应用包不负责升级基础固件；安装本包要求设备已在 0.2.0 及以上 Vibe Mode。

## 证据

本目录保留迁移输入（`migrated-inputs/`）、源码快照、依赖 lock、有效 sdkconfig、bin/ELF/map（见 `idf-low-noise-build/` 与 `evidence/`）、构建日志、官方 inspect/校验结果与复现脚本（`release_*.py`、`reproduction.json`、`bambu-v02-build-source.zip`）。主要结果见 `evidence/validation.json`、`evidence/new-bundle-inspect.json`；本次刷新的构建记录见 `idf-low-noise-build/20261203-210912-build-25548/`，原生回归见 `evidence/native-tests-i18n/`。
