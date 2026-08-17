# SuperCap

本仓库保存基于 STM32G474RETx 的超级电容控制器固件、硬件资料和验证脚本。固件使用
FDCAN 与底盘通信，采集输入、输出和电容侧电气量，在 20 kHz 控制周期中计算 Buck-Boost
PWM，并通过 UART5 DMA 接收裁判系统数据。

## 目录

- `firmware/code -g474`：STM32CubeMX 工程和 Keil MDK 工程。
- `firmware/code -g474/USER`：项目自研模块。
- `firmware/code -g474/Drivers/CMSIS`：构建前按下文恢复的第三方依赖，不纳入 Git。
- `asserts`：README 使用的硬件图片。
- `hardware`：原理图、PCB 压缩包、数据手册和参考资料。

## 硬件设计

硬件采用上下板堆叠结构。上板负责 STM32G474 控制、信号采样、通信和辅助电源，下板负责
Buck-Boost 功率级和母线电容。接口沿板边布置，方便接入输入、输出、超级电容和调试设备。

<p align="center">
  <img src="asserts/实物图.jpg" alt="超级电容控制器实物图" width="85%">
</p>

<table>
  <tr>
    <th width="50%">上板 PCB</th>
    <th width="50%">上板原理图</th>
  </tr>
  <tr>
    <td align="center"><img src="asserts/上板PCB.png" alt="上板 PCB 布局" width="100%"></td>
    <td align="center"><img src="asserts/上板原理图.png" alt="上板原理图" width="100%"></td>
  </tr>
  <tr>
    <th width="50%">下板 PCB</th>
    <th width="50%">下板原理图</th>
  </tr>
  <tr>
    <td align="center"><img src="asserts/下板PCB.png" alt="下板 PCB 布局" width="100%"></td>
    <td align="center"><img src="asserts/下板原理图.png" alt="下板原理图" width="100%"></td>
  </tr>
</table>

## 代码结构

`app.c` 是应用组合根，持有唯一的应用实例并连接 HAL 回调。业务模块通过显式上下文传递
状态；PID、软件滤波、CAN 编解码和 CRC 等逻辑可脱离 HAL 测试。HAL、CMSIS 和 CubeMX
生成区保持供应商原有风格，自研 `USER` 代码由 `.clang-format` 统一格式。

```text
 CubeMX main / IRQ / HAL callbacks
                |
                v
        +----------------+
        | app.c: App     |  唯一组合根和 HAL 适配层
        +---+--------+---+
            |        |
       +----v---+ +--v-------------+
       | Power  | | PowerScheduler |
       +----+---+ +--------+--------+
            |              |
       +----v----+     +---v----------+
       | PID /   |     | SuperCapComm |
       | filters |     | CAN codec    |
       +---------+     +--------------+
            |
       +----v----------+
       | RefereeSystem |  UART DMA FIFO、CRC、协议状态
       +---------------+
```

公开头文件不导出可写业务全局变量。由于 STM32 HAL 回调没有用户上下文参数，`app.c` 保留
一个文件内私有的 `static App` 实例；OLED 显存和 CRC 查找表也只在各自实现文件内可见。

## 开发环境

完整固件构建使用 Keil MDK-ARM 与 ARM Compiler 5。仓库内验证脚本还需要 PowerShell、
ClangFormat、GNU Arm Embedded GCC 和本机 C 编译器 `gcc`。已验证的固件目标如下：

| 项目 | 配置 |
| --- | --- |
| MCU | STM32G474RETx，Cortex-M4F，170 MHz |
| Keil 编译器 | ARMCC 5.06 update 7 |
| STM32CubeG4 | v1.5.2（与 `SuperCap.ioc` 一致） |
| CMSIS Core | 5.3 |
| STM32G4 Device CMSIS | 1.2.3 |
| 快速控制周期 | TIM7，20 kHz |
| 慢速调度周期 | TIM2，2 kHz |
| CAN 接收 / 发送 ID | `0x111` / `0x112` |
| 当前校准板号 | `BOARD_NUMBER = 5` |
| 输出文件 | `MDK-ARM/SuperCap/SuperCap.axf`、`SuperCap.hex` |

## 恢复 CMSIS 依赖

