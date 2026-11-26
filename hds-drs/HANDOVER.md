# hds-drs(HDS-plugin-DRS)交接说明

> 目的:把 SofronioDRS 的“双界面、双功能”做成 `decentespresso/openscale` 的插件。
> 本文件是交接规格,不直接是 openscale 可加载的插件包。
> 实际插件目录应为 openscale 仓库里的 `plugins/hds-drs/`(plugin ID 必须是小写 kebab-case)。
> 本地交接文件夹为 `hds-drs/`;项目名仍可称 HDS-plugin-DRS。

---

## 0. 先读结论

1. **可行,但必须是 firmware-changing patch plugin。**
   - openscale 没有运行时动态固件插件。
   - asset-only 插件只能加 LittleFS 网页,不能改 OLED、按钮、BLE、称重/萃取逻辑,无法实现 DRS 的“双界面/双功能”。
   - 只有 `plugins/<id>/patches/*.patch` 形式的编译期补丁能覆盖固件行为。
2. **官方 hosted custom build 只接受 repository-owned plugin ID。**
   - 不要在任意目录放一个插件文件夹就让服务识别;要 fork openscale,在 `plugins/hds-drs/` 下开发,或在本地用 `tools/build_custom_firmware.py` 验证。
   - 如果只是个人使用,可以做本地 patch 包;如果要进官方 catalog,需要按 openscale 的 plugin PR 流程提交。
3. **不要整体搬运 DRS 的 `webui.h` / `AsyncWebServer` / WiFi / EEPROM。**
   - 复用 openscale 已有的 `webserver`、`websocket`、LittleFS、NVS storage、OTA、ADC recovery、power 管理。
   - DRS 的 Web UI 只能作为交互参考,需要改写成使用 openscale WebSocket/API 的 web app。
   - 不要把 DRS 的 EEPROM 地址布局带进 openscale;openscale 使用 NVS `storage.h`。
4. **先把“双界面/双功能”定义锁定。** 本文按以下定义撰写:
   - 双界面 = OLED 界面 + Web 界面。
   - 双功能 = 纯称重 + 萃取(手冲 / 意式)。
   - 如果实际含义是“两套网页界面”或“两个 OLED 页面”,先修改本节再执行。

---

## 1. 基线与环境

### DRS 源码(移植参考)

- 路径:`/Users/sofronio/Documents/GitHub/SofronioDRS`
- Git:`main`(本次交接提交的父提交为 `b805440`),固件 6.2.0。
- **本次交接提交已包含以下改动**(不要把工作区 reset 回 `b805440`):
  - `include/scale_drift.h`(新文件,openscale 漂移状态机移植)
  - `include/parameter.h`(`ScaleDriftState`、稳定窗口常量)
  - `include/menu.h`(漂移档位 setter/reset)
  - `include/power.h`(USB/充电 1 秒检测,电量图标 30 秒刷新)
  - `src/SofronioDRS.cpp`(纯称重/手冲/意式漂移补偿、稳定输出版本)
  - `README.md`、`README_zh.md`、`CHANGELOG.md`、`docs/behavior-notes.md`
  - `docs/ROADMAP.md`(代码审查路线图)
- 这些改动已经通过 `pio run -e esp32s3_v8_1`,但**尚未烧录/硬件验证**。

### openscale 上游

- 本地 clone:`/Users/sofronio/Documents/GitHub/openscale`
- 已 `fetch`,最新 `origin/main` @ `45597e2`,tag `v3.1.17`。
- 本地 clone 有未提交的 `include/menu.h` 和未跟踪的 `docs/9.0.7/`;**不要动**。
- 建议用干净的 worktree 开发:

```bash
git -C ~/Documents/GitHub/openscale fetch origin --tags
git -C ~/Documents/GitHub/openscale worktree add ../openscale-hds-drs \
  -b catalog/hds-drs origin/main
```

v3.1.17 的补丁单独做:

```bash
git -C ~/Documents/GitHub/openscale worktree add ../openscale-hds-drs-v3.1.17 \
  -b catalog/hds-drs-v3.1.17 v3.1.17
```

### 必须先读的 openscale 文档

