#include "fem2d/output/CsvWriter.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fem2d {

void CsvWriter::write(const std::string& path, const Mesh& mesh, const Eigen::VectorXd& U)
{
  std::filesystem::path out_path(path);
  if (out_path.has_parent_path()) {
    std::filesystem::create_directories(out_path.parent_path());
  }

  std::ofstream out(path);
  if (!out) {
    throw std::runtime_error("Failed to open CSV output: " + path);
  }

  out << "node_id,x,y,ux,uy\n";
  for (const auto& node : mesh.nodes()) {
    const double ux = U(node.dof_u);
    const double uy = U(node.dof_v);
    out << node.id << "," << node.x << "," << node.y << "," << ux << "," << uy << "\n";
  }
}

} // namespace fem2d
