# 发如雪 · 水墨动态漫画 MV

![发如雪封面。白发女子站在雪山之巅，红绸从满月前掠过](docs/images/snow0.jpg)

一滴墨落下，纸上有了山和江。多年以后，等在江边的人已白了头。最后一只红蝶飞进月亮，江上只剩空舟。

**[翻阅 73 镜分镜册](docs/storyboard.md)　·　[制作手记与复盘](docs/making-of.md)　·　[原画目录](docs/art-direction.md)　·　[本地复现](docs/reproduce.md)　·　[成片实测](docs/results.md)**

这个项目记录了如何把周杰伦《发如雪》中的等待、离别与回忆，编排成一部 4 分 59 秒的动态漫画。先用生成式图像工具设计人物和场景，再用 Python 准备素材、C++ 逐帧合成、FFmpeg 编码。每一个镜头的入点、景别和转场都能在 [剪辑表](cuts) 里找到。

公开内容限于预览图、原画、文档和源码。录音、成片、分卷与下载地址均未收录。查看分镜、生成片头或渲染全部无声画面都不需要音频。

## 从三个镜头读懂这次剪辑

| 00:57 · 将触未触 | 02:44 · 青丝成雪 | 04:28 · 终于相拥 |
|:---:|:---:|:---:|
| [![桃花下相距一寸的手](docs/frames/12.jpg)](cuts#L12) | [![白发与风雪](docs/frames/39.jpg)](cuts#L39) | [![云海中的拥抱](docs/frames/70.jpg)](cuts#L70) |
| 红线系在她的手腕，两人还没有碰到。 | 黑发与白发采用相近机位，让时间从同一张脸上掠过。 | 重复三次的指尖特写，在这里得到回应。 |

## 最终交付

| 项目 | 实测结果 |
|---|---|
| 主版本 | 3840 × 2160，恒定 30 fps，8,978 帧，299.267 秒 |
| 画面 | H.264 High，YUV 4:2:0，BT.709，16:9 |
| 音频 | AAC-LC，44.1 kHz，双声道，299.240 秒 |
| 素材 | 20 张上下双联原画，共 40 幅画面，编排为 73 个镜头 |
| 附加输出 | 1280 × 720 全长预览、两张 4K 封面、分卷校验工具 |

人物以关键姿态和特写表演。风雪、红蝶、墨迹、烛火、前景枝叶与镜头运动由代码生成。4K 指最终合成尺寸，底图经过超分辨率放大。人物没有逐帧骨骼动画或口型驱动。

## 先跑一个镜头

在 Linux x86-64 或 Windows 的 WSL2 中运行。需要 AVX2、G++、Make、FFmpeg、curl、Python 3.12 和 Noto CJK 字体。[安装与排错](docs/reproduce.md) 里有完整命令。

```bash
git clone https://github.com/Liao-2007/music-mv.git
cd music-mv/projects/fa-ru-xue
make check
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
make smoke
```

打开 `build/title.png` 查看片名，`build/test.mp4` 是 15 帧的无声编码测试。首次运行会下载并校验模型和片名字体。

| 想做什么 | 从哪里开始 |
|---|---|
| 改镜头时间和构图 | [cuts](cuts) · [参数说明](docs/reproduce.md#剪辑表) |
| 画一只会振翅的红蝶 | [翅面绘制](tools/design.py) · [飞行和合成](src/movie.cpp) |
| 修改绸带、泪光、前景遮挡 | [分层动画](src/layer.inc) |
| 查看音乐节奏如何影响剪辑 | [音频分析](tools/music.py) · [制作决策](docs/making-of.md) |
| 重建封面和交付工具 | [封面渲染](src/poster.cpp) · [分卷与校验](delivery/pack.py) |

## 回看这版作品

最有效的一次转场是秋亭变雪亭。观众先看见亭边有人，后来发现相同位置只剩红绸。最大的遗憾也与人物有关。镜头会动，风会动，手指却在最值得停留的地方缺少连续动作。[复盘](docs/making-of.md) 记录了这次取舍和下一版可以验证的改法。

![白发回眸封面。金蝶簪与白发呼应片头的红蝶](docs/images/snow1.jpg)
