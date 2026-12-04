# USB Pocket Console · RA6M5 固件

开发过程、故障根因与实板验证结果见英文记录：[DEVELOPMENT_LOG.txt](DEVELOPMENT_LOG.txt)。

Wendell 的 USB Pocket Console 学习与开发工程：从 SPI LCD 驱动、五向按键，到一个运行在 128×150 小屏幕上的轻量 UI，逐步搭建可扩展的便携控制台。

当前采用 **C 语言、Renesas FSP、裸机主循环**。显示部分使用自编绘图与页面管理代码，未引入 LVGL。工程也保留了驱动学习过程中的屏幕测试、壁纸和动画示例。

仓库：[Wendellee/USB-Pocket-Console](https://github.com/Wendellee/USB-Pocket-Console) · 固件分支：[`release`](https://github.com/Wendellee/USB-Pocket-Console/tree/release)。分支名称不表示 USB 功能已全部完成。

## 当前进度

| 部分 | 当前能力 |
| --- | --- |
| LCD | ST7735S 命令/数据传输、窗口设置、RGB565 像素与矩形填充、固定竖屏初始化 |
| 输入 | 五路外部中断、软件消抖、按下/释放/单击/长按/连发事件、事件队列 |
| 字体 | Arial Bold Italic，11/12/28px，ASCII 32～126，4bit 灰度字模 |
| UI | 文本标签、列表菜单、五行可视窗口、页面历史、返回时恢复选择、局部刷新 |
| 示例 | Wendell 显现与字幕弹入动画、三张壁纸、屏幕测试 |
| 设置 | 壁纸、动画开关与预览、恢复默认；仅保存在 RAM |
| 图标横滑菜单 | 已预留菜单样式和图标字段，界面显示开发中，尚无图标渲染器 |
| QSPI / littlefs | W25Q64 单线 10MHz 实板擦写已通过；littlefs 实板格式化、三轮大容量读写及重启后小/大文件复验已通过；完全断电条件未在日志中记录 |
| USB HID | 标准三字节 Boot Mouse、描述符/类请求、五向键移动与左键点击、状态页和 RTT；构建/模拟通过，Windows 11 实板待验证 |
| USB CDC / SD 读卡器 | 已有页面入口与占位操作，尚未连接实际功能驱动 |

LCD 图片显示及 `SWD_Check` 下载方式已有实板反馈；五键、菜单和后续功能仍应在目标板逐项验证。模拟测试通过不代表外设时序、接线和全部实板交互均已验证。

## 快速开始

```sh
git clone --branch release git@github.com:Wendellee/USB-Pocket-Console.git
```

开发环境以当前工程配置为准：

- MCU：Renesas **R7FA6M5BH3CFB**，Arm Cortex-M33。
- IDE / SDK：e² studio 2026-07、FSP 6.6.0。
- 编译器：Arm GNU Toolchain 13.2.Rel1，硬浮点配置。
- 调试器：J-Link，SWD。

1. 在 e² studio 中通过 **Existing Projects into Workspace** 导入包含 `.project` 的工程目录。
2. 检查编译器安装位置和工程路径。已提交的构建、调试文件包含开发机的绝对路径，换电脑后需要调整。
3. 选择 **Debug** 构建配置并 Build Project。主固件为 `Debug/261023_ra6m5.elf`，同时生成 `.srec` 和 `.map`。
4. 当前板卡使用 **`261023_ra6m5 SWD_Check`** 启动配置下载。开场动画结束后进入首页，短按中键可跳过开场动画。

`makefile.defs` 为用户维护的构建扩展，补充应用源码发现、目录创建和新增 FSP 模块编译。工具链和 make 已加入环境后，也可在工程根目录运行 `make -C Debug -j4 all`。它依赖 IDE 生成的构建文件；迁移电脑时优先通过 IDE 重新构建。

### 已知下载问题

原 `261023_ra6m5 Debug_Flat` 配置启用了自动设置 TrustZone 边界，现场出现过 SCI Boot 通信失败和 `failed to download`。关闭自动设置边界后，**同一份固件恢复下载**，对应配置保存在 `261023_ra6m5 SWD_Check.launch`。

该配置仅跳过启动时的自动分区设置，不会关闭 MCU 的 TrustZone，也不能代替新芯片所需的初始化。原配置此前能正常使用的原因尚未完全查明。遇到下载失败应先核对启动配置、目标 ELF 和完整控制台日志，不应只根据一条 SCI 报错就判断代码或硬件损坏。

`Debug/button_test.elf`、`splash_test.elf`、`ui_test.elf` 是 PC 模拟测试程序，**不要作为主固件烧录**。

## 工程结构

```text
.
├── configuration.xml           # FSP：时钟、引脚、外设和中断配置
├── ra/                         # FSP 驱动、BSP、CMSIS
├── ra_cfg/                     # FSP 生成的配置头文件
├── ra_gen/                     # FSP 生成的入口、外设实例、引脚和向量
├── script/                     # 链接脚本入口
├── src/
│   ├── hal_entry.c             # 应用入口、事件消费、动画/UI 调度、状态灯
│   ├── hal_warmstart.c         # BSP 启动钩子，打开 IOPORT
│   ├── board/
│   │   ├── lcd/lcd_port.c,h    # RA SPI / GPIO / 延时适配
│   │   ├── keys/              # 引脚映射、ICU、SysTick、GPIO 读取
│   │   ├── flash/             # FSP QSPI 与 /WP 适配
│   │   ├── debug/             # SEGGER RTT
│   │   ├── usb/               # FSP USB 事件、EP0 与异步发送缓冲区
│   │   └── service/           # 同步等待期间的协作服务钩子
│   ├── components/
│   │   ├── button/            # 独立按键状态机与对象
│   │   ├── lcd/               # ST7735 协议、面板参数和初始化
│   │   ├── flash/             # W25Q64 芯片命令
│   │   ├── storage/           # littlefs 块适配
│   │   └── usb_hid/           # USB 身份、描述符和纯 C HID 协议
│   ├── app/
│   │   ├── app_keys.c,h        # 五个按键对象、事件队列和统计
│   │   ├── app_ui.c,h          # 输入映射、页面效果与绘制调度
│   │   ├── app_hid.c,h         # HID 状态、报告队列与鼠标操作
│   │   ├── app_storage.c,h     # 文件系统服务
│   │   ├── storage_stress.c,h  # 手动大容量测试
│   │   └── demos/             # 屏幕/按键/开场示例及图片数组
│   └── ui/
│       ├── core/              # 页面类型、导航、设置与运行状态
│       ├── pages/ui_pages.c   # 页面内容、菜单项和操作定义
│       ├── widgets/           # label、menu 绘制
│       └── gfx/               # 字体度量、逐行渲染、LCD 文本输出
│           └── fonts/         # 三种字号及统一访问接口
├── assets/                    # 图片源素材、动画和菜单预览
├── tools/                     # PC 端字模、图片、IRQ 配置辅助脚本
├── tests/                     # ARM 模拟测试源码、链接脚本与运行器
├── makefile.defs               # 用户维护的构建补充
└── Debug/                     # 构建产物、调试分区信息和测试依赖
```

应用开发主要修改 `src/`。FSP 配置优先修改 `configuration.xml`，再生成工程内容；不要把长期维护的业务逻辑放入 `ra_gen/`。根目录的历史 `lcd/` 不是当前显示模块的源码入口，当前实现位于 `src/board/lcd/` 和 `src/components/lcd/`。

## 系统整体框架

```mermaid
flowchart TD
    Entry[hal_entry 主循环] --> Keys[app_keys 事件队列]
    Entry --> AppUI[app_ui 输入与显示调度]
    Entry --> HIDApp[app_hid 鼠标状态和报告队列]
    HIDApp --> HIDProtocol[hid_mouse 纯 C 请求与报告]
    HIDApp --> USBPort[usb_port FSP USBFS 适配]
    USBPort --> USBFSP[FSP USB Basic + PHID]
    AppUI --> HIDApp
    Entry --> StorageApp[app_storage 文件服务]
    StorageApp --> LFS[littlefs + 块适配]
    LFS --> W25[W25Q64 + QSPI 端口]
    AppUI --> Manager[ui_manager 页面状态与导航]
    Manager --> Pages[ui_pages 页面数据]
    AppUI --> Widgets[label / menu 控件]
    AppUI --> Demos[开场动画 / 壁纸 / 屏幕测试]
    Widgets --> Gfx[字体与逐行文本绘制]
    Gfx --> LCD[st7735P3 命令与像素输出]
    Demos --> LCD
    LCD --> Port[lcd_port SPI / GPIO / 延时]
    Port --> FSP[FSP 与 MCU 外设]
    Keys --> Button[button 按键状态机]
    Button --> KeyPort[key_port GPIO 与时间接口]
    KeyPort --> FSP
```

### 启动和调度

`Reset_Handler → SystemInit / R_BSP_WarmStart → main → hal_entry`。WarmStart 在相应启动阶段打开 IOPORT；应用随后初始化 LCD 面板、启动动画、初始化五键和 UI 管理器。

主循环消费按键事件，更新动画或页面，并维护诊断灯。没有 RTOS。动画使用时间戳推进状态，不为整个动画持续阻塞主循环；但每次 LCD SPI 写入仍为**同步等待完成**，所以单次绘制耗时会影响主循环响应。

### 两条关键数据流

**输入链路：** 外部 IRQ 记录边沿提示 → SysTick 每 1ms 计时、每 5ms 调用服务 → `button_process()` 对有提示或仍活跃的对象采样、消抖并生成事件 → `app_keys` 入队 → 主循环调用 `app_ui_handle_event()`。

外部 IRQ 回调只记录提示与计数；按键处理和入队发生在 SysTick 服务上下文。LCD 绘制始终放在主循环，不能放入上述中断路径。

**显示链路：** 页面/控件或 demo → `gfx_text` / `st7735P3` → `lcd_port_spi_write()` → FSP `R_SPI_Write()` → SPI 中断回调记录完成状态。命令和数据共用 SPI 写入接口，由 D/C 电平区分。

`set_window()` 设置 CASET/RASET 范围；像素写入还需要 RAMWR。RGB565 一个像素占两字节，发送顺序为高字节在前。

## 硬件适配与配置依据

### LCD

| 信号 | 当前软件映射 | 依据 |
| --- | --- | --- |
| MCU | R7FA6M5BH3CFB | `configuration.xml` |
| SPI | SPI0，实例 `g_spi_lcd` | `ra_gen/hal_data.c` |
| SCK | P702 / RSPCKA | FSP 引脚配置 |
| MOSI | P701 / MOSIA | FSP 引脚配置 |
| CS | P703，软件 GPIO 控制 | `board/lcd/lcd_port.c` |
| D/C | P406，低为命令、高为数据 | `board/lcd/lcd_port.c` |
| RST | P405，低有效 | `board/lcd/lcd_port.c` |
| BLK | 当前没有背光 GPIO 控制接口 | 不能据此确定物理接线，需核对硬件原理图 |

当前 SPI 为 1MHz、Mode 0、MSB first，端口按 8bit 数据传输。FSP 同时配置了 P700/MISO，但当前 LCD 显示路径不读取屏幕。

面板参数集中在 `lcd_panel_config.h`：128×150、X 偏移 0、Y 偏移 5、MADCTL 为 `0x08`。它们是当前面板配置，不是所有 ST7735S 屏幕的通用参数。更换屏幕时应重新核对分辨率、偏移、RGB/BGR、反色和厂商初始化序列。

### 五向按键

以下映射依据用户确认的原理图及板上实际方向，集中定义在 `joystick_config.h`。

| 方向 | 开关触点 | MCU 引脚 | ICU 通道 |
| --- | --- | --- | --- |
| 上 | C | P404 | IRQ15 |
| 下 | B | P709 | IRQ10 |
| 左 | D | P708 | IRQ11 |
| 右 | A | P402 | IRQ4 |
| 中 | CEN | P403 | IRQ14 |

COM 接地，外接 10kΩ 上拉和 100nF 电容，按下读低电平。五路使用下降沿和数字滤波；硬件滤波之外，软件仍有 20ms 消抖。长按阈值 800ms，上下键从 500ms 开始以 120ms 间隔连发，左右和中键不连发。

`key_port` 当前自行持有五路 ICU 控制块与配置，配置对应 XML 中的栈，使用生成的向量号。**不要再单独打开同通道的 FSP 生成实例。** SysTick 由该模块独占；接入 RTOS 或其他时基前需要重新分配所有权。

## 页面、控件与操作

```text
Home
├── USB Functions
│   ├── CDC Serial          # 连接、收发统计、清零：占位
│   ├── HID                 # 模式、连接、测试报告：占位
│   └── SD Card Reader      # 状态、容量、启停：占位
├── Settings
│   ├── Menu style          # List 可用；Icon carousel 开发中
│   ├── Wallpaper           # Profile / Photo / Profile wire
│   ├── Boot intro          # On / Off
│   ├── Preview intro
│   ├── Display test
│   └── Restore defaults
└── Help
    ├── Controls
    ├── Firmware
    └── About
```

上下选择，按住上下连续选择；右键或短按中键进入，左键返回，长按中键回首页。壁纸预览时上下切换，左键或确认退出。

`ui_pages.c` 定义“页面有哪些内容”；`ui_manager` 管理“当前在哪一页、选中哪一项、返回到哪里”；`ui_menu` 和 `ui_label` 负责“如何画出来”；`app_ui` 将按键转换为导航输入，并执行壁纸、动画等效果。

返回历史最多 8 层，列表每屏 5 行。`revision` 标记状态变化；同页且滚动范围不变时，选择移动只重画旧行、新行与标题计数，换页或退出覆盖画面时完整重绘。未来图标横滑渲染可复用页面数据，但仍需实现布局、图标资源、动画和输入行为。

设置只在当前运行期间有效。当前 Boot intro 开关用于会话内的设置与预览判断；复位后重新采用编译时默认值，不具备持久保存功能。

## 可复用部分与移植边界

| 模块 | 可复用内容 | 移植需要处理的依赖 |
| --- | --- | --- |
| `components/button` | 多实例消抖、短按/长按/连发、时间戳状态机 | 注入电平读取和事件回调，定期调用；不依赖 FSP |
| `ui/core` + `ui/pages` | 页面模型、导航历史、选择和设置状态 | 替换页面内容与动作；不依赖 LCD/FSP |
| `ui/gfx/font.c,h` | 字符度量、4bit 字模到 RGB565 扫描行 | 提供字体数据与输出缓冲；不依赖 FSP |
| `ui/widgets` / `gfx_text` | 标签、列表、裁剪和文本输出 | 当前依赖 FSP 错误类型及 ST7735 绘图接口，移植需适配 |
| `components/lcd` | ST7735 命令封装、绘图、初始化分层 | 替换 `lcd_port`、错误类型及具体面板参数；并非完全独立的通用驱动 |
| `board` | 当前 RA6M5 外设接入方式 | 与 MCU、板级接线、FSP 配置绑定 |
| `app` / `demos` | 队列整合、动画时间线与显示示例 | 按产品行为、平台时间接口和资源调整 |

按键模块采用 C 的对象封装方式：`const button_config_t` 保存固定配置和回调，`button_t` 保存可变状态，每个按键持有独立对象。函数接收对象指针，可以在不复制算法的情况下创建多个按键。它不要求 C++、动态内存或继承体系。

当前 UI/显示适配层仍包含静态全局状态，面向单屏、单主循环使用，不是可任意创建多屏实例或并发调用的完整 GUI 框架。

## 字体、图片与内存

图片在 PC 上缩放并转换成 Flash 中的 RGB565 数组，MCU 不解析 JPG/PNG；字体也在 PC 上栅格化，MCU 不运行 TrueType 引擎。

```sh
python -m pip install Pillow
python tools/generate_lcd_profile.py path/to/image.jpg --name profile_wire
python tools/generate_arial_fonts.py
```

图片名称支持 `profile`、`photo`、`profile_wire`。字体脚本默认读取 Windows 的 `C:\Windows\Fonts\arialbi.ttf`；其他环境应修改字体路径。更换素材时同时核对素材和字体的使用授权。

显示代码通过扫描行和填充分块输出，不在 MCU 中分配完整帧缓冲。128×150 的 RGB565 全屏缓冲需要 38,400 字节；当前方法节省 RAM，但更依赖 SPI 传输时间。`ST7735_FILL_CHUNK_PIXELS` 决定填充缓存大小，修改时需同时考虑栈空间、调用开销和传输吞吐。

## 验证与排查

`tests/` 使用 Unicorn 执行实际 ARM 测试代码，并以模拟 LCD RAM 检查绘制结果。测试类别包括：

- `button_test`：抖动、单击、长按抑制单击、上电按住、时间回绕、连发、读失败、多对象隔离。
- `splash_test`：动画时序、裁剪、错误传播和最终画面逐像素对照。
- `ui_test`：导航、返回历史、滚动、设置、占位提示、覆盖画面退出、局部重绘和绘制边界。

运行器依赖 Python 与 Unicorn；图像测试还需要 Pillow。先用 Arm GNU 编译器及对应 `tests/*.ld` 编译测试 ELF，再运行 `python tests/run_button_test.py`、`python tests/run_splash_test.py`、`python tests/run_ui_test.py`。测试 ELF 的入口与链接地址用于模拟环境，不能替代主固件。仅运行仓库中已有 ELF 会验证旧产物，修改代码后应重新编译。

主循环保留调试观察变量：`s_lcd_test_stage`、`s_lcd_test_result`、`s_key_test_result`、`s_key_stats`。输入异常先检查引脚电平、IRQ 计数、各键状态和队列溢出；显示异常先检查 FSP 返回值、SPI 时序以及面板参数。SPI 超时/回调错误会停止 SPI，恢复显示前需要重新初始化端口和面板。

## 继续开发

### QSPI 只读探测与 SEGGER RTT

当前新增了上电一次的 W25Q64 只读探测：打开 QSPI、读取 JEDEC ID，再读取 SR1/SR2/SR3。预期 ID 为 `EF 40 17`；匹配该 ID 只能确认预期系列，不能识别完整封装/订货后缀。ID 不匹配时不继续解释型号相关状态寄存器。

文件职责：

| 文件 | 职责 |
| --- | --- |
| `src/board/flash/flash_port.c,h` | FSP QSPI 实例、连续片选事务、只读命令白名单、失败关闭与重新打开 |
| `src/components/flash/w25q64.c,h` | ID 校验和状态位解析 |
| `src/board/debug/debug_port.c,h` | RTT 初始化、非阻塞格式化输出、终端字符输入 |
| `src/app/demos/flash_demo.c,h` | 探测流程、缓存结果、RTT 输出、LCD 结果页 |
| `src/vendor/SEGGER_RTT/` | 瑞萨例程中采用的 SEGGER RTT 原始文件及许可 |

RTT 通过 J-Link 的调试接口访问 MCU RAM，不是 USB CDC/VCOM，不需要额外 UART 接线或配置波特率。参考来源为 [Renesas RA 例程](https://github.com/renesas/ra-fsp-examples/tree/master/application_projects/r01an5865/Arm_DSP_Examples/ra_arm_dsp_examples_ek_ra2e1/src/SEGGER_RTT)。原始四个移植文件为 `SEGGER_RTT.c`、`SEGGER_RTT.h`、`SEGGER_RTT_Conf.h`、`SEGGER_RTT_printf.c`。参考例程的 `common_utils.h` 使用 `APP_PRINT → SEGGER_RTT_printf`；本工程将该适配放入 `board/debug`，未引入例程的断点陷阱等业务宏。

操作步骤：

1. Build 主工程并通过 `261023_ra6m5 SWD_Check` 下载，让 CPU 运行。
2. 打开 SEGGER J-Link RTT Viewer，选择当前探针；IDE 已连接时使用 Viewer 提供的现有调试会话连接方式，避免同时启动第二个独立下载会话。
3. 如果需要指定目标，使用 `R7FA6M5BH`、SWD。查看 Terminal 0。
4. 自动搜索失败时，在 `.map` 中查找 `_SEGGER_RTT` 的 RAM 地址并手动指定；**每次构建后地址都可能变化**。可在 IDE Expressions 中查看 `&_SEGGER_RTT`。
5. 发送字符 `f`（也可输入后回车）再次执行只读探测。非阻塞上行缓冲满时会丢弃输出，因此 Viewer 后连接时用 `f` 获取完整报告。
6. LCD 进入 **Help → Flash probe** 查看最近一次快照；RTT 重新探测后，退出并重新进入该页面刷新显示。

RTT 中 `Open: 0`、`Read result: 0` 表示对应 FSP 调用成功；SR1 的 BUSY/WEL 和 SR2 的 QE 会单独显示。LCD 的 B/W/Q 分别代表这三个位，Open/Read 错误码以十六进制显示。原始状态寄存器值是主要排查依据，不应要求它们必须全部为零。

`ID/status: PASS` 仅表示 ID 与状态寄存器探测通过，尚未验证存储阵列读取、擦除、编程或掉电保持。上电探测和 `f` 命令只读取寄存器；完整擦写测试通过下面的独立命令触发。FSP 外设初始化会设置 MCU QSPI 寄存器。

新增 `tests/flash_test.c` 用模拟 FSP 执行实际 ARM 端口/组件代码，覆盖片选连续性、写命令拒绝、ID 不匹配、状态位解析及失败后关闭/重开；运行器为 `tests/run_flash_test.py`。UI 模拟测试也覆盖新增结果页的实际绘制路径。它们不能替代板上电气连接与实际 JEDEC 响应验证。

### 全片擦除、编程和读回测试

RA6M5 板级注意：Standard/Dual Read 下 QIO2 的输出电平由 `SFMPMD.SFMWPL` 决定，默认低电平；FSP `R_QSPI_Open()` 会清零该寄存器。`board/flash/flash_port.c` 在 Open 成功后设置 SFMWPL=1，以释放 Flash `/WP`。Pin 页的 High 驱动能力不是高电平，不能替代该操作。遗漏它时可能出现 JEDEC/状态读取正常、WEL 可以置位，但写状态寄存器无效的现象。新增模拟用例覆盖这一条件；实板仍需重新验证。

诊断命令 `W` 仅发送 `0x06`、读 SR1、发送 `0x04`、再读 SR1，检查 WEL 是否 `0 → 1 → 0`；不写状态寄存器、不擦除或编程。若初始 SR1 为 `9C`，预期输出为 `before=9C after06=9E after04=9C`。用它区分写使能事务问题和状态寄存器写入问题，不能把 WEL 成功等同于已经解除 BP 保护。

若 `W` 正常但 `E` 的临时保护更新未生效，可使用独立的 **大写 `N`**：标准 WREN `06h`，再发送 `01h + SR1 + 原 SR2`，只改变 SR1 的 BP 位。双字节格式兼容旧代状态寄存器写法，显式保留 QE/CMP/锁定位；SR3 不写。该路径会**持久清除 BP 保护并继续全片擦除/编程/校验**，复位或断电后不会自动恢复原 BP。每次命令仅尝试一次；BUSY 期间仅用 `05h` 轮询，状态写入软件超时 1 秒，完成后仍严格读回校验。BP 已清零时跳过状态写入，减少重复非易失写入。它是受控的替代测试，不说明临时写入失败的根因已经确定。

**RTT Terminal 0 发送大写 `E`：会清空外部 W25Q64 全部 8MiB。** 上电不自动执行，小写 `e` 不触发；运行中再次发送 `E` 只报告正在运行，不排队重复擦除。该测试不会擦除 MCU 内部固件，但不能在存放正式资源后无意触发。

新增 `app/demos/flash_write_demo.c,h` 以非阻塞状态机组织以下步骤：

1. 核对 JEDEC、BUSY、保护模式。当前处理 BP 保护；遇到 CMP/WPS/SRL 等不支持的状态停止，不盲目修改其他位。
2. 使用 `0x50 + 0x01` 临时清除 SR1 的 BP[2:0]，保留 SRP/TB/SEC；不写 SR2/SR3，读回核对 QE 等配置未变。复位或断电恢复原非易失保护设置。
3. 检查 WEL 后发出 Chip Erase，轮询 BUSY；每秒输出等待信息，软件超时为 240 秒。超时只能停止软件后续步骤，不能保证芯片已停止内部擦除。
4. 每次主循环读取 512 字节，检查整个 8MiB 是否均为 `0xFF`，每 1MiB 报告进度。
5. 写入地址相关测试模式：`0x0010F3` 起 1024 字节，及 `0x7FFF00` 起 256 字节，共 1280 字节。每次页编程不跨越 256 字节边界，分别检查 WEL 和 BUSY，页编程超时为 1 秒。
6. 再读完整 8MiB，检查测试区域为预期模式，其余区域仍为 `0xFF`；发现首个不匹配即记录地址、期望值和实际值并停止。通过后输出 `[RW] PASS`，刷新 ID/状态快照。

测试期间原菜单继续运行，`Help → Flash probe` 底部显示当前阶段；RTT `f` 在运行期间只查询进度，不插入 ID 读取事务。不要在擦写期间断电。完成后测试模式保留在外部 Flash 中；本次结果不等同于掉电保持、四线数据通道、高速通信或磨损均衡测试。

`tests/flash_rw_test.c` 通过模拟 FSP 对实际 board/components/app 状态机做 ARM 测试，覆盖完整扫描、页边界、QE 保留、拒绝不支持的保护模式、解保护失败、擦除校验失败和超时。运行器为 `tests/run_flash_rw_test.py`。

建议先验证五键和页面交互，再依次接入 USB CDC、HID、SD 存储。业务状态与操作接口应独立于页面绘制；控件读取状态、发起请求，耗时操作通过主循环状态机推进，避免在中断或绘制函数中等待。

后续可扩展图标横滑渲染器、设置持久化、统一显示后端和更完善的脏区域管理。若新控件反复需要同一项绘图能力，再提取公共接口，逐步形成适合这块小屏幕的 UI 库。


## W25Q64 / littlefs 验证（2026-12-03）

本次加入 littlefs 2.11.2，仍使用当前 FSP QSPI 配置：**单线 Extended SPI、10MHz、3 字节地址**。没有添加第二个 QSPI 所有者，也没有复制参考板的 32MiB / 4 字节地址 / QPI 设置。

| 地址（芯片内偏移） | 大小 | 用途 |
| --- | --- | --- |
| `0x000000..0x7EFFFF` | 8128KiB，2032 个 4KiB 块 | littlefs |
| `0x7F0000..0x7FFFFF` | 64KiB | 保留，不由 littlefs 访问 |

调用关系：

```text
hal_entry / flash_demo_poll       唯一 RTT 输入消费入口
        ↓
app/app_storage.c                挂载、显式格式化、验证文件、LCD 状态
        ↓
vendor/littlefs                   官方文件系统核心（BSD-3-Clause）
        ↓ read / prog / erase / sync
components/storage/lfs_flash_bd.c 分区检查、静态缓存、完成等待、写后校验
        ↓
components/flash/w25q64.c         03h / 02h / 20h、WREN、状态寄存器
        ↓
board/flash/flash_port.c          FSP QSPI、事务 CS、Open 后释放 /WP
```

- `read_size=16`、`prog_size=16`、`block_size=4096`、`cache_size=256`、`lookahead_size=32`。
- `prog_size=16` 是 littlefs 的最小编程单位；实际程序按 Flash 的 **256 字节页边界**拆分。
- 文件系统读、写、分配扫描缓存和文件缓存均由静态数组提供；通过 `lfs_file_opencfg()` 打开文件，启用 `LFS_NO_MALLOC`。
- 编译宏 `LFS_DEFINES=components/storage/pocket_lfs_defines.h` 同时写入 `makefile.defs` 与 `.cproject` 的 Debug/Release C 配置。XML 的主栈从 2KiB 增到 8KiB，生成的 `bsp_cfg.h` 同步；原有堆配置保留，littlefs 不使用堆。
- `block_cycles=500` 是元数据块迁移参数，由 littlefs 配合动态分配分散磨损；不是每 500 次写入就搬迁所有文件，也不是寿命保证。静态图片/字库暂未迁移。
- 文件系统 API 为同步调用，只能在主循环使用。Flash 操作有 BUSY 等待上限，但格式化/提交期间菜单可能短暂停顿；ISR 只继续产生按键事件，不访问 Flash。
- 发生底层 I/O、校验或超时故障后，本次启动内适配层停止后续操作，避免在状态不明时继续写入。查看 RTT 后重新启动再诊断。

### 实板操作顺序

烧录 **`Debug/261023_ra6m5.elf`**，打开 RTT Terminal 0；LCD 进入 **Help → Storage**。测试 ELF 不用于烧录。

1. 首次启动会自动尝试挂载；旧的裸 Flash 测试数据不是文件系统，出现 `Mount: -84` 等错误并不意外。**挂载失败绝不自动格式化**，也不自动解除写保护。
2. 仅首次建立文件系统时，在 RTT 发送大写 `F`，再于 10 秒内发送 `!`。其他命令取消确认。成功应依次看到 `Format: 0`、`Mount: 0`。
3. 发送小写 `t`：暂时解除 BP 保护并验证状态，创建/覆盖 `/pocket-test.txt`，写入固定 v1 内容，sync、close，再以只读方式重新打开比对。应出现 `Create/write/sync/close: 0` 和 `READ PASS`。
4. 发送 `u`，再发送 `m`：卸载、重新挂载并读取已存在文件。应再次 `READ PASS`。
5. 完全切断 Pocket 的供电，包括调试器可能提供的 3.3V；重新供电后，让固件自动挂载并读取。**不要再次发送 F/! 或 t**。LCD 应显示 `Mounted`、`File: READ PASS`。这一步才是本轮实板持久化验证。
6. 如错过启动日志，发送 `r` 只读比较，或 `s` 输出状态。`f` 仍读取 JEDEC/状态，`W` 仍做 WREN/WRDI 诊断。

`F` → `!` 是破坏性格式化，只作用于 littlefs 分区；它初始化文件系统，不是全片安全擦除。**旧 `E/N` 命令已禁用**，即使文件系统尚未挂载也不会触发全片擦除。旧裸 Flash 测试代码保留用于回归，没有活动入口。

验证文件内容（包含末尾换行，不包含 C 字符串结尾的 NUL）：

```text
Pocket USB Console
W25Q64 littlefs persistence test v1
```

模拟测试使用真实 littlefs、存储服务、块适配、W25Q64 驱动和板级端口，仅替代物理 NOR、RTT、LCD。覆盖未格式化挂载不写入、格式化确认/超时/取消、E/N 禁用、文件关闭后重新挂载读取、跨块大文件、页拆分、保留区不变，以及 BUSY 超时/忽略编程/忽略擦除后停止写入：

```powershell
# Arm GNU 编译器需在 PATH；Python 需要 Unicorn。
./tests/test_storage.ps1 -Compiler arm-none-eabi-gcc -Python python
```

2026-12-03 实板反馈：首次挂载返回 `-84`，显式格式化和挂载均返回 `0`；创建/写入/sync/close 后，55 字节验证文件读回通过；卸载再挂载通过；新一轮启动在 `SR1=9C`、`BP=7` 的保护状态下自动挂载并读取同一文件通过，未重新格式化或写入。日志已证明重启后文件可读，但无法单独证明所有供电均已切断；完全断电验证以第 5 步的实际操作为准。


### littlefs 大容量压力测试

本测试不格式化、不运行裸芯片 C7h 擦除，仅创建/替换根目录的专用文件 `/pocket-stress.bin`；`/pocket-test.txt` 和其他文件保留。执行前要求挂载成功。若删除旧压力文件后其他数据仍占用超过 4% 的块，拒绝运行并返回 `LFS_ERR_NOSPC`，不会自行清空其他文件。

- RTT `S` → 10 秒内 `!`：开始三轮压力测试。每轮文件 **7,657,472 字节**，约占 littlefs 分区的 **92.00%**、整颗 8MiB 芯片容量的 **91.28%**。
- 数据依次为 `00`、`FF`、随逻辑地址变化的伪随机模式；前 32 字节含版本、轮次、长度和头部校验。每轮 sync/close 后卸载、重挂载，再重新打开并逐字节核对全部内容。
- 适配层用位图统计本次测试累计成功读取、编程、擦除过的不同物理扇区。整轮 PASS 必须完成三轮且零差异，并且编程/擦除不同扇区数分别达到整颗芯片 2048 个扇区的至少 90%。计数包括文件数据与元数据，不是持久化擦写次数或寿命计数。
- 主循环每次处理 512 字节文件数据，LCD **Help > Storage** 显示阶段和进度；单次 littlefs 调用仍可能执行同步擦除、分配扫描或提交，因此不保证每次循环固定耗时。
- 运行期间 `x` 可停止；`s` 输出状态。其余 RTT 操作（包含格式化、卸载、原始诊断）均被拒绝。停止/失败保留测试文件，不自动重试。
- 三轮成功后保留最后一轮文件。完全断电再上电，发送 `v`，只读验证保留的压力文件，不解除写保护、不擦写、不格式化。启动仍只自动检查 55 字节的小验证文件；长时间的压力文件验证由 `v` 手动触发。
- 确认记录完成后，RTT `k` → `!` 只删除压力文件，回收文件系统空间；删除不是物理安全擦除。正常使用时不建议长期维持此次 92% 的测试占用率。
- `F` → `!` 仍是独立的手动格式化命令，本次压力测试不需要它。`E/N` 仍禁用。

**90% 是测试容量/扇区覆盖门槛，数据比较必须 100% 正确。** 此测试不覆盖末尾保留的 16 个扇区，也不能证明每一物理字节都经过每种数据模式；不等同于全地址裸 Flash 测试或长期寿命验证。不要为了追求表面上的“100%”把文件系统写到完全无空闲块。

磨损说明：静态 RAM 缓存不等于静态磨损均衡。littlefs 使用动态、统计式磨损均衡，在可用块中分散分配，并迁移元数据；没有自制的独立静态磨损均衡/FTL 层。断电后只重新挂载，不会因为断电或挂载错误而自动格式化；未 sync/close 的最后修改可能未提交。参见 [littlefs README](https://github.com/littlefs-project/littlefs#readme) 和 [DESIGN](https://github.com/littlefs-project/littlefs/blob/master/DESIGN.md)。

完整容量的模拟压力测试（真实 littlefs 与 Flash 驱动，模拟物理 NOR）：

```powershell
./tests/test_storage.ps1 -Stress -Compiler arm-none-eabi-gcc -Python python
```

已通过模拟：三轮全容量工作负载、物理扇区覆盖门槛、重挂载、恢复 BP 后只读复验、注入位错误定位、取消、专用文件清理、空间不足拒绝和保留区不变。实板三轮压力测试及重启后大文件只读复验也已通过，详见下方验证记录。


### 实板验证记录 PKT-STO-VAL-001（2026-12-03 归档）

三轮压力测试结果：`error=0`、`checked=22972416`、`mismatches=0`；不同读取/编程/擦除扇区分别为 **2032 / 2031 / 2030**，编程和擦除覆盖整颗芯片扇区数的 **99.169922% / 99.121094%**。新启动后原 55 字节验证文件仍通过，`v` 再比较 **7,657,472 字节**，零差异；最后 `k → !` 删除压力文件返回 `0`。本次没有执行格式化。

- [英文工程验证报告](docs/validation/2026-12-03-pocket-littlefs-stress-report.txt)：步骤、验收结果、覆盖率解释和验证边界。
- [原始 RTT 日志](docs/validation/2026-12-03-pocket-littlefs-stress-rtt.txt)：按原始字节归档。
- [证据及本地源码/ELF 校验值](docs/validation/2026-12-03-pocket-littlefs-stress-manifest.json)：审查快照；日志未输出固件哈希，因此不能独立确认实板二进制与本地 ELF 完全一致。

这是单板存储功能阶段验收通过。扇区计数表示本轮触及的不同扇区，不等同于每字节、每种模式的全地址验证；日志未记录完全断电条件、耗时、环境、写入中断电或长期寿命结果。删除后的空间/文件不存在状态未再次查询，完整边界见报告。


## USB HID 鼠标（第一版）

学习入口：[USB_HID_GUIDE.txt](docs/USB_HID_GUIDE.txt)。该指南按本工程的文件和函数解释硬件、枚举、描述符、VID/PID、报告、异步发送、FSP配置以及Windows识别。

- 硬件：连接 **USB-Device / USB1**，USBFS0专用D+/D-，VBUS=P407。USB-TTL/CH340N接口不是HID。
- 时钟：24MHz晶振 → PLL2 240MHz → USBCLK 48MHz；保持主PLL 200MHz、QSPI 10MHz。
- FSP：PHID + Basic、Peripheral、Full Speed、无RTOS、无DMA/DTC，USBFS INT/RESUME优先级12。
- 描述符：Device 18字节、Configuration整包34字节、Report 50字节；接口HID/Boot/Mouse，EP0=64，Interrupt IN=0x81，3字节，轮询10ms。
- 报告：`[buttons, signed X, signed Y]`，无Report ID。当前支持方向键移动和中键短按左键点击；长按中键退出，不实现拖拽/滚轮。
- Windows标准HID鼠标使用系统驱动，不需要自制INF或安装WinUSB。2026-12-03修正USB1数据线极性后，已在实板完成枚举；Windows识别为HID鼠标，首个中断IN报告完成。实际移动和点击待验证。

个性化配置集中在 [usb_identity.h](src/components/usb_hid/usb_identity.h)：默认制造商 `Wendell`，名称 `Wendell Pocket Mouse`，序列号 `POCKET-0001`，设备BCD版本 `1.00`。字符串当前支持最多31个ASCII字符，发送时转换为UTF-16LE；多台板应使用不同序列号。

**默认 `VID=1209 / PID=0001` 是共享的私有测试标识，不是项目独占ID，不得用于分发或销售的设备。** 正式硬件发布前需要取得合法分配/授权的标识。规则见 [pid.codes Test PID](https://pid.codes/1209/0001/)。名称可自行设计，不能通过随意借用厂商VID来获得专属身份。

烧录主固件 `Debug/261023_ra6m5.elf` 后，用数据线连接USB-Device到Windows 11：

1. RTT观察 `[HID] Open=0`、`CONFIGURED` 及类请求响应；设备管理器检查 `VID_1209&PID_0001` 和HID鼠标。
2. RTT `h` 查看状态/计数；`j` 只发送一次向右移动报告。开机和枚举成功不会自动持续移动。
3. 菜单 **USB Functions → HID → Start mouse**：方向键连续移动，中键短按左键点击，长按返回Home。Connection页面显示USB状态。
4. 拔插或挂起恢复后模式停用，需要重新启用。若停留在控制页且已Configured，可短按OK启用。
5. 保存Windows识别结果、操作反馈和RTT日志。Flash文件系统不需格式化，旧E/N仍禁用。

主循环持续轮询USB，LCD SPI等待及littlefs读/等待点通过 `board/service/background` 继续提供服务。钩子只处理USB，不在其中进入显示、存储或UI；不从按键ISR发报告。同步操作仍不是硬实时调度，挂起低功耗/实际电流/USB认证尚未验证。

SDK USB文件来自本机FSP6.6.0 pack，45个源/头文件逐字节核对一致。FSP写完成事件的 `data_size` 在该版本PHID中未初始化，当前不读取它；EventGet使用独立于Open的控制对象。

```powershell
python tools/check_usb_hid.py
./tests/test_hid.ps1 -Compiler arm-none-eabi-gcc -Python python
```

配置已写入XML并同步生成快照；IDE的Generate Project Content仍是正常流程。`tools/configure_usb_hid.py`是当前固定布局的同步辅助工具，不替代通用FSP生成器。构建扩展已覆盖USB嵌套源目录。

HID模拟、UI C回归、原存储和完整容量压力回归均通过；模拟不能代替Windows实板枚举、实际指针点击及电气时序验证。第三方USB源码许可见 `ra/fsp/src/r_usb_basic/LICENSE.txt`。

USB reference rework (pending board validation)
------------------------------------------------
The current build restores full startup: POCKET_USB_ENUM_TEST_ONLY=0 in
src/app/usb_enum_test.h. USB-only isolation is optional by setting it to1.
The build tag is reference-rework-1; RTT address in the current ELF is0x20005D20.
The local Renesas keyboard example was compared and adapted to Pocket's
bare-metal mouse. XML/generated settings, attach sequence and descriptors were
reviewed. No confirmed root cause or physical enumeration success is claimed.
See docs/validation/2026-12-03-usb-reference-rework.txt for differences and testing.
The IRQ trace is still available through RTT h.

RTT diagnostic update: channel0 is compiled with an8KiB output ring; it remains
nonblocking. RTT h prints retained USB IRQ evidence before register snapshots.
Run tests/test_rtt.ps1 to verify burst retention/full-buffer behavior in simulation.
This logging update does not establish USB enumeration success.

USB hardware diagnosis update (2026-12-03)
-----------------------------------------
Windows ETW reports Low-Speed attachment (USB2 port status0x0301/0x0303), while
the firmware uses Full-Speed. Enlarged USB1 source schematic shows connector
A6/B6 routed to USB_DM and A7/B7 to USB_DP across L1: the data pair is reversed.
Actual PCB continuity and rework are pending. Keep the current firmware while
checking end-to-end polarity with power disconnected. The correct mapping is
A6/B6 -> MCU USB_DP pin39; A7/B7 -> MCU USB_DM pin38.
See docs/validation/2026-12-03-usb-dp-dm-diagnosis.txt and its schematic image.
This supersedes earlier assumptions based only on intermediate DP/DM net names.

USB physical enumeration PASS after polarity rework (2026-12-03)
-------------------------------------------------------------
The user corrected the USB1 D+/D- crossover with the same firmware. RTT now
reports CONFIGURED and one completed neutral IN report, with zero errors/STALLs.
Windows independently shows an OK USB input device1209:0001/POCKET-0001 and an
OK HID-compliant mouse. Mouse movement/click and reconnect/resume tests remain
pending. This supersedes earlier pending-enumeration status entries above.
See docs/validation/2026-12-03-usb-hid-first-enumeration-pass.txt.

Windows naming extension / future web configuration (2026-12-04)
---------------------------------------------------------------
Minimal settings-only INF: host/windows/inf/package/pocket_names.inf.
SetupAPI parsing, live hardware-ID matching and WDK InfVerif /u passed.
Inf2Cat generated an unsigned CAT without errors/warnings. Signing/trust and
installation remain pending; no device/driver settings were changed.
See host/windows/inf/README.txt for the exact scope and packaging steps.
The proposed WebHID control interface/updater is documented in
 docs/USB_WEB_CONFIGURATION.txt; it is not implemented in current firmware.
