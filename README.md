# CAE-Toolkit (FEM2D + CG)

## What it does
A production‑ready 2D linear elasticity FEM solver supporting Tri3 and Quad4 elements with plane stress/strain, plus a minimal CG library for future iterative solves.

## Build
System deps (recommended for local dev):
```bash
brew install eigen nlohmann-json fmt cli11 catch2 spdlog
cmake --preset dev-debug
cmake --build --preset dev-debug
```

First-time build with internet (FetchContent):
```bash
cmake --preset ci
cmake --build --preset ci
```
Note: `ci` enables clang-tidy and sanitizers.

## Run
From `CAE-Toolkit/`:

```bash
./build/dev-debug/apps/fem2d_cli/fem2d_cli --input path/to/problem.json
```

Demo (built‑in cantilever generator):

```bash
./build/dev-debug/apps/fem2d_cli/fem2d_cli --demo cantilever_quad4 --mesh 20x4 --out out/demo.vtu
```

## View results
Open the generated `*.vtu` in ParaView.

## Verification
- Kernel tests (constitutive, Tri3/Quad4 stiffness symmetry, assembly, Dirichlet)
- Patch tests (Tri3, Quad4)
- **Rotated Quad4 patch test** (catches Jacobian mapping errors)
- Cantilever benchmark trend test

Run tests:
```bash
ctest --preset dev-debug
```

## Docs
- Input schema: `docs/fem2d_input_schema.md`
- Design notes: `docs/fem2d_design.md`
- Verification suite: `docs/verification.md`