- `docs/plugin-development.md`
- `docs/AI_PLUGIN_NOTES.md`
- `docs/AI_REPO_MAP.md`
- `docs/AI_FIRMWARE_NOTES.md`(尤其 drift / ADC / tare 部分)
- `plugins/pressensor/`(patch 插件参考)
- `plugins/default-web-apps/`(assets/web app 参考)
- `plugins/grind-by-weight/`(内置 feature gate 参考,不要复制 WiFi 依赖)

---

## 2. 范围

### 第一阶段(建议)

- 在 openscale 固件中加入 **萃取模式**:
  - `pureScale`(保留 openscale 现有行为)
  - `pourOverScale`(手冲)
  - `espressoScale`(意式)
- 复用 openscale 最新 `include/scale_drift.h`:
  - 纯称重继续使用上游漂移补偿。
  - 萃取模式在原始重量进入移动平均前调用 `updateDriftCompensation(raw)` 并减去 `f_driftCompensation`。
  - 进入萃取、去皮、快速清零、修改 Drift 档位时调用 `resetDriftCompensation()`。
  - **不要再复制一份 DRS 的旧漂移算法。**
- OLED:
  - 称重/萃取状态、计时、流速、粉水比、粉量、当前重量。
  - 复用 openscale 的 `menu.h`/`display.h` 风格;所有新增代码放在 `HDS_ENABLE_HDS_DRS` 门控内。
- 按钮:
  - 左/右键在纯称重与萃取之间的切换、计时、去皮、旋转等,需与 openscale 现有按钮规则对齐。
- Web:
  - 先做一个 DRS web app(见第 4 节),不要复制 DRS 的 web server。

### 第二阶段(可选)

- DRS 自定义 BLE 命令(`0x30` 校准、`0x31` 容器、`0x32` 充电查询)。
  - 先检查与 openscale 标准 Decent 协议、现有 vendor 命令是否冲突。
  - 冲突时不要硬加;先保留标准协议,把 DRS 自定义命令单独设计成插件专属 command space。
- DRS 的更多菜单/动画/Logo 插件等,按需迁移。

### 明确不做

- 不把 DRS 的 `AsyncWebServer`/WiFi AP 代码搬进 openscale。
- 不启用第二套 Web server(80 端口冲突)。
- 不用 DRS 的 EEPROM 地址(0/4/…)替代 openscale NVS。
- 不在正常 `esp32s3` 构建里激活插件代码;必须由 gate 关闭。
- 不声称未做的硬件验证。

---

## 3. 插件包布局

实际目录(openscale 仓库内):

```text
plugins/hds-drs/
├── plugin.json
├── README.md
├── assets/
│   ├── index.html          # 根 index 会被映射为 /apps/hds-drs/index.html
│   ├── app.js
│   ├── style.css
│   └── ...
├── patches/
│   ├── main.patch
│   └── v3.1.17.patch
└── tests/
    └── test_hds_drs_*.py
```

说明:

- `assets/index.html` 存在时,openscale 的 custom builder 会把整个 assets 映射到 `/apps/hds-drs/`,并自动在 manifest 中登记 webapp 入口。**不要**试图覆盖根 `/index.html`。
- 不要创建 `webapp/` 目录;openscale 明确只支持 `assets/`。
- 每个受支持的固件 ref 必须有独立 patch;不要假设 `main.patch` 能 fuzzy 应用到 `v3.1.17`。
- patch 必须通过 `git apply --check --whitespace=error`。

### `plugin.json` 草案

实际 budget 必须填**测量值**,不能猜。

```json
{
  "schema": 2,
  "id": "hds-drs",
  "name": "HDS DRS",
  "description": "DRS-style dual weighing/extraction interface for HDS.",
  "version": "0.1.0",
  "firmware_refs": ["main", "v3.1.17"],
  "requires": ["webserver", "websocket", "littlefs"],
  "depends_on": [],
  "recommends": {"features": [], "plugins": []},
  "conflicts": ["pressensor", "grind-by-weight"],
  "conflicts_features": [],
  "patches": {
    "main": "patches/main.patch",
    "v3.1.17": "patches/v3.1.17.patch"
  },
  "budget": {
    "firmware_flash_bytes": 0,
    "static_ram_bytes": 0,
    "littlefs_bytes": 0
  }
}
```

