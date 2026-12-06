# Bambu Monitor 社区 0.2 发布包

社区上传请选择根工作区 `firmware/bambu_monitor-v0.2-system-update.irisfw`。

| 项目 | 值 |
| --- | --- |
| 文件大小 | 1,991,105 字节 |
| SHA-256 | `a648a61f1ea0334334d2ab68d101526b0984f615c5740ca8ef3594253983cf01` |
| schema | `esp-iris-system-update/0.2` |
| release | `1.0.0` |
| 最低 Vibe Mode | `0.2.0` |
| 契约 | `esp-mosaico/v2` / `mosaico-retained-test-2m-v2` / ABI 2 |
| utils revision | `be151ae047014e79a9c7ae0092dd203844499003` |
| ESP-IDF revision | `7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe` |
| BSP revision | `a2c985ad698b3f04a21c63e006b43e7e948bc1d7` + `evidence/bsp-existing-key-fix.patch` |
| 刷新 | 2026-12-07 云账号配对刷新，覆盖 2026-12-03 i18n 包（1,961,000 字节 / `327535c7…494eb`）与 2026-11-21 首包（1,950,862 字节 / `ee7b2030…94bc5d`） |

独立构建源：`C:/Users/zeroz/esp/work/bambu-v02-release`。原 0.1 开发工作区、0.1 设备与所有在线服务保持不变。迁移遵循官方 0.2 说明（utils `mosaico-tools/docs/migration-0.2.md`、`esp-mosaico-vibe-mode/docs/migration-0.2.md`，对应 `be151ae` 检出），重新编译应用，没有仅改旧 ZIP 的 schema。

**设备与账号声明：本次发布全程只在本机进行。用户的 Mosaico 设备仍在 0.1 固件上执行真实打印任务，从未连接、烧录或更新；未执行任何社区上传、云账号登录或服务登录；构建与校验均不访问网络。**

## 2026-12-07 云账号配对刷新内容

从权威工作区 `projects/bambu_monitor` 复制 `main/`、`pc/`、`ui/`、`tools/` 覆盖独立副本后第三次重建：

- **云账号配对模块** `main/bmb_cloud.c/h` 与 `main/bmb_cloud_parse.h`：账号登录（账号 + 可选密码；密码留空走邮件/短信验证码路径），选取账号下首台在线打印机，凭据持久化后把传输切换到云 MQTT。设备侧网络动作在专用短任务执行，host 回放构建从 UI tick 推进同一状态机（`BMB_CLOUD_IDLE/LOGGING/CODE_SENT/OK/FAILED/BADCODE/BADPWD/NONET/NOPRINTER`）。
- `main/bmb_mqtt.c` 双栈代理选择：存在云配对（NVS 凭据）时用 `bmb_cloud_mqtt_host(region)`/uid/token 连云 MQTT，否则保持 LAN 直连。
- `main/bmb_config.c/h` 新增云凭据 NVS 键（`bmb_cloud_pairing_t`，`bmb_config_cloud_load/save`）；`bmb_state.h` 增加 `cloud_state` 枚举与字段。
- `main/CMakeLists.txt`：`REQUIRES` 增加 `esp_http_client`，`SRCS` 增加 `bmb_cloud.c`（0.2 契约校验通过，官方产品校验不受影响）。
- UI：`tools/gen_ui.py` 新增 `cloud_page`（标题/提示/账号/密码/登录/状态/返回，设置页新增 `set_cloud_btn` 入口）；`tools/ui_strings.json` 增至 107 组（其中 `cloud_*` 20 组）。在副本中重新运行 `tools/gen_lang.py`（`bmb_lang_strings.h` 107 组）与 `tools/gen_ui.py`（场景 237 个对象），输出与权威文件逐字节一致。
- `ui_apps.bin` 由 gspc 0.7.0 重新烘焙为 1,377,808 字节（较上一包 +21,120），距 `ui_apps` 分区上限 1,572,864 字节仍有 195,056 字节余量。
- `pc/tests`：新增 `test_bmb_cloud.c`（仅链接 `bmb_json.c`，38 项检查）；`run_native_tests.py` 增加 `cloud` 用例；`test_bmb_ui_startup.c` 增加云桩（`bmb_config_cloud_load/save`、`bmb_cloud_pair_start/code_submit` 计数）并把 `MAX_COMPONENTS` 提到 256；`run_ui_startup_tests.py`/`test_ui_integration.py` 同步更新。

原 2026-12-03 i18n 内容（`bmb_lang.c/h` 84→现 107 组字符串、首启语言选择页、`BMB_SIM_LANG` host 回放钩子）与 2026-11-21 迁移内容（0.2 契约/构建级适配：`esp-mosaico-vibe-mode` 路径、`vibe_mode`/`main_app` 分区、双 CDC 等）保持不变。

