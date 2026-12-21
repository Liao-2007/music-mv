# 七里香

**周杰伦　／　录音室版剪辑　／　04:59.20　／　2560 × 1440 · 30 fps**

[![晨光照在稻田上，白云在山谷两侧打开](docs/images/cover.jpg)](docs/storyboard.md)

他把她画进速写本。她把纸船放进水渠。直到雨停，他才看到那本画册里还有自己的侧脸。

这部动态漫画用同一座山谷的三个时刻串起一首歌。晴天有窗外吵闹的麻雀、偷看鱼盘的橘猫和舍不得吃的草莓。入夜后，雨水把窗台、院子和星空连在一起。日落时，他们穿过金色稻田，交换各自留下的那一页。

[<img src="docs/frames/018.jpg" width="32%" alt="女孩与猫等着鱼盘落桌">](docs/storyboard.md) [<img src="docs/frames/045.jpg" width="32%" alt="星空倒映在水田里">](docs/storyboard.md) [<img src="docs/frames/090.jpg" width="32%" alt="雨后逆光下的两人">](docs/storyboard.md)

[96 镜分镜册](docs/storyboard.md)　·　[原画与美术设计](docs/art-direction.md)　·　[时间线](timeline.txt)　·　[源码导航](docs/source.md)

[技术说明](docs/technology.md)　·　[制作复盘](docs/making-of.md)　·　[复现教程](docs/reproduce.md)　·　[成片检测](docs/results.md)

## 先看 3 秒

按[复现教程](docs/reproduce.md)准备 Linux 环境，在本目录执行 `make smoke`。它会试渲第 52 镜开始前后的 90 帧，输出无声的 `build/smoke.mp4`。首次构建需要取得标题字体。

## 本次剪辑

画面按 299.20 秒的录音重新计时。第二轮副歌回到小院，顺着屋檐的水看落叶堆起来。此前的现场版使用了另一段唱词，不能把两版音频直接互换。尾奏收在空书桌和风声里。

公开工程包含 31 张双联原画、96 张逐镜预览和完整画面渲染程序。录音、歌词文件、私人播放页和整片均不包含在仓库中。使用音乐或对外发布前请确认相应授权。人物是原创虚构角色，歌手姓名仅用于标明音乐来源。
