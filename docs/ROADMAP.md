# SofronioDRS 代码改进路线图

> **审查基线**: `main` @ `b805440`(2026-11-11),固件 6.2.0  
> **性质**: 基于源码的静态审查,未在硬件上逐项复现;行号会随代码变化,修复时以函数/符号为准。  
> **目标**: 先修稳定性与安全问题,再修功能正确性,最后做架构与工程化。  
> **约束**: 不移动校准值(EEPROM 地址 0)和容器重量(地址 4);新设置只追加并递增 `SETTINGS_VERSION`。

## 优先级

| 级别 | 含义 | 处理原则 |
| --- | --- | --- |
| **P0** | 可能崩溃、越界、未授权控制或数据损坏 | 尽快修,优先做回归测试 |
| **P1** | 功能错误、并发问题、边界条件 | 与 P0 同批或紧随其后 |
| **P2** | 架构、可测试性、构建可复现性 | 持续重构,避免阻断功能开发 |

状态标记:`[ ]` 未开始 · `[~]` 进行中 · `[x]` 完成

## 建议里程碑

| 里程碑 | 包含项 | 完成标准 |
| --- | --- | --- |
| **M1 稳定与安全** | R0-1 ~ R0-4、R1-1、R1-2 | BLE 畸形帧不崩溃/不误动作;EEPROM 不再保存 String;Web/OTA 需要认证;默认构建参数正确 |
| **M2 功能与并发** | R1-3 ~ R1-9 | 流速/粉水比正确;ADC 不永久阻塞;上传与跨任务状态安全 |
| **M3 架构与工程化** | R2-1 ~ R2-5 | 主要逻辑可主机测试;CI 固定依赖并做静态检查;版本/日期自动生成 |

---

## P0:稳定与安全

### R0-1 BLE 命令解析加固 `[ ]`

**位置**

- `src/SofronioDRS.cpp:362-398` — `onWrite()` 入口与 `0x0A/0x0B/0x0F` 分支
- `src/SofronioDRS.cpp:487-529` — `0x1F/0x30/0x31/0x32` 分支
- `src/SofronioDRS.cpp:2784-2810` — `sendBleChargingStatus()`

**现状**

- 没有先检查 `len` 就访问 `data[0]`/`data[1]`;`0x0A`、`0x0B` 分支直接读取 `data[2]`。0~2 字节的 BLE 写入即可越界读取。
- `0x0F` 去皮在校验和无效时只打印日志,仍然执行 `scale.tareNoDelay()`。
- `0x0A` 关机、`0x0B` 计时器、`0x1A` 校准、`0x1C`/`0x1D`/`0x1E`/`0x1F` 等命令没有校验 XOR。
- `0x0A` 在 BLE 回调里直接调用 `shut_down_now_nobeep()`;`0x32` 在回调里做 `analogRead()` 并直接 notify。

**修复方向**

1. 入口统一 `if (len < 2) return;`,为每个 opcode 建立最小长度检查;所有多字节命令先验证校验和。
2. 校验和无效时**不得改变状态**,只记录日志并返回;`0x0F` 尤其要修。
3. 关机、去皮、查询电压等动作改为 pending flag/队列,由主循环执行;不要在 BLE 任务里直接操作电源、ADC 或显示。
4. 增加畸形帧回归用例:0/1/2 字节、截断命令、错误 XOR、超长帧。

**验收**

- 上述畸形帧不会崩溃,也不会触发去皮/关机/计时变化。
- 硬件上用 BLE 客户端发送错误 XOR 的 `03 0F ...`,确认不动作。

**工作量**: M

---

### R0-2 EEPROM 不再保存 Arduino `String` `[ ]`

**位置**

- `include/parameter.h:56`、`:302-303`
- `src/SofronioDRS.cpp:1305-1306`、`:2840`
- `docs/AI_STORAGE_NOTES.md`(EEPROM 布局说明)

**现状**

