#include "01_dataframe_housing/report/summary.h"

#include <filesystem>

namespace housing::report {

using pluss::table::DataFrame;

DataFrame value_by_proximity(const DataFrame& frame) {
  return frame.group({.dropnull = true, .sort = true})
      .by({"ocean_proximity"})
      .agg({{"n", "median_house_value", DataFrame::GroupOp::Count},
            {"mean_value", "median_house_value", DataFrame::GroupOp::Mean},
            {"std_value", "median_house_value", DataFrame::GroupOp::Std},
            {"max_value", "median_house_value", DataFrame::GroupOp::Max}});
}

std::string save(const DataFrame& summary, const std::string& results_dir, const std::string& name) {
  std::filesystem::create_directories(results_dir);
  const auto path = (std::filesystem::path(results_dir) / (name + ".csv")).string();
  summary.save_csv(path);
  return path;
}

}  // namespace housing::report
