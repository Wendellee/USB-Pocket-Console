# USB Pocket Console 外壳 v0.1

这是 0.6 寸 LCD 版的首件试装模型。外壳合拢尺寸约 60.4 × 45.4 × 12.4 mm。包括四角 PCB 支撑，三个沉入底面的螺钉和左上角定位销。

| 文件 | 用途 |
|---|---|
| Top_Print.stl、Bottom_Print.stl | 以毫米导入切片。上壳已把外表面朝下摆放，底壳外表面朝下 |
| Top.step、Bottom.step | 实体 CAD 文件，共用原 PCB 的 STEP 坐标，可直接和 PCB 叠放检查 |
| USB-Pocket-Console.FCMacro、dimensions.json | 两个文件放在同一目录，在 FreeCAD 里运行宏可生成 FCStd。修改 JSON 中的尺寸后可以重新生成 |
| Enclosure_Preview.png | 合壳、拆分与底面预览，颜色仅用于区分零件 |

PCB 模型含有 55 × 40 mm 板框、约 1.586 mm 板厚以及四角 Ø2.0 mm 孔。USB Device、USB‑TTL、SWD、五向键和 MicroSD 卡座的位置依据 STEP。LCD、两面的 I²C、ADC、UART 的开口依据照片估算。内部给底面的屏幕排线座留了空间，本版配置为板载 LCD，排线接口留在壳内。

试装先将 PCB 放在底壳支撑上，再放上壳。可试用 M1.6 × 8 mm、头部直径不超过 2.9 mm 的螺钉，先用手试拧。底壳螺杆让位孔为 Ø1.86 mm，顶壳螺柱的先导孔为 Ø1.40 mm。若孔径或螺钉头与手头的零件不同，可调尺寸后再打样。

首件实物重点检查 LCD 四边可视区、五向键四个方向和中按、两支实际 USB‑C 插头是否能插到底，以及 MicroSD 能否从背面取出。I²C、ADC、UART 用实际线束检查插拔。两件 STEP 各导出为一个实体，两件 STL 均通过闭合、无退化三角形和正体积检查。FreeCAD 宏已检查 Python 语法，本环境未运行 FreeCAD。实物试装待验证。
