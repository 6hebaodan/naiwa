# Naiwa · 奶蛙

[中文首页](../README.md) · [Watch the full silent clip](../campuses/ncepu/dance.mp4) · [Six stills](../campuses/ncepu/storyboard.jpg)

Naiwa (奶蛙) is a cartoon character familiar to many viewers of Chinese short videos. This project takes the same dance to different university campuses in China. How much can a single photograph, a jacket and a few steps tell you about a school?

## First stop · North China Electric Power University

Naiwa wears a black puffer jacket embroidered with 华电, the university’s Chinese short name. At about 13 seconds, four more dancers step out from behind the first one.

<p align="center"><img src="../campuses/ncepu/preview.gif" width="360" alt="Naiwa claps and raises one foot before four more dancers join in front of the university gate"></p>

The gold lettering on the gate stays visible throughout the dance. The camera never moves. All five dancers fit on the narrow strip of pavement in the original photograph, with no cropping or added scenery.

## Try it locally

In the repository root on Debian, Ubuntu or a compatible WSL installation, run the following commands.

```bash
sudo apt install g++ imagemagick ffmpeg python3
python3 scripts/verify.py demo
bash render.sh preview
bash render.sh main
python3 scripts/verify.py 60fps
```

The preview goes to `output/preview.jpg`. The full render goes to `output/NCEPU_Gate_60fps.mp4`. The bundled clip and default render are silent.

[Campus files](../campuses/ncepu/) hold the photograph, embroidery and layout. [Motion tracks](../motion/) drive the dance. [C++ source](../src/) handles geometry, lighting, shading, shadows and compositing on the CPU.

An independent fan animation. The university is not affiliated with the project.
