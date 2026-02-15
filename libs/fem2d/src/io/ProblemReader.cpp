#include "fem2d/io/ProblemReader.h"

#include "common/Logger.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <unordered_set>
#include <vector>

namespace fem2d {

namespace {

PlaneModel parsePlaneModel(const std::string& type)
{
  if (type == "plane_stress") {
    return PlaneModel::PlaneStress;
  }
  if (type == "plane_strain") {
    return PlaneModel::PlaneStrain;
  }
  throw std::runtime_error("model.type must be 'plane_stress' or 'plane_strain'");
}

ElementType parseElementType(const std::string& type)
{
  if (type == "tri3") {
    return ElementType::Tri3;
  }
  if (type == "quad4") {
    return ElementType::Quad4;
  }
  throw std::runtime_error("element.type must be 'tri3' or 'quad4'");
}

void validateLogLevel(const std::string& level)
{
  if (level == "trace" || level == "debug" || level == "info" || level == "warn" ||
      level == "error") {
    return;
  }
  throw std::runtime_error("output.log_level must be one of: trace, debug, info, warn, error");
}

void requireKeys(const nlohmann::json& obj, const std::vector<std::string>& keys,
                 const std::string& context)
{
  for (const auto& key : keys) {
    if (!obj.contains(key)) {
      throw std::runtime_error(context + " missing required key: " + key);
    }
  }
}

void ensureNoExtraKeys(const nlohmann::json& obj,
                       const std::unordered_set<std::string>& allowed,
                       const std::string& context)
{
  for (const auto& item : obj.items()) {
    if (allowed.find(item.key()) == allowed.end()) {
      throw std::runtime_error(context + " contains unsupported key: " + item.key());
    }
  }
}

} // namespace

Problem ProblemReader::read(const std::string& path)
{
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("Failed to open input file: " + path);
  }

  nlohmann::json j;
  in >> j;

  ensureNoExtraKeys(j, {"metadata", "model", "nodes", "materials", "elements",
                       "boundary_conditions", "loads", "output"},
                    "Top-level JSON");
  requireKeys(j, {"metadata", "model", "nodes", "materials", "elements",
                  "boundary_conditions", "loads", "output"},
              "Top-level JSON");

  Problem problem{};

  // metadata
  const auto& meta = j.at("metadata");
  requireKeys(meta, {"name"}, "metadata");
  problem.metadata.name = meta.at("name").get<std::string>();
  if (meta.contains("units")) {
    problem.metadata.units = meta.at("units").get<std::string>();
  }

  // model
  const auto& model = j.at("model");
  requireKeys(model, {"type"}, "model");
  problem.model = parsePlaneModel(model.at("type").get<std::string>());

  // nodes
  const auto& nodes = j.at("nodes");
  if (!nodes.is_array()) {
    throw std::runtime_error("nodes must be an array");
  }
  problem.nodes.reserve(nodes.size());
  std::unordered_set<int> node_ids;
  for (const auto& node : nodes) {
    requireKeys(node, {"id", "x", "y"}, "nodes[]");
    Node n{};
    n.id = node.at("id").get<int>();
    n.x = node.at("x").get<double>();
    n.y = node.at("y").get<double>();
    if (!node_ids.insert(n.id).second) {
      throw std::runtime_error("Duplicate node id: " + std::to_string(n.id));
    }
    problem.nodes.push_back(n);
  }

  // materials
  const auto& materials = j.at("materials");
  if (!materials.is_array()) {
    throw std::runtime_error("materials must be an array");
  }
  problem.materials.reserve(materials.size());
  std::unordered_set<int> material_ids;
  for (const auto& mat : materials) {
    requireKeys(mat, {"id", "E", "nu"}, "materials[]");
    Material m{};
    m.id = mat.at("id").get<int>();
    m.E = mat.at("E").get<double>();
    m.nu = mat.at("nu").get<double>();
    m.model = problem.model;

    if (!(m.nu > -1.0 && m.nu < 0.5)) {
      throw std::runtime_error("Material id " + std::to_string(m.id) +
                               " has invalid nu (must be -1 < nu < 0.5)");
    }

    if (problem.model == PlaneModel::PlaneStress) {
      if (!mat.contains("thickness")) {
        throw std::runtime_error("Material id " + std::to_string(m.id) +
                                 " missing thickness for plane_stress");
      }
      m.thickness = mat.at("thickness").get<double>();
    } else {
      if (mat.contains("thickness")) {
        common::Logger::logf(common::LogLevel::Warn, "parse",
                             "Plane strain ignores thickness (material id {}).", m.id);
      }
      m.thickness = 1.0;
    }

    if (!material_ids.insert(m.id).second) {
      throw std::runtime_error("Duplicate material id: " + std::to_string(m.id));
    }
    problem.materials.push_back(m);
  }

