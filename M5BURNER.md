# M5Burner 发布资料 — VIGIL (Cardputer ADV)

在 M5Burner 右下/左下 **USER CUSTOM → Publish** 里填：

| 字段 | 填什么 |
|---|---|
| **Name** | `VIGIL` |
| **Version** | `1.0.1` |
| **Device Type** | `CARDPUTER-ADV`（Cardputer ADV；如列表无此项则选 Cardputer） |
| **Github** | `https://github.com/sipjjeo/vigil-cardputer-adv` |
| **FirmWare** | `vigil-adv-v1.0.1-full.bin`（合并镜像，bootloader@0x0 + 分区表@0x8000 + app@0x10000，2,472,144 字节，SHA-256 `8d8f6f0e9fd3359bc5c9eb1920b71cd7a9b0620ae0f3a6004cbea263bf8a2b38`） |
| **Cover** | `assets/m5burner-cover.png`（1280×960 PNG） |

## Description（中文，直接粘贴）

```
🛡️👁️ VIGIL — ARTEX 口袋值守终端 (Cardputer ADV 版)

🚨 AI 半夜要动你服务器？把审批按钮揣进兜里！VIGIL 把 M5Stack Cardputer ADV 变成你的 ARTEX 掌上风控指挥官：240×135 像素，ESP32-S3FN8 无 PSRAM 照样丝滑。

✨ 能干啥：
✅ APPROVALS 审批：OK 允许 · DEL 拒绝 · A 连按两次 1.6 秒内 = 始终允许
📋 TASKS / DETAIL：实时活动 Feed，P 暂停继续 · T Turbo 加速 · E 延长 10 分钟
🔍 FINDINGS：TAB 筛 All/CR/HI/MD/LO，R 一键请求复测
📡 RADAR：78×78 圆弧覆盖率雷达，右侧一屏统计
📶 自带 WiFi 扫网 + 密码输入（最多 20 个 AP），凭据存 NVS
🎮 离线演示模式：Host 填 demo，断网也能玩
⚙️ Settings：亮度 PWM、TLS 校验、演示模式、重新连接、切换账号

⌨️ 键位：1–6 切主屏；Fn + ; . , / = 方向键；OK 确认；DEL 拒绝/退格；ESC 返回（长按回首页）。
🧠 ESP-IDF v5.4.2 · LVGL 9.5（裁剪）· 96KB 内存池 · 约 1.2MB 固件

🔗 源码与更新：https://github.com/sipjjeo/vigil-cardputer-adv
```

## Description（英文备用，直接粘贴）

```
🛡️👁️ VIGIL — ARTEX pocket command console for M5Stack Cardputer ADV

Your AI agent wants to touch prod at 3 AM? Approve or deny it from your pocket. VIGIL turns Cardputer ADV (ESP32-S3FN8, 240×135, no PSRAM) into a tiny ARTEX control deck on ESP-IDF v5.4.2 + LVGL 9.5.

• Approvals: OK allow · DEL deny · A×2 (1.6s) always allow
• Tasks / Detail: P pause · T turbo · E extend 10 min
• Findings: TAB severity filter · R retest
• Radar: 78×78 arc coverage radar
• Built-in WiFi scan + password entry (saved to NVS)
• Demo mode: set host to "demo"
• Settings: brightness, TLS verify, demo toggle, reconnect, switch account
• Keys: 1–6 pages, Fn+; . , / = arrows, OK confirm, DEL deny/backspace, ESC back (hold to home)

Source & updates: https://github.com/sipjjeo/vigil-cardputer-adv
```

## 版本说明（Version Notes，追加到 Description 末尾或填到版本说明栏）

中文：

```
📌 版本说明 v1.0.1（修复版）
• v1.0.1 修复：顶栏主机/状态文字改用中文字体，告别口口方块；活动 Feed 分隔符与命令文本改用中文可显示字体/符号；字体扩充至 GB2312 6763 汉字 + 全角标点，动态中文数据不再乱码
• 首个 Cardputer ADV 原生 ESP-IDF v5.4.2 固件（ESP32-S3FN8，240×135 ST7789V2，无 PSRAM）
• 全新 240×135 界面：11 个界面 / 13 个视图（Splash、WiFi 列表/密码、Login、Home、Tasks、Detail 三标签、Approvals、Findings、Radar、Settings）
• 完整 ARTEX 客户端：审批允许/拒绝/始终允许；任务详情实时 Feed（P 暂停、T Turbo、E 延长 10 分钟）；Findings 复测与分级筛选；覆盖率雷达
• 开箱即用：首次启动自动 WiFi 扫网 + 密码输入（凭据与登录信息存 NVS）；Login 主机填 demo 即离线演示模式
• TCA8418 键盘深度适配：Fn 层方向键、OK/DEL/ESC、1–6 分页与 Detail 快捷键
• Settings：屏幕亮度 PWM、TLS 校验开关、演示模式、重新连接、切换账号
• 性能：裁剪 LVGL 9.5 + 96KB 内存池，无 PSRAM 运行，空闲堆约 87KB，app 分区剩余 42%
• 验证：真机 USB 烧录通过，启动日志正常（display / TCA8418 / ui ready）

⚠️ 已知说明：不同批次屏幕如有方向/镜像差异，可在 main.c 顶部调整 LCD_SWAP_XY / LCD_MIRROR_X / LCD_MIRROR_Y / LCD_GAP_X / LCD_GAP_Y 后重编；完整交互依赖你的 ARTEX 主机与网络环境。
```

