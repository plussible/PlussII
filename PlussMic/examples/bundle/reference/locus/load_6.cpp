#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::table::DataFrame;
using pluss::bundle::locus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  pluss::table::DataFrame({{"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", pluss::table::Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", pluss::table::Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  pluss::table::DataFrame({{"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", pluss::table::Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  std::filesystem::create_directories("raw/more");
  Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/more/archive.csv");
  LoadOptions options;
  options.recursive = true;
  const auto data = Locus::load("raw", options);
  std::cout << data.ntables() << "\n";
  std::cout << std::boolalpha << data.has("archive") << "\n";
  return 0;
}
