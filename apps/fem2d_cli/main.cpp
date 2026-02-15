#include "common/Logger.h"
#include "fem2d/assembly/Assembler.h"
#include "fem2d/io/ProblemReader.h"
#include "fem2d/model/Mesh.h"
#include "fem2d/output/CsvWriter.h"
#include "fem2d/output/VtkWriter.h"
#include "fem2d/post/PostProcessor.h"
#include "fem2d/solver/Solver.h"

#include <CLI/CLI.hpp>
#include <fmt/core.h>

#include <cmath>
#include <filesystem>
#include <stdexcept>
#include <chrono>

namespace {

std::pair<int, int> parseMeshSpec(const std::string& spec)
{
  const auto pos = spec.find('x');
  if (pos == std::string::npos) {
    throw std::runtime_error("mesh spec must be in NxM form (e.g. 20x4)");
  }
  const int nx = std::stoi(spec.substr(0, pos));
  const int ny = std::stoi(spec.substr(pos + 1));
  if (nx <= 0 || ny <= 0) {
    throw std::runtime_error("mesh spec dimensions must be positive");
  }
  return {nx, ny};
}

fem2d::Problem makeCantileverProblem(bool quad4, int nx, int ny, const std::string& vtk_path)
{
  fem2d::Problem problem{};
  problem.metadata.name = quad4 ? "cantilever_quad4" : "cantilever_tri3";
  problem.model = fem2d::PlaneModel::PlaneStress;

  const double L = 1.0;
  const double H = 0.2;
  const double dx = L / static_cast<double>(nx);
  const double dy = H / static_cast<double>(ny);

  const int npx = nx + 1;
  const int npy = ny + 1;

  problem.nodes.reserve(static_cast<size_t>(npx * npy));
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
  problem.materials.push_back(mat);

  auto nodeId = [npx](int i, int j) { return j * npx + i + 1; };

  int elem_id = 1;
  for (int j = 0; j < ny; ++j) {
    for (int i = 0; i < nx; ++i) {
      const int n1 = nodeId(i, j);
      const int n2 = nodeId(i + 1, j);
      const int n3 = nodeId(i + 1, j + 1);
      const int n4 = nodeId(i, j + 1);

      if (quad4) {
        fem2d::ElementDef e{};
        e.id = elem_id++;
        e.type = fem2d::ElementType::Quad4;
        e.material_id = 1;
        e.node_ids = {n1, n2, n3, n4};
        problem.elements.push_back(e);
      } else {
        fem2d::ElementDef e1{};
        e1.id = elem_id++;
        e1.type = fem2d::ElementType::Tri3;
        e1.material_id = 1;
        e1.node_ids = {n1, n2, n3};
        problem.elements.push_back(e1);

        fem2d::ElementDef e2{};
        e2.id = elem_id++;
        e2.type = fem2d::ElementType::Tri3;
        e2.material_id = 1;
        e2.node_ids = {n1, n3, n4};
        problem.elements.push_back(e2);
      }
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

  // Downward load on right edge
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

  problem.output.write_vtk = true;
  problem.output.vtk_path = vtk_path;
  const auto base = std::filesystem::path(vtk_path).replace_extension(".csv").string();
  problem.output.csv_path = base;
  problem.output.log_level = "info";

  return problem;
}

} // namespace

int main(int argc, char** argv)
{
  try {
    CLI::App app{"2D Continuum FEM solver"};

    std::string input_path;
    std::string outdir;
    std::string demo;
    std::string mesh_spec;
    std::string demo_out;

    app.add_option("--input", input_path, "Path to JSON problem file");
    app.add_option("--outdir", outdir, "Override output directory");
    app.add_option("--demo", demo, "Run built-in demo: cantilever_quad4 or cantilever_tri3");
    app.add_option("--mesh", mesh_spec, "Demo mesh divisions NxM (e.g. 20x4)");
    app.add_option("--out", demo_out, "Demo VTK output path");

    CLI11_PARSE(app, argc, argv);

    if (input_path.empty() && demo.empty()) {
      throw std::runtime_error("Either --input or --demo must be specified");
    }
    if (!input_path.empty() && !demo.empty()) {
      throw std::runtime_error("Use either --input or --demo, not both");
    }

    common::Logger::log(common::LogLevel::Info, "units",
                        "Units are user-responsibility; solver assumes consistency.");

    fem2d::Problem problem{};
    if (!demo.empty()) {
      const auto demo_name = demo;
      const bool quad4 = (demo_name == "cantilever_quad4");
      if (!quad4 && demo_name != "cantilever_tri3") {
        throw std::runtime_error("Unknown demo: " + demo_name);
      }
      if (mesh_spec.empty()) {
        mesh_spec = "20x4";
      }
      if (demo_out.empty()) {
        demo_out = "out/demo.vtu";
      }
      const auto [nx, ny] = parseMeshSpec(mesh_spec);
      problem = makeCantileverProblem(quad4, nx, ny, demo_out);
    } else {
      problem = fem2d::ProblemReader::read(input_path);
    }
    common::Logger::setLevel(common::parseLogLevel(problem.output.log_level));

    if (!outdir.empty()) {
      std::filesystem::create_directories(outdir);
      const auto vtk_name = std::filesystem::path(problem.output.vtk_path).filename();
      const auto csv_name = std::filesystem::path(problem.output.csv_path).filename();
      problem.output.vtk_path = (std::filesystem::path(outdir) / vtk_name).string();
      problem.output.csv_path = (std::filesystem::path(outdir) / csv_name).string();
    }

    common::Logger::logf(common::LogLevel::Info, "parse", "Problem loaded: {}",
                         problem.metadata.name);

    auto mesh = fem2d::Mesh::fromProblem(problem);
    const auto assembly = fem2d::Assembler::assemble(mesh, problem.nodal_forces);

    common::Logger::logf(common::LogLevel::Info, "assemble", "K nnz = {}",
                         assembly.K.nonZeros());

    common::Logger::log(common::LogLevel::Info, "bc", "Applying Dirichlet constraints.");
    common::Logger::log(common::LogLevel::Info, "solve", "Solving system.");
    const auto t0 = std::chrono::high_resolution_clock::now();
    const auto solve = fem2d::Solver::solve(mesh, assembly, problem.dirichlet);
    const auto t1 = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double> solve_time = t1 - t0;

    common::Logger::log(common::LogLevel::Info, "postprocess", "Computing strains/stresses.");
    const auto elem_results = fem2d::PostProcessor::compute(mesh, solve.U);

    common::Logger::log(common::LogLevel::Info, "write", "Writing outputs.");
    fem2d::CsvWriter::write(problem.output.csv_path, mesh, solve.U);
    if (problem.output.write_vtk) {
      fem2d::VtkWriter::write(problem.output.vtk_path, mesh, solve.U, elem_results);
    }

    fmt::print(
        "summary: nNodes={}, nElems={}, nnz(K)={}, solve_time={:.6e}s, max|U|={:.6e}, residual={:.6e}\n",
        mesh.nodes().size(), mesh.elements().size(), solve.nnz, solve_time.count(),
        solve.max_disp, solve.residual_norm);

    return 0;
  } catch (const std::exception& e) {
    fmt::print(stderr, "Error: {}\n", e.what());
    return 1;
  }
}