  // elements
  const auto& elements = j.at("elements");
  if (!elements.is_array()) {
    throw std::runtime_error("elements must be an array");
  }
  problem.elements.reserve(elements.size());
  std::unordered_set<int> element_ids;
  for (const auto& elem : elements) {
    requireKeys(elem, {"id", "type", "material_id", "node_ids"}, "elements[]");
    ElementDef e{};
    e.id = elem.at("id").get<int>();
    e.type = parseElementType(elem.at("type").get<std::string>());
    e.material_id = elem.at("material_id").get<int>();
    e.node_ids = elem.at("node_ids").get<std::vector<int>>();

    if (!element_ids.insert(e.id).second) {
      throw std::runtime_error("Duplicate element id: " + std::to_string(e.id));
    }

    std::unordered_set<int> local_ids;
    for (int nid : e.node_ids) {
      if (!local_ids.insert(nid).second) {
        throw std::runtime_error("Element " + std::to_string(e.id) +
                                 " repeats node id " + std::to_string(nid));
      }
      if (node_ids.find(nid) == node_ids.end()) {
        throw std::runtime_error("Element " + std::to_string(e.id) +
                                 " references missing node " + std::to_string(nid));
      }
    }

    if (material_ids.find(e.material_id) == material_ids.end()) {
      throw std::runtime_error("Element " + std::to_string(e.id) +
                               " references missing material " +
                               std::to_string(e.material_id));
    }

    problem.elements.push_back(e);
  }

  // boundary conditions
  const auto& bcs = j.at("boundary_conditions");
  requireKeys(bcs, {"dirichlet"}, "boundary_conditions");
  const auto& dirichlet = bcs.at("dirichlet");
  if (!dirichlet.is_array()) {
    throw std::runtime_error("boundary_conditions.dirichlet must be an array");
  }
  bool has_any_constraint = false;
  for (const auto& bc : dirichlet) {
    requireKeys(bc, {"node_id"}, "dirichlet[]");
    DirichletBC dbc{};
    dbc.node_id = bc.at("node_id").get<int>();
    if (node_ids.find(dbc.node_id) == node_ids.end()) {
      throw std::runtime_error("Dirichlet BC references missing node " +
                               std::to_string(dbc.node_id));
    }

    if (bc.contains("ux") && !bc.at("ux").is_null()) {
      dbc.ux = bc.at("ux").get<double>();
      has_any_constraint = true;
    }
    if (bc.contains("uy") && !bc.at("uy").is_null()) {
      dbc.uy = bc.at("uy").get<double>();
      has_any_constraint = true;
    }
    if (!dbc.ux.has_value() && !dbc.uy.has_value()) {
      throw std::runtime_error("Dirichlet BC for node " + std::to_string(dbc.node_id) +
                               " has neither ux nor uy specified");
    }

    problem.dirichlet.push_back(dbc);
  }
  if (!has_any_constraint) {
    throw std::runtime_error("No Dirichlet constraints provided (system likely singular)");
  }

  // loads
  const auto& loads = j.at("loads");
  requireKeys(loads, {"nodal_forces"}, "loads");
  const auto& nodal_forces = loads.at("nodal_forces");
  if (!nodal_forces.is_array()) {
    throw std::runtime_error("loads.nodal_forces must be an array");
  }
  for (const auto& nf : nodal_forces) {
    requireKeys(nf, {"node_id", "fx", "fy"}, "nodal_forces[]");
    NodalForce f{};
    f.node_id = nf.at("node_id").get<int>();
    f.fx = nf.at("fx").get<double>();
    f.fy = nf.at("fy").get<double>();
    if (node_ids.find(f.node_id) == node_ids.end()) {
      throw std::runtime_error("Nodal force references missing node " +
                               std::to_string(f.node_id));
    }
    problem.nodal_forces.push_back(f);
  }

  if (loads.contains("body_force")) {
    common::Logger::logf(common::LogLevel::Warn, "parse",
                         "body_force is not supported in v1 and will be ignored.");
  }

  // output
  const auto& output = j.at("output");
  requireKeys(output, {"write_vtk", "vtk_path", "csv_path", "log_level"}, "output");
  problem.output.write_vtk = output.at("write_vtk").get<bool>();
  problem.output.vtk_path = output.at("vtk_path").get<std::string>();
  problem.output.csv_path = output.at("csv_path").get<std::string>();
  problem.output.log_level = output.at("log_level").get<std::string>();
  validateLogLevel(problem.output.log_level);

  return problem;
}

} // namespace fem2d