- `String str_welcome` 被 `EEPROM.get()`/`EEPROM.put()` 原样读写。Arduino EEPROM 的模板实现是 `memcpy`,存进去的是 `String` 对象的堆指针、长度和容量,而不是字符串内容。
- 下次开机执行 `EEPROM.get(i_addr_welcome, str_welcome); str_welcome.trim();` 时,可能解引用已释放的堆指针,导致启动崩溃或随机异常。
- `i_addr_*` 后续地址依赖 `sizeof(String)`,与编译器/ABI 绑定。

**修复方向**

1. 改用固定大小的 `char welcome[N]`(例如 32/64 字节),或用 `Preferences` 单独存欢迎语。
2. 做带版本的 EEPROM/NVS 迁移;保留校准值 0 和容器 4 的地址不变;新增字段追加到末尾并递增 `SETTINGS_VERSION`。
3. 对读取值做长度/内容校验,拒绝越界和未初始化数据。

**验收**

- 通过串口 `welcome ...` 写入后连续重启 100 次,无崩溃、显示/日志正常。
- 从旧固件升级后校准值、容器重量、语言等设置不丢失。

**工作量**: M

---

### R0-3 Web UI / OTA 认证 `[ ]`

**位置**

- `include/webui.h:297-452` — 所有 `/api/*` 路由
- `include/webui.h:472-477` — `webuiRaiseAP()`
- `include/wifi_ota.h:11-12`、`:84` — OTA 热点与 `ElegantOTA.begin()`

**现状**

- Web UI 的所有控制接口没有 token/HTTP 认证;热点密码固定为 `12345678`。
- 加入家庭 WiFi 后,Web 服务暴露在 STA 网络,任何 LAN 设备都能去皮、关机、校准、修改 WiFi 配置、上传插件。
- OTA 热点密码同样固定,ElegantOTA 没有认证,近距离任何人都能刷任意固件。

**修复方向**

1. Web UI 增加会话 token 或 HTTP Basic;token 只通过屏幕/串口显示,写操作统一校验。
2. OTA 使用 ElegantOTA 自带的认证参数,或使用每台设备随机生成、屏幕上显示的一次性密码。
3. 上传插件/Logo、修改 WiFi、关机等高风险接口额外确认或限制为 AP 本地访问。
4. 更新 README,说明默认安全边界。

**验收**

- 未认证请求返回 401/403,不能改变秤的状态。
- OTA 未认证无法上传;认证后升级成功。
- 换用随机密码后,旧密码无法连接。

**工作量**: M/L

---

### R0-4 `rtrim()` 空字符串越界 `[ ]`

**位置**

- `include/display.h:243-248` — `rtrim()`
- `include/display.h:251-253` — `trim()`

**现状**

- `char* back = s + strlen(s); while (isspace(*--back)) ;` 在字符串为空时会把指针指到缓冲区之前;全空格字符串也会越界。
- `c_weight`、`c_brew_ratio` 在首次更新前是空缓冲区,启动阶段可能触发未定义行为。
- `isspace` 应传入 `unsigned char`,否则非 ASCII 字节是未定义行为。

**修复方向**

- 增加 `if (!s || !*s) return s;`;从末尾向前扫描时限制 `back > s`;使用 `isspace((unsigned char)*back)`。
- 为 `""`、`"   "`、普通数值、UTF-8 字符串增加主机测试。

**验收**

- 在第一次称重前反复绘制界面不崩溃/不出现异常。
- 主机测试覆盖空字符串和全空格。

**工作量**: S

---

## P1:功能与并发

### R1-1 派生 PlatformIO 环境保留全局 `build_flags` `[ ]`

**位置**

- `platformio.ini:68-75` — `esp32s3_v8_1`
- `platformio.ini:78-91` — `esp32s3_v8_0` / `v7_5` / `v7_2`

**现状**

- 派生环境重新定义了 `build_flags`,没有包含 `${env.build_flags}`;默认 v8.1 构建因此丢失 `-DCONFIG_ASYNC_TCP_RUNNING_CORE=1`。
- `esp32` 环境已经正确包含 `${env.build_flags}`。

