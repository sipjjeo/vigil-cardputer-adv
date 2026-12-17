# M5Burner 发布资料 — VIGIL (Cardputer ADV)

在 M5Burner 右下/左下 **USER CUSTOM → Publish** 里填：

| 字段 | 填什么 |
|---|---|
| **Name** | `VIGIL` |
| **Version** | `1.0.0` |
| **Device Type** | `CARDPUTER-ADV`（Cardputer ADV；如列表无此项则选 Cardputer） |
| **Github** | `https://github.com/sipjjeo/vigil-cardputer-adv` |
| **FirmWare** | `vigil-adv-v1.0.0-full.bin`（合并镜像，bootloader@0x0 + 分区表@0x8000 + app@0x10000，1,257,664 字节，SHA-256 `31bb32b5eb0d31e60ed03763a8f7fc7a3387a78b729c48e73afacb00cd60f5d6`） |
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