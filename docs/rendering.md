# 渲染与验证

[返回《奶蛙》](../README.md)　·　[华电篇](../campuses/ncepu/)　·　[动作表](../motion/)

## 先看作品

仓库里的 [完整短片](../campuses/ncepu/dance.mp4) 是可直接下载的无声 MP4。不想编译也能查看 [动态预览](../campuses/ncepu/preview.gif) 和 [六帧分镜](../campuses/ncepu/storyboard.jpg)。

## 从源码开始

以下命令在项目根目录执行。渲染依赖 Bash、支持 C++17 和 OpenMP 的 g++、能解码 WebP 的 ImageMagick，以及带 libx264 的 FFmpeg。验证脚本只使用 Python 3 标准库、FFmpeg 和 ffprobe。无需独立显卡。

```bash
sudo apt install g++ imagemagick ffmpeg python3
python3 scripts/verify.py demo
bash render.sh preview
```

第一条验证命令检查随项目分发的短片。预览成功后，打开 `output/preview.jpg`，检查角色脚底、校名和字幕位置。

| 命令 | 在 output 目录中生成 | 规格 |
| --- | --- | --- |
| `bash render.sh preview` | `preview.jpg` | 六帧预览 |
| `bash render.sh main` | `NCEPU_Gate_60fps.mp4` | 1152 × 1536，60 fps，1492 帧 |
| `bash render.sh classic` | `NCEPU_Gate_Classic.mp4` | 1152 × 1536，30 fps，无外套 |
| `bash render.sh mobile` | `NCEPU_Gate_Mobile.mp4` | 720 × 960，30 fps，746 帧 |
| `bash render.sh all` | 以上三种视频 | 完整重建 |

每次渲染会覆盖同名输出。手机版默认复用已生成的高清片。改过动作或音频后，请用 `all` 一次更新三版。编译缓存位于 `build/` 中。默认同时绘制 6 帧，内存有限时可运行 `WORKERS=2 bash render.sh main`。

## 给本地版本配音

仓库不包含原音轨。可以用自己准备的 AAC 音轨做本地配音，长度建议为 24.87 秒，起点与画面一致。渲染器会复制输入文件的第一条音轨。

```bash
AUDIO="/path/to/voice.m4a" bash render.sh main
AUDIO="/path/to/voice.m4a" python3 scripts/verify.py 60fps
```

也可以把音频放在 `local/audio.m4a`，脚本会自动读取。明确需要静音时，用 `AUDIO=none bash render.sh all`。本地音轨、普通导出文件和编译缓存会被 Git 忽略。

## 检验成片

```bash
bash render.sh all
python3 scripts/verify.py
```

只生成主片时，使用 `python3 scripts/verify.py 60fps`。如指定了音轨，验证时传入相同的 `AUDIO` 值。

- 渲染器在编码前逐帧检查校名区域和字幕框以外的上半部背景。两项计数都应为 0。
- 验证脚本核对原照的 SHA-256、视频尺寸、帧率、时长、帧数、字幕出入点和音轨。
- 看到 `Inscription overlap` 时，按日志中的 30 fps 帧号定位画面，先检查 [站位参数](../campuses/ncepu/layout.h)。看到 `Background changed` 时，检查字幕框和人物最高点。

## 更新首页预览

运行以下命令会覆盖华电篇的三份展示文件。脚本仅选取视频画面，始终排除音频。

```bash
bash render.sh preview
bash render.sh mobile
bash scripts/showcase.sh
python3 scripts/verify.py demo
```