注意:

- `id` 必须匹配 `^[a-z0-9]+(?:-[a-z0-9]+)*$`;`HDS-plugin-DRS` 不合法。
- `requires` 只在确实使用 WebServer/WebSocket/LittleFS 时声明。若第一阶段只做 OLED,可以先不依赖这些。
- `conflicts` 是暂定值:Pressensor/Grind 都改菜单/显示/按钮,实际是否冲突要以 openscale PR 检查为准;若验证过兼容,用 `conflicts_by_ref` 放宽。
- `patch` 文件名不是兼容声明;必须在 `patches` 映射里逐 ref 声明。

### 编译门控

patch 内所有 include、全局变量、菜单、显示、按钮、setup、loop、storage、power 改动必须被同一个 gate 包住:

```c
#ifndef HDS_ENABLE_HDS_DRS
#if HDS_CUSTOM_BUILD
#define HDS_ENABLE_HDS_DRS 1
#else
#define HDS_ENABLE_HDS_DRS 0
#endif
#endif
```

并增加直接验证环境(名字必须是 `esp32s3-hds-drs`):

```ini
[env:esp32s3-hds-drs]
extends = env:esp32s3
build_flags =
  ${env:esp32s3.build_flags}
  -DHDS_ENABLE_HDS_DRS=1
```

三种状态要成立:

- `esp32s3` 无插件 patch:正常固件,不含 DRS 代码。
- `esp32s3-hds-drs` 应用 patch 后:插件代码开启。
- `esp32s3-custom` 应用 patch 后:`HDS_CUSTOM_BUILD` 自动激活,DTS 与已有 feature 组合。

---

## 4. 架构与移植策略

### 4.1 复用 openscale,而不是 fork 一套固件

openscale 最新已经有:

- `include/scale_drift.h`(DRS 当前漂移算法的上游版本)
- `applyStableOutput` 的 settle/漂移修正输入修复
- NVS storage (`include/storage.h`)
- Web server / WebSocket / LittleFS web apps
- OTA、ADC recovery、power/sleep、charging icon、菜单按钮指示

DRS 只提供“萃取状态机 + 双界面交互”的增量。不要把 DRS 整套 main loop/菜单/存储复制过来。

### 4.2 萃取状态机

从 DRS 参考:

- `src/SofronioDRS.cpp:1651` `pourOverScale()`
- `src/SofronioDRS.cpp:1808` `espressoScale()`
- `src/SofronioDRS.cpp` `initExtration()`
- `include/parameter.h` 中 `b_extraction`、`b_mode`、计时/流速/粉水比状态

适配到 openscale 时:

- 保留 openscale `pureScale()` 不动,新增 `pourOverScale()`/`espressoScale()`。
- 采样链路:
  ```cpp
  float raw = scale.getData();
  updateDriftCompensation(raw);
  circularBuffer[bufferIndex] = raw - f_driftCompensation;
  ```
- 萃取模式不要套 `applyStableOutput()` 的 0.1g 死区和 tracking,否则小流速会被吞掉。
- 进入萃取、萃取去皮、快速清零时重置 drift/tracking/stable output。
- 漂移设置改变时用 `setMaxDriftCompensation()`(上游实现会重置 drift/tracking/stable)。
- 极慢注液可能被当成漂移;保留“可关闭 Drift”的提示。

### 4.3 OLED / 菜单

- 复用 openscale `include/display.h`、`include/menu.h`、`include/parameter.h` 的字体/布局约定。
- DRS 的 `drawExtrationScale()`、`drawPureScale()` 可作为视觉参考,但不要直接复制 DRS 的 `u8g2` 初始化和 menu 框架。
- 新增菜单项放在 `HDS_ENABLE_HDS_DRS` 门控内;避免改 openScale 核心菜单结构导致 patch 冲突。
- 按钮逻辑遵循 openscale 现有 `AceButton` 规则;DRS 的长按/双击规则需要逐项对照。

### 4.4 Web 界面