为减少仓库体积，`firmware/code -g474/Drivers/CMSIS` 不纳入 Git。构建前需要从
[STM32CubeG4 v1.5.2](https://github.com/STMicroelectronics/STM32CubeG4/tree/v1.5.2)
恢复该目录。这个版本与工程 `.ioc` 中声明的 `STM32Cube FW_G4 V1.5.2` 匹配，并包含工程
使用的 CMSIS Core 和 STM32G4 Device CMSIS。

在仓库根目录运行：

```powershell
git clone --recursive --depth 1 --branch v1.5.2 `
  https://github.com/STMicroelectronics/STM32CubeG4.git `
  .deps/STM32CubeG4

New-Item -ItemType Directory -Force `
  '.\firmware\code -g474\Drivers\CMSIS' | Out-Null

Copy-Item -Recurse -Force `
  '.deps\STM32CubeG4\Drivers\CMSIS\*' `
  '.\firmware\code -g474\Drivers\CMSIS'
```

必须保留 `--recursive`：STM32G4 Device CMSIS 在官方仓库中是 Git 子模块。直接下载仓库
ZIP 不会包含完整的子模块内容。`.deps` 和目标 CMSIS 目录都已加入 `.gitignore`，不会被
提交。

复制后可检查关键头文件是否存在：

```powershell
Test-Path '.\firmware\code -g474\Drivers\CMSIS\Include\core_cm4.h'
Test-Path '.\firmware\code -g474\Drivers\CMSIS\Device\ST\STM32G4xx\Include\stm32g474xx.h'
```

两条命令都应输出 `True`。如果本机已经通过 STM32CubeMX 安装了 STM32CubeG4 v1.5.2，
也可以从 CubeMX 的本地软件包中复制整个 `Drivers/CMSIS` 目录到上述目标位置。不要混用
其他版本，以免设备头文件、启动代码和 ARMCC5 工程的目录结构不一致。

## 构建固件

用 Keil 打开：

```text
firmware/code -g474/MDK-ARM/SuperCap.uvprojx
```

选择 `SuperCap` target 后执行 Build。命令行环境已把 `UV4.exe` 加入 `PATH` 时，也可从仓库
根目录运行：

```powershell
UV4.exe -b '.\firmware\code -g474\MDK-ARM\SuperCap.uvprojx'
```

成功构建会在 `firmware/code -g474/MDK-ARM/SuperCap` 生成 AXF 和 HEX。

## 运行检查

从仓库根目录运行全部自动检查：

```powershell
.\firmware\scripts\test_firmware.ps1
```

该入口依次执行：

- 23 个 `USER` C/C 头文件的格式检查。
- 公开全局状态和纯逻辑模块依赖边界审计。
- 12 个自研和 Core 集成源文件的 ARM 目标语法检查。
- PID、窗口滤波和低通滤波测试。
- CAN 载荷编解码测试。
- 裁判系统 FIFO、CRC 和数据帧解析测试。
- 功率调度、CAN 超时和输出启停测试。

只检查或修复格式时运行：

```powershell
.\firmware\scripts\format_firmware.ps1 -Check
.\firmware\scripts\format_firmware.ps1
```

格式脚本只处理 `firmware/code -g474/USER`，不会改写 HAL、CMSIS 或 CubeMX 生成文件。

## 修改控制配置

板号、开环模式、低通滤波、预校准和软启动时间位于
`firmware/code -g474/USER/power_calc.c` 文件顶部。修改 `BOARD_NUMBER` 前应确认对应板卡的
五路 ADC 校准数据；不要把其他板卡的校准值直接用于当前硬件。CAN ID 在
`firmware/code -g474/USER/app.c` 中配置。时钟、DMA、ADC、HRTIM 和定时器参数由
`SuperCap.ioc` 管理，重新生成代码时只在 CubeMX 标记的 `USER CODE` 区域保留手写集成代码。

新增有状态模块时，把状态放入模块上下文结构体，由 `App` 持有实例，并通过函数参数传入。
硬件句柄和寄存器访问留在适配层；纯算法模块不要包含 HAL 头文件。函数和文件使用
`snake_case`，类型使用 `PascalCase`，宏使用 `UPPER_SNAKE_CASE`。

## 下载与实板验收

连接 ST-LINK 后，在 Keil 中选择与目标板一致的调试器和 Flash Download Algorithm，再执行
Download。首次上电或更换板号后检查以下行为：

- OLED 和各外设初始化成功，程序没有进入 `Error_Handler`。
- TIM7 保持 20 kHz 控制中断，TIM2 保持 2 kHz 调度中断。
- FDCAN2 能接收 ID `0x111`，并周期发送 ID `0x112`。
- UART5 DMA 能接收并解析有效裁判系统帧。
- 机器人 HP 为零、CAN 超时或输入电压低于 16 V 时关闭 PWM；条件恢复后重新启动。
- Buck-Boost PWM 波形、死区、采样值和电流方向与目标板硬件一致。

自动测试和 Keil 构建不能替代高功率实板测试。接入电容和负载前应使用限流电源，并先在低压、
低占空比条件下确认采样极性和 PWM 波形。
