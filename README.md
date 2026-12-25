# Dashboard · STM32H757 双核仪表盘

基于 **STM32H757XIH6** 的桌面汽车仪表盘。Cortex-M4 运行 FreeRTOS，采集摇杆、挡位和转向按键，收发经典 CAN 报文。Cortex-M7 运行 LVGL 9.4，在 320 × 240 的彩屏上绘制指针、挡位和转向箭头。

挂入 D 挡并前推摇杆，指针会逐渐升高。松手回中后，CAN 目标转速降到零，表针继续模拟滑行。后拉摇杆可以让指针更快回零。仪表盘可以独立演示，也可以接入 USB-CAN 对照查看指令。

> [!NOTE]
> 当前表针显示 **0～120 km/h 的模拟车速**。仪表已能解析 CAN 反馈中的实际转速、母线电压和累计圈数，这三个值暂时保存在 M4，尚未接入主界面。屏幕上的 `TRIP` 显示摇杆电压，`POWER` 显示实际画面更新帧率。

## 快速开始

### 1. 准备硬件

参考硬件为慧勤智远 STM32H757XIH6 CB V1.0 核心板与 CL24CK1082-18A 屏幕转接板。屏幕使用 ST7789V，触摸控制器为 FT6336。只演示仪表时，可以省去 CAN 收发器和 USB-CAN。

| 功能 | STM32 引脚 | 接线与行为 |
| --- | --- | --- |
| 摇杆 X 轴 | PA7 · ADC1_INP7 | VRx 接 PA7，摇杆使用 3.3 V 供电并与开发板共地，前推时电压升高 |
| D / R 拨挡开关 | PE3 / PC13 | 公共端接 GND，两个触点均断开时为 N 挡 |
| D / R 挡位灯 | PB1 / PA3 | 板载 LED，低电平点亮 |
| 左 / 右转向按键 | PI13 / PI14 | 按下接地，同侧再按取消，按另一侧直接切换 |
| 左 / 右转向灯 | PG13 / PG14 | 低电平点亮，每 500 ms 翻转一次，屏幕箭头同步闪烁 |
| CAN 收发器 | PB9 / PB8 | PB9 接收发器 TXD，PB8 接 RXD，收发器的 CANH、CANL 接总线 |
| LCD | PE2 / PE6 / PE4 / PC3 | 依次为 SPI4 SCK、MOSI、CS、D/C。PH5 复位，PB0 控制背光，PI11 使能屏幕供电 |
| 电容触摸 | PB10 / PB11 / PE5 | I²C2 SCL、SDA 和触摸复位 |

参考板的 ADC 参考电压由 `P2-6 REF` 引出。使用本项目的 3.3 V 量程时，先确认 REF 已接到 3.3 V。摇杆回中时，`TRIP` 应显示约 1.65 V。

### 2. 编译和烧录

安装 **CMake 3.22 或更高版本**、**Ninja** 和 **Arm GNU Toolchain**，确保终端能找到 `cmake`、`ninja`、`arm-none-eabi-gcc` 和 `arm-none-eabi-g++`。仓库已包含 HAL、FreeRTOS、LVGL 和生成的界面代码。

在仓库根目录执行以下命令，一次构建两个内核。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

| 内核 | 固件 | Flash 起始地址 | Debug 构建占用的 Flash |
| --- | --- | --- | ---: |
| Cortex-M7 | `CM7/build/Dashboard_CM7.elf` | `0x08000000` | 445.4 KiB |
| Cortex-M4 | `CM4/build/Dashboard_CM4.elf` | `0x08100000` | 54.4 KiB |

上表数据来自 Arm GNU 14.3.1 的链接报告，随代码和工具链变化。用支持 STM32H757 的下载工具按 ELF 中的地址写入两份固件，完成后复位整板。修改共享结构体时，两核应从同一版本重新构建和烧录。

### 3. 验证仪表

1. 上电后让摇杆回中、拨挡开关置于中位，确认屏幕显示 N，指针归零。
2. 切到 D 挡，缓慢前推摇杆，观察 `TRIP` 电压、D 挡指示灯和表针。回中后再后拉，比较滑行和制动时的回落速度。
3. 切到 R 挡，前推仍然加速，方向由挡位表示。切回 N 挡，目标转速与模拟车速归零。
4. 依次点按左、右、右转向按键，观察左闪、右闪、关闭三个状态。

## 双核架构

```mermaid
flowchart TB
    subgraph M4["Cortex-M4 · FreeRTOS"]
        ADC["ADC1 + DMA"] --> A["ADCTask · 滤波与转速映射"]
        K["KeyTask · 扫描与消抖"] -->|KeyQueue| L["LedTask · 挡位灯与转向灯"]
        C["CANTask · 指令打包与反馈解析"] -->|0x123| F["FDCAN1"]
        F -->|0x124 · FIFO0 中断| Q["CanRxQueue"]
        Q --> C
        C --> R["rx_frame · 电机反馈"]
    end
    K --> S["SRAM4 · shared_data_t"]
    L --> S
    A --> S
    S -->|挡位与目标转速| C
    subgraph M7["Cortex-M7 · LVGL"]
        U["custom.c · 表针、挡位与转向箭头"] --> D["RGB565 局部双缓冲"]
        D --> P["SPI4 DMA · ST7789V"]
    end
    S --> U
```

M7 启动时初始化 SRAM4 中的 [共享数据](System/shared_data.h)，再通过 HSEM 唤醒 M4。运行期间 M4 更新输入和灯光状态，M7 在主循环调用 LVGL。两个消息队列都位于 M4 内部。

