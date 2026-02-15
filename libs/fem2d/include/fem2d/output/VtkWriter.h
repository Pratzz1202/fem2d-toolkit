#pragma once

#include "fem2d/model/Mesh.h"
#include "fem2d/post/PostProcessor.h"

#include <Eigen/Dense>

#include <string>
#include <vector>

namespace fem2d {

class VtkWriter {
public:
  static void write(const std::string& path, const Mesh& mesh, const Eigen::VectorXd& U,
                    const std::vector<ElementResult>& elem_results);
};

} // namespace fem2d
