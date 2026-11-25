# GPU-Accelerated Real-Time Crowd Simulation

USC CSCI 596 final project. The project explores 2D Boids steering, obstacle-aware
flow-field navigation, and spatial-grid acceleration on the CPU and GPU.
See [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) for the scope and milestones.

Milestones 0 through 2 provide a Windows build, a CPU all-pairs Boids
baseline, static obstacles, single-goal flow-field navigation, and a 2D
GLFW/OpenGL viewer. The next milestone adds a CPU neighbor grid.

## Windows build

Use the **x64 Native Tools Command Prompt for VS 2022**, with the Desktop
development with C++ workload, a Windows SDK, and CMake 3.24 or newer.
The commands below use CMake's Visual Studio generator and MSBuild.
If CMake is missing from `PATH`, run this in the developer prompt for the
default Visual Studio Community 2022 installation.

```bat
set "VS_CMAKE=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%VS_CMAKE%\CMake\bin;%PATH%"
```

From the repository root, build and test the CPU simulation. The headless
configuration requires no downloads or graphics libraries.

```bat
cmake -S . -B build/headless -G "Visual Studio 17 2022" -A x64
cmake --build build/headless --config Release
build\headless\Release\crowd_smoke.exe
ctest --test-dir build/headless -C Release --output-on-failure
```

### OpenGL viewer

The viewer requests an OpenGL 2.1 context and uses basic OpenGL drawing calls.
The first viewer configuration downloads a pinned, SHA-256-checked GLFW 3.4
source archive. For an offline build, unpack the matching source archive and
append `"-DFETCHCONTENT_SOURCE_DIR_GLFW=C:\path\to\glfw-source"` to the configure
command. [Pinned GLFW 3.4 source archive](https://codeload.github.com/glfw/glfw/tar.gz/7b6aead9fb88b3623e3b3725ebb42670cbe4c579) · [GLFW zlib/libpng license](https://www.glfw.org/license.html)

```bat
cmake -S . -B build/viewer -G "Visual Studio 17 2022" -A x64 -DCROWD_BUILD_VIEWER=ON
cmake --build build/viewer --config Release
build\viewer\Release\crowd_viewer.exe
```

The demo starts 64 cyan agents on the left of a gray wall, using seed 42.
They move through the opening above the wall toward the amber goal on
the right. The blue arrows show which neighboring cell lowers the cost
to the goal. Press **Esc** or close the window to exit.

With a graphical desktop available, the smoke check opens the window,
checks that OpenGL rendered the wall, goal, arrows, and agent motion, and
exits automatically.

```bat
build\viewer\Release\crowd_viewer.exe --smoke
```

## Simulation and validation

- The CPU library checks every agent pair each step, giving it quadratic work
  in the agent count. The viewer reads the simulation state for drawing.
- In the 96 × 60 world, agents consider neighbors within 7 units and repel
  neighbors closer than 3 units. Separation, alignment, and cohesion have
  weights of 16, 0.75, and 6 respectively. The acceleration limit is 20
  units/s², and the speed limit is 10 units/s.
- The simulation reads one state buffer, writes the next, and swaps buffers
  after each fixed 1/60-second step. It updates velocity before position and
  reflects agents at the rectangular boundary. After a render stall, the
  viewer limits elapsed time added to the accumulator to 0.1 s per frame.
- The 24 × 15 navigation grid uses square cells of 4 world units.
  A CPU breadth-first search from the goal assigns the shortest
  four-neighbor distance to each reachable cell. Blocked and unreachable
  cells have distinct costs and no outgoing direction. The fixed map is
  built once per scene.
- A reachable agent steers toward the center of its downhill neighbor
  at a desired speed capped at 8 units/s. Inside the goal cell it slows
  toward the center. Flow steering is added to the Boids acceleration
  before clamping. Each step checks movement on X and then Y, stopping
  the corresponding velocity component if a move would enter a blocked
  cell.
- The Boids-only tests isolate the steering rules and compare two seeded
  256-agent runs for 600 steps. Navigation tests cover a known shortest
  detour, a sealed-off region, wall sliding, diagonal corner blocking,
  and an agent actually following the field around a wall.

On the Windows development machine, both Release builds passed all three
CTest tests. In the viewer's seeded scene, all **64 of 64 agents** entered
the goal cell at least once within 1,800 steps. The test checked that all
centers stayed in walkable cells and velocities stayed finite and bounded.
The OpenGL smoke check confirmed the scene layers and motion over 60 steps.

Agents are modeled as points. A drawn marker can overlap a wall edge
while its center remains in free space. Boids interactions use distance
and can act across a wall. Dense crowds can still stall at bottlenecks or
push agents back out of the goal cell.

## Coursework connections

| Homework | Connection to the final project |
| --- | --- |
| HW1, HW4, HW5 | The linked-cell molecular dynamics code motivates assigning nearby agents to buckets in M3. M2's fixed navigation grid stores walkability and cost to the goal. |
| HW2 | The tree reduction in `global_avg.c` is background for distributed computation. |
| HW3 | The strong and weak scaling analysis in `plot_results.py` informs the planned benchmark comparisons across workload sizes. |
| HW6 | The submitted CUDA histogram in `pdf.cu` demonstrates kernel launches and explicit synchronization. The Windows CUDA smoke check uses the same launch and synchronization pattern before CPU-side result validation. |
| HW7 | M2 adapts the reusable OpenGL display-list pattern in `atomv.c`. The viewer compiles wall, goal, and arrow geometry once, then draws agent positions from the current simulation state each frame. |

The final project's navigation work combines a new four-neighbor flow
field with autonomous Boids steering and obstacle constraints.

## Development environment

The Windows machine has Visual Studio Community 2022 17.14, MSVC 19.44,
CMake 3.31.6, and a Windows SDK. The Ninja probe on this machine missed
header dependencies with the localized compiler output. The documented
Windows build uses MSBuild to track them. A native OpenGL context probe
reported OpenGL 4.6 on an NVIDIA GeForce RTX 3080 with driver 617.14. The GPU
reports CUDA compute capability 8.6.

CUDA was verified with NVIDIA's portable CUDA 13.2.1 components in the local,
Git-ignored `build/cuda-toolchain-check` directory. The `nvcc` compiler
(13.2.78) used MSVC 19.44 to compile and link a standalone C++17 `.cu` file
for `sm_86`. The RTX 3080 executed the kernel and all 1,024 values copied
back to the CPU matched the reference. An independent driver-only PTX JIT
check also passed. The crowd project currently builds its CPU backend.
[NVIDIA CUDA component manifest](https://developer.download.nvidia.com/compute/cuda/redist/redistrib_13.2.1.json)

To repeat the smoke check on this Windows machine, run these commands from
the repository root in the x64 Visual Studio developer prompt.

```bat
set "PATH=%CD%\build\cuda-toolchain-check\toolkit\bin;%PATH%"
nvcc -arch=sm_86 -std=c++17 -Xcompiler=/utf-8 build\cuda-toolchain-check\cuda_smoke.cu -o build\cuda-toolchain-check\cuda_smoke.exe
build\cuda-toolchain-check\cuda_smoke.exe
```
