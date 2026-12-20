# PUBLISH — VIGIL for Cardputer ADV

| Field | Value |
|---|---|
| App name | VIGIL (Cardputer ADV edition) |
| Version | `1.0.3` |
| Hardware | M5Stack Cardputer ADV — ESP32-S3FN8, 512KB SRAM (no PSRAM), 8MB Flash, 240×135 ST7789V2, TCA8418 keypad |
| Framework | ESP-IDF v5.4.2 (target esp32s3), LVGL 9.5.0 (trimmed, 96KB pool) |
| Full image | `vigil-adv-v1.0.3-full.bin` — 3,414,048 bytes (0x341820), flash at `0x0` |
| Full image SHA-256 | `e5d3ec6ac09ec5718c2e126ac6ba43132274ea4714dc1e2fe55e8f93ef5831e0` |
| App image | `vigil-adv-v1.0.3-app.bin` — 3,348,512 bytes (0x331820), flash at `0x10000` |
| App image SHA-256 | `758190a8ce643beb57cd6fc4499edf79faa6e38ca7c3f48315e32d0dfb8a797f` |
| Bootloader SHA-256 | `dbaf32a255cd6740507575cf51238d7162671efef9ea86a593a93c343061c481` |
| Partition table SHA-256 | `c9a826e85500d14d1854ce78e47452d4614a1be371bbd056278d2cb3398fbbfd` |
| Flash args | `--flash_mode dio --flash_freq 80m --flash_size 8MB` · 0x0 bootloader · 0x8000 partition-table · 0x10000 app |
| Source tarball | `vigil-cardputer-adv-1.0.3-src.tar.gz` |
| License | MIT (Copyright (c) 2026 Michael Wxh) |
| Hardware smoke test | v1.0.3 app flashed at 0x10000 on a real Cardputer ADV over USB (COM8, esptool, hash verified); 150 s serial capture: 40+ activity JSON parses (5–7KB each), 0 panics / 0 resets, free heap steady at 68–69KB after each parse, ARTEX 192.168.2.50:8787 API calls all return 200 |
| UI prototype | https://4mpeb5pantx4h.doubao.link/app/app_17m5an2ce4b |
| GitHub repo | https://github.com/sipjjeo/vigil-cardputer-adv |
| GitHub release | https://github.com/sipjjeo/vigil-cardputer-adv/releases/tag/v1.0.3 |

## Rebuild

```bash
source /home/user/esp-idf/export.sh   # ESP-IDF v5.4.2
idf.py set-target esp32s3
idf.py build
esptool --chip esp32s3 merge_bin -o vigil-adv-v1.0.3-full.bin \
  --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/vigil-adv.bin
```

## Notes

- Screen orientation / mirror macros live at the top of `main/main.c` (`LCD_SWAP_XY`,
  `LCD_MIRROR_X`, `LCD_MIRROR_Y`, `LCD_GAP_X`, `LCD_GAP_Y`). Flip them if a unit's panel
  is rotated or mirrored.
- Source archive is generated from the git tag (`git archive --format=tar.gz --prefix=vigil-cardputer-adv-1.0.3/ HEAD`).
- Release assets: full.bin, app.bin, bootloader.bin, partition-table.bin, flash_args.txt,
  SHA256SUMS, src tarball.