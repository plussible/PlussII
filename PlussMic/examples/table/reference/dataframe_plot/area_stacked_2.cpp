#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown3 = DataFrame({
      {"month",   Shelf(pluss::make_note({"Jan", "Feb", "Mar"}))},
      {"product", Shelf(pluss::make_series({60.0, 70.0, 55.0}))},
      {"support", Shelf(pluss::make_series({20.0, 18.0, 22.0}))},
      {"other",   Shelf(pluss::make_series({5.0, 6.0, 4.0}))},
  });

  std::vector<std::string_view> parts{"product", "support", "other"};
  auto chart = breakdown3.plot().area_stacked("month", parts);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
