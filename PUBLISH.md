# PUBLISH — VIGIL for Cardputer ADV

| Field | Value |
|---|---|
| App name | VIGIL (Cardputer ADV edition) |
| Version | `1.0.0` |
| Hardware | M5Stack Cardputer ADV — ESP32-S3FN8, 512KB SRAM (no PSRAM), 8MB Flash, 240×135 ST7789V2, TCA8418 keypad |
| Framework | ESP-IDF v5.4.2 (target esp32s3), LVGL 9.5.0 (trimmed, 96KB pool) |
| Full image | `vigil-adv-v1.0.0-full.bin` — 1,257,664 bytes, flash at `0x0` |
| Full image SHA-256 | `31bb32b5eb0d31e60ed03763a8f7fc7a3387a78b729c48e73afacb00cd60f5d6` |
| App image | `vigil-adv-v1.0.0-app.bin` — 1,192,128 bytes (0x1230c0), flash at `0x10000` |
| App image SHA-256 | `374e970d21c0f0ca30b96135c0b56d1032c52682b871c9032601372b6d514458` |
| Bootloader SHA-256 | `dbaf32a255cd6740507575cf51238d7162671efef9ea86a593a93c343061c481` |
| Partition table SHA-256 | `c9a826e85500d14d1854ce78e47452d4614a1be371bbd056278d2cb3398fbbfd` |
| Flash args | `--flash_mode dio --flash_freq 80m --flash_size 8MB` · 0x0 bootloader · 0x8000 partition-table · 0x10000 app |
| Source tarball | `vigil-cardputer-adv-1.0.0-src.tar.gz` |
| License | MIT (Copyright (c) 2026 Michael Wxh) |
| Hardware smoke test | Flashed from 0x0 on a real Cardputer ADV over USB (COM8, USB-Serial/JTAG) with esptool 5.7.0; image hash verified; boot log: display ready, TCA8418 ready, ui ready, free heap ≈ 87KB, no crash in 5s |
| UI prototype | https://4mpeb5pantx4h.doubao.link/app/app_17m5an2ce4b |
| GitHub repo | https://github.com/sipjjeo/vigil-cardputer-adv |
| GitHub release | https://github.com/sipjjeo/vigil-cardputer-adv/releases/tag/v1.0.0 |

## Rebuild

```bash
source /home/user/esp-idf/export.sh   # ESP-IDF v5.4.2
idf.py set-target esp32s3
idf.py build
esptool --chip esp32s3 merge_bin -o vigil-adv-v1.0.0-full.bin \
  --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/vigil-adv.bin
```

## Notes

- Screen orientation / mirror macros live at the top of `main/main.c` (`LCD_SWAP_XY`,
  `LCD_MIRROR_X`, `LCD_MIRROR_Y`, `LCD_GAP_X`, `LCD_GAP_Y`). Flip them if a unit's panel
  is rotated or mirrored.
- Source archive is generated from the git tag (`git archive --format=tar.gz --prefix=vigil-cardputer-adv-1.0.0/ HEAD`).
- Release assets: full.bin, app.bin, bootloader.bin, partition-table.bin, flash_args.txt,
  SHA256SUMS, src tarball.