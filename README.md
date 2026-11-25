# GPU-Accelerated Real-Time Crowd Simulation

USC CSCI 596 final project. The project explores 2D Boids steering, obstacle-aware
flow-field navigation, and spatial-grid acceleration on the CPU and GPU.
See [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) for the scope and milestones.

## Windows build

Use the **x64 Native Tools Command Prompt for VS 2022**, with the Desktop
development with C++ workload, a Windows SDK, CMake 3.24 or newer, and Ninja.
If CMake or Ninja is missing from `PATH`, the default Visual Studio Community
2022 install bundles both. Run this in the developer prompt as needed.

```bat
set "VS_CMAKE=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%VS_CMAKE%\CMake\bin;%VS_CMAKE%\Ninja;%PATH%"
```

From the repository root, configure, build, and run the smoke test.

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\crowd_smoke.exe
ctest --test-dir build --output-on-failure
```

## Development environment

The Windows machine has Visual Studio Community 2022 17.14, MSVC 19.44,
CMake 3.31.6, Ninja 1.12.1, and a Windows SDK. A native Windows context probe
reported OpenGL 4.6 on an NVIDIA GeForce RTX 3080. The NVIDIA driver is 617.14
and the GPU reports CUDA compute capability 8.6. The CUDA Toolkit compiler
`nvcc` was unavailable. To validate a future CUDA setup, run `nvcc --version`
from the developer prompt, then build and run NVIDIA's `deviceQuery` sample.
[NVIDIA Windows CUDA installation guide](https://docs.nvidia.com/cuda/cuda-installation-guide-microsoft-windows/index.html)
