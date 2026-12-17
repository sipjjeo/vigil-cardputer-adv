# 🛡️👁️ VIGIL — ARTEX 口袋值守终端 for Cardputer ADV

> 🚨 **AI 打工人半夜掀桌？别慌，把审批按钮揣进兜里！** 📟✨
>
> VIGIL 把 **M5Stack Cardputer ADV** 变成口袋里的 ARTEX 风控指挥官：**批准 / 拒绝高危操作、盯实时活动、翻 Findings、刷覆盖率雷达** —— 只有 240×135 像素，ESP32-S3FN8 没有 PSRAM，照样把 LVGL 9.5 和 11 块屏硬塞进了 512KB SRAM！🕹️💪

<p align="center">
  <img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-yellow.svg">
  <img alt="Platform: Cardputer ADV" src="https://img.shields.io/badge/Platform-Cardputer%20ADV-6C5CE7">
  <img alt="Chip: ESP32-S3FN8" src="https://img.shields.io/badge/Chip-ESP32--S3FN8-00B894">
  <img alt="UI: LVGL 9.5 240x135" src="https://img.shields.io/badge/UI-LVGL%209.5%20240%C3%97135-0984E3">
  <img alt="ESP-IDF: 5.4.2" src="https://img.shields.io/badge/ESP--IDF-5.4.2-orange">
  <a href="https://github.com/sipjjeo/vigil-cardputer-adv/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/sipjjeo/vigil-cardputer-adv?color=F87171"></a>
</p>

