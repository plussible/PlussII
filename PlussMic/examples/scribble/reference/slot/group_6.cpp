#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  const auto short_key = Slot(pluss::make_note({"east"}));
  try {
    std::cout << sales.group().by(short_key).sum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