**修复方向**

- 每个派生环境改为 `build_flags = ${env.build_flags} ...`。
- 用 `pio run -e esp32s3_v8_1 -v` 或编译命令检查 `CONFIG_ASYNC_TCP_RUNNING_CORE=1` 确实存在。

**验收**

- v8.1/v8.0/v7.5/v7.2 的编译命令都包含全局 build flags。

**工作量**: S

---

### R1-2 `Join WiFi` 时 AP/STA 网段冲突 `[ ]`

**位置**

- `include/webui.h:474`
- `include/wifi_ota.h:70`
- README / README_zh 中的热点地址说明

**现状**

- AP 固定为 `192.168.1.1/24`;配网使用 `WIFI_AP_STA`,而大多数家用路由器也使用 `192.168.1.0/24`,会产生重复网段和路由冲突。

**修复方向**

- 改为 `192.168.4.1/24` 或 `192.168.71.1/24`;同步更新 OTA 热点、UI、README。
- 验收时在 192.168.1.0/24 的家庭网络下执行一次完整配网。

**验收**

- AP+STA 模式下手机可打开配网页,STA 连接成功后能通过 `drs.local`/新 IP 访问。
- 家庭网络为 192.168.1.0/24 时不出现断网/无法访问。

**工作量**: S

---

### R1-3 流速按实际时间归一化 `[ ]`

**位置**

- `src/SofronioDRS.cpp:1733-1739` — 手冲
- `src/SofronioDRS.cpp:1838-1844` — 意式

**现状**

- 当前用“两次采样重量差”直接作为 g/s,假设间隔正好 1000 ms;WiFi 扫描、OTA、显示阻塞会让流速失真。
- 去皮/切换模式后没有重置 `f_flow_rate_last_weight`,首帧可能出现尖峰。

**修复方向**

- 用 `(now - t_flow_rate)` 计算实际秒数:`g/s = deltaWeight * 1000.0f / elapsedMs`。
- 在去皮、进入/退出萃取、切换模式时重置基准重量和时间戳。
- 对异常大的单帧变化做限幅,避免显示跳变。

**验收**

- 用已知流速(如 2 g/s)的注水测试,显示值稳定在合理范围。
- 去皮后第一帧不出现异常大的流速。

**工作量**: S

---

### R1-4 粉水比先判零再除法 `[ ]`

**位置**

- `src/SofronioDRS.cpp:1764-1768` — 手冲
- `src/SofronioDRS.cpp:1957-1961` — 意式

**现状**

- 先执行 `f_displayedValue / f_weight_dose`,再判断 `f_weight_dose < 0.1`;粉量为 0 时会产生 inf/NaN,虽然后面覆盖为 0,但语义不安全。
- 极端比例可能超出显示缓冲区预期。

**修复方向**

- 先判断 `f_weight_dose >= 0.1` 再除法;对结果做上下限保护。
- 统一用 `isfinite()` 检查。

**验收**

- 粉量为 0、极小、读数异常时界面不显示 `inf`/`nan`,不溢出。

**工作量**: S

---

### R1-5 ADS1232 阻塞与超时 `[ ]`

**位置**

- `src/ADS1232_ADC.cpp:483-493` — `refreshDataSet()`
- `src/ADS1232_ADC.cpp:106`、`:148` — `startMultiple()` 的 `static timeout`
- 调用点:`src/SofronioDRS.cpp:2599`、`:2700`

**现状**

- `refreshDataSet()` 的 `while (s > 0)` 没有超时;ADC 未接/异常时可能永久卡住,校准流程会挂死。
- `startMultiple()` 使用函数内 `static unsigned long timeout = millis() + ...`,只初始化一次,后续调用可能立即超时。当前项目主要使用 `start()`,但驱动层仍应修。

**修复方向**

- 为 `refreshDataSet()` 增加 deadline 和失败返回;校准失败时显示明确错误并退出。
- 移除 `static timeout`,每次调用重新计算;使用 `millis() - start >= timeoutMs` 的无符号差值写法。

