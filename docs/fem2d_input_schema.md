# FEM2D Input/Output Schema (v1)

This document defines the **exact** JSON input contract and required outputs for the `fem2d_cli` solver. All consumers and tests must follow this contract exactly.

## Scope
- Static linear elasticity, small strain
- 2D: `plane_stress` or `plane_strain`
- Elements: `tri3`, `quad4`
- Loads: nodal forces (body force reserved for later)

## JSON Top-Level Object
Required top-level keys (no additional top-level keys are allowed in v1):
- `metadata`
- `model`
- `nodes`
- `materials`
- `elements`
- `boundary_conditions`
- `loads`
- `output`

## Types and Constraints
### `metadata`
- `name` (string, required)
- `units` (string, optional)

### `model`
- `type` (string, required): `"plane_stress"` or `"plane_strain"`

### `nodes`
Array of objects:
- `id` (int, required, unique)
- `x` (number, required)
- `y` (number, required)

### `materials`
Array of objects:
- `id` (int, required, unique)
- `E` (number, required)
- `nu` (number, required, must satisfy `-1 < nu < 0.5`)
- `thickness` (number, required for `plane_stress`)
  - For `plane_strain`, `thickness` is optional; if omitted, default to `1.0`.

### `elements`
Array of objects:
- `id` (int, required, unique)
- `type` (string, required): `"tri3"` or `"quad4"`
- `material_id` (int, required, must reference `materials.id`)
- `node_ids` (int array, required)
  - `tri3`: exactly 3 node IDs
  - `quad4`: exactly 4 node IDs
  - Node IDs must exist in `nodes` and must be unique within the element.
  - **Ordering:** nodes must be counterclockwise (CCW).
    - `tri3`: CCW around the triangle.
    - `quad4`: CCW around the boundary with standard layout
      (`n1` bottom-left, `n2` bottom-right, `n3` top-right, `n4` top-left).

### `boundary_conditions`
Object with:
- `dirichlet` (array, required)
  - Each entry:
    - `node_id` (int, required, must reference `nodes.id`)
    - `ux` (number or null, optional)
    - `uy` (number or null, optional)
  - At least one constrained DOF is required to avoid rigid body modes.

### `loads`
Object with:
- `nodal_forces` (array, required)
  - Each entry:
    - `node_id` (int, required, must reference `nodes.id`)
    - `fx` (number, required)
    - `fy` (number, required)
- `body_force` (object, optional, reserved for later)
  - If present in v1, it must be ignored and logged as unsupported.

### `output`
Object with:
- `write_vtk` (bool, required)
- `vtk_path` (string, required)
- `csv_path` (string, required)
- `log_level` (string, required): `"trace" | "debug" | "info" | "warn" | "error"`

## Determinism Rules
- IDs are integers and must be unique within their category.
- All lookups and DOF assignment are in ascending `node_id` order.
- Elements must be iterated in ascending `element.id` order for assembly.

## Validation Rules (Hard Fail)
- Duplicate IDs in `nodes`, `materials`, or `elements`.
- Missing references (unknown `node_id` or `material_id`).
- `nu` outside `(-1, 0.5)`.
- Element with repeated node IDs.
- Degenerate elements:
  - `tri3`: area <= eps
  - `quad4`: detJ <= 0 at any Gauss point
- No Dirichlet constraints.

## Output Contract
### `stdout`
Must include a summary line with:
- `nNodes`, `nElems`, `nnz(K)`, solve time, `max|U|`

### CSV (`output.csv_path`)
- Columns: `node_id, x, y, ux, uy`
- Rows sorted by `node_id`

### VTK (`output.vtk_path`)
VTU (XML Unstructured Grid):
- Points: `(x, y, 0)`
- Cells:
  - `tri3` => VTK_TRIANGLE (5)
  - `quad4` => VTK_QUAD (9)
- PointData:
  - `U` (vec3, z = 0)
- CellData:
  - `sigma_x`, `sigma_y`, `tau_xy`, `von_mises`

## Example (Minimal)
```json
{
  "metadata": {"name": "cantilever_tri3"},
  "model": {"type": "plane_stress"},
  "materials": [
    {"id": 1, "E": 210000000000.0, "nu": 0.3, "thickness": 0.01}
  ],
  "nodes": [
    {"id": 1, "x": 0.0, "y": 0.0},
    {"id": 2, "x": 1.0, "y": 0.0},
    {"id": 3, "x": 1.0, "y": 0.2},
    {"id": 4, "x": 0.0, "y": 0.2}
  ],
  "elements": [
    {"id": 1, "type": "tri3", "material_id": 1, "node_ids": [1, 2, 3]},
    {"id": 2, "type": "tri3", "material_id": 1, "node_ids": [1, 3, 4]}
  ],
  "boundary_conditions": {
    "dirichlet": [
      {"node_id": 1, "ux": 0.0, "uy": 0.0},
      {"node_id": 4, "ux": 0.0, "uy": 0.0}
    ]
  },
  "loads": {
    "nodal_forces": [
      {"node_id": 2, "fx": 0.0, "fy": -1000.0},
      {"node_id": 3, "fx": 0.0, "fy": -1000.0}
    ]
  },
  "output": {
    "write_vtk": true,
    "vtk_path": "out/cantilever.vtu",
    "csv_path": "out/cantilever.csv",
    "log_level": "info"
  }
}
```
