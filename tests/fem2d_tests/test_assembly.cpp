#include "fem2d/assembly/Assembler.h"
#include "fem2d/model/Mesh.h"

#include <catch2/catch_test_macros.hpp>

#include <Eigen/Dense>

TEST_CASE("Global assembly reproducibility and correctness", "[assembly]")
{
  fem2d::Problem problem{};
  problem.model = fem2d::PlaneModel::PlaneStress;

  problem.nodes = {
    {1, 0.0, 0.0, -1, -1},
    {2, 1.0, 0.0, -1, -1},
    {3, 0.0, 1.0, -1, -1}};

  fem2d::Material mat{};
  mat.id = 1;
  mat.E = 1.0;
  mat.nu = 0.0;
  mat.thickness = 1.0;
  mat.model = fem2d::PlaneModel::PlaneStress;
  problem.materials = {mat};

  fem2d::ElementDef elem{};
  elem.id = 1;
  elem.type = fem2d::ElementType::Tri3;
  elem.material_id = 1;
  elem.node_ids = {1, 2, 3};
  problem.elements = {elem};

  auto mesh = fem2d::Mesh::fromProblem(problem);

  const auto assembly1 = fem2d::Assembler::assemble(mesh, {});
  const auto assembly2 = fem2d::Assembler::assemble(mesh, {});

  REQUIRE(assembly1.K.nonZeros() == assembly2.K.nonZeros());
  REQUIRE((assembly1.K - assembly2.K).norm() < 1e-12);

  Eigen::Matrix<double, 6, 6> expected;
  expected << 0.75, 0.25, -0.5, -0.25, -0.25, 0.0,
    0.25, 0.75, 0.0, -0.25, -0.25, -0.5,
    -0.5, 0.0, 0.5, 0.0, 0.0, 0.0,
    -0.25, -0.25, 0.0, 0.25, 0.25, 0.0,
    -0.25, -0.25, 0.0, 0.25, 0.25, 0.0,
    0.0, -0.5, 0.0, 0.0, 0.0, 0.5;

  Eigen::MatrixXd Kdense(assembly1.K);
  CAPTURE(Kdense);
  CAPTURE(expected);
  REQUIRE((Kdense - expected).norm() < 1e-12);
}
