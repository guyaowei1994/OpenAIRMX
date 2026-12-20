#!/usr/bin/env python3
"""First install on an empty S3 N16R8. No network access, no mass erase."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

FIRMWARE = Path(__file__).resolve().parents[1] / "firmware"
FILES = {
    "bootloader.bin": 0x0, "partitions.bin": 0x8000,
    "boot_app0.bin": 0xe000, "OpenAIRMX-S3-OTA.bin": 0x10000,
}
VERSION = "0.5.3"


def validate():
    sums = {}
    for line in (FIRMWARE / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split()
        sums[name] = digest
    if sums.keys() != FILES.keys():
        raise ValueError("固件清单不完整")
    for name in FILES:
        data = (FIRMWARE / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != sums[name]:
            raise ValueError("固件校验失败 " + name)
    app = (FIRMWARE / "OpenAIRMX-S3-OTA.bin").read_bytes()
    if (not 65536 <= len(app) <= 0x300000 or app[0] != 0xe9 or app[12:14] != b"\x09\x00"
            or app[23] != 1 or hashlib.sha256(app[:-32]).digest() != app[-32:]
            or b"OpenAIRMX|S3-N16R8|3M-OTA|home|v1" not in app or VERSION.encode() not in app):
        raise ValueError("固件型号或版本不符")
    print("固件校验通过，OpenAIRMX", VERSION)
    return 0x10000 + ((len(app)+4095)//4096)*4096


def choose_port(ports, selected):
    choices = [p.device for p in ports if p.vid == 0x303a and p.pid == 0x1001]
    if selected:
        if selected not in choices:
            raise ValueError("请选择 ESP32-S3 原生 USB 口，不能用其他串口")
        return selected
    if len(choices) != 1:
        raise ValueError("没有唯一的 Espressif 原生 USB 串口。检查数据线或指定 --port。候选 " + str(choices))
    return choices[0]


def run_tool(port, *args):
    command = [sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port", port,
               "--baud", "460800", "--connect-attempts", "3", "--after", "watchdog-reset", *args]
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors="replace", timeout=180)
    if result.returncode:
        raise RuntimeError("esptool 未完成，请检查板型、USB 和下载模式。\n" + result.stdout[-700:])
    time.sleep(2)
    return result.stdout


def check_board(output):
    if not (re.search(r"Chip type:\s+ESP32-S3\b",output,re.I)
            and re.search(r"Detected flash size:\s*16\s*MB",output,re.I)
            and re.search(r"PSRAM\s+8\s*MB",output,re.I)):
        raise ValueError("未确认 ESP32-S3、16 MB Flash 和 8 MB PSRAM，停止写入")
    mac = re.search(r"MAC:\s*([a-f0-9:]{17})", output, re.I)
    if not mac:
        raise ValueError("无法核实开发板身份")
    return mac[1].lower()


def usb_status(port, save):
    import serial
    deadline = time.monotonic()+30
    while time.monotonic() < deadline:
        try:
            with serial.Serial(port, 115200, timeout=0.4) as conn:
                conn.write(b"\nVERSION\n")
                data = conn.read(1024)
                m = re.search(rb"OpenAIRMX ([0-9.a-z-]+) (app[01]) ([0-9.]+)",data)
                if not m:
                    continue
                print("USB 已确认固件",m[1].decode(),"分区",m[2].decode(),"家庭地址",m[3].decode())
                if not save:
                    return m[1].decode()
                conn.write(b"OTAKEY\n")
                key = re.search(rb"OTAKEY=([0-9a-f]{32})",conn.read(1024))
                if not key:
                    continue
                dest = Path.home() / ".openairmx"
                dest.mkdir(mode=0o700,exist_ok=True)
                path = dest / ("ota-" + hashlib.sha256(key[1]).hexdigest()[:10] + ".txt")
                if not path.exists():
                    fd = os.open(path,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
                    with os.fdopen(fd,"wb") as out:
                        out.write(key[1]+b"\n")
                elif path.read_bytes().strip()!=key[1]:
                    raise ValueError("本地升级码文件有冲突，未覆盖")
                print("升级码已保存到",path)
                return m[1].decode()
        except serial.SerialException:
            time.sleep(1)
    raise RuntimeError("USB 未读到启动确认。请检查 USB 串口后用 --status 复查，不要重复烧录。")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port")
    mode = parser.add_mutually_exclusive_group(required=True)
    for flag in ("check","status","save-key","install"):
        mode.add_argument("--"+flag,action="store_true")
    args = parser.parse_args()
    if args.check:
        validate()
        return
    from serial.tools.list_ports import comports
    port = choose_port(comports(),args.port)
    if not args.install:
        usb_status(port,args.save_key)
        return
    size = validate()
    print("正在核对 ESP32-S3 与存储容量")
    mac = check_board(run_tool(port,"flash-id"))
    with tempfile.TemporaryDirectory() as tmp:
        previous = Path(tmp)/"preflight.bin"
        output = run_tool(port,"read-flash","0",hex(size),str(previous))
        if mac not in output.lower() or not previous.exists() or previous.stat().st_size != size:
            raise ValueError("两次检测结果不一致，停止写入")
        if previous.read_bytes() != b"\xff"*size:
            raise ValueError("板上已有程序或数据，未写入。已装 OpenAIRMX 请用网页升级。")
    params = [part for name, addr in FILES.items() for part in (hex(addr), str(FIRMWARE/name))]
    print("空板检查通过，正在写入，请保持 USB 连接")
    run_tool(port,"write-flash",*params)
    if usb_status(port,True) != VERSION:
        raise RuntimeError("版本不符，请查验启动结果")
    print("安装完成。手机连接 miaoxin 后用浏览器打开 http://192.168.4.1/ ，电脑无需切换网络。")


if __name__ == "__main__":
    try:
        main()
    except (OSError,ValueError,RuntimeError,subprocess.SubprocessError,ImportError) as exc:
        sys.exit(str(exc))