- 新建 `assets/index.html` + `app.js` + `style.css`;构建后位于 `/apps/hds-drs/index.html`。
- 通过 openscale 现有 WebSocket 接收重量/计时/状态,并调用 openscale 已有命令接口;先读 `plugins/default-web-apps/assets/shared/` 和 `include/websocket.h`。
- 不要移植 DRS `webui.h` 的 AsyncWebServer/WiFi/AP 逻辑,也不要新开端口。
- 如果 openscale WebSocket 没有萃取所需字段/命令,再在 gate 内添加**最小**字段/命令,并补协议文档与测试。
- DRS 的 Web UI 页面很大(HTML/JS/CSS);建议先做“纯称重 + 手冲/意式 + 计时/流速/粉水比”的核心视图,不要一次搬完 Logo/插件系统。

### 4.5 BLE / 存储 / 电源

- BLE:先保留 openscale 标准协议;DRS 自定义 `0x30/0x31/0x32` 第二阶段再评估。
- 存储:用 `storage.h` 的 NVS key;不要复用 DRS EEPROM 地址;如需要迁移,单独做一次性导入,不改变 openscale 默认行为。
- 电源/OTA/ADC recovery:直接复用 openscale,不要复制 DRS 的 power.h/OTA 实现。
- 电池:openscale 已有最新充电图标逻辑,不要移植 DRS 的 1s/30s 电池代码;除非 openscale 不满足需求,再单独评估。

---

## 5. 实施步骤

### Step 0:干净工作区

```bash
git -C ~/Documents/GitHub/openscale fetch origin --tags
git -C ~/Documents/GitHub/openscale worktree add ../openscale-hds-drs \
  -b catalog/hds-drs origin/main
cd ../openscale-hds-drs
```

不要动 `/Users/sofronio/Documents/GitHub/openscale` 里已有的未提交改动。

### Step 1:插件骨架

```bash
mkdir -p plugins/hds-drs/{patches,assets,tests}
```

写 `plugin.json`(第 3 节草案),先填 `budget` 为 0 占位,待测量后替换。

### Step 2:加 feature gate 和验证环境

- 在 patch 中增加 `HDS_ENABLE_HDS_DRS` 默认值(第 3 节)。
- 在 `platformio.ini` 加 `esp32s3-hds-drs`,但只在 patch 内。
- 先只放一个空的 gate 和编译可过的空集成,验证 `esp32s3` / `esp32s3-hds-drs` / `esp32s3-custom` 三种构建。

### Step 3:萃取状态机

- 新增 `pourOverScale()` / `espressoScale()`(可放在新头文件 `include/hds_drs_extraction.h` 或 main 的 gate 块,按 openscale 代码风格)。
- 复用上游 drift;实现 DRS 的:
  - 手冲:清零后监测注水自动开始计时;稳态移杯(>50g)自动停止。
  - 意式:放杯自动清零并开始计时;停止落液且读数稳定后自动停止。
  - 计时、流速、粉水比、粉量显示。
- 每次状态切换/去皮/进入萃取重置 drift 状态。

### Step 4:OLED/菜单/按钮

- 在 gate 内增加萃取显示/菜单入口/按钮行为。
- 不要在未开启 gate 时改变纯称重行为。
- 与 pressensor/grind 的菜单/显示冲突需要在 manifest 中声明或验证兼容。

### Step 5:Web app

- `assets/index.html` 作为 webapp 入口,构建后 `/apps/hds-drs/`。
- 用 openscale WebSocket 实时数据;先实现核心视图,再加历史/导出/插件等。
- 不要在 web app 里自己起热点或做 OTA;复用 openscale。

### Step 6:生成 patch

在干净的 `main` worktree 完成实现后:

```bash
git diff --binary -- . ':(exclude)plugins/hds-drs/patches' \
  > /tmp/hds-drs-main.raw.patch
# 手工把 patch 拆到 plugins/hds-drs/patches/main.patch
# 或先在临时 commit 中整理,再生成只包含固件改动的 patch
```

要求:

