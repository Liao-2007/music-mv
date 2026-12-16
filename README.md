<h1 align="center">Music MV</h1>
<p align="center"><strong>AI生成艺术与程序化音乐影像作品集</strong></p>

<p align="center">
  <a href="projects/fa-ru-xue/README.md">壹　发如雪</a>　·　
  <a href="projects/ai-cuo/README.md">贰　爱错</a>　·　
  <a href="CONTRIBUTING.md">收录规范</a>
</p>

一部把时间写进发色，一部把距离留在餐桌上。这里收录音乐影像的原画、分镜、渲染程序与制作笔记。点封面进入作品，点剧照翻阅分镜。

---

## 壹　发如雪

周杰伦　／　水墨动态漫画　／　04:59　／　4K · 30 fps

[![发如雪高清封面。满月、雪山与白发女子，红绸迎风扬起](projects/fa-ru-xue/docs/images/cover.jpg)](projects/fa-ru-xue/README.md)

桃花下，两只手差一点碰到。等到那一点距离终于消失，江上已落满了雪。

[<img src="projects/fa-ru-xue/docs/images/59.jpg" width="32%" alt="桃花树下，两只手即将触碰">](projects/fa-ru-xue/docs/storyboard.md) [<img src="projects/fa-ru-xue/docs/images/167.jpg" width="32%" alt="同一张侧脸，青丝已成雪">](projects/fa-ru-xue/docs/storyboard.md) [<img src="projects/fa-ru-xue/docs/images/270.jpg" width="32%" alt="雪中重逢，两人紧紧相拥">](projects/fa-ru-xue/docs/storyboard.md)

**00:59**　将触未触　 ·　 **02:47**　青丝成雪　 ·　 **04:30**　终于相拥

[进入作品](projects/fa-ru-xue/README.md)　·　[73 镜分镜册](projects/fa-ru-xue/docs/storyboard.md)　·　[原画](projects/fa-ru-xue/docs/art-direction.md)　·　[源码](projects/fa-ru-xue/src)

[技术文档](projects/fa-ru-xue/docs/technology.md)　·　[制作复盘](projects/fa-ru-xue/docs/making-of.md)　·　[复现教程](projects/fa-ru-xue/docs/reproduce.md)　·　[实测报告](projects/fa-ru-xue/docs/results.md)

---

## 贰　爱错 · 爱的代价

王力宏　／　写实风格动态分镜　／　04:03　／　1440p · 24 fps

[![爱错高清封面。夫妻在签字前隔着一张长桌对坐](projects/ai-cuo/docs/images/cover.jpg)](projects/ai-cuo/README.md)

一支钢笔签了两次名。婚礼上飘下的花瓣变成一张张财产清单。多年以后，他在旧街看见两个人分吃一碗面。

[<img src="projects/ai-cuo/docs/frames/youth0.jpg" width="32%" alt="出租屋里的两个人在笑着分一碗面">](projects/ai-cuo/docs/storyboard.md) [<img src="projects/ai-cuo/docs/frames/shower1.jpg" width="32%" alt="教堂变为法院，白花瓣化作财产分割清单">](projects/ai-cuo/docs/storyboard.md) [<img src="projects/ai-cuo/docs/frames/echo1.jpg" width="32%" alt="旧街两端，一边是驻足的男人，一边是分吃晚餐的年轻情侣">](projects/ai-cuo/docs/storyboard.md)

**00:19**　一碗面　 ·　 **02:45**　清单雨　 ·　 **03:45**　树的两侧

[进入作品](projects/ai-cuo/README.md)　·　[64 幅分镜册](projects/ai-cuo/docs/storyboard.md)　·　[原画与提示词](projects/ai-cuo/docs/art-direction.md)　·　[源码](projects/ai-cuo/docs/source.md)

[技术文档](projects/ai-cuo/docs/technology.md)　·　[制作复盘](projects/ai-cuo/docs/making-of.md)　·　[复现教程](projects/ai-cuo/docs/reproduce.md)　·　[实测报告](projects/ai-cuo/docs/results.md)

---

## 两部作品的制作选择

| 母版实测 | 发如雪 | 爱错 |
|---|---|---|
| 尺寸 | 3840 × 2160 | 2560 × 1440 |
| 帧率 | 30 fps | 24 fps |
| 帧数 | 8,978 | 5,832 |
| 视频时长 | 299.267 秒 | 243.000 秒 |
| 平均视频码率 | 28.24 Mbps | 20.48 Mbps |
| 平均音频码率 | 325.30 kbps | 320.03 kbps |
| 原画 | 20 张双联图，40 幅 | 32 张双联图，64 幅 |
| 剪辑 | 73 镜 | 94 段画面与 1 段片尾 |
| 底图处理 | 分块超分辨率 | Lanczos4 插值、局部反差 |
| 运动设计 | 墨晕、振翅、红绸 | 粒子换材质、镜裂、焦点移动 |

两部作品均使用 Python 准备素材、C++ 逐帧合成、FFmpeg 编码。母版为 H.264 High、YUV420p、BT.709，声音为 44.1 kHz 双声道 AAC-LC。分辨率指合成输出。人物采用生成的关键姿态，动作主要靠剪辑表现。

## 在本地试一个片段

按各自的复现教程安装依赖，在对应目录运行 `make check` 和 `make smoke`。两种测试片段都无需音乐。《发如雪》首次试渲会下载并校验字体和超分模型。

仓库只公开可展示的图片、说明与程序。录音、成片和视频分卷不随仓库分发。作品为独立创作练习，歌名和演唱者用于标明音乐来源。复现带声版本或公开传播前，请自行确认相关授权。

[如何收录下一部作品](CONTRIBUTING.md)　·　[检查公开文件与链接](tools/check_collection.py)
