// A third program: how many blocks fall in each value band (SQL), and a deliberate failure when asked.
//   pluss run src/apps/value_ranges.cpp            normal run
//   pluss run src/apps/value_ranges.cpp -- fail    exits with an error, to see how a multi-program run reports it
#include <cstring>
#include <iostream>

#include "01_dataframe_housing/io/loader.h"

int main(int argc, char** argv) {
  const auto frame = housing::io::load("config/housing.cfg");
  const auto bands = frame.sql().execute(
      "SELECT CASE WHEN median_house_value < 150000 THEN 'low' WHEN median_house_value < 300000 THEN 'middle' ELSE 'high' END AS band, "
      "COUNT(*) AS blocks FROM df GROUP BY band ORDER BY blocks DESC");
  std::cout << bands.to_string() << "\n";
  if (argc > 1 && std::strcmp(argv[1], "fail") == 0) {
    std::cout << "about to fail\n";
    (void)frame.features("no_such_feature");
  }
}
