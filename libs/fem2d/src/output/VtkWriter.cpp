#include "fem2d/output/VtkWriter.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fem2d {

void VtkWriter::write(const std::string& path, const Mesh& mesh, const Eigen::VectorXd& U,
                      const std::vector<ElementResult>& elem_results)
{
  std::filesystem::path out_path(path);
  if (out_path.has_parent_path()) {
    std::filesystem::create_directories(out_path.parent_path());
  }

  std::ofstream out(path);
  if (!out) {
    throw std::runtime_error("Failed to open VTK output: " + path);
  }

  const auto& nodes = mesh.nodes();
  const auto& elements = mesh.elements();

  out << "<?xml version=\"1.0\"?>\n";
  out << "<VTKFile type=\"UnstructuredGrid\" version=\"0.1\" byte_order=\"LittleEndian\">\n";
  out << "  <UnstructuredGrid>\n";
  out << "    <Piece NumberOfPoints=\"" << nodes.size() << "\" NumberOfCells=\"" << elements.size() << "\">\n";

  // Points
  out << "      <Points>\n";
  out << "        <DataArray type=\"Float64\" NumberOfComponents=\"3\" format=\"ascii\">\n";
  for (const auto& node : nodes) {
    out << "          " << node.x << " " << node.y << " 0\n";
  }
  out << "        </DataArray>\n";
  out << "      </Points>\n";

  // Cells
  out << "      <Cells>\n";
  out << "        <DataArray type=\"Int32\" Name=\"connectivity\" format=\"ascii\">\n";
  for (const auto& elem_ptr : elements) {
    const auto ids = elem_ptr->nodeIds();
    out << "          ";
    for (const auto id : ids) {
      out << mesh.nodeIndex(id) << " ";
    }
    out << "\n";
  }
  out << "        </DataArray>\n";

  out << "        <DataArray type=\"Int32\" Name=\"offsets\" format=\"ascii\">\n";
  int offset = 0;
  for (const auto& elem_ptr : elements) {
    offset += static_cast<int>(elem_ptr->nodeIds().size());
    out << "          " << offset << "\n";
  }
  out << "        </DataArray>\n";

  out << "        <DataArray type=\"UInt8\" Name=\"types\" format=\"ascii\">\n";
  for (const auto& elem_ptr : elements) {
    const auto t = elem_ptr->type();
    const int vtk_type = (t == ElementType::Tri3) ? 5 : 9;
    out << "          " << vtk_type << "\n";
  }
  out << "        </DataArray>\n";
  out << "      </Cells>\n";

  // Point data
  out << "      <PointData>\n";
  out << "        <DataArray type=\"Float64\" Name=\"U\" NumberOfComponents=\"3\" format=\"ascii\">\n";
  for (const auto& node : nodes) {
    out << "          " << U(node.dof_u) << " " << U(node.dof_v) << " 0\n";
  }
  out << "        </DataArray>\n";
  out << "      </PointData>\n";

  // Cell data
  out << "      <CellData>\n";
  out << "        <DataArray type=\"Float64\" Name=\"sigma_x\" format=\"ascii\">\n";
  for (const auto& er : elem_results) {
    out << "          " << er.stress.sx << "\n";
  }
  out << "        </DataArray>\n";

  out << "        <DataArray type=\"Float64\" Name=\"sigma_y\" format=\"ascii\">\n";
  for (const auto& er : elem_results) {
    out << "          " << er.stress.sy << "\n";
  }
  out << "        </DataArray>\n";

  out << "        <DataArray type=\"Float64\" Name=\"tau_xy\" format=\"ascii\">\n";
  for (const auto& er : elem_results) {
    out << "          " << er.stress.txy << "\n";
  }
  out << "        </DataArray>\n";

  out << "        <DataArray type=\"Float64\" Name=\"von_mises\" format=\"ascii\">\n";
  for (const auto& er : elem_results) {
    out << "          " << er.von_mises << "\n";
  }
  out << "        </DataArray>\n";
  out << "      </CellData>\n";

  out << "    </Piece>\n";
  out << "  </UnstructuredGrid>\n";
  out << "</VTKFile>\n";
}

} // namespace fem2d
