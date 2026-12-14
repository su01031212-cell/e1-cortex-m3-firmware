# E1 — Cortex-M3 裸机固件（MPS2 AN385）

Quarkslab 实习题 E1 的提交。目标板：ARM MPS2 AN385（Cortex-M3），运行在 QEMU 的
`mps2-an385` 机器上。全部代码手写：不使用厂商 SDK、HAL、IDE 启动文件，也不使用 RTOS；
输出只走板载 CMSDK APB UART0，不使用半主机。

固件上电后打印启动信息，然后执行 **三个互相独立的检查**，判断当前是模拟器（QEMU）
还是真实芯片，并把读到的原始数值和判断一起打印出来。

## 目录

```
Makefile                 build / run / capture / clean
linker.ld                存储布局，异常向量表放在 0x00000000
src/startup.s            向量表（16 个异常 + 32 个中断）与 Reset_Handler
src/main.c               横幅、启动信息、调用检查、死循环
src/uart.c / uart.h      CMSDK APB UART0 轮询驱动 + 十六进制/十进制输出
src/checks.c / checks.h  三个检查与最终判定
src/handlers.c           异常处理（HardFault 打印标记）
include/mps2_an385.h     手写寄存器定义（SCB、DWT、SysTick、UART、SCC）
tools/capture.py         供 make capture 使用的小工具
artifacts/firmware.elf   编译产物（证据）
artifacts/uart.txt       在 QEMU 上抓到的 UART 输出（证据）
docs/probe-rejected.log  一次性的探测固件原始日志（用来筛选检查项）
```

## 提交清单

| 要求 | 位置 |
|---|---|
| 源码 | `src/`、`include/` |
| Makefile（`make run` 完成构建并运行） | `Makefile` |
| ELF 文件 | `artifacts/firmware.elf` |
| 启动过程 / 检查原理 / 实测与预期值 / 失败尝试 / 工具与 AI | 本文件、`README.md` |
| 原始证据 | `artifacts/uart.txt`、`docs/probe-rejected.log` |

## 环境

* Arm GNU Toolchain（`arm-none-eabi-gcc`）——用 13.2.rel1（gcc 13.2.1）测试
* QEMU 的 `mps2-an385` 机器——用 10.2.0 测试
* GNU make——用 4.4.1 测试
* POSIX 风格的 shell（Makefile 里用了 `mkdir -p`、`rm -rf`；Windows 请在 Git Bash / MSYS2 / WSL 里运行）
* 可选：Python 3（`make capture` 用）

```sh
make              # 生成 build/firmware.elf
make run          # qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/firmware.elf
make capture      # 跑 3 秒，打印 UART 日志后退出
make clean
```

`make run` 会一直运行（固件最后是死循环，裸机程序通常如此），按 **Ctrl-A** 再按 **X** 退出。
`make capture` 是非交互版本，`artifacts/uart.txt` 就是它抓的。

## 运行演示

![演示](docs/demo.gif)

以上是 `artifacts/uart.txt` 中实际输出的终端回放；本机执行 `make run` 可实时复现。

## 启动过程

1. **复位**：Cortex-M3 从 `0x00000000` 取初始栈指针，从 `0x00000004` 取复位向量。
   链接脚本把 `.isr_vector` 放在最前面，因此向量表就在 0 地址。
   * `vector[0]` = `_estack` = `0x20400000`（SSRAM2 顶部）
   * `vector[1]` = `Reset_Handler | 1`（Thumb 位），日志里看到的是 `0x000000C1`
2. **Reset_Handler**（`src/startup.s`）：
   * 把 `.data` 从 SSRAM1 里的加载地址复制到 SSRAM2 的运行地址（`_sidata` → `_sdata.._edata`）；
   * `.bss` 清零（`_sbss.._ebss`）；
   * 写 `SCB->VTOR = &g_vectors`；
   * 调用 `main()`。
3. **main()**：初始化 UART0（`BAUDDIV=16`，`CTRL=1` 打开发送），打印横幅和启动信息
   （当前 MSP、VTOR、vector[0]、vector[1]），执行三个检查，打印结果，然后进入 `for(;;)`。
