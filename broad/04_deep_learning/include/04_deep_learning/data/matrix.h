#pragma once

#include <string>
#include <vector>

#include <pluss/pluss.h>

namespace dl::data {

struct Matrix {
  pluss::Series x;  // standardised features, shape {rows, features}
  pluss::Series y;  // target in units of 100k, shape {rows, 1}
  std::vector<double> mean, scale;
};

// Columns of a frame to a standardised matrix (missing values filled with the column mean) and the label scaled by 1e5.
Matrix to_matrix(const pluss::table::DataFrame& frame, const std::vector<std::string>& features, const std::string& label);

}  // namespace dl::data
