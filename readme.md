# About

Demo of a GLSL/C++ shader. 
Uses [GLFW](https://www.glfw.org/docs/latest/), [GLAD](https://glad.dav1d.de/), [Assimp](https://assimp.org/), and [IMgui](https://imgui.org/).

## Controls
- Mouse to look around
- <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> to move
- <kbd>shift</kbd> to go faster
- <kbd>esc</kbd> to unlock mouse, click on window to lock again

## Lighting
- Gouraud (per-vertex) ambient & diffuse
- Attenuation

## Post-processing:
1. slight pixelation
2. Dithering
3. De-dithering for soft effect
4. HDR & Bloom
5. gamma correction
6. Object outline
7. Fog/DOF
8. Vignette

# Websites I Stole Code From
- [Learn OpenGL](https://learnopengl.com/)
- [Bayer Matrices](https://github.com/tromero/BayerMatrix)
- [Purp’s N64 Soft/Blurry Post Process Effect](https://godotshaders.com/shader/n64-post-process-effect/)
- [Jitter](https://godotshaders.com/shader/ps1-psx-model/)
- [Vignette](https://www.shadertoy.com/view/lsKSWR)