4. **异常**：`HardFault_Handler` 打印 `[HARDFAULT]` 后停机；其余异常和中断都落到 `Default_Handler`。

`linker.ld` 的存储布局：

| 区域 | 地址 | 大小 | 内容 |
|---|---|---|---|
| SSRAM1（`CODE`） | `0x00000000` | 4 MB | `.isr_vector`、`.text`、`.rodata`，以及 `.data` 的加载镜像 |
| SSRAM2（`RAM`）  | `0x20000000` | 4 MB | `.data`、`.bss`、栈（`_estack = 0x20400000`） |

向量表用 `KEEP(*(.isr_vector))` 保住，避免被链接器优化掉。

## UART（不使用半主机）

CMSDK APB UART0 的基址是 `0x40004000`，驱动只用到：

| 偏移 | 寄存器 | 用途 |
|---|---|---|
| `0x00` | `DATA` | 写入一个字节发送 |
| `0x04` | `STATE` | bit0 = 发送缓冲满 |
| `0x08` | `CTRL` | bit0 = 发送使能 |
| `0x14` | `BAUDDIV` | 设为 16 |

`uart_putc()` 先轮询 `STATE` 直到不忙，再写 `DATA`。全程没有 `bkpt 0xAB` 之类的
半主机调用，QEMU 也没有加 `-semihosting`。

## 三个检查

题目要求至少两种独立检查。这里做了三个，各自读取不同类型的硬件资源。

### 检查 1 —— CPUID（`SCB->CPUID`，`0xE000ED00`）

CPUID 里有实现者、部件号（0xC23 = Cortex-M3）、修订号。修订号由芯片决定，改不了。

* QEMU 的 `cortex-m3` 模型读出 **`0x410FC231`**，即 Cortex-M3 **r0p1**
* MPS2 AN385 的 FPGA 镜像里的 Cortex-M3 是 **r2p0**，CPUID 为 **`0x412FC230`**

判定：等于 QEMU 的值 → 模拟器；是别的 Cortex-M3 修订 → 真实芯片；否则不确定。

### 检查 2 —— DWT 周期计数器（`DWT`，`0xE0001000`）

`DWT->CTRL` 的 bit0（`CYCCNTENA`）使能 32 位周期计数器 `DWT->CYCCNT`。
真实 Cortex-M3 上它每个内核时钟加一；在 1000 次空循环前后各读一次，差值应大于 0。

QEMU 没有实现 DWT：`DWT->CTRL` 读回 `0x00000000`，前后两次 `CYCCNT` 都是
`0x00000000`，差值 0 → 模拟器。

### 检查 3 —— CoreSight ROM 表（`0xE00FF000`）

真实 Cortex-M3 在 `0xE00FF000` 有一张 CoreSight ROM 表，用来列出调试组件；
表的条目非零，`0xE00FFFD0` 起的组件 ID 也是标准的，ARM 组件的 `CID0` 是 `0x0D`。

QEMU 读出来全是 `0x00000000`（条目、`CID0`、`PID0`）→ 模拟器。

### 判定逻辑

每个检查投 EMULATOR / REAL HARDWARE / UNKNOWN 一票，最终按多数；票数打平或互相矛盾
就报 UNKNOWN，不硬猜。

## 实测值（QEMU）与预期值（真实 AN385）

环境：QEMU 10.2.0（`-M mps2-an385 -cpu cortex-m3`），Windows 11，Arm GNU Toolchain 13.2.rel1。
完整日志见 `artifacts/uart.txt`。

| # | 检查 | 地址 | QEMU 实测 | 真实 AN385 预期 | 判定 |
|---|---|---|---|---|---|
| 1 | `SCB->CPUID` | `0xE000ED00` | `0x410FC231`（r0p1） | `0x412FC230`（r2p0） | 模拟器 |
| 2 | 使能后的 `DWT->CTRL` | `0xE0001000` | `0x00000000` | bit0 置位 | 模拟器 |
| 2 | 循环前后 `DWT->CYCCNT` | `0xE0001004` | `0x00000000` / `0x00000000`，差 0 | 递增 | 模拟器 |
| 3 | ROM 表 entry0 / entry1 | `0xE00FF000` / `0xE00FF004` | `0x00000000` / `0x00000000` | 非零 | 模拟器 |
| 3 | ROM 表 `CID0` | `0xE00FFFD0` | `0x00000000` | `0x0D` | 模拟器 |