## 校验结果

- 官方 `esp_iris.py bundle --json inspect` 与 Ideas `validate_firmware()` 均通过（`evidence/new-bundle-inspect.json`、`evidence/validation.json`）。
- 三个组件与 SHA-256 核对通过：分区表 4,096 字节（写入 `0x8000`）；应用 2,043,616 字节（写入 `main_app`/`0x210000`）；UI 数据 1,377,808 字节（写入 `0xE80000`）。
- 包内只有 `manifest.json`、`partition-table.bin`、`ota_0.bin`、`ui_apps.bin`；没有 Bootloader、Vibe Mode 固件或 NVS 镜像，无 `manifest.sig`。
- 有效 sdkconfig 符合官方 v2 契约、ABI 2、双 CDC、QIO，应用不含 OTA writer（`effective-sdkconfig`）。
- 54 个 `main/ui/pc` 源文件与构建前快照哈希一致（`evidence/source-snapshot.json`）；构建前与构建后全目录 grep 两台测试打印机的真实 LAN 访问码字面量与两个陈旧提交前缀（`35909bc7`/`4af8d8f6`）均为 0 处（本 README 仅在记录 grep 目标时出现该前缀字面量），`BMB_DEFAULT_IP_STR`/`BMB_DEFAULT_CODE_STR` 保持为空，云凭据仅存设备 NVS，仓库与发布包不含任何账号口令。
- 便携原生回归 6 组全部通过（report / command / rx / lang / cloud / transport_policy；report 39 组 1,380 项检查、command 23/23 组 1,141 项、lang 445 项、cloud 38 项、transport_policy 10 个生命周期用例；`evidence/native-tests-cloud`）。另在构建产物上运行 GSP host UI 启动回归：29 用例 / 37,027 项检查全部通过，覆盖真实 `bmb_ui.c` 与 237 对象场景（含 `cloud_page`，`evidence/ui-startup-cloud`）。
- 完整 low-noise build 成功，runner 计数 3 warnings：IDF 将应用与较小的 `vibe_mode`/test 分区比较产生的尺寸提示（应用实际写入容量充足的 `main_app`，官方产品校验通过）、IDF 对 `esp_iris` 组件扩展的"未受信来源"提示，以及新增 `bmb_cloud.c:146` 的 `-Wunused-but-set-variable`（变量 `status` 赋值后未使用，纯提示级，不影响构建；随权威源码修复，发布管线不改动源码）。其他提示为上游固有且不计入 runner 计数：IDF `esp_wifi`/`wpa_supplicant` 私有 include 检查、上游 `gsp_bundle.cmake` 的 CMP0175 dev 提示（见 `idf-low-noise-build` 记录）。

**验证范围：本地构建与官方校验通过；尚未在 Vibe Mode 0.2 设备上实测，没有执行社区上传，也未连接 Bambu 云账号（配对流程由 host 回放与原生单测覆盖）。** 旧 0.1 设备迁移到 0.2 基础固件属于单独操作，本应用包不负责升级基础固件；安装本包要求设备已在 0.2.0 及以上 Vibe Mode。

## 证据

本目录保留迁移输入（`migrated-inputs/`）、源码快照、依赖 lock、有效 sdkconfig、bin/ELF/map（见 `idf-low-noise-build/` 与 `evidence/`）、构建日志、官方 inspect/校验结果与复现脚本（`release_*.py`、`reproduction.json`、`bambu-v02-build-source.zip`）。主要结果见 `evidence/validation.json`、`evidence/new-bundle-inspect.json`；本次刷新的构建记录见 `idf-low-noise-build/20261207-072110-build-12548/`，原生回归见 `evidence/native-tests-cloud/`，UI 启动回归见 `evidence/ui-startup-cloud/`，陈旧前缀/访问码 grep 见 `evidence/forbidden-hash-grep-prebuild.txt` 与 `evidence/forbidden-hash-grep-postbuild.txt`。

## 2026-12-03 i18n 刷新内容（历史）

- 多语言模块 `main/bmb_lang.c/h` 与生成的 `main/bmb_lang_strings.h`（当时 84 组）；当前语言为 UI 任务进程级状态，默认 zh，经设置页持久化到 NVS `bambu` 命名空间 `lang` 键。
- 首启语言选择页：`gen_ui.py` 新增 `lang_page`（当时场景 219 个对象）；`bmb_config.c` 增加 host 回放钩子 `BMB_SIM_LANG`；pc 集成测试新增 `language_first_boot` 场景。
