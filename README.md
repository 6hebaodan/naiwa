# 奶蛙

**奶蛙 × 中国高校**　·　[English](docs/english.md)

奶蛙是国内短视频里许多人熟悉的卡通形象。我想带它去不同的大学跳同一支舞，看看每次换到一所学校，哪些细节能让同学一眼认出自己的校园。

## 第一站 · 华北电力大学

奶蛙穿上绣着「华电」的黑色羽绒服，站在校门的金色大字旁边。留意第 13 秒，它往中间一退，身后就多出了四个舞伴。

<p align="center">
  <a href="campuses/ncepu/dance.mp4"><img src="campuses/ncepu/preview.gif" width="360" alt="华北电力大学校门前，一只奶蛙拍手、抬腿，随后变成五只并排齐舞"></a>
</p>

<p align="center">
  <a href="campuses/ncepu/dance.mp4"><strong>完整短片 · 24.87 秒 · 无声</strong></a>　·　
  <a href="campuses/ncepu/storyboard.jpg">六帧分镜</a>　·　
  <a href="campuses/ncepu/">华电篇制作笔记</a>
</p>

原照片底部只露出了一小段路面。为了让五只奶蛙都站得下，我让中间的一只稍微靠前，两侧的往后错开。照片四边都保留下来，校名也从头到尾看得清。

## 从哪里开始

| 想做什么 | 去哪里看 |
| --- | --- |
| 看校园实景和奶蛙是怎样合在一起的 | [华电校门、服装与站位](campuses/ncepu/) |
| 改一段舞步或口型 | [身体、手臂、脚步和嘴型的关键帧](motion/) |
| 看奶蛙是怎样画出来的 | [角色建模](src/actor.h) · [光照和材质](src/core.h) · [合成与阴影](src/stage.h) |
| 在自己电脑上生成视频 | [渲染与验证](docs/rendering.md) |
| 给下一所大学做一版 | [新校园制作指南](docs/new-campus.md) |

## 试着渲染六帧

在 Linux 或 Windows 的 WSL 中，进入项目根目录。项目用 C++ 在 CPU 上绘制三维角色，再用 FFmpeg 合成视频。以下命令适用于已配置软件源的 Debian 或 Ubuntu 环境。

```bash
sudo apt install g++ imagemagick ffmpeg python3
bash render.sh preview
```

打开 `output/preview.jpg` 可以看到六个动作。运行 `bash render.sh main` 生成 1152 × 1536、60 帧每秒的完整视频。仓库内的展示片和默认渲染都没有音轨。

这是个人制作的校园同人动画，与学校官方无关。
