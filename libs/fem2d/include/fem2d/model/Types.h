#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace fem2d {

enum class PlaneModel {
  PlaneStress,
  PlaneStrain
};

enum class ElementType {
  Tri3,
  Quad4
};

struct Node {
  int id = -1;
  double x = 0.0;
  double y = 0.0;
  int dof_u = -1;
  int dof_v = -1;
};

struct Material {
  int id = -1;
  double E = 0.0;
  double nu = 0.0;
  double thickness = 1.0;
  PlaneModel model = PlaneModel::PlaneStress;
};

struct Strain {
  double ex = 0.0;
  double ey = 0.0;
  double gxy = 0.0;
};

struct Stress {
  double sx = 0.0;
  double sy = 0.0;
  double txy = 0.0;
};

struct DirichletBC {
  int node_id = -1;
  std::optional<double> ux;
  std::optional<double> uy;
};

struct NodalForce {
  int node_id = -1;
  double fx = 0.0;
  double fy = 0.0;
};

struct Metadata {
  std::string name;
  std::optional<std::string> units;
};

struct OutputSpec {
  bool write_vtk = true;
  std::string vtk_path;
  std::string csv_path;
  std::string log_level = "info";
};

struct ElementDef {
  int id = -1;
  ElementType type = ElementType::Tri3;
  int material_id = -1;
  std::vector<int> node_ids;
};

struct Problem {
  Metadata metadata;
  PlaneModel model = PlaneModel::PlaneStress;
  std::vector<Node> nodes;
  std::vector<Material> materials;
  std::vector<ElementDef> elements;
  std::vector<DirichletBC> dirichlet;
  std::vector<NodalForce> nodal_forces;
  OutputSpec output;
};

} // namespace fem2d