**验收**

- 拔掉/模拟 ADC 无响应时,校准在有限时间内失败返回,设备不重启/不卡死。

**工作量**: S/M

---

### R1-6 上传 staging 并发与上限 `[ ]`

**位置**

- `include/webui.h:60-68` — `g_logoBuf`、`g_pluginBody` 等全局状态
- `include/webui.h:218-267` — Logo/插件上传回调

**现状**

- Logo 和插件上传使用全局变量,两个客户端同时上传会互相污染。
- Logo 只检查 `index + len` 不超过 1024,没有强制 `total == 1024`;插件限制单文件 64 KB,但没有数量/总容量配额。
- 文件写操作发生在 AsyncWebServer 任务,和主循环/其他请求没有协调。

**修复方向**

- 用 `request->_tempObject` 或在请求对象上保存每请求状态;或显式拒绝并发上传。
- 校验 Logo 总长度必须正好 1024;插件增加数量/总容量限制;清理孤立临时文件。
- 文件写入与主循环读取(开机 Logo)加互斥或延迟到主循环。

**验收**

- 两个浏览器同时上传不产生损坏文件。
- 上传超大/截断文件被拒绝,文件系统不被写满。

**工作量**: M

---

### R1-7 跨任务共享状态 `[ ]`

**位置**

- `include/parameter.h:194-195` — `i_webAction` / `i_webActionParam`
- `include/webui.h:76-78` — `g_wifiStaSsid` / `g_wifiStaPass` / `g_wifiError`
- `include/webui.h:655-664` — WiFi 连接动作
- `src/SofronioDRS.cpp:2784-2810` — BLE 查询中更新电池
- `include/wifi_ota.h:21-54` — OTA 回调绘制 OLED

**现状**

- Web 动作是单槽队列,连续两个动作会覆盖,动作与参数可能错配。
- WiFi SSID/密码是 `String`,HTTP 任务写入、主循环读取,没有同步;String 不是线程安全的。
- BLE 任务直接采样 ADC 并写 `f_batteryVoltage`;主循环也在写。
- OTA 回调和主循环同时操作 `u8g2`,显示对象没有互斥。

**修复方向**

- 用 FreeRTOS queue 传递动作和参数,或临界区内一次性拷贝。
- 跨任务字符串使用固定 `char[]` + 长度,或在临界区拷贝。
- 所有硬件/显示操作只在主循环执行;BLE/HTTP/OTA 回调只投递事件。
- 为显示增加单一所有者或互斥锁。

**验收**

- 连续快速点击网页按钮/连续 BLE 命令不丢动作、不串参数。
- 长时间运行无 heap 损坏、无显示花屏/卡死。

**工作量**: M/L

---

### R1-8 Web/OTA 边界条件 `[ ]`

**位置**

- `include/webui.h:100-108` — `webJsonEscape()`
- `include/webui.h:354-359` — `/api/calibrate`
- `include/wifi_ota.h:26` — 进度百分比
- `include/wifi_ota.h:98` — `sprintf(ver, ...)`
- `src/SofronioDRS.cpp:1093-1094` — `while (!Serial)`

**修复方向**

- JSON 转义补充 `\n`、`\r`、`\t` 和 `<0x20` 控制字符。
- `/api/calibrate` 用 `isfinite(w)` 并限制合理范围。
- OTA 进度对 `final == 0` 做保护;`sprintf` 改 `snprintf`。
- `while (!Serial)` 增加超时,避免原生 USB CDC 板无串口时卡在启动。

**验收**

- SSID 含特殊字符时 `/api/status` 仍是合法 JSON。
- 非法校准参数返回 400;OTA 进度不出现除零。

**工作量**: S

---

### R1-9 状态 JSON 的堆分配与文件系统访问 `[ ]`

**位置**

- `include/webui.h:153-171` — `webBuildStatus()`
- `include/webui.h:743-751` — 4 Hz 广播