- patch 只包含 `plugins/hds-drs/` 之外的固件改动 + 必要的 `platformio.ini` 验证环境。
- patch 不包含 `plugins/hds-drs/assets/`(assets 由 manifest 映射)。
- 不要在 patch 中写入绝对路径、生成文件、二进制。
- 对 v3.1.17 重复:新建 v3.1.17 worktree,应用/适配实现,生成 `patches/v3.1.17.patch`。
- 每个 patch 执行:
  ```bash
  git apply --check --whitespace=error plugins/hds-drs/patches/main.patch
  git apply --check --whitespace=error plugins/hds-drs/patches/v3.1.17.patch
  ```

### Step 7:manifest / catalog / 测试

补齐 `plugin.json`:

- `firmware_refs` 至少 `main`、`v3.1.17`。
- `requires` 只声明实际使用的 feature。
- `conflicts` / `conflicts_by_ref` 按实际验证结果。
- `budget` 填**测量值**。
- 重新生成 catalog(按 openscale 工具说明)。

---

## 6. 验证清单

### 构建/静态

```bash
# 正常固件不受影响
pio run -e esp32s3

# 插件独立验证环境
pio run -e esp32s3-hds-drs

# patch 可应用
git apply --check --whitespace=error plugins/hds-drs/patches/main.patch
git apply --check --whitespace=error plugins/hds-drs/patches/v3.1.17.patch

# openscale 仓库测试
python tools/test_plugin_catalog.py
python tools/test_plugin_ci_contract.py
python tools/test_custom_build_execution.py
python tools/test_ai_docs_contract.py

# 隔离插件环境验证(选择文件按仓库要求生成)
python tools/build_custom_firmware.py --config <selection.json> \
  --verify-plugin-environment esp32s3-hds-drs

# 完整 custom build
python tools/build_custom_firmware.py --config <selection.json> \
  --output .pio.nosync/custom-output
```

### 资源

- 测量正常 `esp32s3` vs `esp32s3-hds-drs` 的 flash/RAM 增量。
- 把测量值写进 `plugin.json` budget,保留合理余量;不要猜。
- 检查 LittleFS 资产大小(Web app)并填 `littlefs_bytes`。

### 硬件(能接称时)

- [ ] OLED:纯称重、手冲、意式界面正常,不花屏。
- [ ] 按钮:模式切换、去皮、计时、旋转不误触。
- [ ] 手冲:清零后注水自动开始,稳态移杯自动停止。
- [ ] 意式:放杯自动清零/开始,停止落液后自动停止。
- [ ] 漂移:慢漂移可补偿;快速加液不被吞;极慢注液可关闭 Drift。
- [ ] Web app:`/apps/hds-drs/` 实时重量/计时/模式切换。
- [ ] BLE(若做):标准协议不受影响;自定义命令可回退。
- [ ] 电池/充电:openscale 现有行为不被破坏。
- [ ] 与 pressensor/grind by weight 同时选择时是否冲突(如声明冲突则不测组合)。

不能做的验证要明确写“未验证”,不要用编译通过代替硬件结论。

---

## 7. 主要风险

1. **patch 维护成本高**
   - 每个 openscale 版本都要独立 patch;上游菜单/显示/存储改动会导致 patch 失效。
   - 没有 fuzzy merge;必须满足 `git apply --check`。

2. **大 patch 与插件预算**
   - DRS 的萃取/OLED/Web 增量可能超过现有插件预算;需要测量并按实际调整。
   - 如果 patch 太大,考虑拆成:
     - `hds-drs-core`(萃取状态机)
     - `hds-drs-web`(web app assets)
     - 可选 `hds-drs-ble`(自定义命令)
   - 但插件依赖/patch 顺序会增加复杂度。

3. **官方 catalog 限制**
   - 只有 openscale 仓库内的 plugin ID 能被 hosted custom build 接受。
   - 独立的 `hds-drs/` 资料文件夹不能直接成为官方可选项;必须进 fork/PR 或仅本地构建。

4. **UI/交互冲突**
   - openscale 的菜单/按钮/显示与 DRS 的设计不同;不要把 DRS 的菜单框架整套复制,否则与 pressensor/grind 冲突。
   - “双界面”要与 openscale 默认 web apps 的体验协调;不要覆盖根 dashboard。

