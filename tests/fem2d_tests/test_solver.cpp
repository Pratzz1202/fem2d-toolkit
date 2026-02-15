#include "fem2d/assembly/Assembler.h"
#include "fem2d/model/Mesh.h"
#include "fem2d/solver/Solver.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

TEST_CASE("Solver correctness against known displacement", "[solver]")
{
  fem2d::Problem problem{};
  problem.model = fem2d::PlaneModel::PlaneStress;

  problem.nodes = {
    {1, 0.0, 0.0, -1, -1},
    {2, 1.0, 0.0, -1, -1},
    {3, 1.0, 1.0, -1, -1},
    {4, 0.0, 1.0, -1, -1}};

  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 150.0;
  mat.nu = 0.25;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;
  problem.materials = {mat};

  fem2d::ElementDef e1{};
  e1.id = 1;
  e1.type = fem2d::ElementType::Tri3;
  e1.material_id = 1;
  e1.node_ids = {1, 2, 3};

  fem2d::ElementDef e2{};
  e2.id = 2;
  e2.type = fem2d::ElementType::Tri3;
  e2.material_id = 1;
  e2.node_ids = {1, 3, 4};

  problem.elements = {e1, e2};

  auto mesh = fem2d::Mesh::fromProblem(problem);
  auto assembly = fem2d::Assembler::assemble(mesh, {});

  // Exact linear displacement field
  const double a = 0.01;
  const double b = -0.02;
  const double c = 0.03;
  const double d = 0.04;

  // Prescribe exact displacement on left edge to remove rigid modes
  for (const auto& node : problem.nodes) {
    if (std::abs(node.x) < 1e-12) {
      fem2d::DirichletBC bc{};
      bc.node_id = node.id;
      bc.ux = a * node.x + b * node.y;
      bc.uy = c * node.x + d * node.y;
      problem.dirichlet.push_back(bc);
    }
  }

  Eigen::VectorXd U_exact(mesh.numDofs());
  for (const auto& node : mesh.nodes()) {
    const double u = a * node.x + b * node.y;
    const double v = c * node.x + d * node.y;
    U_exact(node.dof_u) = u;
    U_exact(node.dof_v) = v;
  }

  // Build equivalent nodal loads for this discrete system
  assembly.F = assembly.K * U_exact;

  const auto solve = fem2d::Solver::solve(mesh, assembly, problem.dirichlet);

  const double err = (solve.U - U_exact).norm();
  REQUIRE(err < 1e-10);
}
