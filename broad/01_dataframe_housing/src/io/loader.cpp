#include "01_dataframe_housing/io/loader.h"

#include <filesystem>
#include <fstream>

namespace housing::io {

std::string setting(const std::string& file, const std::string& key) {
  std::ifstream in(file);
  for (std::string line; std::getline(in, line);)
    if (line.rfind(key + "=", 0) == 0) return line.substr(key.size() + 1);
  return {};
}

pluss::table::DataFrame load(const std::string& config_file, bool fill_missing) {
  // the data path is relative to the config file, so any working directory finds it
  const auto data = std::filesystem::path(config_file).parent_path() / setting(config_file, "data");
  auto frame = pluss::table::DataFrame::load_csv(data.lexically_normal().string());
  if (!fill_missing) return frame;
  const double median = frame.features("total_bedrooms").as_series().median().item<double>();
  return frame.fillnull(median, {"total_bedrooms"});
}

}  // namespace housing::io
