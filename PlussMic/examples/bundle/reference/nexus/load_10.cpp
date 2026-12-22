#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  pluss::table::DataFrame({{"id", Shelf(pluss::make_series({1.0, 2.0}))}, {"label", Shelf(pluss::make_note({"a", "b"}))}}).save_csv("raw/codes.csv", pluss::loader::Config{{"sep", ";"}});
  LoadOptions options;
  options.config = pluss::loader::Config{{"sep", ";"}};
  const auto data = Nexus::load("raw", options);
  std::cout << data.frame("codes").nfeatures() << "\n";
  return 0;
}