5. **存储/协议**
   - 不要复用 DRS EEPROM 布局;openscale 已用 NVS。
   - DRS 自定义 BLE 命令可能与标准协议或未来上游命令冲突,先做兼容性分析。

6. **漂移算法的物理限制**
   - openscale 最新算法仍无法区分极慢真实加载与热漂移;慢注液要允许关闭 Drift。
   - 需要硬件验证热杯、慢注、冲击等场景。

7. **许可证**
   - DRS 和 openscale 都是 GPLv3;移植/合并时保留版权与许可声明,确认第三方代码来源。

---

## 8. 需要先确认的问题

执行前请先回答/锁定:

1. **目标形态**
   - A. 个人/本地固件(不上官方 catalog)
   - B. 进入 openscale 官方 custom build catalog(推荐按 patch plugin PR 做)
   - C. 只做 Web app(asset-only,接受没有 OLED/BLE/萃取固件)

2. **“双界面”是什么意思?**
   - OLED + Web?
   - 两个 web app(如 DRS 主界面 + 数据/图表)?
   - 两个 OLED 页面?
   本文按“OLED + `/apps/hds-drs/` web app”执行。

3. **“双功能”范围**
   - 纯称重 + 手冲 + 意式?
   - 是否包含 DRS 的容器/粉量/流速/粉水比/自动停止的全部行为?

4. **是否要 DRS 自定义 BLE 命令**
   - 0x30 校准、0x31 容器、0x32 充电查询?
   - 先做标准 BLE,还是第一阶段一起做?

5. **支持哪些 firmware refs**
   - 建议先 `main` + `v3.1.17`;是否还要 `v3.1.16`?

6. **Web app 实现方式**
   - 重写 DRS 页面并接 openscale WebSocket?
   - 还是先做精简版核心视图?
   建议先精简版,再迭代。

7. **插件拆分**
   - 一个 `hds-drs` 大插件,还是 core/web/ble 三个依赖插件?
   建议先一个 core+web;BLE 后续拆出。

---

## 9. 参考位置

### DRS

- `src/SofronioDRS.cpp`
  - `pourOverScale()`:手冲萃取/自动停止
  - `espressoScale()`:意式萃取/自动停止
  - `pureScale()`:纯称重 + drift/stable output
  - `initExtration()`:进入萃取的重置入口
- `include/scale_drift.h`:DRS 当前移植的 openscale 漂移状态机
- `include/parameter.h`:萃取/计时/漂移/稳定输出状态
- `include/menu.h`:漂移档位、菜单动作
- `webui.h` / `webui_page.h`:DRS Web UI 参考(不要整段移植)
- `docs/behavior-notes.md`:手冲/意式/漂移行为
- `docs/ROADMAP.md`:已知问题与优先级

### openscale 最新

- `include/scale_drift.h`:上游漂移状态机(优先复用)
- `src/hds.ino` `pureScale()`:上游称重/漂移/稳定输出集成
- `docs/AI_FIRMWARE_NOTES.md`:drift/tare/ADC 行为说明
- `docs/plugin-development.md`:插件开发完整指南
- `docs/AI_PLUGIN_NOTES.md`:patch plugin 约束、gate、测试
- `plugins/pressensor/`:patch 插件参考
- `plugins/default-web-apps/`:web app/assets 参考
- `tools/configure_custom_build.py`:plugin.json/asset/patch 规则
- `tools/build_custom_firmware.py`:custom build 验证
- `tools/test_plugin_*`:catalog/CI contract 测试

---

## 10. 交接完成的标准

最小可交付:

- [ ] `plugins/hds-drs/plugin.json` 可被 catalog 工具解析。
- [ ] `main.patch` / `v3.1.17.patch` 可通过 `git apply --check`。
- [ ] `esp32s3` 正常构建不受影响。
- [ ] `esp32s3-hds-drs` 构建通过。
- [ ] 自定义组合构建通过。
- [ ] 资源预算为实测值。
- [ ] 至少完成 OLED/手冲/意式/Web 核心路径的硬件或明确“未验证”声明。
- [ ] 文档写清支持的 refs、已知限制、与 pressensor/grind 的冲突。
