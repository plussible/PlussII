#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0, 150.0, 142.0, 168.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0, 120.0, 100.0, 140.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0, 44.0, 39.0, 47.0}))},
  });
  auto plot = traffic.plot({.include_features = {"web", "email"}});
  auto lines = [](const pluss::pl::Studio& fig) { return fig.panes().front().trace_count(); };
  std::cout << "accessor selection (web, email):        " << lines(plot.line()) << " traces\n";
  std::cout << "per-plot include_features = {mobile}:   "
            << lines(plot.line({.features = {.include_features = {"mobile"}}})) << " trace\n";
  std::cout << "names in the call, line(\"web\", \"mobile\"): " << lines(plot.line("web", "mobile")) << " trace\n";
  std::cout << "plain traffic.plot().line():            " << lines(traffic.plot().line()) << " traces\n";
  return 0;
}
