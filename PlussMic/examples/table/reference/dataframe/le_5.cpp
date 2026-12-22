#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = DataFrame({
      {"name", pluss::make_note({"Ada", "Bola", "Ada"})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  DataFrame bad;
  try {
    auto out_names = bad.le("Ada");
  } catch (const pluss::Error& e) {
    std::cout << "le: " << e.message() << "\n";
  }
  return 0;
}