最终输出：

```
[probe 1] CPUID ...            verdict = EMULATOR
[probe 2] DWT cycle counter... verdict = EMULATOR
[probe 3] CoreSight ROM table  verdict = EMULATOR
==================== RESULT ====================
    votes for EMULATOR : 3 / 3
    votes for HARDWARE : 0 / 3
    FINAL              : EMULATOR (QEMU) - not real silicon
```

预期值的依据是 ARM Cortex-M3 TRM（DDI 0337）和 ARM MPS2 TRM（100112）：CPUID 的
修订号是内核属性，DWT 是 Cortex-M3 调试系统的一部分，ROM 表是标准 CoreSight 发现表。
换成其他修订的 Cortex-M3 时，检查 1 的具体数值可能不同，但检查 2、3 不受影响。

## 失败 / 放弃的尝试

同一次 QEMU 上试过、后来放弃的判据（数值均为实测）：

| 候选 | QEMU 实测 | 为什么放弃 |
|---|---|---|
| SCS 的 `PID4/PID0/CID0`（`0xE000EFD0`、`0xE000EFE0`、`0xE000EFF0`） | `0x00` / `0x00` / `0x0D` | QEMU 把 `CID0` 正确实现成了标准的 `0x0D`，和真实 ARM 组件一样，区分不了 |
| CMSDK UART 的 ID 寄存器（`0x40004FD0`、`0x40004FE0`、`0x40004FF0`） | `0x04` / `0x21` / `0x0D` | QEMU 忠实实现了标准 PrimeCell/CMSDK ID，没有差异 |
| `SYST_CALIB`（`0xE000E01C`） | `0x0000270F`（9999） | `TENMS` 在真实芯片上是实现相关的，没有 AN385 的公开预期值，不能当硬判据 |
| MPS2 SCC（`0x4002A000`） | 偏移 0 读 `0x00000000`，其他偏移 `0xFFFFFFFF` | SCC 的寄存器/ID 值缺少可用文档，无法给出预期值，结论不确定 |
| `0x40000000`（MPS2 系统控制器） | `0x00000000` | 同上，没有可靠预期值 |
| 用半主机（`BKPT 0xAB`）做检测 | — | 题目禁止，也没必要 |

失败的共同点：QEMU 对**有文档的外设 ID 寄存器**实现得很忠实，靠它们分不出模拟器；
最终采用的三个检查，读的是 QEMU 没有实现的调试/CPU 属性资源。

## 工具与 AI

* **工具链**：Arm GNU Toolchain 13.2.rel1（`arm-none-eabi-gcc 13.2.1`）、GNU make 4.4.1
* **模拟器**：QEMU 10.2.0（`qemu-system-arm -M mps2-an385 -cpu cortex-m3`）
* **主机**：Windows 11 + PowerShell；最终抓日志用 `-serial file:build/uart.txt`
* **AI 辅助**：用 AI 助手梳理检查方案、审阅启动/链接代码、排查输出格式问题。
  本 README 里的所有实测数值都来自上面这个 QEMU 的真实运行，没有编造。

## 参考

* ARM Cortex-M3 Technical Reference Manual, DDI 0337（CPUID、DWT、ROM 表）
* ARM MPS2 and MPS2+ Technical Reference Manual, 100112（存储布局、UART、SCC）
* QEMU 文档 `docs/system/arm/mps2.rst`（mps2-an385 机器、UART 分配、映射说明）
* CMSDK APB UART 寄存器定义（DATA/STATE/CTRL/BAUDDIV）

## AI 交流记录

本次任务中与 AI 的真实对话节选（文字取自对话原文，按原文排版为图片）：

![AI 对话 1](docs/ai-1.png)

![AI 对话 2](docs/ai-2.png)

![AI 对话 3](docs/ai-3.png)
