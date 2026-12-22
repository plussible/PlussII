#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  std::filesystem::create_directories("raw/more");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/more/archive.csv");
  const auto data = Nexus::load("raw");
  std::cout << data.size() << "\n";
  return 0;
}
