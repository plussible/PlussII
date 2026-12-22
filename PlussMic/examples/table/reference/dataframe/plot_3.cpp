#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0, 150.0, 142.0, 168.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0, 120.0, 100.0, 140.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0, 44.0, 39.0, 47.0}))},
  });

  auto plot = traffic.plot({.include_features = {"web", "email"}});
  auto lines = plot.line();   // web and email on one axes, against the row labels
  auto hists = plot.hist();   // one histogram each for web and email
  auto boxes = plot.box();    // one box each for web and email
  std::cout << "panes: " << boxes.panes().size() << ", traces in the first: " << boxes.panes().front().trace_count() << "\n";
  return 0;
}
