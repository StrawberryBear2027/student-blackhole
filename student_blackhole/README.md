# 黑洞可视化实验台 · 扩展版

## 在 Visual Studio 2022 中构建

用 Visual Studio 的“打开文件夹”打开本目录。选择 `VS 2022 Win32 (v143)` CMake 配置、`Debug` 或 `Release`，并选择 `student_blackhole.exe` 启动目标。本作品的正式配置入口为 `CMakeLists.txt` 和 `CMakePresets.json`。

也可以从本目录在已配置 CMake 与 CTest 的 PowerShell 中构建。若这两个命令未加入 PATH，可通过本机 Visual Studio 自带的 CMake 与 CTest 完整路径调用。

```powershell
cmake --preset win32
cmake --build --preset win32-debug
cmake --build --preset win32-release
ctest --test-dir out/build/win32 -C Release --output-on-failure
```

运行 `out\build\win32\Release\student_blackhole.exe`。程序以启动时的工作目录保存参数、CSV 和截图，运行前请进入可写目录。本机实际构建版本和独立验收记录见相邻的“验收材料”。

- `student_blackhole/model.*` 负责参数、二维追踪、三维像素光照与文件格式。
- `student_blackhole/cinema.*` 负责逐行渲染、图像、纹理与质量档位。
- `student_blackhole/main.cpp` 负责交互、状态、二维视图及验收入口。
- `tests/model-tests.cpp` 是独立模型测试。`tests/index-demo.cpp` 用于在隔离程序中演示行索引错误。
- 自写 C++ 源码采用 CP936。MSVC 构建明确指定了源字符集。说明文档采用 UTF-8。
- raylib 5.5 的构建源码位于 `vendor/raylib`，根 LICENSE 和内置 GLFW 许可证随附。

## 验收模式

`student_blackhole.exe --smoke` 在可用的桌面/OpenGL 环境内，以与交互模式相同的处理函数执行保存、加载、导出、偏折切换、分辨率切换、半途重算和步长对照，保存截图和数字结果。普通启动进入交互模式。

`student_blackhole.exe --render default-render.png` 用默认参数生成 480×288 的静态图。`E` 导出的是当前选中的二维轨迹。调参完成后可直接导出，程序在本帧轨迹更新后写入。该 CSV 的列为 `x,y,z`，单位为 (L_0)。

`index_demo` 目标按需构建。它把同一场景写入正确和错误两个缓冲区，输出两档的对照 PNG、重叠格数和未填格数。

```powershell
cmake --build out/build/win32 --config Release --target index_demo
```

源码目录中的参数样例可复制到运行目录后用 L 加载。raylib 上游的音频演示资源未随提交包携带，本工程构建关闭示例及音频。
