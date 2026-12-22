#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Int64;

  auto out = Shelf(pluss::make_note({"1", "2", "3"})).cast(options).series();
  std::cout << out << "\n";
  std::cout << out.dtype();
  return 0;
}
