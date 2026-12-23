#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"whole", Shelf(pluss::make_note({"3", "14", "159"}))}});
  ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Int64;
  std::cout << df.cast(options).series() << "\n";
  return 0;
}
