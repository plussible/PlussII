#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.group().by("zzz").sum("sales") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
