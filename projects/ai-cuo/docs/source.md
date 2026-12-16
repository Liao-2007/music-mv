# 读源码的三条路线

[项目](../README.md)　/　[渲染原理](technology.md)　/　[运行说明](reproduce.md)

**先改一个镜头**　从 [时间线](../timeline.txt) 找到 `shower0` 和 `shower1`，两处相邻的 `storm` 共用同一只时钟。再看 [film.cpp](../film.cpp) 中的 `compose` 与 `render`，最后到 [motion.hpp](../motion.hpp) 修改 `flight` 或 `verdict`。用 [Makefile](../Makefile) 的 `smoke` 快速试看。

**从空目录开始合成**　[render.sh](../render.sh) 负责编译和混流。依赖列在 [requirements.txt](../requirements.txt)。[graphics.py](../graphics.py) 绘制纹理，[prepare.py](../prepare.py) 切分 [原画](../art)，[raster.hpp](../raster.hpp) 执行取景与像素混合。[preview.sh](../preview.sh) 从已完成的主文件派生 720p 预览。

**追溯镜头和质量数据**　[beat.py](../tools/beat.py) 为原制作阶段的音频分析脚本。以下工具在作品集整理时添加，便于以后核对。

| 文件 | 输入与输出 |
|---|---|
| [boards.py](../tools/boards.py) | 合并 [分镜注释](boards.tsv) 与剪辑表，生成分镜册和时间轴 |
| [frames.py](../tools/frames.py) | 从本地成片按帧号提取 64 张 JPEG |
| [inspect_video.py](../tools/inspect_video.py) | 读取轨道参数、逐包检查时间戳、可选全片解码 |
| [verify.py](../tools/verify.py) | 用 Python 标准库核对原始文件、预览和本地成片 |
| [测试](../tests/test_archive.py) | 验证时间换算、隐式转场和单字节篡改检测 |

[初次工程说明](production-notes.md) 是原交付源码包中的 README 归档，文中命令相对于本项目根目录执行。原渲染文件沿用当时的相对位置和名称。
