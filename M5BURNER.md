# M5Burner 发布资料 — VIGIL (Cardputer ADV)

在 M5Burner 右下/左下 **USER CUSTOM → Publish** 里填：

| 字段 | 填什么 |
|---|---|
| **Name** | `VIGIL` |
| **Version** | `1.0.3` |
| **Device Type** | `CARDPUTER-ADV`（Cardputer ADV；如列表无此项则选 Cardputer） |
| **Github** | `https://github.com/sipjjeo/vigil-cardputer-adv` |
| **FirmWare** | `vigil-adv-v1.0.3-full.bin`（合并镜像，bootloader@0x0 + 分区表@0x8000 + app@0x10000，3,414,048 字节，SHA-256 `e5d3ec6ac09ec5718c2e126ac6ba43132274ea4714dc1e2fe55e8f93ef5831e0`） |
| **Cover** | `assets/m5burner-cover.png`（1280×960 PNG） |

## Description（中文，直接粘贴）

```
🛡️👁️ VIGIL — ARTEX 口袋值守终端 (Cardputer ADV 版)

🚨 AI 半夜要动你服务器？把审批按钮揣进兜里！VIGIL 把 M5Stack Cardputer ADV 变成你的 ARTEX 掌上风控指挥官：240×135 像素，ESP32-S3FN8 无 PSRAM 照样丝滑。

✨ 能干啥：
✅ APPROVALS 审批：OK 允许 · DEL 拒绝 · A 连按两次 1.6 秒内 = 始终允许
📋 TASKS / DETAIL：实时活动 Feed（单行省略不叠字），P 暂停继续 · T Turbo 加速 · E 延长 10 分钟
🔍 FINDINGS：TAB 筛 All/CR/HI/MD/LO，R 一键请求复测
📡 RADAR：78×78 圆弧覆盖率雷达，右侧一屏统计
📶 自带 WiFi 扫网 + 密码输入（最多 20 个 AP），凭据存 NVS
🎮 离线演示模式：Host 填 demo，断网也能玩
🔤 字体大小三档：设置 → 字体大小，小 11px / 标准 12px（设计稿 1:1）/ 大 14px，掉电保存
⚙️ Settings：亮度 PWM、字体大小、TLS 校验、演示模式、重新连接、切换账号

⌨️ 键位：1–6 切主屏；方向键直接按 ; . , / = ↑ ↓ ← →（文本输入时 Fn + 同键）；` 直接 ESC；OK 确认；DEL 拒绝/退格。
🧠 ESP-IDF v5.4.2 · LVGL 9.5（裁剪）· 96KB 内存池 · 约 3.3MB 固件

🔗 源码与更新：https://github.com/sipjjeo/vigil-cardputer-adv
```

## Description（英文，直接粘贴）

```
🛡️👁️ VIGIL — ARTEX Pocket Command Console for M5Stack Cardputer ADV

🚨 AI about to touch your servers at 3 AM? Keep the approve button in your pocket! VIGIL turns M5Stack Cardputer ADV (ESP32-S3FN8, 240×135, no PSRAM) into a pocket ARTEX risk console on ESP-IDF v5.4.2 + LVGL 9.5.

✨ What it does:
✅ APPROVALS: OK allow · DEL deny · double-tap A within 1.6s = always allow
📋 TASKS / DETAIL: live activity feed (single-line ellipsis, no overlapping text), P pause/resume · T turbo · E extend 10 min
🔍 FINDINGS: TAB filters All/CR/HI/MD/LO, R requests a retest
📡 RADAR: coverage arc radar with stats on the right
📶 Built-in WiFi scan + password entry (up to 20 APs), credentials saved to NVS
🎮 Offline demo mode: set Host to "demo", works with no network
🔤 Three font sizes: Settings → Font size — Small 11px / Normal 12px (1:1 design baseline) / Large 14px, saved in NVS
⚙️ Settings: brightness PWM, font size, TLS verify, demo mode, reconnect, switch account

⌨️ Keys: 1–6 pages; arrow keys directly on ; . , / = ↑ ↓ ← → (Fn + same keys while typing text); ` = ESC; OK confirm; DEL deny/backspace.
🧠 ESP-IDF v5.4.2 · LVGL 9.5 (trimmed) · 96KB memory pool · ~3.3MB firmware
🔗 Source & updates: https://github.com/sipjjeo/vigil-cardputer-adv
```

## 版本说明（Version Notes，追加到 Description 末尾或填到版本说明栏）

中文：

