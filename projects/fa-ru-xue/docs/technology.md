# 水墨动画的合成顺序

[作品](../README.md)　/　[镜头表](../cuts)　/　[复现指南](reproduce.md)

1. [音乐分析](../tools/music.py) 统计起音与低频峰。剪辑表给定镜头起点、两组取景、转场和特效。镜头在每秒 30 帧的时间轴上执行。
2. [素材管理](../tools/assets.py) 核对字体和模型的 SHA-256。[超分脚本](../tools/upscale.py) 检测上下幅的分界，借助 ONNX Runtime 在 CPU 上分块处理。首次准备墨景即可试片。
3. [纹理生成](../tools/design.py) 准备纸纹、笔触、蝶翼与粒子。[分层工具](../tools/layer.py) 准备额外纹理。墨迹的抵达时间由遮罩调节，雨丝和雪随深度改变视运动。
4. [主合成器](../src/movie.cpp) 计算相机与转场，用 AVX2 采样。红蝶由双翼的投影与轨迹驱动。[图层代码](../src/layer.inc) 让红绸穿过相邻镜头。[封面程序](../src/poster.cpp) 另行合成海报。
5. [编码管道](../tools/encode.sh) 将 YUV 数据交给 FFmpeg。[封装脚本](../tools/finish.sh) 加入本地音乐并派生轻量版。[质量工具](../tools/quality.py) 对照合成器重渲的亮度平面计算抽样 PSNR。

[制作手记](making-of.md) 说明这些选择怎样影响叙事。[检测报告](results.md) 保留原版的帧数、音轨对齐抽检与 SHA-256。
