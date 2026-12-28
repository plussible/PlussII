#include <pluss/pluss.h>

#include <iostream>
#include <string>

namespace {
std::string name_of(pluss::pl::LimitMethod method) {
  switch (method) {
    case pluss::pl::LimitMethod::Tight: return "Tight";
    case pluss::pl::LimitMethod::Padded: return "Padded";
    case pluss::pl::LimitMethod::TickAligned: return "TickAligned";
  }
  return "?";
}
}  // namespace

int main() {
  using namespace pluss::table;
  using pluss::pl::LimitMethod;

  auto readings = DataFrame({
      {"hour",  Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"level", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
  });

  // Nothing set: each axis uses the default fit of this chart.
  const auto plain = readings.plot().step("hour", "level");
  std::cout << "default: x " << name_of(plain.panes().front().x_axis().limit_method)
            << ", y " << name_of(plain.panes().front().y_axis().limit_method) << "\n";

  for (const auto method : {LimitMethod::Tight, LimitMethod::TickAligned, LimitMethod::Padded}) {
    StepPlotOptions options;
    options.x_limit_method = method;
    options.y_limit_method = method;
    const auto chart = readings.plot().step("hour", "level", options);
    std::cout << name_of(method) << ": x " << name_of(chart.panes().front().x_axis().limit_method)
              << ", y " << name_of(chart.panes().front().y_axis().limit_method) << "\n";
  }
  return 0;
}
