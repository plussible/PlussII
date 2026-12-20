#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    const auto archive = data.unsqueeze(Stream(pluss::make_note({"a", "b"})));
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
