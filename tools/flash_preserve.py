#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""保留 NVS（WiFi / 打印机绑定 / 配置）的本地 USB 烧录脚本。

背景：platformio 默认 `pio run -t upload` 会把 boot_app0.bin 写到 0xE000，
而本项目的自定义分区表里 NVS 从 0x9000 开始（128KB），0xE000 正好落在 NVS 内，
每次默认烧录都会破坏一部分已保存的配置/绑定。

本脚本只写两处：
  - 0x29000  otadata（boot_app0.bin 初始化，让设备启动 app0 新固件）
  - 0x30000  app0 固件（firmware.bin）
完全不触碰 0x9000~0x29000 的 NVS 与 0x0/0x8000 的 bootloader/分区表。

用法：
  python tools/flash_preserve.py                # 默认 COM8
  python tools/flash_preserve.py COM7           # 指定串口
  python tools/flash_preserve.py COM8 path/to/firmware.bin
"""
import os
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
port = sys.argv[1] if len(sys.argv) > 1 else "COM8"
fw = sys.argv[2] if len(sys.argv) > 2 else str(ROOT / ".pio" / "build" / "esp32s3" / "firmware.bin")

home = pathlib.Path.home()
boot_app0 = home / ".platformio" / "packages" / "framework-arduinoespressif32" / "tools" / "partitions" / "boot_app0.bin"
esptool = home / ".platformio" / "penv" / "Scripts" / "esptool.exe"
penv_py = home / ".platformio" / "penv" / "Scripts" / "python.exe"

if not os.path.exists(fw):
    sys.exit("找不到固件文件：%s（请先执行 pio run 编译）" % fw)
if not boot_app0.exists():
    sys.exit("找不到 boot_app0.bin：%s" % boot_app0)

if esptool.exists():
    cmd = [str(esptool)]
else:
    cmd = [str(penv_py), "-m", "esptool"]

cmd += [
    "--chip", "esp32s3", "--port", port, "--baud", "921600",
    "--before", "default-reset", "--after", "hard-reset",
    "write-flash", "-z", "--flash-mode", "dio", "--flash-freq", "80m", "--flash-size", "detect",
    "0x29000", str(boot_app0),
    "0x30000", fw,
]
print("烧录（保留 NVS 配置 / WiFi / 绑定）：")
print("  0x29000 boot_app0.bin（otadata -> app0）")
print("  0x30000 %s" % fw)
print("  不写入 0x9000~0x29000 的 NVS 分区，已有 WiFi / 绑定 / 配置将保留")
sys.exit(subprocess.call(cmd))