English:

```
📌 Release Notes v1.0.1 (bug-fix release)
• v1.0.1 fixes: top-bar host/status text now uses the CJK font (no more tofu boxes); activity feed separator and command text use CJK-safe glyphs; fonts expanded to full GB2312 (6763 hanzi) + full-width punctuation so dynamic Chinese data renders cleanly
• First native ESP-IDF v5.4.2 firmware for Cardputer ADV (ESP32-S3FN8, 240×135 ST7789V2, no PSRAM)
• All-new 240×135 UI: 11 screens / 13 views (Splash, WiFi list/password, Login, Home, Tasks, Detail ×3 tabs, Approvals, Findings, Radar, Settings)
• Full ARTEX client: approve/deny/always-allow; live task feed (P pause, T turbo, E extend 10 min); findings retest & severity filter; coverage radar
• Works out of the box: built-in WiFi scan + password entry (saved in NVS); set host to "demo" for offline demo mode
• Deep TCA8418 keyboard support: Fn-layer arrows, OK/DEL/ESC, 1–6 page keys and Detail shortcuts
• Settings: brightness PWM, TLS verify toggle, demo mode, reconnect, switch account
• Performance: trimmed LVGL 9.5 + 96KB pool, runs without PSRAM, ~87KB free heap, 42% app partition free
• Verified: flashed over USB on real hardware, boot log clean (display / TCA8418 / ui ready)

⚠️ Notes: if a panel batch is rotated/mirrored, flip LCD_SWAP_XY / LCD_MIRROR_X / LCD_MIRROR_Y / LCD_GAP_X / LCD_GAP_Y at the top of main.c and rebuild. Full interaction needs your ARTEX host and network.
```

## Description（英文完整版，含版本说明 — 直接粘贴）

```
🛡️👁️ VIGIL — ARTEX Pocket Command Console for Cardputer ADV

🚨 AI about to touch your servers at 3 AM? Keep the approve button in your pocket! VIGIL turns M5Stack Cardputer ADV into your pocket ARTEX risk commander — just 240×135 pixels, running smoothly on ESP32-S3FN8 with no PSRAM.

✨ What it does:
✅ APPROVALS: OK allow · DEL deny · double-tap A within 1.6s = always allow
📋 TASKS / DETAIL: live activity feed, P pause/resume · T turbo · E extend 10 min
🔍 FINDINGS: TAB filters All/CR/HI/MD/LO, R requests a retest
📡 RADAR: 78×78 arc coverage radar with stats on the right
📶 Built-in WiFi scan + password entry (up to 20 APs), credentials saved to NVS
🎮 Offline demo mode: set Host to demo, works with no network
⚙️ Settings: brightness PWM, TLS verify, demo mode, reconnect, switch account

⌨️ Keys: 1–6 pages; Fn + ; . , / = arrows; OK confirm; DEL deny/backspace; ESC back (hold = home)
🧠 ESP-IDF v5.4.2 · LVGL 9.5 (trimmed) · 96KB memory pool · ~1.2MB firmware
🔗 Source & updates: https://github.com/sipjjeo/vigil-cardputer-adv

📌 Release Notes v1.0.1 (bug-fix release)
• v1.0.1 fixes: top-bar host/status text now uses the CJK font (no more tofu boxes); activity feed separator and command text use CJK-safe glyphs; fonts expanded to full GB2312 (6763 hanzi) + full-width punctuation so dynamic Chinese data renders cleanly
• First native ESP-IDF v5.4.2 firmware for Cardputer ADV (ESP32-S3FN8, 240×135 ST7789V2, no PSRAM)
• All-new 240×135 UI: 11 screens / 13 views (Splash, WiFi list/password, Login, Home, Tasks, Detail ×3 tabs, Approvals, Findings, Radar, Settings)
• Full ARTEX client: approve/deny/always-allow; live task feed (P pause, T turbo, E extend 10 min); findings retest & severity filter; coverage radar
• Works out of the box: built-in WiFi scan + password entry (saved in NVS); set host to "demo" for offline demo mode
• Deep TCA8418 keyboard support: Fn-layer arrows, OK/DEL/ESC, 1–6 page keys and Detail shortcuts
• Settings: brightness PWM, TLS verify toggle, demo mode, reconnect, switch account
• Performance: trimmed LVGL 9.5 + 96KB pool, runs without PSRAM, ~87KB free heap, 42% app partition free
• Verified: flashed over USB on real hardware, boot log clean (display / TCA8418 / ui ready)

⚠️ Notes: if a panel batch is rotated/mirrored, flip LCD_SWAP_XY / LCD_MIRROR_X / LCD_MIRROR_Y / LCD_GAP_X / LCD_GAP_Y at the top of main.c and rebuild. Full interaction needs your ARTEX host and network.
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