**现状**

- 每 250 ms 构造多个 `String`(IP、SSID、错误信息、转义),并调用 `LittleFS.exists("/logo.xbm")`;长期运行会增加堆碎片和 FS 访问。

**修复方向**

- 缓存不常变化的字段(IP、SSID、Logo 是否存在),用固定 `char[]`/`snprintf` 构造 JSON。
- Logo 状态在启用/上传/删除时更新布尔变量。
- 仅在客户端数量 > 0 时构造和发送。

**验收**

- 连续广播 24 小时,heap 最低水位稳定,无周期性 FS 访问。

**工作量**: S/M

---

### R1-10 ADS1232 `SCALE_A0=-1` 产生 `Invalid IO 255` `[ ]`

**位置**

- `include/ADS1232_ADC.h:120` — `uint8_t a0Pin`
- `src/ADS1232_ADC.cpp:26` — 三参构造赋 `-1`
- `src/ADS1232_ADC.cpp:41-42`、`:53` — `pinMode(a0Pin, ...)`

**现状**

- `a0Pin` 是 `uint8_t`,`-1` 会变成 255;`if (a0Pin != -1)` 恒成立,`begin(gain)` 也无条件 `pinMode(a0Pin)`,所以启动日志出现 `Invalid IO 255 selected`。当前 V8.1 没有 A0 引脚,功能不受影响,但会产生错误日志和潜在误配置。

**修复方向**

- 将 `a0Pin` 改为 `int8_t`/`int16_t`,统一用 `a0Pin >= 0` 判断;`begin()`、`begin(gain)`、`setChannelInUse()` 都检查引脚有效性。

**验收**

- 启动日志不再出现 `Invalid IO 255 selected`;有 A0 的板子切通道仍正常。

**工作量**: S

---

## P2:架构与工程化

### R2-1 头文件中的全局定义 `[ ]`

**位置**

- `include/parameter.h` — 全局变量
- `include/display.h` — `u8g2` 对象与函数定义
- `include/declare.h` — `scale`、`stopWatch`、BLE 对象
- `include/webui.h` — `static` 服务器/状态

**现状**

- 目前只有一个主翻译单元,所以能编译;任何新增 `.cpp` 都可能重复定义,或让 `static` 状态出现多份副本。

**修复方向**

- 头文件只保留声明和 `extern`;定义移到 `.cpp`。
- 避免在头文件使用 `static` 保存可变状态;必要时用 C++17 `inline` 变量但优先明确所有权。
- 逐步拆分 `globals.cpp` / `app_state.h`。

**验收**

- 新增一个 `.cpp` 包含公共头文件后仍能链接,状态唯一。

**工作量**: M

---

### R2-2 模块拆分与主机测试 `[ ]`

**位置**

- `src/SofronioDRS.cpp`(约 3758 行)
- `include/menu.h`(约 1110 行)
- `test/`(目前只有 README)

**修复方向**

- 抽出纯逻辑模块:BLE 帧解析/校验、校准验证、粉水比/流速计算、JSON 转义、EEPROM 序列化。
- 用 PlatformIO native 测试或 Unity/Catch2 做主机测试,覆盖边界值。
- 主循环保留硬件编排,状态机/算法可独立测试。

**验收**

- CI 能在不接硬件的情况下运行核心逻辑测试。
- 新增/修改 BLE 命令时有对应测试用例。

**工作量**: L

---

### R2-3 构建可复现性与 CI `[ ]`

**位置**

- `platformio.ini:11` — `stable` 平台 URL
- `platformio.ini:22-34` — `lib_deps` 使用 `^`
- `.github/workflows/release.yml` — `pip install --upgrade platformio`

**修复方向**

- 固定 pioarduino 平台版本、库版本、PlatformIO 版本;建立升级清单。
- CI 增加 `pio check`(或 cppcheck)、`clang-format --dry-run`。
- 对 `esp32s3_v8_0`、`v7_5`、`v7_2`、`esp32` 做编译矩阵(发布仍可只发布 v8.1)。
- 增加 `generated_fonts.h` 重新生成后的 diff 检查。

