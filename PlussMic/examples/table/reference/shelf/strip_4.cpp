#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_note({"[[[SKU-1001]]]", "((SKU-1002))", "SKU-1003"}));
  Shelf bad;
  try {
    auto out2 = bad.strip("[]()");
  } catch (const pluss::Error& e) {
    std::cout << "strip: " << e.message() << "\n";
  }
  return 0;
}
