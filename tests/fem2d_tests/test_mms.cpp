#include "fem2d/assembly/Assembler.h"
#include "fem2d/model/Mesh.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

namespace {

fem2d::Problem makeStructuredQuad4(int nx, int ny)
{
  fem2d::Problem problem{};
  problem.model = fem2d::PlaneModel::PlaneStress;

  const double L = 1.0;
  const double H = 1.0;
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
  mat.E = 200.0;
  mat.nu = 0.3;
  mat.thickness = 1.0;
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

  return problem;
}

double residualMeasure(const fem2d::Mesh& mesh, const Eigen::SparseMatrix<double>& K)
{
  Eigen::VectorXd U(mesh.numDofs());
  for (const auto& node : mesh.nodes()) {
    const double u = node.x * node.x + 0.5 * node.y * node.y;
    const double v = 0.25 * node.x * node.y + node.y * node.y;
    U(node.dof_u) = u;
    U(node.dof_v) = v;
  }

  const Eigen::VectorXd r = K * U; // zero traction/body force baseline
  const double rnorm = r.norm();
  const double unorm = U.norm();
  return rnorm / (1.0 + unorm);
}

} // namespace

TEST_CASE("Manufactured solution residual decreases with refinement", "[mms]")
{
  const std::vector<std::pair<int, int>> meshes = {{4, 4}, {8, 8}, {16, 16}};
  std::vector<double> residuals;

  for (const auto& m : meshes) {
    auto problem = makeStructuredQuad4(m.first, m.second);
    auto mesh = fem2d::Mesh::fromProblem(problem);
    auto assembly = fem2d::Assembler::assemble(mesh, {});
    residuals.push_back(residualMeasure(mesh, assembly.K));
  }

  REQUIRE(residuals.size() == 3);
  REQUIRE(residuals[1] < residuals[0]);
  REQUIRE(residuals[2] < residuals[1]);
}
