# FEM2D Design (v1)

## Scope
- Static linear elasticity, small strain
- 2D: `plane_stress` or `plane_strain`
- Elements: `tri3`, `quad4`
- Solver: direct sparse (Eigen SimplicialLDLT)

## Units
- Units are **user-responsibility**; solver assumes consistency.

## DOF Ordering
- 2 DOF per node: `(ux, uy)`
- Nodes sorted by `node_id` ascending
- Global DOF index:
  - `dof_u(node_i) = 2*i`
  - `dof_v(node_i) = 2*i + 1`

## Element Conventions
### Tri3
- Node ordering must be CCW
- If area is negative, auto-fix by swapping nodes 2 and 3 (warn)
- If area <= eps: throw

### Quad4
- Node ordering must be CCW around boundary
- Standard layout: `n1` bottom-left, `n2` bottom-right, `n3` top-right, `n4` top-left
- If `detJ <= 0` at any Gauss point: throw

## Plane Model
- `plane_stress`: thickness required and used in stiffness
- `plane_strain`: thickness ignored; default to 1.0 if omitted

## Determinism
- IDs are unique integers
- Nodes/materials/elements sorted by ID for assembly
- Assembly order is stable and deterministic

## Runtime Invariants (Debug Expectations)
- Tri3 area > eps
- Quad4 detJ > 0 at all Gauss points
- Assembled K symmetric within tolerance
- Reduced Kff symmetric
- Residual norm reported
- Prescribed DOFs satisfied within tolerance

## Output
- CSV: `node_id, x, y, ux, uy`
- VTU: displacement `U` as point data, stress components and von Mises as cell data