**验收**

- 同一 commit 在不同机器/时间构建得到相同依赖版本。
- 其他 PCB 环境编译不回归。

**工作量**: M

---

### R2-4 版本号与构建日期自动化 `[ ]`

**位置**

- `include/config.h:42-43`
- `rename_firmware.py:77-110`
- `README.md` / `README_zh.md` / `CHANGELOG.md`

**现状**

- `FW: 6.2.0` 和 `Built-date` 是硬编码;`rename_firmware.py` 通过 `rglob` 扫描源码并用正则找版本,可能扫到 `.pio` 中的旧文件。
- README、CHANGELOG、release workflow 各自解析版本,容易漂移。

**修复方向**

- 建立单一版本源(例如 `include/version.h` 或 `platformio.ini` 自定义选项),构建时注入 build date。
- `rename_firmware.py` 直接读版本源,找不到版本时明确失败。
- CI 校验 README/CHANGELOG 版本与固件版本一致。

**验收**

- 修改版本号只需改一处;构建产物文件名、设备信息、README/CHANGELOG 自动一致。

**工作量**: S/M

---

### R2-5 时间戳类型统一 `[ ]`

**位置**

- `include/parameter.h:30`、`:36`、`:38`、`:60`、`:65` 等 `long t_*`
- 全项目的 `millis()` 时间比较

**现状**

- `long` 在 ESP32 上是 32 位有符号,`millis()` 是 32 位无符号;跨约 24.8 天会溢出,部分 `millis() > t + interval` 写法在回绕时不安全。

**修复方向**

- 统一 `uint32_t` 保存时间戳;使用 `(uint32_t)(millis() - t) >= interval`。
- 对超时/去抖逻辑做回绕测试。

**验收**

- 注入接近 0xFFFFFFFF 的模拟时间,状态机不误触发。

**工作量**: M

---

### R2-6 可选安全加固 `[ ]`

- OTA 固件签名 / Secure Boot / Flash Encryption(取决于量产需求)。
- 插件系统增加 CSP/沙箱或明确“仅可信局域网”限制。
- WiFi 扫描改异步,避免阻塞称重/显示。

---

## 建议 PR 批次

1. **PR-1 低风险快速修复**:R0-4、R1-1、R1-3、R1-4(加测试)
2. **PR-2 BLE 加固**:R0-1 + 畸形帧测试
3. **PR-3 EEPROM 迁移**:R0-2 + 升级/回滚测试
4. **PR-4 安全与网络**:R0-3、R1-2
5. **PR-5 并发与文件上传**:R1-5、R1-6、R1-7、R1-10
6. **PR-6 架构与 CI**:R2-1 ~ R2-5

## 每轮验收清单

- [ ] `pio run -e esp32s3_v8_1` 通过
- [ ] 主机测试通过(核心逻辑)
- [ ] BLE 错误帧/错误校验和不会改变状态
- [ ] 写入欢迎语后重启不崩溃
- [ ] Web/OTA 未认证请求被拒绝
- [ ] AP+STA 在常见 192.168.1.0/24 家庭网络下配网成功
- [ ] 手冲/意式流速与粉水比显示符合预期
- [ ] 拔掉 ADC 后校准能超时退出
- [ ] 启动日志无 `Invalid IO 255 selected`
- [ ] 连续运行 24 小时无 heap 崩溃/显示异常

## 待确认事项

- Web/OTA 认证采用会话 token、HTTP Basic 还是随机一次性密码?
- AP 网段改为 `192.168.4.1` 还是 `192.168.71.1`?是否需要兼容旧地址?
- EEPROM 欢迎语迁移使用固定 `char[]` 还是直接迁到 Preferences?
- 主机测试用 PlatformIO native + Unity,还是独立 CMake/Catch2?
- 是否需要 Secure Boot / OTA 签名,还是维持“可信局域网”定位?
