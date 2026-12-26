#include "07_plotting/frames/market_frames.h"

namespace market {

using pluss::table::DataFrame;

DataFrame returns_and_variance(const std::string& data_dir) {
  const auto returns = DataFrame::load_csv(data_dir + "/exreturns.csv");
  const auto variance = DataFrame::load_csv(data_dir + "/RV5.csv");
  auto joined = returns.unify("Date", variance, "Date", "common");
  return joined.assign("abs_return", joined.features("exret").abs());
}

}  // namespace market
