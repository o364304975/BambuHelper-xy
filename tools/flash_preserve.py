#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""保留 NVS（WiFi / 打印机绑定 / 配置）的本地 USB 烧录脚本。

背景：platformio 默认 `pio run -t upload` 会把 boot_app0.bin 写到 0xE000，
而本项目的自定义分区表里 NVS 从 0x9000 开始（128KB），0xE000 正好落在 NVS 内，
每次默认烧录都会破坏一部分已保存的配置/绑定。

本脚本只写三处（均不在 NVS 内）：
  - 0x29000  otadata（boot_app0.bin 初始化，让设备固定启动 app0 新固件）
  - 0x30000  app0 固件（ota_0，1.875MB）
  - 0x210000 app1 固件（ota_1，1.875MB）
app0 / app1 两个 OTA 分区写入同一份新固件：即使设备之前通过网页/自动 OTA
把启动分区切到了 app1，或者 otadata 没被重置，重启后运行的也一定是最新固件
（此前只写 app0 时出现过设备仍从 app1 启动旧固件的情况）。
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

fsize = os.path.getsize(fw)
if fsize > 0x1E0000:
    sys.exit("固件过大（%d 字节 > 分区 1.875MB），无法写入 OTA 分区" % fsize)

cmd += [
    "--chip", "esp32s3", "--port", port, "--baud", "921600",
    "--before", "default-reset", "--after", "hard-reset",
    "write-flash", "-z", "--flash-mode", "dio", "--flash-freq", "80m", "--flash-size", "detect",
    "0x29000", str(boot_app0),
    "0x30000", fw,
    "0x210000", fw,
]
print("烧录（保留 NVS 配置 / WiFi / 绑定）：")
print("  0x29000  boot_app0.bin（otadata -> app0）")
print("  0x30000  app0 固件 %s" % fw)
print("  0x210000 app1 固件（与 app0 相同，避免从旧分区启动）")
print("  不写入 0x9000~0x29000 的 NVS 分区，已有 WiFi / 绑定 / 配置将保留")
sys.exit(subprocess.call(cmd))
