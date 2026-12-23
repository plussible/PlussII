#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  DataFrame bad;
  try {
    auto window = bad.case_study().span("B", "C");
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
