# Verification Suite

This document defines the required verification cases for FEM2D.

## V1 — Patch Test (Mandatory)
**Goal:** verify constant strain/stress reproduction.
- Build a small mesh (>= 2 elements for Tri3).
- Impose a linear displacement field:
  - `u(x,y) = a x + b y`
  - `v(x,y) = c x + d y`
- Expected strain:
  - `ex = a`, `ey = d`, `gxy = b + c`
- Stress must be uniform and match analytic values.

**Pass criteria:**
- Stress uniformity across elements within `1e-6` relative tolerance.

## V2 — Manufactured Solution (Recommended)
**Goal:** confirm convergence with mesh refinement.
- Choose smooth `u(x,y), v(x,y)`.
- Compute body force fields to make it exact.
- Apply displacement BCs on boundary.
- Evaluate L2 error of displacement for refined meshes.

**Pass criteria:**
- Error decreases with refinement.

**Current implementation (v1):**
- Residual-based MMS: compute `r = K * U_exact` for a smooth displacement field.
- Check that `||r||` decreases with mesh refinement.

## V3 — Cantilever Benchmark (Sanity)
**Goal:** compare tip displacement against beam theory.
- 2D plane stress cantilever, end load.
- Mesh refinement study (Tri3 or Quad4).

**Pass criteria:**
- Tip displacement trends toward beam theory value.
- Use as sanity, not strict pass/fail.
