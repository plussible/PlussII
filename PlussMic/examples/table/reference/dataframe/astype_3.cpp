#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");
  try {
    auto out = raw.features({"not_a_column"}).astype(pluss::ScalarType::Bool);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
