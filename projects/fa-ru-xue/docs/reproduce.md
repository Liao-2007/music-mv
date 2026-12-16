# 从原画复现作品

[首页](../README.md) · [制作手记](making-of.md) · [原画索引](art-direction.md) · [验收记录](results.md)

## 运行环境

原工程使用 Linux x86-64、G++ 14、Python 3.12、FFmpeg 7.1 和 CPU 版 ONNX Runtime。合成器显式使用 AVX2 指令，建议使用支持 AVX2 的 Linux 电脑或 Windows 上的 WSL2。脚本依赖 Bash、GNU Make、curl、FFprobe、libx264 和 Noto Serif CJK 字体。无需 Blender 或独立显卡。

在 Ubuntu 24.04 或相应 WSL2 发行版中安装依赖。首次进入时从仓库根目录运行 `cd projects/fa-ru-xue`。后续命令均在该项目目录执行。

```bash
sudo apt-get update
sudo apt-get install -y build-essential python3.12-venv ffmpeg curl fonts-noto-cjk
grep -m1 -w avx2 /proc/cpuinfo
ffmpeg -hide_banner -encoders | grep libx264
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
make check
sha256sum -c docs/results/art-sha256.txt
```

`make check` 只需要 Make 和 Python 标准库。它会检查 73 行剪辑参数、20 张原画的尺寸、镜头时间和转场。全流程建议预留约 8 GB 磁盘空间，安装环境、缓存、成片和分卷会同时占用空间。

## 不需要音乐的最短路径

```bash
make smoke
make covers
make gallery
```

| 命令 | 会发生什么 | 查看结果 |
|---|---|---|
| `make smoke` | 编译合成器，生成特效与第一组底图，输出第 336 帧和 15 帧的视频 | `build/title.png`、`build/test.mp4` |
| `make covers` | 用月下雪峰和回眸特写排版两张封面 | `build/snow0.png`、`build/snow1.png` |
| `make gallery` | 准备全部画面并取每一镜的中间帧 | `build/stills/01.jpg` 至 `73.jpg` |
| `make video` | 将 8,978 帧直接送给 FFmpeg，生成无声画面 | `build/visual-4k.mp4` |

第一次运行会由 [assets.py](../tools/assets.py) 下载两个固定输入，并在读取前验证 SHA-256。离线环境可自行放置脚本指定版本的 `build/brush.ttf` 与 `build/anime.pth`。标题使用 Google Fonts 提供的马善政字体三字子集，朱印和封面署名使用系统字体。模型取自 [Real-ESRGAN 的 v0.2.5.0 发布页](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0)，文件为 `realesr-animevideov3.pth`。字体、模型和依赖库各自遵循上游许可。

## 剪辑表

每个镜头一行，空格分隔，时间以秒表示。以下是黑发切换到白发的两行。

```text
160.05 winter0 .557 .461 1.132 .557 .461 1.045 flash .81 red,flake
164.61 winter1 .557 .461 1.045 .567 .364 1.36 brush 1.65 snow
```

| 字段 | 解释 |
|---|---|
| 1 | 镜头开始时间，乘 30 并取最近帧 |
| 2 | 原画主名与编号。0 取上幅，1 取下幅 |
| 3–5 | 起始相机中心 x、y 和缩放值。坐标归一化至 0–1，左上为原点 |
| 6–8 | 结束相机中心和缩放值。缩放越大，视野越窄 |
| 9–10 | 入场方式和时长。`cut` 硬切、`soft` 叠化、`flash` 亮场、`black` 暗场、`iris/sink` 径向晕染、`brush/rev` 横向笔触 |
| 11 | 逗号分隔的效果名。`-` 留空，`rush/build` 控制镜头速度，`flake/snow/blast` 控制雪量，`fly/back/close/away` 控制红蝶路径 |

上一镜的结束时间包含下一镜的转场时长。例中两镜在 164.61 秒开始交叠，约 166.26 秒完全过渡到白发。修改局部效果时还要看 [layer.inc](../src/layer.inc) 和 [movie.cpp](../src/movie.cpp) 里的场景名与时间条件。

只渲染这一段可执行以下命令。范围为起始帧到结束帧，包含起始帧，不含结束帧。

```bash
make compile fx
python tools/upscale.py art/winter.png
bash tools/encode.sh 4860 5070 build/change.mp4
```

这个区间为 162–169 秒，涉及同一张原画的上下两幅。如果更换了模型或裁切算法，请运行 `python tools/upscale.py --force` 重建缓存。既有缓存按照原画时间判断更新。强制刷新缓存后，用 `bash tools/encode.sh 0 8978 build/visual-4k.mp4` 更新完整无声文件。

## 本地加入音乐

项目不附带音频。将有权使用且时间对齐的录音放在 `input/music.mp3`，或者指定 `AUDIO`。剪辑表按首次制作使用的约 299.24 秒版本编排。另一版录音即使时长相近，也可能有不同长度的片头静音。

```bash
export AUDIO="$HOME/Music/my-authorized-track.mp3"
make analysis
make preview
make quality
```

- `analysis` 将 16 kHz 分析样本与低频数据放在 `build/`，在终端输出节拍周期候选和峰值时间。
- `master` 自动依赖完整无声画面，复制 H.264 视频流并生成双声道 AAC，输出 `build/FaRuXue-4K.mp4`。文件元数据对应本项目曲目。
- `preview` 会先运行 `master`，再单独生成 `build/FaRuXue-720p.mp4`。只想要 4K 时使用 `make master`。
- `verify` 复核已生成的主文件与本地音源。验证脚本用到 Python 断言，请保持默认解释器选项。
- `quality` 要求先有主文件，输出亮度 PSNR 抽样结果和十五格预览图 `build/encoded.jpg`。

## 分卷与下载页源码

```bash
python -m unittest discover -s tests
make package
python delivery/serve.py build/FaRuXue-4K.mp4 dist
```

[pack.py](../delivery/pack.py) 在新的 `dist/` 目录生成独立 ZIP、校验清单、Windows 合并工具和本地网页。每个 ZIP 内是一段原始字节，最大载荷 214,000,000 字节。已有目录会受到保护。需要再次打包时，可用 `python delivery/pack.py build/FaRuXue-4K.mp4 dist/new-run` 指定新目录。

[serve.py](../delivery/serve.py) 只监听本机 `127.0.0.1:8090`。启动后访问本机根路径即可测试浏览器分块保存。页面会核对每块的大小和 SHA-256，适用于支持文件选择器的桌面 Chrome 或 Edge。也可以把所有 ZIP 解压到同一目录，再双击生成的 BAT。Windows 脚本依赖系统的 certutil 和 findstr。不要将不同编码版本的分卷混用。

## 常见故障

| 现象 | 检查位置 |
|---|---|
| 编译失败或非法指令 | 确认使用 x86-64 和 AVX2。编译带有 `-march=native`，请在目标机重编译 |
| 缺少字体 | 检查 `/usr/share/fonts/opentype/noto/` 中的 NotoSerifCJK-Bold.ttc 与 NotoSerifCJK-Regular.ttc |
| 下载哈希不符 | 核对 [assets.py](../tools/assets.py) 中的版本。本项目只解析已校验的权重 |
| 找不到底图 | 检查是否处于 `projects/fa-ru-xue/`，执行 `make plates`，错误发生在转场时也要准备上一镜 |
| 校验时长失败 | 对照 [成片数据](results.md)，核实音源开头、结束和版本 |
