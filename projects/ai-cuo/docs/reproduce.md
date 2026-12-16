# 从一场花雨开始复现

[作品](../README.md)　/　[源码导航](source.md)　/　[质量检测](results.md)

## 安装

推荐 Linux x86-64 或 Windows 的 WSL2。需要 AVX2 和 FMA、G++ 17 标准支持、Python 3.12、GNU Make、Bash、FFmpeg、FFprobe、libx264 和 Noto CJK。生成分镜预览和渲染都在本地运行。以下以 Ubuntu 24.04 为例。若已克隆仓库，直接从根目录进入项目。

```bash
git clone https://github.com/Liao-2007/music-mv.git
cd music-mv/projects/ai-cuo
sudo apt update
sudo apt install build-essential python3.12-venv ffmpeg fonts-noto-cjk
grep -m1 -w avx2 /proc/cpuinfo
grep -m1 -w fma /proc/cpuinfo
ffmpeg -hide_banner -encoders | grep libx264
python3.12 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
make check
make smoke
```

`make check` 只用 Python 标准库核对时间线、文件哈希和单元测试。原画、原始程序和预览图的校验与初次交付对应。改动这些文件后应先检查差异，确认有意更新再维护清单。`make smoke` 从第 3936 帧渲染到第 3983 帧，输出两秒无声片段 `build/test.mp4`。不需要歌曲、联网模型或另一个作品的文件。

## 本地带音乐渲染

准备自己有权使用、与该时间线对齐的录音。将其放到项目内的 `input/music.mp3`，或替换命令中的路径。WSL 可使用 `"/mnt/d/音乐/爱错.mp3"`。渲染脚本会切到脚本所在的项目目录，请使用相对于该目录的路径或绝对路径。输出目录需提前建立，已有成片受同名保护。

```bash
mkdir -p build
bash render.sh 720p  input/music.mp3 build/review.mp4
bash render.sh 1080p input/music.mp3 build/hd.mp4
bash render.sh 2K    input/music.mp3 build/master.mp4
bash render.sh 4K    input/music.mp3 build/uhd.mp4
```

| 首参数 | 输出尺寸 | x264 目标码率 | 本次实际用途 |
|---|---|---:|---|
| 720p | 1280 × 720 | 5.5 Mbps | 直接试渲 |
| 1080p | 1920 × 1080 | 11 Mbps | 短片测试 |
| 2K | 2560 × 1440 | 20.5 Mbps | 原始母版 |
| 4K | 3840 × 2160 | 40 Mbps | 短片测试 |

四档均为 24 fps。此次交付的轻量版另由母版派生，使用 CRF 18、最大码率 3.2 Mbps，复制主文件音频。用以下命令生成，参数与直接渲染 720p 有区别。

```bash
bash preview.sh build/master.mp4 build/light.mp4
bash render.sh 720p input/music.mp3 build/transition.mp4 3936 3984
make analysis AUDIO=input/music.mp3
```

最后两个数字为起始帧和排他的结束帧。请在 0 到 5832 的范围内选择有音轨的片段。初次使用的音频解码约 238.827 秒，输出在末尾补静默。不同前奏长度会移动所有切点。分析脚本面向本曲长度，结果在终端及 `build/pulse.npy`，不会改写剪辑表。

## 环境差异

- 片名和字幕默认读取 `/usr/share/fonts/opentype/noto`。也可设置 `CJK_PATH` 指向含 NotoSerifCJK-Regular.ttc 与 NotoSerifCJK-Bold.ttc 的目录。
- 要沿用首版音频链路，请在 PATH 中准备 fdkaac 1.0.6。缺少该命令或起点不为零时，会使用 FFmpeg 原生 AAC，目标为 320 kbps，平均码率可能变化。
- 原制作使用 Python 3.12、NumPy 2.5.5、SciPy 1.17.0、Pillow 13.0.0、OpenCV 5.1.0。工程的依赖表列的是下限。不同软件版本和字体可能改变输出字节。建议依次执行命令，避免多个渲染进程共写 `fx/` 和 `cache/`。
- `render.sh` 会用到 GNU 工具与管道，Windows 请在 WSL2 内执行。高分辨率会增加内存和存储占用。先试小片段，确认依赖正常后再渲染全片。

## 重建文档与检查文件

```bash
python3 tools/boards.py --check
python3 tools/frames.py build/master.mp4 build/new-frames
python3 tools/inspect_video.py build/master.mp4 --decode
python3 tools/verify.py build/master.mp4
```

抽帧目标目录须为新目录。画面取样点、标题和文案见 [boards.tsv](boards.tsv)。修改后运行 `python3 tools/boards.py` 可重建分镜册和放映顺序表。时间线与程序里还有绝对秒数绑定的片名、花瓣雨和片尾，移动这些场次时请同时修改合成逻辑。
