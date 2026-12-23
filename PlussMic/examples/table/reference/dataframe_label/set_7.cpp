#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",   pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"})},
      {"region", pluss::make_note({"south", "south", "middle", "north"})},
      {"units",  pluss::make_series({10.0, 7.0, 12.0, 5.0})},
      {"price",  pluss::make_series({3.0, 4.0, 2.5, 5.0})},
  });
  try {
    auto invalid = sales.labels().set(pluss::make_note({"row-a", "row-b"}));
  } catch (const pluss::Error& e) {
    std::string message(e.message());
    std::cout << message.substr(0, message.find('\n'));
  }
  return 0;
}
