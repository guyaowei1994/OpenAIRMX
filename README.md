# OpenAIRMX

用一块 ESP32-S3 N16R8 集中管理家里的秒新 AirWater A3S 加湿器和 AirPro 新风机。手机连家庭 Wi-Fi，打开一个网址就能切换房间、看读数、设置不同的开关机时间。控制器独立提供热点、本地 DNS、HTTP 和 MQTT 服务，无需原厂云、Home Assistant 或常开电脑。

**v0.5.3 已修复重连后可能一直显示「等待状态」的问题。** 使用 v0.5.1 的用户可直接[网页升级](#网页升级)，无需重置配对。更新仓库不会自动升级已安装的控制器。

同一设备快速重连时，控制器会核对客户端标识、来源地址和设备主题，再接替旧连接。已经完成 MQTT 握手却一直没有绑定设备或缺少订阅的连接会在约 20 秒后被清理，让设备重新连接。实际重新上线时间取决于设备自身的重试周期。

一台 A3S 实机已验证配对保留和状态接收，一台 A3S V2 实机已验证注册、订阅和状态上报。3 台加湿器（其中一台为 A3S V2）与 3 台 AirPro 混合运行通过软件模拟。AirPro 尚无真机验证，6 台是本版配置上限，未做六机实测。

## 一句话安装

将空白 ESP32-S3 N16R8 的原生 USB 口接到电脑，把下面这句话发给有本机终端和 USB 操作权限的 AI 助手。

> 请按 https://github.com/guyaowei1994/OpenAIRMX/blob/main/INSTALL_AI.md 给我接在 USB 上的空白 ESP32-S3 N16R8 安装 OpenAIRMX，自动检查、烧录、验收并保存升级码，遇到已有数据先停下，完成后告诉我手机怎么连接。

[AI 安装说明](INSTALL_AI.md) · [预编译固件](firmware/) · [升级文件](https://raw.githubusercontent.com/guyaowei1994/OpenAIRMX/main/firmware/OpenAIRMX-S3-OTA.bin) · [文件校验值](firmware/SHA256SUMS)

已安装旧版的用户请先看[网页升级](#网页升级)。纯聊天环境无法直接操作 USB。首次家电配网和输入家中 Wi-Fi 密码需本人完成。

## 界面截图

| 多设备与 AirPro · 模拟 | 设备管理 · 模拟 | 新增定时 · iPhone 实拍 | 缺水提示 · iPhone 旧版实拍 |
| :---: | :---: | :---: | :---: |
| <img src="docs/screenshots/airpro-demo.png" width="200" alt="多设备选择、AirPro 风量和滤网模拟数据"> | <img src="docs/screenshots/manager-demo.png" width="200" alt="修改设备名称和调整顺序"> | <img src="docs/screenshots/schedule-iphone.jpg" width="200" alt="新增定时弹窗"> | <img src="docs/screenshots/no-water-iphone.jpg" width="200" alt="旧版加湿器缺水时的手机界面"> |

## 添加设备

1. 手机加入控制器热点 `miaoxin`，使用公开配网密码 `miaoxin666`，打开 [192.168.4.1](http://192.168.4.1/)。在「家庭 Wi-Fi」里设置 2.4 GHz 家庭网络。连接成功后，记下页面显示的家庭网址。手机切回家中 Wi-Fi，建议收藏这个网址。
2. **新增 A3S** 时，仅对需要重新配网的设备操作。按[上游 A3S 配网说明](https://github.com/dext0r/airmx/tree/03ea159d004fbc7394931514aa56ef1f290a4c90#adding-the-humidifier-to-home-assistant)，长按电源和加水键约 3 秒会重置配网。先确认机型和机身说明，已连好的设备不用重置。控制页出现设备后，在「设备设置」选择实际用水并保存。当前支持类型 20（A3S）和 21（A3S V2）。
3. **新增 AirPro 新风机** 为实验功能。可按 [Open AIRMX 蓝牙配网项目](https://github.com/openairmx/setup) 使用支持 Web Bluetooth 的浏览器，将控制器热点的名称和密码提供给新风机。此处使用控制器热点参数。需实机核对蓝牙配网、设备注册、订阅与回报。密钥由控制器本地保存，未开放第三方页面最后的密钥导出接口，以本地设备列表和状态为准。
4. 只有一台时隐藏标签栏，在「设备设置」中修改名称。第二台注册后，点顶部文字标签切换设备。点右侧三横线进入「管理设备」，修改名称、用上下箭头调整顺序后保存。清空名称可恢复默认名称。排序不改变设备编号和定时归属。单台可直接打开 `/?unit=1`，第二台用 `/?unit=2`。离线设备保留原位置和定时。注册记录与设备身份绑定，暂不提供网页删除或重新绑定密钥。
5. 每台设备分别保存最多 12 条每周定时，按北京时间执行。控制器重启后打开网页校时，校时前暂停执行。倒计时不跨重启，倒计时进行中不允许升级。设备离线时不会将操作转发给其他设备。

| 功能 | A3S 加湿器 | AirPro 新风机（待实测） |
| --- | --- | --- |
| 读数 | 当前湿度、温度、水位及来源 | 风量、转速、进风温度、三种滤网的原始百分比、电辅热状态 |
| 控制 | 开关、智能、静音、手动、童锁、负离子 | 开关、智能、静音、手动、强力、降噪 |
| 额外数据 | 目标湿度 40% 至 60%，需收到完整设置 | 检测仪有上报时显示 PM2.5、CO₂、TVOC |
| 定时 | 每周、开机模式、目标湿度或风量、倒计时 | 每周、开机模式、手动风量、倒计时 |

手动五档为网页风量预设，和机身档位的对应关系仍待校准。AirPro 的滤网百分比只显示原始值。电辅热暂时只读，发送其他命令时沿用设备回报值。

### 加湿器显示在线但不能控制

先检查机身、水量和清洁状态。旧版在模式 5 时锁住了所有按钮。新版仍提示异常，仅在水位有读数且大于零、连接和时钟正常时允许手动尝试开关或切换模式。上报水位也可能滞后，请以机身为准。清洁期间或水位异常时请先处理设备提示。模式 5 下自动任务仍暂停。设备回报确认后才算操作成功。

## 网页升级

1. 下载 [OpenAIRMX-S3-OTA.bin](https://raw.githubusercontent.com/guyaowei1994/OpenAIRMX/main/firmware/OpenAIRMX-S3-OTA.bin)，对照[同版本 SHA-256](firmware/SHA256SUMS)。不要上传完整闪存镜像、分区表或引导文件。
2. 在可信的家庭网络里打开控制页面，展开底部「固件升级」，选择文件，输入本机升级码，确认后保持供电。日常设备操作无需登录。升级码可用 [安装工具](INSTALL_AI.md) 的 `--save-key` 经 USB 重新读取。
3. 控制器将新程序写入备用分区，检查芯片、版本系列标识及应用完整性，校验通过才切换启动分区。配对、家庭网络、设备名和每周定时保存在独立区域。重启后打开控制页，确认版本和设备重新在线，部分设备重连可能需要几分钟。
4. 旧版没有升级入口时，需要通过 USB 安装一次带 OTA 的版本。不要向已有控制器写入整片镜像。保留旧配置的迁移需要确认实际分区和启动位置。

控制页和升级接口使用明文 HTTP。仅在可信的本地网络使用，勿将端口开放到公网。配网热点参数属于公开信息，附近可连接热点的人也可能操作设备或更改家庭网络。升级需要单独的随机码，文件完整性检查不验证发布者身份，请只使用可信固件。不要分享升级码、家庭密码、设备密钥或闪存备份。

## 诊断和开发

- `GET /api/health` 返回固件版本、启动分区、运行秒数、热点客户端数、MQTT 会话数和时钟状态。客户端数可能包括手机。自本次启动以来的旧连接替换、冲突和缺失通道超时次数分别记录在 `replaced`、`conflicts`、`noChannelTimeouts` 中。
- `GET /api/state?unit=1` 返回单机状态和不含密钥的设备目录。`mqtt` 表示控制通道是否可用，`reportAge` 是距上次有效状态上报的秒数，启动以来尚未收到时为 `null`。多台时写操作必须明确指定 `unit`。命令和定时以设备的独立状态处理，未获确认会提示超时。
- 参考 [A3S 社区协议](https://github.com/dext0r/airmx/tree/03ea159d004fbc7394931514aa56ef1f290a4c90)、[AirPro 注册](https://github.com/openairmx/server/blob/72e1c3cb3430a19cc4d5b1d1f57bc40be8d10036/server.mjs)、[AirPro 消息与设备字段](https://github.com/openairmx/airmx/tree/02298eb69f34876143e4955b6660d5cd9d2631a5/src)及[新风机字段记录](https://github.com/cloverstd/airmx/blob/ce9bc04001951ba0359382879443f72d86bc35f4/docs/07-fields.md)。
- [多设备注册和路由](OpenAIRMX/Fleet.h) · [设备状态与控制](OpenAIRMX/Appliance.h) · [本地协议](OpenAIRMX/Protocol.h) · [OTA](OpenAIRMX/Ota.h) · [ESP32-S3 OTA 说明](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/system/ota.html)

### 从源码构建和测试

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
OPENAIRMX_PROFILE=a3s sh build.sh
sh tests/run.sh
git clone --depth 1 --branch v1.7.19 https://github.com/DaveGamble/cJSON.git /tmp/openairmx-cjson
CJSON_DIR=/tmp/openairmx-cjson sh tests/fleet.sh
npm install --no-save playwright
npx playwright install chromium
node tests/page_test.cjs
node tests/multi_page.cjs
node tests/tabs.cjs
python3 -m pip install pyserial==3.5
python3 tests/installer_test.py
```

`a3s` 沿用旧版家庭配置名，包含两种设备。省略环境变量会构建独立实验版，不会读取家庭配置。硬件参数见 [build.sh](build.sh)。网页升级使用编译生成的 `OpenAIRMX.ino.bin`。测试包括协议字节、模拟并发设备、网页交互和模拟空板安装。测试程序不需要连接家电。

### 许可证

本项目暂未指定开源许可证。A3S 参考提交未找到仓库级许可证，未收录其网关、集成或服务源码。AirPro 参考项目使用 MIT 许可，本仓库根据其接口独立实现。固件依赖 [Arduino-ESP32 3.3.12](https://github.com/espressif/arduino-esp32/tree/3.3.12) 及 Espressif 的配套组件，相关许可见[上游说明](https://github.com/espressif/arduino-esp32/blob/3.3.12/LICENSE.md)及各组件的许可证。项目与原厂无隶属关系。
