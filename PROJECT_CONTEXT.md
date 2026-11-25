# CSCI 596 Final Project — Project Context

> **Purpose:** This document is the authoritative handoff of the project decisions made in ChatGPT for use by Codex and future contributors. Read it before proposing architecture or writing code. It describes the **approved proposal**, recommended implementation choices, delivery constraints, and open technical risks. It is not a claim that any feature has already been implemented.
>
> **Status as of November 24, 2026:** The professor has confirmed by email that the proposed project scope is acceptable. Implementation status is **not yet verified**. Do not assume a working repository, completed modules, available CUDA GPU, or benchmark results.

## 1. Course and deliverables

- **Course:** USC CSCI 596 — Scientific Computing and Visualization (Fall 2026).
- **Project option:** **I. Programming**, not the research-proposal alternative.
- **Official assignment:** A programming project related to material covered in the class. Relevant areas include simulation, parallel computing, and scientific visualization. The assignment encourages MS students to create a GitHub repository useful as a professional portfolio showcase.
- **Topic discussion:** The assignment requested agreement on the topic by **Friday, November 20, 2026**. **The user reports that the professor has already approved the proposal by email.**
- **Preliminary presentation:** A roughly **one-minute informal in-class outline** on **Monday, November 30** or **Wednesday, December 2, 2026**, covering the **problem, methods, and expected results**. The assignment specifies showing **only the preliminary GitHub repository** at this stage. Do not assume a fully finished project is required for this presentation.
- **Final deadline:** **Friday, December 11, 2026**. Create a GitHub repository containing the final project and submit its URL to Brightspace. If working in a team, each member submits the same repository URL separately.
- **Primary deliverable:** A functional, documented GitHub code repository. The README, demonstrations, tests, and benchmark data described below are **recommended project-quality practices**, not separate items explicitly mandated by the two-page assignment.

## 2. Approved project proposal

### Title

**GPU-Accelerated Real-Time Crowd Simulation with Spatial Hashing and Flow-Field Navigation**

### Approved summary

Build a **real-time crowd simulation for game-like environments** with many autonomous agents. Each agent combines:

1. **Boids-style local steering:** separation, alignment, and cohesion.
2. **Flow-field global navigation:** movement toward a goal while routing around obstacles.
3. **Spatial grid / spatial hashing:** efficient local neighbor queries instead of scanning all agent pairs.
4. **CUDA parallelization:** GPU acceleration of agent updates.
5. **OpenGL visualization:** an interactive, real-time view of the simulation.

The proposal also states that performance will be evaluated across varying agent counts using three approaches:

- **CPU naïve:** all-pairs neighbor search.
- **CPU spatial grid:** restricted local neighbor search.
- **CUDA spatial grid:** GPU-parallel agent simulation with spatial partitioning.

The professor approved this **conceptual scope**. Specific library selections, exact scene sizes, kernel organization, rendering implementation, and optional UI features below are **planning recommendations** unless separately approved.

### Primary problem statement

> How can we simulate large numbers of autonomous game agents in real time while supporting both local crowd interactions and global navigation around obstacles?

### Expected outcomes (hypotheses, not measured claims)

- Spatial neighbor queries should reduce unnecessary pairwise work when neighborhood radius and agent density are controlled.
- CUDA parallelism may improve simulation throughput as agent count increases, but GPU transfer/launch overhead can make small simulations slower.
- Combining flow-field guidance with local steering should enable crowd-like motion toward goals around static obstacles.
- The system should yield an explainable CPU-versus-GPU performance study and a visually demonstrable game-engine-style subsystem.

**Do not invent speedups, FPS, maximum supported agent counts, or successful behaviors. Verify them experimentally.**

## 3. Why this is more than a repeat of homework