> 🐣 这是 **Cardputer ADV（ESP32-S3 固件）** 版。想在 Linux 口袋机 CardputerZero 上跑？左边请 👉 [vigil-cardputerzero](https://github.com/sipjjeo/vigil-cardputerzero)

---

## 📦 最新固件（GitHub Release）

| 文件 | 干嘛用的 | 烧哪儿 |
|---|---|---|
| ⭐ `vigil-adv-v1.0.1-full.bin` | **合并镜像**（bootloader + 分区表 + app），懒人直刷 | `0x0` |
| `vigil-adv-v1.0.1-app.bin` | 只更新 app（保留现有 bootloader / 分区表） | `0x10000` |
| `bootloader.bin` / `partition-table.bin` | 拆开刷时用 | `0x0` / `0x8000` |
| `flash_args.txt` | 拆开刷的地址参数（dio / 80MHz / 8MB） | — |
| `SHA256SUMS` | 校验和，刷前对一眼保平安 🧾 | — |
| `vigil-cardputer-adv-1.0.1-src.tar.gz` | 完整源码包（含裁剪版 LVGL） | — |

下载地址：[Releases 最新版](https://github.com/sipjjeo/vigil-cardputer-adv/releases/latest) 🚀

### 🔥 一键烧录（推荐）

```bash
esptool --chip esp32s3 -p <PORT> -b 460800 write_flash 0x0 vigil-adv-v1.0.1-full.bin
```

Windows 举例：`-p COM8`；Linux 举例：`/dev/ttyACM0`。刷完板子自动重启，屏幕先亮 **VIGIL 启动页**，然后进 WiFi 列表。✨

### 🧩 拆分烧录

```bash
esptool --chip esp32s3 -p <PORT> -b 460800 write_flash \
  --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 vigil-adv-v1.0.1-app.bin
```

## 🎨 UI 长啥样？

- 🖥️ 240×135 重设计稿（可点交互原型）：[VIGIL Cardputer ADV UI](https://4mpeb5pantx4h.doubao.link/app/app_17m5an2ce4b)
- 🧱 布局：顶栏 16px（紫条 + VIGIL + host + 状态 LIVE/OFFLINE/DEMO/SETUP），底栏 16px（6 个分页点或 Approvals 三按钮）
- 🗺️ 11 个界面 / 13 个视图：Splash · WiFi 列表 · WiFi 密码 · Login · Home（活跃任务卡 + 3 tile + 40 柱 pulse 柱状图）· Tasks · Detail（直播 / 发现 / 控制 3 标签）· Approvals · Findings · Radar（78×78 圆弧雷达）· Settings（9 行）

## 🚀 首次开机

1. 📶 **没配过 WiFi** → 自动扫 AP 列表（最多 20 个）：方向键选，`OK` 连接，`R` 重新扫描；加密网络进入密码页（`Shift` 大写，`Fn` 层符号）。
2. 🔐 **登录页**：Host 填 `https://你的-vigil-主机`，想离线把玩就填 `demo`（演示模式）；`TAB` 切字段，`OK` 下一步 / 提交，`ESC` 退回 WiFi 列表。
3. 💾 登录信息和 WiFi 凭据存在 NVS（`vigil` 命名空间），下次自动登录。
4. ⚙️ 设置里也能切到 **演示模式**（重启生效）、调屏幕亮度（LEDC PWM）、开关 `TLS 校验`、重新连接、切换账号。

## ⌨️ 按键速查

| 按键 | 作用 |
|---|---|
| `1`–`6` | 主界面切换：Home / Tasks / Approvals / Findings / Radar / Settings；Detail 里 `1`–`3` 切标签（直播 / 发现 / 控制） |
| 方向键 | `Fn` + `;` = ↑ · `Fn` + `.` = ↓ · `Fn` + `,` = ← · `Fn` + `/` = → |
| `OK`（回车） | 进入 / 允许 / 确认 |
| `DEL`（退格） | 拒绝（Approvals）/ 删除字符 |
| `ESC`（`Fn` + `` ` ``） | 返回上一级；**长按** = 回首页 / 请求退出重启 |
| `A` ×2 | 1.6 秒内连按两次 = **始终允许** ⚠️ 手滑党慎用 |
| `P` / `T` / `E` | Detail「直播」页快捷：暂停·继续 / Turbo 加速 / 延长 10 分钟 |
| `R` | 刷新 / 复测（Findings 选中的条目） |
| `TAB` | Login 切字段；Findings 循环筛严重级别（All / CR / HI / MD / LO） |

## 🧠 硬件与内存

| 项 | 值 |
|---|---|
| 芯片 | ESP32-S3FN8，双核 240MHz，512KB SRAM，**无 PSRAM** |
| Flash | 8MB（自定义分区：nvs 0x9000/0x6000 · phy_init 0xf000/0x1000 · factory 0x10000/0x3F0000） |
| 屏幕 | 1.14" 240×135 ST7789V2，SPI2（CS 37 / MOSI 35 / SCLK 36 / DC 34 / RST 33 / BL 38 LEDC PWM），双 DMA 缓冲 16 行 |
| 键盘 | TCA8418 I2C（SDA 8 / SCL 9，0x34），4×14 矩阵 56 键，`Fn` 层原生方向键 |
| GUI | LVGL 9.5（裁剪到 arc / canvas / image / label 等实际用到的控件），内置内存池 96KB；空闲时 free heap ≈ 87KB |
| 固件 | ESP-IDF v5.4.2 编译链接；app 2,406,608 字节，app 分区还剩 42% 🎉 |
| 字体 | CJK12 / CJK14（GB2312 6763 汉字 + 全角标点 + UI 符号，各约 6800 字形）+ 完整 ASCII |

## 🛠️ 从源码构建

需要 ESP-IDF **v5.4.2**：

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p <PORT> -b 460800 flash monitor
```

生成合并镜像（可选，等价于 Release 里的 full.bin）：

```bash
esptool --chip esp32s3 merge_bin -o vigil-adv-full.bin \
  --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/vigil-adv.bin
```

## 🩹 屏幕方向 / 画面不对？

不同批次的小屏模组可能有差异。改 `main/main.c` 顶部这几个宏，重新编译再刷即可：

```c
#define LCD_SWAP_XY   1
#define LCD_MIRROR_X  1
#define LCD_MIRROR_Y  0
#define LCD_GAP_X     40
#define LCD_GAP_Y     52
```

文字镜像 → 翻 `LCD_MIRROR_X` / `LCD_MIRROR_Y`；长宽颠倒 → 翻 `LCD_SWAP_XY`；整体偏移 → 调 `LCD_GAP_X` / `LCD_GAP_Y`。

## 🧪 验证情况（v1.0.1）

- ✅ ESP-IDF v5.4.2（target esp32s3）编译、链接通过，无警告阻断。
- ✅ 合并镜像 2,472,144 字节，SHA-256 与 Release 资产一致。
- ✅ v1.0.0 真机烧录通过（USB COM8，esptool 5.7.0 Hash 校验通过），启动日志正常：`display ready` → `TCA8418 ready` → `ui ready`。
- ✅ v1.0.1 修复真机反馈的「口口」方块字，已于真机重新烧录（COM8，esptool 5.7.0，Hash 校验通过）。
- ℹ️ 屏幕实际显示的朝向、键盘手感请以你手上的真机为准；如不对，按上面 👆 改宏重编。
- ℹ️ 离线静态检查过 UI 渲染逻辑，真机完整交互（登录、审批、雷达）依赖你的主机与网络环境。

## 🐛 更新日志

- **v1.0.1（2026-12-18）** — 修复真机「口口」方块字：
  - 顶栏主机名 / 状态文字（`未配置`、`● SETUP` 等）改用中文字体 `CJK12`，不再使用仅含 ASCII 的 Montserrat；
  - 详情页活动 Feed 元信息分隔符 `·` 改为可显示的 `•`，非 ASCII 字段安全降级；
  - 详情页命令文本改用 `CJK12`，中文/全角字符正常显示；
  - 字体从 220 字扩充为 **GB2312 6763 汉字 + 全角标点 + UI 符号**（12/14 px 两份），API 动态中文（任务名、摘要等）不再乱码。
- **v1.0.0（2026-12-17）** — 首发：Cardputer ADV 原生 ESP-IDF 固件，240×135 全新 UI。

## 📁 仓库结构

```
.
├── CMakeLists.txt          # 顶层工程（set(COMPONENTS main) + EXTRA_COMPONENT_DIRS components）
├── partitions.csv          # 8MB Flash 分区表
├── sdkconfig.defaults      # IDF 默认配置（CPU 240MHz / WiFi 缓冲 / cert bundle 等）
├── lv_conf.h / components/lv_conf.h
├── main/
│   ├── main.c              # 入口：ST7789 初始化、LVGL 任务循环、屏参宏
│   ├── ui.c / ui.h         # 240×135 全套 UI（11 屏 / 13 视图）
│   ├── input.c / input.h   # TCA8418 键盘驱动 + Fn/Shift 层
│   ├── api.c / api.h       # ARTEX HTTP API 客户端（复用自 CardputerZero 版）
│   ├── net.c / net.h       # esp_http_client + TLS（证书包 / 不安全跳过）
│   ├── wifi.c / wifi.h     # STA 扫描 / 连接 / NVS 保存
│   ├── cfg.c / cfg.h       # NVS 配置（host/user/token/insec/demo）
│   ├── util.c / util.h     # 工具函数
│   └── font_cjk12.c / font_cjk14.c
└── components/
    ├── lv_conf.h
    └── lvgl/               # 裁剪版 LVGL 9.5.0
```

## 📝 说明

- 本仓库对应的是 **Cardputer ADV**（ESP32-S3），不是 CardputerZero（aarch64 Linux / .deb）。两版界面布局与键位都针对各自硬件重新适配过。
- LVGL 9.5.0 以源码形式内嵌并裁剪（仅保留实际用到的控件与核心模块），遵循其 MIT 许可。
- 本项目代码为 MIT 许可，见 [LICENSE](LICENSE)。

## 🙏 相关

- 🖥️ CardputerZero 版 VIGIL：[sipjjeo/vigil-cardputerzero](https://github.com/sipjjeo/vigil-cardputerzero)
- 🧩 [LVGL](https://lvgl.io/) · [ESP-IDF](https://github.com/espressif/esp-idf) · [M5Stack Cardputer ADV](https://docs.m5stack.com/)