| M4 任务 | 调度方式 | 处理内容 |
| --- | --- | --- |
| [KeyTask](APP/Tasks/key_app.c) | 每 5 ms | 独立扫描四路输入，电平稳定 20 ms 后更新状态，向队列发送按下或释放事件 |
| [LedTask](APP/Tasks/led_app.c) | 按键事件或闪烁超时 | 控制实体灯，将实际亮灭状态写入共享区 |
| [ADCTask](APP/Tasks/adc_app.c) | 约每 10 ms | 读取 30 点 DMA 均值，经过系数 0.25 的一阶低通滤波，再按中心死区映射转速与制动开度 |
| [CANTask](APP/Tasks/can_app.c) | 每 20 ms | 尝试发送最新指令，从接收队列取出完整报文并解析 |

显示端使用两块 `320 × 12` 像素的 RGB565 缓冲区，共占 **15 KiB**。一块由 SPI4 DMA 发送，另一块供 LVGL 绘制。[显示移植层](Components/Display/LCD/lv_port_h757.c) 只统计实际完成更新的帧，静止画面下 FPS 降低属于正常现象。

## CAN 报文与联调

FDCAN1 工作在普通模式，使用 **经典 CAN、500 kbit/s、11 位标准数据帧**。以下方向均以仪表盘为基准，多字节字段采用小端序，字节从 0 开始编号。

| ID | 方向 | 长度 | 字节 | 字段 |
| --- | --- | --- | --- | --- |
| `0x123` | 发送 | 4 | 0～1 | 目标转速，`uint16_t`，0～300 rpm |
| | | | 2 | 挡位触点位图，`00` 为 N，`01` 为 D，`02` 为 R，`03` 为双触点同时接通 |
| | | | 3 | 8 位计数器，成功加入发送队列后递增，255 的下一个值为 0 |
| `0x124` | 接收 | 8 | 0～1 | 实际转速，`int16_t`，单位 rpm，符号表示方向 |
| | | | 2～3 | 母线电压，`uint16_t`，每单位 0.01 V |
| | | | 4～7 | 累计机械圈数，`uint32_t` |

双触点同时接通时，屏幕显示 N，目标转速强制为零，报文保留原始挡位值 `03`。摇杆后拉产生的制动开度仅用于表针动画，当前 `0x123` 没有独立的制动字段。

### 使用 PCAN-View 测试

1. 确认 [`CAN_TEST_ENABLE`](APP/Tasks/can_app.h) 为 `1U`。设为 `0U` 时 M4 会挂起 CAN 任务，方便独立调试仪表。修改后重新构建并烧录 M4。
2. 在台架上只连接仪表盘和 USB-CAN，检查总线两端的终端电阻。将 PCAN-View 设为 500 kbit/s，关闭 Listen-Only，接收过滤范围包含 `0x123`。
3. 观察接收区的 `0x123`。仪表主动发送该帧，电脑端保持该 ID 停发即可。

| 操作 | 预期报文 | 含义 |
| --- | --- | --- |
| N 挡前推 | `00 00 00 XX` | 目标转速保持 0 |
| D 挡前推到 150 rpm | `96 00 01 XX` | `0x0096` = 150 |
| D 挡前推到底 | `2C 01 01 XX` | `0x012C` = 300 |
| R 挡前推到底 | `2C 01 02 XX` | 转速大小相同，方向改变 |

`XX` 为计数器。测试接收时，用 PCAN-View 发送一帧 `0x124`，数据填入 `C8 00 B0 04 10 27 00 00`。在 M4 调试器中查看 [`rx_frame`](APP/Tasks/can_app.c)，应读到 **200 rpm、12.00 V、10 000 圈**。

如果挡位和计数都在变，前推时前两个字节却始终为 `00 00`，请检查 `TRIP` 电压是否随摇杆升高，再确认烧录的 M4 固件在 `can_proc()` 中将 `SHARED_DATA.target_rpm` 写入了发送帧。

## 开发入口

| 需要调整的内容 | 文件 |
| --- | --- |
| 外设、引脚、时钟、DMA | [Dashboard.ioc](Dashboard.ioc) |
| 任务创建、队列容量和调度周期 | [freertos.c](CM4/Core/Src/freertos.c) |
| 摇杆中心与死区、最大转速 | [adc_app.c](APP/Tasks/adc_app.c) · [shared_data.h](System/shared_data.h) |
| 表针角度、滑行与制动、文字和箭头 | [custom.c](Middlewares/MyUI/custom/custom.c) · [M7 主循环](CM7/Core/Src/main.c) |
| LVGL 配置、DMA 缓冲区布局 | [lv_conf.h](CM7/Core/Inc/lv_conf.h) · [lcd_dma.ld](CM7/lcd_dma.ld) |
| CAN 过滤、收发与协议 | [can.c](BSP/CAN/can.c) · [can_app.c](APP/Tasks/can_app.c) |

## 后续计划

- [ ] 将实际转速、母线电压和累计圈数接入 M7，增加反馈超时提示与故障记录。
- [ ] 实现 ISO-TP 和 UDS，支持读取仪表数据与故障码，再接入 DoIP。
- [ ] 实现双核固件的 A/B 升级、签名验证、启动确认与失败回滚。

## 许可

项目许可见 [MIT License](LICENSE)。第三方库及 GUI Guider 生成文件的使用条款见各自的许可文件和源码声明。
