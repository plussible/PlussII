#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"word", Shelf(pluss::make_note(std::vector<std::string>{"\xEF\xAC\x81ne", "caf\xC3\xA9"}))},
  });
  try {
    auto folded = words.nt().normalize(UnicodeForm::NFKC);
    std::cout << folded << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