Prior project discussions covered these **course concepts** (this is not a verified audit of the user's personally submitted HW code):

| Course context | Technique relevant to this project | How the final project extends it |
| --- | --- | --- |
| HW1 / molecular dynamics | Pair interactions, linked-cell spatial localization, algorithmic complexity | Apply neighbor-query ideas to autonomous agent behavior rather than atom forces |
| HW3 / scalability | Runtime measurement and scaling comparisons | Analyze performance across crowd populations and implementation strategies |
| HW4 / parallel molecular dynamics | Parallel simulation and spatial decomposition | Integrate simulation ideas into a game-style crowd system |
| HW5 / hybrid MPI + OpenMP | Parallel-programming concepts | Useful background; MPI and multi-node execution are **not** required |
| HW6 / CUDA | GPU kernels and CPU/GPU timing | Implement a new crowd-specific GPU data path and neighborhood algorithm |
| HW7 / visualization | Scientific/MD visualization and OpenGL | Build an interactive viewer for the new simulation domain |

**Differentiation:** The interesting new application is **autonomous crowd behavior + goal-directed flow-field navigation + obstacle-aware movement**, integrated with spatially accelerated GPU simulation. Simply displaying particles or copying an MD kernel is not the project objective. Do not claim the underlying Boids, flow fields, CUDA, or spatial hashing algorithms are newly invented research contributions.

## 4. Scope decisions

### Core targets (the approved project to work toward)

| Component | Intent / completion criterion |
| --- | --- |
| 2D agent simulation | Maintain positions and velocities; agents advance consistently with a fixed simulation time step |
| Local steering | Separation, alignment, and cohesion demonstrably influence movement |
| Goal navigation | Agents move toward a designated goal |
| Obstacles + flow field | Static blocked cells and a computed direction/cost field guide agents around obstacles |
| Spatial neighborhood search | Dynamic agent-to-cell indexing; agents query relevant nearby cells only |
| CPU baselines | Naïve all-pairs and grid-based implementations share simulation rules and test inputs |
| CUDA implementation | Agent updates are actually executed on an NVIDIA GPU; spatial-index construction and update strategy are documented |
| OpenGL visualization | A running 2D viewer shows agents, obstacles, and their motion |
| Validation and benchmarking | Behavioral sanity checks plus reproducible CPU/GPU timing comparisons |
| GitHub delivery | Clear README and source code; final repository URL submitted by December 11 |

**Important nuance:** CPU-only milestones are useful fallback progress but do **not** replace the professor-approved GPU plan. If CUDA becomes impossible, flag the issue immediately and discuss a scope adjustment with the user/professor rather than silently claiming the original plan was completed.

### Recommended but not essential for a first complete version

- Click to change goal; recompute flow field on the CPU.
- Toggle spatial-grid and flow-vector debug overlays.
- Simple runtime readout: agent count, backend, simulation time, FPS.
- A short GIF/video of the running program in the GitHub README.
- Instanced rendering and improved visualization if time permits.

### Explicitly out of scope unless the user approves a change

- A complete video game or integration with Unity/Unreal.
- 3D navigation, human character meshes, skeletal animation, complex asset pipelines.
- Advanced rigid-body physics, continuous collision detection, sophisticated crowd avoidance solvers.
- MPI multi-node orchestration or multi-GPU support.
- Dynamic obstacle editing, sophisticated navigation meshes, multi-goal planner, advanced CUDA–OpenGL interoperability as prerequisites.

Keep the result a focused **simulation/algorithm/performance** project, not a general-purpose game engine.

## 5. Conceptual architecture

```text
Static obstacle map + goal
        |
        v
CPU flow-field builder (BFS for uniform-cost 4-neighbor grids,
or Dijkstra if movement costs vary)
        |
        +-----------------------+
                                |
Agent position/velocity        flow vectors
        |                       |
        v                       |
Dynamic spatial agent grid     |
(cell memberships / ranges)    |
        |                       |
        +-----------+-----------+
                    |
                    v
        Local steering + goal steering
        separation / alignment / cohesion
                    |
                    v
        Integrate agent velocity + position
                    |
         +----------+----------+
         |                     |
        CPU                   CUDA
         |                     |
         +----------+----------+
                    |
                    v
             OpenGL 2D viewer
                    |
                    v
         Behavioral checks + benchmarks
```

### Two different grids — do not confuse them

1. **Navigation grid:** Mostly static cells describing obstacles, cost-to-go, and flow direction. Typically rebuild when the goal or map changes. Can be constructed on CPU and copied to GPU as needed.
2. **Dynamic agent spatial grid:** Rebuilt or updated as agents move; indexes agents by current location for neighborhood queries. CPU and CUDA implementations may use different data layouts.

These solve different problems and should remain separately named and tested.

### Local motion model

A reasonable prototype combines weighted steering vectors:

\[
\mathbf{s} = w_f\mathbf{s}_{flow} + w_s\mathbf{s}_{separation}
+ w_a\mathbf{s}_{alignment} + w_c\mathbf{s}_{cohesion}.
\]

Then clamp acceleration/speed and integrate consistently using a fixed \(\Delta t\). These are implementation details, not evidence that the resultant motion is physically exact. Define and document coordinate conventions, neighborhood radius, boundary handling, and behavior weights.

### Navigation algorithm

For a simple uniform-cost grid, a **4-neighbor BFS from the goal** is a low-complexity starting point. For nonuniform costs, use **Dijkstra's algorithm**. Mark blocked cells impassable; unreachable cells should have no valid guidance direction. Navigation correctness is more important than fancy smoothing. Flow fields do not automatically guarantee collision-free, deadlock-free paths for finite-size agents; add simple local wall avoidance / position constraints where necessary, and document limitations.

### CUDA design cautions

- Moving one agent per thread is straightforward; **building a correct GPU spatial grid is a separate, potentially difficult problem**.
- Consider a staged implementation: CUDA naïve steering as a diagnostic intermediate, followed by CUDA grid construction/query.
- Avoid in-place reads/writes that cause order-dependent behavior or races; prefer input/output buffers (double buffering) and explicit synchronization at kernel boundaries.
- An implementation calling a CUDA kernel while all work stays on the CPU is **not** a CUDA crowd simulator.
- Measure actual GPU kernel time with appropriate GPU timing/synchronization, and distinguish simulation-only timing from end-to-end frame time including CPU↔GPU transfers and rendering.
- Do not prematurely require CUDA–OpenGL interoperability; a verified copy-to-host path is acceptable for the initial implementation.

## 6. Development roadmap and milestone acceptance

This is the **recommended sequence**, not a professor-mandated internal schedule. The near-term presentation should show the preliminary GitHub repository and an accurate status.

### M0 — Environment and repository (start immediately)

- Set up a dedicated repository, suggested name: `gpu-crowd-simulation`.
- Inspect actual Windows development environment, compiler, CMake, graphics support, NVIDIA GPU and CUDA Toolkit.
- Check `nvidia-smi` and `nvcc --version` where appropriate; do not infer GPU availability from an installed PyTorch package.
- Choose a maintainable build strategy and write initial README and `AGENTS.md`.

**Acceptance:** Clean CMake configuration and a small executable; actual toolchain status documented.

### M1 — Simple CPU crowd + visualization

- Define agent state and fixed-timestep simulation loop.
- Implement local steering: separation, alignment, cohesion.
- Draw agents as 2D points/triangles/arrows using OpenGL; avoid complex models.

**Acceptance:** A reproducible small crowd simulation runs without obvious numerical instability.

### M2 — Static obstacles + flow-field navigation

- Add walkable/blocked map, one goal, and cost/direction field.
- Combine flow guidance with local steering.
- Demonstrate agents moving toward the goal around an obstacle layout; validate reachable/unreachable cells.

**Acceptance:** At least one deterministic test scenario and an explainable visual example.

### M3 — CPU grid + correctness baseline

- Preserve a CPU all-pairs implementation as an algorithmic baseline.
- Implement dynamic agent spatial indexing and neighborhood queries on CPU.
- Compare behavior on small deterministic scenes; verify neighbors and finite states.

**Acceptance:** CPU naïve and CPU grid use the same rules and produce comparable results within documented tolerances.

### M4 — CUDA crowd simulation

- Establish actual GPU execution and simple correctness checks.
- Parallelize agent update, then develop the GPU spatial-index/query pipeline.
- Keep CPU flow-field generation if it reduces complexity.
- Validate outputs and run without data races or out-of-range access.

**Acceptance:** CUDA-backed simulation works for representative scenes; GPU spatial-grid approach is documented and compared fairly.

### M5 — Benchmarking, presentation, and release

- Test multiple agent counts, e.g. **1k / 5k / 10k / 25k / 50k**; treat these as **targets**, not guarantees. Scale up only if hardware allows.
- Record repeated timing runs, warm-up policy, machine specs, population density, and simulation configuration.
- Chart CPU naïve vs CPU grid vs CUDA grid simulation time, and compute speedups only from real measurements.
- Include a short demo, architecture explanation, build instructions, limitations, and accurate results in README.
- Prepare the **~one-minute preliminary presentation** for November 30 or December 2, showing only the preliminary GitHub repository per the assignment.
- Submit repository URL by December 11, 2026.

**Acceptance:** A reviewer can understand, build, run, and assess the simulation without guessing missing commands.

### Proposed near-term priority

Because time is limited after November 24, prioritize **a working demo and repository for the presentation**, then CPU spatial grid / CUDA correctness and fair measurements. Keep optional visual polish secondary. A scope issue should be surfaced immediately, not hidden until the deadline.

## 7. Testing and benchmarking expectations

### Behavioral / correctness tests

- Fixed seed and fixed time step for repeatable scenarios.
- Agents have finite positions and velocities and obey chosen speed bounds.
- Separation has an observable effect in close encounters.
- Flow-field path around a simple wall reaches the goal when a path exists.
- Blocked and unreachable cells are handled correctly.
- Neighbor sets for the CPU grid match brute-force checks on small scenes.
- CUDA positions/velocities are compared with a CPU reference using justified numerical tolerances; floating-point operations may differ in order.

### Performance method

- Keep agent rules, map, time step, behavior weights, and population distribution consistent across comparisons.
- Include a fair **simulation-only metric**; add end-to-end FPS separately to avoid conflating rendering with simulation performance.
- Include warm-up and multiple repeated runs; report typical values (e.g., median) and optionally variability.
- Synchronize device work before reading elapsed times; specify CUDA event or wall-clock method.
- Distinguish GPU kernel compute, grid construction, host/device transfers, and rendering if breakdown is available.
- For O(N²) naïve runs, limit very large N if impractical; report missing data honestly with a reason.
- **Never make up benchmark numbers or claim a speedup before measurement.**

## 8. Suggested toolchain and repository layout

Tools below are **suggested**, not prescribed by the professor:

- C++17 or later, CMake, Windows-compatible compiler/toolchain.
- GLFW + OpenGL for a small viewer, with a minimal loader or build setup as needed.
- CUDA Toolkit + NVIDIA CUDA-capable GPU for the CUDA backend.
- Simple math utilities or a small library; minimize dependencies.

```text
gpu-crowd-simulation/
├── README.md
├── PROJECT_CONTEXT.md
├── AGENTS.md
├── CMakeLists.txt
├── include/
├── src/
│   ├── main.cpp
│   ├── simulation/      # agent rules and CPU simulation
│   ├── navigation/      # obstacle grid and flow field
│   ├── spatial/         # agent neighbor indexing
│   ├── gpu/             # CUDA implementation
│   └── rendering/       # OpenGL viewer
├── tests/
├── benchmarks/
├── docs/
└── assets/              # only small, necessary demo assets
```

Do **not** create empty folders and placeholder files merely to match this illustration. Let the actual structure evolve from working milestones. Do not commit compiler outputs, large benchmark dumps, personal paths, or unrelated assets.

## 9. Open questions to resolve with actual environment / early prototyping

1. Is an NVIDIA CUDA-capable GPU available **where the code will run**, and is its toolchain functioning?
2. Which Windows compiler and OpenGL/GLFW setup can build a small executable cleanly?
3. Which CUDA spatial grid strategy is practical within the deadline (e.g., key-sort-ranges versus atomic cell insertion with bounded storage)?
4. Which deterministic scenes can validate navigation, obstacle handling, and CPU/GPU parity?
5. Which agent counts, density patterns, and timing protocol are feasible on the available hardware?
6. What visual demonstration and preliminary repo state can honestly be shown at the presentation?

Do not silently answer these by assumption. Confirm them during implementation.

## 10. What to tell Codex first

> Read `PROJECT_CONTEXT.md` and `AGENTS.md` before modifying code. This is a professor-approved USC CSCI 596 final project, due December 11, 2026. Start by inspecting the local repository and Windows build/CUDA environment, reporting the actual state, and proposing the smallest runnable M0/M1 implementation. Do not implement all milestones at once. Preserve the approved scope and flag any missing prerequisites.
