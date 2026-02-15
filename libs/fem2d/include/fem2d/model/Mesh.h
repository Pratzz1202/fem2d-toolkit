#pragma once

#include "fem2d/model/Element.h"
#include "fem2d/model/Types.h"

#include <memory>
#include <unordered_map>

namespace fem2d {

class Mesh {
public:
  Mesh(std::vector<Node> nodes, std::vector<Material> materials,
       std::vector<std::unique_ptr<Element>> elements);

  static Mesh fromProblem(const Problem& problem);

  const std::vector<Node>& nodes() const { return nodes_; }
  const std::vector<Material>& materials() const { return materials_; }
  const std::vector<std::unique_ptr<Element>>& elements() const { return elements_; }

  const Node& nodeById(int id) const;
  const Material& materialById(int id) const;
  int nodeIndex(int id) const;
  int numDofs() const { return static_cast<int>(nodes_.size()) * 2; }

  std::vector<int> elementDofs(const Element& element) const;

  void assignDofs();

private:
  void buildMaps();

  std::vector<Node> nodes_;
  std::vector<Material> materials_;
  std::vector<std::unique_ptr<Element>> elements_;

  std::unordered_map<int, int> node_id_to_index_;
  std::unordered_map<int, int> material_id_to_index_;
  std::unordered_map<int, int> element_id_to_index_;
};

} // namespace fem2d
