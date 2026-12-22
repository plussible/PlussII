#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"ada", "bola", "chen"}));

  auto out = names.map([](const ShelfValue& v) {
    auto text = v.to_str();
    return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{
        std::to_string(text.size())})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
