#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_case = DataFrame({
      {"amount", Shelf(pluss::make_series({0.0, 10.0, 25.0}))},
  });
  try {
    auto out = edge_case.bucketize({0.0, 20.0, 10.0, 30.0});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
