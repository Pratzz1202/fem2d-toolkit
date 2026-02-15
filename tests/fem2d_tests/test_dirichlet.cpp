#include "fem2d/solver/Dirichlet.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

using Catch::Approx;

TEST_CASE("Dirichlet elimination correctness", "[dirichlet]")
{
  std::vector<fem2d::Node> nodes = {{1, 0.0, 0.0, -1, -1}};
  std::vector<fem2d::Material> materials;
  std::vector<std::unique_ptr<fem2d::Element>> elements;
  fem2d::Mesh mesh(nodes, materials, std::move(elements));
  mesh.assignDofs();

  Eigen::SparseMatrix<double> K(2, 2);
  K.setIdentity();
  Eigen::VectorXd F(2);
  F << 1.0, 2.0;

  fem2d::DirichletBC bc{};
  bc.node_id = 1;
  bc.ux = 0.5;

  const auto system = fem2d::applyDirichlet(K, F, {bc}, mesh);
  REQUIRE(system.Kff.rows() == 1);
  REQUIRE(system.ff.size() == 1);
  REQUIRE(system.ff(0) == Approx(2.0));

  Eigen::VectorXd u_free(1);
  u_free(0) = 2.0;
  const auto U = fem2d::expandSolution(system, u_free);
  REQUIRE(U(0) == Approx(0.5));
  REQUIRE(U(1) == Approx(2.0));
}
