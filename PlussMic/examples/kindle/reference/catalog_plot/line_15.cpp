#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::LimitMethod>> methods = {{"tight", pluss::pl::LimitMethod::Tight}, {"tick_aligned", pluss::pl::LimitMethod::TickAligned}, {"padded", pluss::pl::LimitMethod::Padded}};
  for (const auto& [name, method] : methods) {
    pluss::kindle::CatalogLinePlotOptions options;
    options.y_limit_method = method;
    data.plot().line("a", options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
