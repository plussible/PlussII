#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.similarity("text", "other", "jaccard") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
