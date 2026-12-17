#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0}))});
  try {
    std::cout << ct.ts().rolling_block({}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
