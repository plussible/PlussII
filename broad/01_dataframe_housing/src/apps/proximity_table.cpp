// A second program on the same headers: income by ocean_proximity, saved under results/.
#include <iostream>

#include "01_dataframe_housing/report/summary.h"

int main() {
  using pluss::table::DataFrame;
  const auto frame = housing::features::add_ratios(housing::io::load("config/housing.cfg"));
  const auto income = frame.group({.dropnull = true, .sort = true})
                          .by({"ocean_proximity"})
                          .agg({{"mean_income", "median_income", DataFrame::GroupOp::Mean},
                                {"mean_rooms", "rooms_per_household", DataFrame::GroupOp::Mean}});
  std::cout << income.to_string() << "\n";
  std::cout << "saved " << housing::report::save(income, "results", "income_by_proximity") << "\n";
}
