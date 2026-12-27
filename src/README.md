# 一帧动画是怎样画出来的

[返回《奶蛙》](../README.md)　·　[站位参数](../campuses/ncepu/layout.h)　·　[动作数据](../motion/)

以下过程以第 13 秒，也就是动作时间轴上第 390 帧为例。

1. [scene.cpp](scene.cpp) 把校门原照复制到当前帧。此时照片四边和原始画幅都不变。
2. [core.h](core.h) 的 `Track` 在相邻关键帧之间插值，得到身体、四肢和嘴部姿势。
3. [actor.h](actor.h) 的 `Actor` 计算躯干和头部旋转、弯曲的手臂以及脚掌位置。网格顶点经过投影和光照计算后，由深度缓冲决定前后遮挡。
4. [stage.h](stage.h) 把渲染出的角色整理成带透明度的图层。几只奶蛙共用同一帧姿势，程序分别计算它们的大小、位置与脚底阴影。
5. [scene.cpp](scene.cpp) 先画阴影，再从后向前绘制舞伴和中间的主角。第 390 帧的四个分身已经展开，第一排的奶蛙最后绘制。
6. 程序比较校名和固定背景区域，随后把 RGB 帧送给 FFmpeg。每个线程可以单独绘制一帧，最终按播放顺序写出。

## 单独检查一个动作

先在项目根目录运行 `bash render.sh preview` 编译程序并解码原照。下面的命令会把第 390 帧写到输出目录，方便检查齐舞时的站位。

```bash
./build/naiwa coat 1 2 390 | ffmpeg -v error -f rawvideo -pixel_format rgb24 \
  -video_size 1152x1536 -i - -frames:v 1 -y output/frame-390.png
```

参数从左到右依次是造型、并行帧数、超采样倍数和原始帧号。将 `coat` 改为 `plain` 可以对比无外套造型。