```
📌 版本说明 v1.0.3（修复运行中崩溃重启 + WiFi 自动重连加固）
• 修复使用中「断链、自动回到正在连接 WiFi」：根因是解析 ARTEX 活动流 JSON 时堆内存耗尽触发 panic 重启，并非 WiFi 掉线
• JSON 解析器重写为低内存 arena + 链表 + 零拷贝原地解码，解析失败不再崩溃，全接口增加 OOM 保护
• 活动流单次拉取条数下调（首次 24 / 增量 20），降低内存峰值
• WiFi 断线后 0.5s→10s 退避无限自动重连，20s 连接超时自动重试，启动即关闭省电模式
• 启动页连接成功才进入主界面（最多 12 秒），重连期间不再被踢回 WiFi 设置页，可按 ESC/OK 手动进 WiFi 列表
• 实测：真机 COM8 刷入后串口连续 150 秒无 panic、无重启，解析 5–7KB 活动流 40+ 次，空闲堆稳定 68–69KB
• 继承 v1.0.2：UI 排版 1:1 复原、字体大小三档、ADV 方向键直按

📌 版本说明 v1.0.2（UI 排版修复 + 字体大小设置 + 方向键直按）
• 修复详情页「直播」Feed 文字折行互相重叠：单行标签固定 1 行高度并真正以 … 截断，审批命令框固定 2 行、超出省略，理由/摘要/任务名不再压到下一行
• 新增「字体大小」设置（Settings 第 7 行，OK 循环切换并存入 NVS）：小 11px / 标准 12px（1:1 复原设计稿，默认）/ 大 14px（标题 16px）
• 所有页面按字号自适应：顶栏、行高、列表可见行数、底栏提示都从字体行高推导；大字号下 WiFi/Tasks/Findings/控制列表自动滚动，雷达圆弧自动缩放
• 方向键直按：非文本输入界面 ; , . / = ↑ ← ↓ →、` = ESC，不用再按 Fn；登录/WiFi 密码输入仍为字符，Fn 方向键照旧可用
• 排版修复：雷达圆弧不再压标题、底栏提示不再被裁切/压到屏幕外、初始化页翻页点不再压提示文字、详情三标签改为设计稿全宽
• 继承 v1.0.1：字体 GB2312 6763 汉字 + 全角标点 + UI 符号，动态中文数据不再乱码/口口
• 验证：主机端模拟器三档字号 × 11 视图全部渲染检查；真机 COM8 烧录 Hash 校验通过，连 ARTEX 192.168.2.50:8787 全部接口返回 200，无崩溃
```

English:

```
📌 Release Notes v1.0.3 (fix crash-restart while running + WiFi reconnect hardening)
• Fixed "disconnect / back to connecting WiFi" during use: root cause was heap exhaustion while parsing the ARTEX activity JSON, causing a StoreProhibited panic and reboot — not a WiFi dropout
• JSON parser rewritten as a low-memory arena + linked-list DOM with in-place zero-copy string decoding; parse failures no longer crash and all API handlers gained OOM guards
• Activity fetch page size reduced (24 initial / 20 incremental) to lower peak heap use
• WiFi reconnects forever with 0.5s→10s backoff after a drop, 20s connect timeout restarts the attempt, modem sleep disabled from boot
• Splash screen now waits for a real connection (max 12s) and stays put during reconnects instead of jumping back to the WiFi page; ESC/OK opens the WiFi list manually
• Verified: real card flashed on COM8, 150s serial capture with 0 panics / 0 resets, 40+ activity parses of 5–7KB, free heap steady at 68–69KB
• Inherits v1.0.2: 1:1 UI layout, three font sizes, direct arrow keys on ADV

📌 Release Notes v1.0.2 (UI layout fixes + font size setting + direct arrow keys)
• Fixed overlapping text in Detail → Live feed: single-line labels are pinned to one line height and truly truncated with "…"; the approval command box is a fixed 2-line box with ellipsis; reason/summary/task names can no longer spill into the next row
• New "Font size" setting (Settings row 7, OK cycles, persisted in NVS): Small 11px / Normal 12px (1:1 design baseline, default) / Large 14px (titles 16px)
• Every screen now adapts to the font size: top bar, row heights, visible list rows and bottom hints are derived from font line heights; WiFi/Tasks/Findings/Control lists scroll when fewer rows fit and the radar arc scales automatically
• Direct arrow keys: outside text entry, ; , . / act as ↑ ↓ ← → and ` acts as ESC — no Fn needed; Login / WiFi password entry keeps characters and Fn arrows as before
• Layout fixes: radar arc no longer overlaps the title, bottom hints are no longer clipped or drawn off-screen, pager dots no longer collide with hint text on setup screens, Detail tabs are full-width per the design
• Inherits v1.0.1: GB2312 6763 hanzi + full-width punctuation + UI symbols in the font, dynamic Chinese data renders cleanly (no tofu boxes)
• Verified: host simulator renders all 11 views at all 3 sizes; real hardware flash on COM8 with hash verification, ARTEX 192.168.2.50:8787 API calls all return 200, no crash
```

## 上传步骤

1. M5Burner 右上角登录 M5Stack 社区账号。
2. 左下角 **USER CUSTOM** → **Publish**（蓝色按钮）。
3. 按上表填 Name / Version / Description / Device Type / Github，选 FirmWare 文件、Cover 图片。
4. 点 **Upload**，成功后条目会出现在 User Custom 列表里。
5. 点 **Publish** 切换公开状态（点 **Share** 可拿 Share Code）。
6. 之后想改字：点 **Detail**；删除点 **Remove**。

## 烧录小贴士

- 下载后点 **Burn**，端口选 Cardputer ADV 的串口；M5Burner 默认 1500000 波特率若有问题，换 460800 / 115200。
- Cardputer ADV 进下载模式：侧面开关拨到 OFF，按住 **G0** 再开机（上电后松开），然后插 USB。