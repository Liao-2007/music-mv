# 从哪里读起

[项目说明](../README.md)　·　[本地复现](reproduce.md)　·　[算法与取样](technology.md)

| 入口 | 负责的工作 |
|---|---|
| [Makefile](../Makefile) · [渲染](../render.sh) · [轻量版](../preview.sh) | 试片、编译、可选声轨与封装 |
| [时间线](../timeline.txt) · [主程序](../film.cpp) | 读取 96 个镜头，取景、合成、转场、输出帧 |
| [底图准备](../prepare.py) · [图形素材](../graphics.py) | 找到双联图边缘，准备纹理、花瓣、蝶翼和字卡 |
| [采样器](../raster.hpp) | AVX2 双线性采样、逐平面透明度和颜色混合 |
| [场景特效](../motion.hpp) · [手写轨迹](../brush.h) | 雨滴、波纹、蓝蝶、卷页、灯笼和笔画 |
| [字体下载](../tools/font.py) · [原画摘要](../ART-SHA256.txt) | 校验第三方字体和本项目原画 |
| [工程检测](../tests/check.py) · [成片检测](../tools/inspect_movie.py) | 检查时间线、图片尺寸和成片时间戳 |
| [分镜导出](../tools/board.py) | 从无声渲染器抽取 JPEG，供[图册](storyboard.md)引用 |

完整画面源代码在本目录即可编译。交付版所用的录音和逐句字幕不在工程中。可用本地有权使用的音频和带时间码的字幕文件渲染。
