// Executable twin of the notebook. Run from the project folder:  pluss run src/apps/housing_report.cpp
#include <iostream>

#include "01_dataframe_housing/report/summary.h"

int main() {
  const auto frame = housing::features::add_ratios(housing::io::load("config/housing.cfg"));
  const auto summary = housing::report::value_by_proximity(frame);
  std::cout << summary.to_string() << "\n";
  std::cout << "saved " << housing::report::save(summary, "results", "value_by_proximity") << "\n";
}
