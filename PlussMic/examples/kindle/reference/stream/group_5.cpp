#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east", "west"}));
  const auto short_key = Stream(pluss::make_note({"east"}));
  try {
    std::cout << sales.group().by(short_key).sum().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
