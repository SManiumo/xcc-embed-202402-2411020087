# STM32 DHT11 手机网页监测

本项目完成从 STM32F407 本地采集到手机网页显示的完整链路：

- STM32 每 2 秒读取一次 DHT11，保留 LCD 日期时间、TIM6 软件计时、TIM7 数码管扫描和 PE0/PE1/PE2 按键调时。
- USART1 以 115200、8N1、无流控发送 `ENV`/`ERR`，并处理 `0xFF + ACK + 7 字节时间 + TIME` 校时握手。
- 电脑端只在串口线程接收数据，网页每秒读取内存缓存，不会因为网页访问重新打开串口或重新采样。
- 最新值、接收时间、历史 180 个样本、7 秒过期判断、传感器错误、串口断开和校时状态均有独立语义。

![运行效果](web-preview-500.png)

## 最快运行

没有开发板时，双击 `启动实验.bat`，或运行：

```powershell
python server.py --simulate
```

然后在电脑打开 `http://127.0.0.1:8765`。手机与电脑连接同一热点后，打开服务启动时打印的局域网地址，例如 `http://192.168.43.2:8765`。

模拟器每 2 秒产生一个样本，并自动轮换正常、传感器失败、断线和恢复场景。页面顶部只会在收到新有效数据且串口在线时显示“实时连接”。

## 实板串口模式

1. 安装串口依赖：

```powershell
python -m pip install -r requirements.txt
```

2. 在设备管理器确认板载 USB 串口编号，例如 `COM5`。
3. 启动：

```powershell
powershell -ExecutionPolicy Bypass -File .\Start-Lab.ps1 -SerialPort COM5
```

若无法确定当前电脑 IP，可在 PowerShell 运行 `ipconfig`，使用与手机热点同一网段的 IPv4 地址。Windows 首次监听 8765 端口时，需要允许 Python 通过专用网络防火墙。

## 在 STM32CubeIDE 中使用固件

1. 打开 STM32CubeIDE，选择 `File > Import > General > Existing Projects into Workspace`。
2. 选择本目录下的 `firmware`，导入 `Spark_DHT11_Web`。
3. 选择 `Project > Build Project`。已验证 Debug 构建为 0 errors。
4. 使用工程自带的 `Spark_DHT11_Web Debug.launch`，调试器类型为 OpenOCD/CMSIS-DAP，SWD 速度 4 MHz。
5. 若板载 CMSIS-DAP 需要兼容模式，在 OpenOCD 初始化后执行 `cmsis-dap quirk enable`，再下载并观察 `Verified OK`。

固件入口为 `firmware/Core/Src/app.c`。业务代码已独立，重新生成 CubeMX 代码时优先保留 Core 用户文件和 `app.c`、`dht11.c`。时钟仍为 HSE 8 MHz、SYSCLK 168 MHz、APB1 定时器 84 MHz。

开发板上电后，日期时间先以本次编译时间初始化，再由 TIM6 每秒递增。要使用电脑当前时间进行准确校时，需要连接 USB 串口并在网页点击“使用上位机时间校准开发板”；也可以使用 PE0、PE1、PE2 分别调整时、分、秒。DHT11 数据线按课程要求连接 PC13，模块通常还需要 VCC 和 GND；裸传感器需要 4.7k-10k 上拉电阻。

### CubeIDE 出现 Error finishing flash operation

该错误发生在调试器烧写阶段，不代表固件编译失败。课程板 CMSIS-DAP_XH 需要兼容 quirk，工程已经在 `Spark_DHT11_Web Debug.cfg` 的 Flash 擦除事件中启用它。若 CubeIDE 仍报同样错误，直接双击 `烧录固件.bat`，脚本会依次执行初始化、`cmsis-dap quirk enable`、烧写、校验和复位。看到 `Verified OK` 后开发板会自动运行。

工程内另提供 `Spark_DHT11_Web Attach.launch`。使用独立脚本烧录成功后，可在 CubeIDE 中按 `F5` 刷新工程，右键该启动配置并选择 `Run As > Spark_DHT11_Web Attach`。此配置只连接调试器并加载符号，不会再次执行导致报错的 GDB Flash `load`。

## 串口协议

STM32 到电脑的业务消息均为完整文本行：

```text
ENV,<序号>,<温度>,<湿度>,OK
ERR,DHT11_READ,<序号>
ACK,<累计探测次数>
TIME,OK,YYYY-MM-DD HH:MM:SS
TIME,INVALID,RANGE_OR_DATE
```

电脑发起校时：

1. 向 USART1 写入单字节 `0xFF`。
2. 等待开发板返回完整 `ACK,<n>\r\n`。
3. 写入 7 字节：`年-2000, 月, 日, ISO星期, 时, 分, 秒`。
4. 等待 `TIME,OK,...` 或 `TIME,INVALID,...`。页面收到 HTTP 202 仅表示请求已排队，最终必须等待 `TIME`。

旧版逻辑把任意收到的 7 个字节当作日期，并回传接收计数作为 ACK。串口业务数据、探测字节或调试文本一旦混入，就会发生帧边界错位，因此新版只解析完整换行行消息，并在识别 `0xFF` 后严格接收紧随其后的 7 个时间字节。

## 验证命令

```powershell
python -m unittest discover -s tests -v
node --check web/app.js
```

固件构建产物位于 `firmware/Debug/Spark_DHT11_Web.elf`。
