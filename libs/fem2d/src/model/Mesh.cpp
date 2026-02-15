#include "fem2d/model/Mesh.h"

#include "fem2d/elements/Quad4Element.h"
#include "fem2d/elements/Tri3Element.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace fem2d {

Mesh::Mesh(std::vector<Node> nodes, std::vector<Material> materials,
           std::vector<std::unique_ptr<Element>> elements)
    : nodes_(std::move(nodes)), materials_(std::move(materials)),
      elements_(std::move(elements))
{
  buildMaps();
}

Mesh Mesh::fromProblem(const Problem& problem)
{
  auto nodes = problem.nodes;
  auto materials = problem.materials;
  auto elements = std::vector<std::unique_ptr<Element>>{};

  std::sort(nodes.begin(), nodes.end(), [](const Node& a, const Node& b) {
    return a.id < b.id;
  });
  std::sort(materials.begin(), materials.end(), [](const Material& a, const Material& b) {
    return a.id < b.id;
  });

  auto elem_defs = problem.elements;
  std::sort(elem_defs.begin(), elem_defs.end(), [](const ElementDef& a, const ElementDef& b) {
    return a.id < b.id;
  });

  std::unordered_map<int, int> node_id_to_index;
  node_id_to_index.reserve(nodes.size());
  for (size_t i = 0; i < nodes.size(); ++i) {
    node_id_to_index[nodes[i].id] = static_cast<int>(i);
  }

  std::unordered_map<int, int> mat_id_to_index;
  mat_id_to_index.reserve(materials.size());
  for (size_t i = 0; i < materials.size(); ++i) {
    mat_id_to_index[materials[i].id] = static_cast<int>(i);
  }

  elements.reserve(elem_defs.size());
  for (const auto& def : elem_defs) {
    const auto mat_it = mat_id_to_index.find(def.material_id);
    if (mat_it == mat_id_to_index.end()) {
      throw std::runtime_error("Material id not found: " + std::to_string(def.material_id));
    }
    const auto& mat = materials.at(static_cast<size_t>(mat_it->second));
    if (def.type == ElementType::Tri3) {
      if (def.node_ids.size() != 3) {
        throw std::runtime_error("Tri3 element must have exactly 3 node IDs");
      }
      std::array<int, 3> ids{def.node_ids[0], def.node_ids[1], def.node_ids[2]};
      const auto n0 = node_id_to_index.at(ids[0]);
      const auto n1 = node_id_to_index.at(ids[1]);
      const auto n2 = node_id_to_index.at(ids[2]);
      std::array<Eigen::Vector2d, 3> X{
        Eigen::Vector2d(nodes[static_cast<size_t>(n0)].x, nodes[static_cast<size_t>(n0)].y),
        Eigen::Vector2d(nodes[static_cast<size_t>(n1)].x, nodes[static_cast<size_t>(n1)].y),
        Eigen::Vector2d(nodes[static_cast<size_t>(n2)].x, nodes[static_cast<size_t>(n2)].y)};
      elements.emplace_back(std::make_unique<Tri3Element>(def.id, ids, X, mat));
    } else if (def.type == ElementType::Quad4) {
      if (def.node_ids.size() != 4) {
        throw std::runtime_error("Quad4 element must have exactly 4 node IDs");
      }
      std::array<int, 4> ids{def.node_ids[0], def.node_ids[1], def.node_ids[2], def.node_ids[3]};
      const auto n0 = node_id_to_index.at(ids[0]);
      const auto n1 = node_id_to_index.at(ids[1]);
      const auto n2 = node_id_to_index.at(ids[2]);
      const auto n3 = node_id_to_index.at(ids[3]);
      std::array<Eigen::Vector2d, 4> X{
        Eigen::Vector2d(nodes[static_cast<size_t>(n0)].x, nodes[static_cast<size_t>(n0)].y),
        Eigen::Vector2d(nodes[static_cast<size_t>(n1)].x, nodes[static_cast<size_t>(n1)].y),
        Eigen::Vector2d(nodes[static_cast<size_t>(n2)].x, nodes[static_cast<size_t>(n2)].y),
        Eigen::Vector2d(nodes[static_cast<size_t>(n3)].x, nodes[static_cast<size_t>(n3)].y)};
      elements.emplace_back(std::make_unique<Quad4Element>(def.id, ids, X, mat));
    } else {
      throw std::runtime_error("Unknown element type");
    }
  }

  Mesh mesh(std::move(nodes), std::move(materials), std::move(elements));
  mesh.assignDofs();
  return mesh;
}

void Mesh::assignDofs()
{
  std::sort(nodes_.begin(), nodes_.end(), [](const Node& a, const Node& b) {
    return a.id < b.id;
  });

  for (size_t i = 0; i < nodes_.size(); ++i) {
    nodes_[i].dof_u = static_cast<int>(2 * i);
    nodes_[i].dof_v = static_cast<int>(2 * i + 1);
  }

  buildMaps();
}

void Mesh::buildMaps()
{
  node_id_to_index_.clear();
  material_id_to_index_.clear();
  element_id_to_index_.clear();

  for (size_t i = 0; i < nodes_.size(); ++i) {
    node_id_to_index_[nodes_[i].id] = static_cast<int>(i);
  }
  for (size_t i = 0; i < materials_.size(); ++i) {
    material_id_to_index_[materials_[i].id] = static_cast<int>(i);
  }
  for (size_t i = 0; i < elements_.size(); ++i) {
    element_id_to_index_[elements_[i]->id()] = static_cast<int>(i);
  }
}

const Node& Mesh::nodeById(int id) const
{
  auto it = node_id_to_index_.find(id);
  if (it == node_id_to_index_.end()) {
    throw std::runtime_error("Node id not found: " + std::to_string(id));
  }
  return nodes_.at(static_cast<size_t>(it->second));
}

const Material& Mesh::materialById(int id) const
{
  auto it = material_id_to_index_.find(id);
  if (it == material_id_to_index_.end()) {
    throw std::runtime_error("Material id not found: " + std::to_string(id));
  }
  return materials_.at(static_cast<size_t>(it->second));
}

int Mesh::nodeIndex(int id) const
{
  auto it = node_id_to_index_.find(id);
  if (it == node_id_to_index_.end()) {
    throw std::runtime_error("Node id not found: " + std::to_string(id));
  }
  return it->second;
}

std::vector<int> Mesh::elementDofs(const Element& element) const
{
  const auto ids = element.nodeIds();
  std::vector<int> dofs;
  dofs.reserve(ids.size() * 2);
  for (const auto id : ids) {
    const auto& node = nodeById(id);
    dofs.push_back(node.dof_u);
    dofs.push_back(node.dof_v);
  }
  return dofs;
}

} // namespace fem2d
