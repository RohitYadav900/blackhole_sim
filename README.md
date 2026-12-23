# Black Hole Explorer — C + raylib + GLSL

## Build (your setup: raylib installer + w64devkit)
Open PowerShell in this folder and run:

```powershell
& "C:\raylib\w64devkit\bin\gcc.exe" main.c -o blackhole.exe -O2 -std=c99 -Wall -I"C:\raylib\raylib\src" -L"C:\raylib\w64devkit\lib" -lraylib -lopengl32 -lgdi32 -lwinmm
```

If that library folder does not match your installation, use the folder containing `libraylib.a`.
Keep `blackhole.fs` beside `blackhole.exe`. Run `.\blackhole.exe`.

## Controls
- Left mouse drag: orbit the view
- Right mouse drag: pan
- Mouse wheel: zoom
- WASD: move/pan
- Space: pause
- D: toggle accretion disk
- F: fullscreen
- R: reset
- H: hide UI

## Physics / accuracy
The shader numerically integrates the Schwarzschild null-orbit equation
`u'' + u = 3u^2` in units G=c=M=1 to estimate the bending angle and critical
impact parameter `b_crit = 3*sqrt(3) M`. This is a Schwarzschild (non-rotating)
black-hole visualization. The accretion-disk appearance, Doppler boost and
secondary image are visual approximations, not full general-relativistic
radiative transfer. It is not a Kerr renderer or a precision scientific instrument.

The shader performs per-pixel numerical integration; performance depends on GPU.
