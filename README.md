# USB Pocket Console · RA6M5 固件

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
| USB CDC / HID / SD 读卡器 | 已有页面入口与占位操作，尚未连接实际功能驱动 |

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
│   │   └── keys/              # 引脚映射、ICU、SysTick、GPIO 读取
│   ├── components/
│   │   ├── button/            # 独立按键状态机与对象
│   │   └── lcd/               # ST7735 协议、面板参数和初始化
│   ├── app/
│   │   ├── app_keys.c,h        # 五个按键对象、事件队列和统计
│   │   ├── app_ui.c,h          # 输入映射、页面效果与绘制调度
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

建议先验证五键和页面交互，再依次接入 USB CDC、HID、SD 存储。业务状态与操作接口应独立于页面绘制；控件读取状态、发起请求，耗时操作通过主循环状态机推进，避免在中断或绘制函数中等待。

后续可扩展图标横滑渲染器、设置持久化、统一显示后端和更完善的脏区域管理。若新控件反复需要同一项绘图能力，再提取公共接口，逐步形成适合这块小屏幕的 UI 库。
