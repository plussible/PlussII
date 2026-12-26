#pragma once

#include <pluss/pluss.h>

namespace market {

// Daily excess returns (exreturns.csv) joined to realised variance (RV5.csv) on Date, with abs_return added.
pluss::table::DataFrame returns_and_variance(const std::string& data_dir);

}  // namespace market
