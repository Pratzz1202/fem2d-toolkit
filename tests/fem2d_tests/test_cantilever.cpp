#include "fem2d/assembly/Assembler.h"
#include "fem2d/model/Mesh.h"
#include "fem2d/solver/Solver.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

namespace {

fem2d::Problem makeCantilever(int nx, int ny)
{
  fem2d::Problem problem{};
  problem.model = fem2d::PlaneModel::PlaneStress;

  const double L = 1.0;
  const double H = 0.2;
  const double dx = L / static_cast<double>(nx);
  const double dy = H / static_cast<double>(ny);

  const int npx = nx + 1;
  const int npy = ny + 1;

  int node_id = 1;
  for (int j = 0; j < npy; ++j) {
    for (int i = 0; i < npx; ++i) {
      fem2d::Node node{};
      node.id = node_id++;
      node.x = static_cast<double>(i) * dx;
      node.y = static_cast<double>(j) * dy;
      problem.nodes.push_back(node);
    }
  }

  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 210e9;
  mat.nu = 0.3;
  mat.thickness = 0.01;
  mat.model = problem.model;
  problem.materials = {mat};

  auto nodeId = [npx](int i, int j) { return j * npx + i + 1; };
  int elem_id = 1;
  for (int j = 0; j < ny; ++j) {
    for (int i = 0; i < nx; ++i) {
      fem2d::ElementDef e{};
      e.id = elem_id++;
      e.type = fem2d::ElementType::Quad4;
      e.material_id = 1;
      e.node_ids = {nodeId(i, j), nodeId(i + 1, j), nodeId(i + 1, j + 1), nodeId(i, j + 1)};
      problem.elements.push_back(e);
    }
  }

  // Fixed left edge
  for (const auto& node : problem.nodes) {
    if (std::abs(node.x) < 1e-12) {
      fem2d::DirichletBC bc{};
      bc.node_id = node.id;
      bc.ux = 0.0;
      bc.uy = 0.0;
      problem.dirichlet.push_back(bc);
    }
  }

  const double total_load = -1000.0;
  int right_nodes = 0;
  for (const auto& node : problem.nodes) {
    if (std::abs(node.x - L) < 1e-12) {
      ++right_nodes;
    }
  }
  const double fy = total_load / static_cast<double>(right_nodes);
  for (const auto& node : problem.nodes) {
    if (std::abs(node.x - L) < 1e-12) {
      fem2d::NodalForce f{};
      f.node_id = node.id;
      f.fx = 0.0;
      f.fy = fy;
      problem.nodal_forces.push_back(f);
    }
  }

  return problem;
}

double tipDisplacement(const fem2d::Mesh& mesh, const Eigen::VectorXd& U)
{
  const double L = 1.0;
  double sum = 0.0;
  int count = 0;
  for (const auto& node : mesh.nodes()) {
    if (std::abs(node.x - L) < 1e-12) {
      sum += U(node.dof_v);
      ++count;
    }
  }
  return sum / static_cast<double>(count);
}

} // namespace

TEST_CASE("Cantilever benchmark trends", "[cantilever]")
{
  const double L = 1.0;
  const double H = 0.2;
  const double t = 0.01;
  const double E = 210e9;
  const double P = 1000.0;

  const double I = t * std::pow(H, 3) / 12.0;
  const double delta_theory = P * std::pow(L, 3) / (3.0 * E * I);

  auto run_case = [&](int nx, int ny) {
    auto problem = makeCantilever(nx, ny);
    auto mesh = fem2d::Mesh::fromProblem(problem);
    auto assembly = fem2d::Assembler::assemble(mesh, problem.nodal_forces);
    const auto solve = fem2d::Solver::solve(mesh, assembly, problem.dirichlet);
    const double tip = std::abs(tipDisplacement(mesh, solve.U));
    const double rel_err = std::abs(tip - delta_theory) / delta_theory;
    return rel_err;
  };

  const double err_coarse = run_case(10, 2);
  const double err_fine = run_case(20, 4);

  REQUIRE(err_fine < err_coarse);
  REQUIRE(err_fine < 0.25);
}
