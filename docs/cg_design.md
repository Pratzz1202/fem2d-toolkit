# CG Design (v1)

## Scope
- Conjugate Gradient solver for SPD systems
- Intended as optional iterative backend for FEM later

## API
- `cg::solve(A, b, x, max_iters, tol)`
  - `A`: Eigen sparse matrix (SPD)
  - `b`: RHS vector
  - `x`: initial guess (updated in place)

## Notes
- No preconditioning in v1
- Intended primarily for benchmarking and future integration
