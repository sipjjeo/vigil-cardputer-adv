# PUBLISH — VIGIL for Cardputer ADV

| Field | Value |
|---|---|
| App name | VIGIL (Cardputer ADV edition) |
| Version | `1.0.2` |
| Hardware | M5Stack Cardputer ADV — ESP32-S3FN8, 512KB SRAM (no PSRAM), 8MB Flash, 240×135 ST7789V2, TCA8418 keypad |
| Framework | ESP-IDF v5.4.2 (target esp32s3), LVGL 9.5.0 (trimmed, 96KB pool) |
| Full image | `vigil-adv-v1.0.2-full.bin` — 3,412,000 bytes (0x341020), flash at `0x0` |
| Full image SHA-256 | `62fe407dd347db4c29322d9fd375a02f935400abb1b66eedc9384332da814a6b` |
| App image | `vigil-adv-v1.0.2-app.bin` — 3,346,464 bytes (0x331020), flash at `0x10000` |
| App image SHA-256 | `7269901091062f86869716db9aaa48df9eb69773bb377f715c4252b07f224c3d` |
| Bootloader SHA-256 | `dbaf32a255cd6740507575cf51238d7162671efef9ea86a593a93c343061c481` |
| Partition table SHA-256 | `c9a826e85500d14d1854ce78e47452d4614a1be371bbd056278d2cb3398fbbfd` |
| Flash args | `--flash_mode dio --flash_freq 80m --flash_size 8MB` · 0x0 bootloader · 0x8000 partition-table · 0x10000 app |
| Source tarball | `vigil-cardputer-adv-1.0.2-src.tar.gz` |
| License | MIT (Copyright (c) 2026 Michael Wxh) |
| Hardware smoke test | v1.0.2 app flashed at 0x10000 on a real Cardputer ADV over USB (COM8, USB-Serial/JTAG) with esptool 5.7.0; hash verified; serial log shows WiFi connected to ARTEX 192.168.2.50:8787 with all API calls returning 200, no crash/panic |
| UI prototype | https://4mpeb5pantx4h.doubao.link/app/app_17m5an2ce4b |
| GitHub repo | https://github.com/sipjjeo/vigil-cardputer-adv |
| GitHub release | https://github.com/sipjjeo/vigil-cardputer-adv/releases/tag/v1.0.2 |

## Rebuild

```bash
source /home/user/esp-idf/export.sh   # ESP-IDF v5.4.2
idf.py set-target esp32s3
idf.py build
esptool --chip esp32s3 merge_bin -o vigil-adv-v1.0.2-full.bin \
  --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/vigil-adv.bin
```

## Notes

- Screen orientation / mirror macros live at the top of `main/main.c` (`LCD_SWAP_XY`,
  `LCD_MIRROR_X`, `LCD_MIRROR_Y`, `LCD_GAP_X`, `LCD_GAP_Y`). Flip them if a unit's panel
  is rotated or mirrored.
- Source archive is generated from the git tag (`git archive --format=tar.gz --prefix=vigil-cardputer-adv-1.0.2/ HEAD`).
- Release assets: full.bin, app.bin, bootloader.bin, partition-table.bin, flash_args.txt,
  SHA256SUMS, src tarball.