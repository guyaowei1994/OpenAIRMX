# OpenAIRMX

用一块 ESP32-S3 给秒新 AirWater A3S 恢复本地控制。手机连接家庭 Wi-Fi 后，直接在浏览器里开关机、切换模式、查看湿度、室温和水位，以及设置每周定时和倒计时关机。ESP32 独立处理配网、设备注册、MQTT 通信和网页服务，无需原厂云服务、Home Assistant 或常开的电脑。

目前在一台 AirWater A3S（设备类型 20）上日常使用约一周。目标板为 ESP32-S3 N16R8。手动五档是网页风量预设，机身各档对应值待校准。调整目标湿度需要设备上报完整设置。每周定时以北京时间执行，控制器断电后重新打开网页可完成校时。

## 界面截图

| 首页演示 | 新增定时 · iPhone 实拍 | 缺水时的首页 · iPhone 实拍 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/dashboard-demo.jpg" width="220" alt="手机控制页演示，显示湿度、水位、智能模式和每周定时"> | <img src="docs/screenshots/schedule-iphone.jpg" width="220" alt="新增定时弹窗，显示时间滚轮、重复、执行动作和开机模式"> | <img src="docs/screenshots/no-water-iphone.jpg" width="220" alt="加湿器缺水时的手机实拍，设备在线，控制按钮灰显"> |

## 编译和使用

1. 准备 Arduino CLI、ESP32-S3 N16R8 开发板和 USB 数据线。安装并使用 Espressif Arduino-ESP32 3.3.12。
2. 在仓库目录运行以下命令。构建产物会写到 `build/`。

   ```sh
   arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   OPENAIRMX_PROFILE=a3s sh build.sh
   ```

3. 首次安装时，可以在 Arduino IDE 中打开 `OpenAIRMX/OpenAIRMX.ino`，选择 ESP32S3 Dev Module。按 `build.sh` 配置 16 MB Flash、OPI PSRAM、硬件 USB CDC 和 `app3M_fat9M_16MB` 分区，并将 `-DOPENAIRMX_REAL_A3S` 加到 C++ 编译选项。也可用 Arduino CLI 对同一板型和分区执行完整上传。更新现有控制器时保留 NVS，以保留配网和定时。
4. 控制器启动后会开出 `miaoxin` 热点。加湿器使用该型号原有的热点参数连接。手机可从同一热点打开 [控制器设置](http://192.168.4.1/)，在「家庭 Wi-Fi」里填写家里的 2.4 GHz Wi-Fi。配置成功后，切回家庭 Wi-Fi，使用页面显示的局域网地址。

网页在局域网内免登录，同网段的人可操作设备。请在你信任的家庭网络使用，保留路由器的入站限制。加湿器的注册和 MQTT 服务只在控制器热点提供。

## 本地测试

```sh
sh tests/run.sh
npm install --no-save playwright
npx playwright install chromium
node tests/page_test.cjs
```

协议测试使用合成数据。浏览器测试模拟控制器的 HTTP 接口，覆盖设备状态、定时编辑、倒计时和 Wi-Fi 配置。

## 协议参考和许可证

感谢 [dext0r/airmx 社区项目](https://github.com/dext0r/airmx/tree/03ea159d004fbc7394931514aa56ef1f290a4c90) 提供 AirWater 协议参考。本仓库发布独立 ESP32 实现的源码。上游参考提交未找到仓库级许可证，发布包未收录其网关、Home Assistant 集成、Flask 服务或图片。本项目暂未选定开源许可证。构建需要的 Arduino-ESP32 和其他依赖遵循各自的许可。
