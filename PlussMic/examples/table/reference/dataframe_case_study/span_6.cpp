#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  try {
    (void)frame.case_study().span("A", "missing");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
