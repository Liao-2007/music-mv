# 本地复现

[项目说明](../README.md)　·　[源码导航](source.md)　·　[技术说明](technology.md)

## 环境

在支持 AVX2 和 FMA 的 x86-64 Linux 或 WSL2 中打开本项目目录。使用带 libx264 的 FFmpeg、GNU Make、Bash、G++ 和 Python 3。以下为 Debian 或 Ubuntu 示例。

```bash
sudo apt-get update
sudo apt-get install -y g++ make python3-venv ffmpeg fonts-noto-cjk
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
make check
make smoke
```

首次试渲会从 Google Fonts 获取马善政字体，在写入本地前核验 SHA-256。离线构建可预先将[同一版本的字体](https://github.com/google/fonts/tree/main/ofl/mashanzheng)放在项目根目录并命名为 `brush.ttf`。若校验失败，请对照[字体脚本](../tools/font.py)中的摘要检查版本。署名使用系统的 Noto Serif CJK。

试片位于 `build/smoke.mp4`，从编号 5049 的帧起渲染 90 帧，刚好跨过第 52 镜的入点。无需音频。完整工程可以脱离仓库其他作品单独使用。

## 生成全片

```bash
# 无声合成，默认 2560 × 1440
make silent

# 本地音频需与本片所用录音相同，解码时长约 299.2 秒
make render AUDIO="input/music.mp3"

# 如果另备了同一录音的 SRT 字幕，可改用下面的命令
SUBTITLES="input/subtitles.srt" make render W=1920 AUDIO="input/music.mp3"
```

`W` 可取 1280、1920、2560 或 3840，输出高度分别为 720、1080、1440、2160。四档都是 30 fps，切点相同。交付版只对 1440p 和由其缩小的 720p 做了全片检查。高分辨率会提高纹理内存占用。输出存放在 `build/`，同名成片存在时请先更名。

选择声轨时脚本会按 44.1 kHz 解码测长，明显偏离目标长度时会停止。等长不意味着版本相同，请先试听。交付使用 fdkaac，未安装该工具时会回退到 FFmpeg 自带 AAC 编码器，实际码率和文件摘要可能变化。不同播放器对 MP4 字幕的默认选择也可能不同。

## 轻量版、分镜与自检

```bash
bash preview.sh build/QiLiXiang-Studio-1440p-sound.mp4 build/preview.mp4
python3 tools/inspect_movie.py build/preview.mp4
sha256sum -c ART-SHA256.txt
```

先执行 `make smoke`，再运行 `python3 tools/board.py` 可以用当前时间线重绘并覆盖本目录下的 96 张分镜 JPEG。仅需浏览时可直接打开[分镜册](storyboard.md)。
