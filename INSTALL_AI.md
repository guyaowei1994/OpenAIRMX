# 让 AI 助手安装 OpenAIRMX

把 ESP32-S3 N16R8 的原生 USB 口用数据线接到电脑。将下面这句话发给能在你电脑上操作文件、终端和 USB 串口的助手，例如具备这些权限的 WorkBuddy、豆包或 Codex 桌面环境。

> 请按 https://github.com/guyaowei1994/OpenAIRMX/blob/main/INSTALL_AI.md 给我接在 USB 上的空白 ESP32-S3 N16R8 安装 OpenAIRMX，自动检查、烧录、验收并保存升级码，遇到已有数据先停下，完成后告诉我手机怎么连接。

普通聊天窗口没有连接本机的权限时只能提供指导。安装固件后，手机首次填写家庭 Wi-Fi、家电首次进入配网模式仍需要本人操作。已安装 0.5 系列的控制器请直接用 [网页升级](README.md#网页升级)。

## 给安装助手的执行说明

### 1. 确认环境

- 在用户明确要求安装后执行。只处理指定的 ESP32 控制器。不要操作加湿器或新风机的电源、恢复出厂设置或定时，不要切换电脑 Wi-Fi、改 DNS 或路由器。
- 使用可信的 [项目仓库](https://github.com/guyaowei1994/OpenAIRMX)。下载到新的本地目录，记录具体提交。检查安装脚本和固件校验清单是否来自同一提交。无 Git 时可下载仓库 ZIP 并解压。
- 需要 Python 3.10 或更新版本。不要全局替换已安装的软件。仓库自带预编译固件，不需要 Arduino IDE 或编译环境。缺 USB 权限、板子不唯一、检测到旧数据时说明具体原因。
- 不必让用户逐条执行命令。只在需要更换数据线、按键、选择实体板或处理已有数据时请用户协助。

```sh
git clone --depth 1 https://github.com/guyaowei1994/OpenAIRMX.git
cd OpenAIRMX
git rev-parse HEAD
```

### 2. 在仓库根目录执行

有 uv 时可以直接执行下面两条命令。第一条只查文件，第二条会检查开发板、写入并验证启动。

```sh
uv run --no-project --python 3.12 --with esptool==5.3.1 --with pyserial==3.5 python tools/install.py --check
uv run --no-project --python 3.12 --with esptool==5.3.1 --with pyserial==3.5 python tools/install.py --install
```

没有 uv 时，macOS 或 Linux 可执行以下命令。

```sh
python3 -m venv .venv
.venv/bin/python -m pip install esptool==5.3.1 pyserial==3.5
.venv/bin/python tools/install.py --check
.venv/bin/python tools/install.py --install
```

没有 uv 的 Windows 可使用 PowerShell。

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install esptool==5.3.1 pyserial==3.5
.\.venv\Scripts\python.exe tools\install.py --check
.\.venv\Scripts\python.exe tools\install.py --install
```

- 脚本仅自动选择 Espressif 原生 USB 串口（303A:1001）。若出现多个候选，请用户确认板子后追加 `--port 端口名`。无候选时先检查数据线和板上标为 USB 或 OTG 的接口。无法进入下载模式时，可尝试按住 BOOT，轻按一次 RESET，再松开 BOOT。
- 脚本检查固件 SHA-256、芯片型号、16 MB 闪存和 8 MB PSRAM，读取安装涉及的区域，发现非空就停止。出厂演示程序也可能触发保护。不要擅自清空、跳过保护或反复写入。没有兼容性证据时不要尝试别的板型。
- 只在空板上写入引导程序、分区表、启动选择数据和应用程序。已有旧版控制器不走空板流程。若当前没有网页升级功能，必须先单独核实分区布局和启动位置，备份旧程序及配置，再计划一次 USB 迁移。
- 若写入后 USB 改了端口号，重新查看端口，用相同 Python 环境把 `--install` 替换为 `--status` 核对版本，再以 `--save-key` 找回升级码。这两种操作不写闪存。
- 安装脚本将升级码保存到当前用户主目录的 `.openairmx/ota-*.txt`。告知用户具体路径即可。不要打印升级码、家庭 Wi-Fi 密码、配对密钥或原始闪存，不要上传到聊天、云盘或代码仓库。

### 3. 验收及手机接入

1. 读到 USB 返回的 OpenAIRMX 版本、运行分区和家庭地址后再报告“固件已启动”。首次地址为 `0.0.0.0` 表示尚未接入家庭网络。下载成功或写入成功不能证明家电已在线。
2. 请用户用手机加入 `miaoxin`，密码为该系列的公开配网参数 `miaoxin666`，保留无互联网连接，打开 [控制器首页](http://192.168.4.1/)。在「家庭 Wi-Fi」填写 2.4 GHz 家庭网络，记下连接成功后显示的网址，手机切回家庭 Wi-Fi。密码由用户自行在页面输入。
3. 依照 [添加设备](README.md#添加设备) 接入家电。确认加湿器的水箱用水并保存。网页会用手机时间校时，断电重启后请重新打开。
4. 只有在可访问家庭网址时才核对 `/api/health` 和 `/api/state?unit=1`。v0.5.3 可用 `mqtt` 检查控制通道，连续观察 `reportAge` 是否随新上报回落。若显示「等待状态」，先等设备自动重连几分钟，查看 `conflicts` 和 `noChannelTimeouts` 是否增加。不要因此重置配网或重复烧录。网页显示设备在线、时钟就绪且读数更新后，才报告设备接入成功。AirPro 暂无真机验证。
5. 最终简短告知固件版本、启动验证结果、手机网址、升级码文件位置，以及任何尚需用户完成的配网步骤。无需电脑常开。
