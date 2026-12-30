# 黑洞可视化实验台 · C++ 扩展结课作业

[下载完整提交材料 ZIP](https://github.com/StrawberryBear2027/student-blackhole/releases/download/v1.0/submission.zip) · [运行说明](运行包/README.txt) · [验收与评分记录](验收材料/调试与评分记录.md)

本作品包含二维光线实验台和三维吸积盘渐进渲染。Q 键在 240×144 与 120×72 间切换。自选创新 T 键在同一视图中对照三种二维积分步长，显示各自终态及满足条件时的最终方向角。

## 运行与审阅

1. 下载完整提交 ZIP 并解压到可写目录。
2. 进入「运行包」，运行 Windows Win32 Release 的 student_blackhole.exe。
3. 阅读[作品说明](验收材料/作品说明.md)和[三维图注](验收材料/三维图注.txt)。如需重新构建，请查阅[源码构建说明](student_blackhole/README.md)。

| 目录 | 内容 |
| --- | --- |
| [student_blackhole](student_blackhole/) | C++17 源码、VS2022/CMake 预设、raylib 5.5 构建源码及许可证 |
| [运行包](运行包/) | Release 程序、操作手册、默认参数样例及第三方许可 |
| [验收材料](验收材料/) | 作品说明、调试与评分记录、实测日志、截图及轨迹 CSV |

三维画面使用教学偏折模型。近场轨迹采用定性近似，吸积盘颜色和亮度不对称仅用于演示。

![三维吸积盘，偏折开启](验收材料/运行复验/02-3d-bend-on.png)
