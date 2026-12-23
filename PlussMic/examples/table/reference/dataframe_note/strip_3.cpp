#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"  Accra", "Tema ", " Kumasi "}))},
  });

  auto direct = DataFrameNoteAccessor(mixed, {"city"});
  auto out2 = direct.strip();
  std::cout << out2; std::cout << "\n";
  try {
    auto bad = DataFrameNoteAccessor(mixed, {"price"});
    auto out3 = bad.strip();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
