#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  try {
    (void)chord.at(2);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    (void)chord.at(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
