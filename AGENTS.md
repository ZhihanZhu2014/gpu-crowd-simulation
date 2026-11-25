# AGENTS.md — Codex Instructions for GPU Crowd Simulation

These instructions apply to work in this repository. Read **`PROJECT_CONTEXT.md` first** for the professor-approved scope, deliverables, and development roadmap. If instructions conflict, prioritize the user's latest explicit request and the actual course requirements; raise the conflict before changing scope.

## Mission

Build a **small, explainable, reproducible C++/CUDA/OpenGL project** for USC CSCI 596:

**GPU-Accelerated Real-Time Crowd Simulation with Spatial Hashing and Flow-Field Navigation.**

Core system: **2D Boids-style agents + obstacle-aware flow-field navigation + dynamic agent spatial grid + CPU naïve / CPU grid / CUDA grid implementations + OpenGL visualization + honest benchmarks**.

The professor approved the conceptual proposal, **not any particular code architecture or claim of performance**. Final GitHub repo is due **December 11, 2026**; the roughly one-minute preliminary presentation is **November 30 or December 2** and should show the preliminary GitHub repository.

## First action in a new repository

1. Inspect repository files and git status; do not assume the project is empty.
2. Inspect actual toolchain/environment relevant to the task (Windows C++ compiler, CMake, OpenGL/GLFW, NVIDIA GPU, CUDA Toolkit). Never claim a check passed without running it.
3. Summarize what exists, what is missing, and the **smallest testable next milestone**.
4. Present a concise implementation plan before large architectural edits; make only the changes needed for the agreed milestone.
5. If the machine cannot run CUDA, keep CPU development moving and explain the required GPU environment. Do not pretend CUDA was tested.

## Scope control

- **In scope:** 2D agent state, separation/alignment/cohesion, goal steering, static obstacle map, CPU-built flow field, dynamic spatial indexing, CPU/GPU backend comparison, OpenGL real-time viewer, tests, benchmarks, GitHub documentation.
- **Not default tasks:** 3D crowds, skeletal animation, large art assets, full game framework, Unreal/Unity, MPI/multi-node, multi-GPU, advanced collision physics, dynamic obstacle editing, CUDA–OpenGL interoperability, sophisticated GUI.
- Do not add libraries or change build systems merely for elegance. Use maintainable components and minimal dependencies.
- Do not delete working implementations or rewrite unrelated modules without explaining why.
- If time pressure requires reducing a core feature (especially CUDA spatial grid), surface the tradeoff promptly; do not silently redefine project completion.

## Milestone discipline

Work on **one milestone at a time**, in this order unless directed otherwise:

1. Environment / CMake / minimal executable.
2. Working CPU Boids and simple 2D viewer.
3. Static obstacles, target, and flow-field guidance.
4. CPU spatial grid with a preserved naïve baseline and correctness checks.
5. CUDA implementation, correct grid/index updates, GPU/CPU validation.
6. Benchmarks, README, reproducible demo and final polish.

It is fine to introduce a **CUDA naïve prototype** as an intermediate kernel test; it does not replace the required spatial-grid CUDA target.

Every substantial change should end with a short report:

- **Changed:** relevant paths / behavior.
- **Verified:** exact build/test/run commands executed and their outcomes.
- **Not verified:** anything not run, blocked, or unsupported on this machine.
- **Next:** the smallest next task and any risks.

## Implementation rules

- Prefer C++17 or later with CMake; retain cross-platform structure where practical, but prioritize the actual Windows environment.
- Keep rendering separate from simulation and navigation. Simulation must be testable without an OpenGL window.
- Keep the **navigation grid** (obstacles + flow field) distinct from the **agent spatial grid** (neighbor lookup).
- Use a fixed simulation time step or document the timestep/integration strategy; define explicit velocity and acceleration limits.
- Use an explicit seed for reproducible initial conditions. Avoid nondeterministic tests unless necessary and documented.
- Keep CPU naïve, CPU grid, and CUDA simulation rules as aligned as possible so performance comparisons mean something.
- Prefer simple, readable data structures first. Explain any GPU-specific transformations such as structure-of-arrays, key sorting, cell offsets, or atomic writes.
- Protect GPU reads/writes against races; use separate input/output state buffers where needed. Guard array bounds and handle empty cells.
- Flow-field computation may remain on the CPU. For uniform-cost, 4-neighbor grid maps, BFS is an acceptable minimal planner; document assumptions and unreachable cells.
- Static obstacle avoidance must be demonstrated, not merely claimed. Explain limitations such as dense-agent deadlocks and possible wall overlap.
- Keep external libraries and their licenses documented. Do not copy third-party code into the project without attribution and license compliance.

## Validation requirements

Before calling a milestone complete, add/run appropriate checks:

- Baseline build/run works in the actually available environment.
- Behavior stays finite (no NaNs or runaway speeds) over a representative simulation interval.
- Basic obstacle/navigation test: reachable goal, wall detour, and unreachable cell.
- CPU grid neighbor queries agree with brute-force neighborhood checks on small deterministic inputs.
- GPU and CPU states are compared with a stated tolerance and consistent update semantics.
- Avoid relying only on the visual appearance of movement as proof of correctness.

If a tool or GPU is not accessible, label the affected checks **not run** and give an exact command or procedure to run later.

## Benchmark integrity

- **Never fabricate or estimate measured FPS, millisecond timings, speedups, GPU utilization, or agent counts achieved.**
- Use comparable workloads: same agent counts, initial seed, map, steering weights, timestep, iteration count, and population density where possible.
- Separate **simulation-only time** from **end-to-end/rendering FPS**. If measuring both, label them clearly.
- Warm up CPU/GPU as appropriate; repeat runs; document aggregation (e.g., median) and hardware specs.
- GPU timings must account for asynchronous execution (e.g., CUDA events or explicit synchronization).
- Disclose costs of GPU spatial-grid construction, memory transfers, and rendering when relevant.
- Do not imply linear-time performance merely because a grid is used; workload, cutoff radius, density, and occupancy affect complexity.
- If a baseline is too slow for large N, show tested ranges and state that it was omitted for time/memory constraints.
- Never present predicted numbers in a report as observed results.

## Repository hygiene and handoff

- Use focused commits with clear descriptions when git is available; do not push or overwrite remote history without the user's instruction.
- Keep README current with *actual* build requirements, commands, key controls, implementation status, methodology, limitations, and measurements.
- Avoid committing `build/`, binary artifacts, IDE caches, local paths, secrets, or large raw output files.
- Add or update small targeted tests when changing simulation, spatial indexing, navigation, or CUDA logic.
- Do not create empty scaffolding across the entire planned architecture; implement only modules needed now.
- Preserve this file and `PROJECT_CONTEXT.md` unless explicitly asked to update the project policy.

## Suggested next action

At the start, inspect the environment and repository, report what is available, and propose an **M0/M1 plan** (CMake + tiny executable + basic CPU boids/viewer) with concrete acceptance tests. **Do not generate the full final project in one pass.**
