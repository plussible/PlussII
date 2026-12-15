#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");

  std::cout << chord.search("risk market", {.top = 2}).size() << "\n";
  std::cout << chord.search("risk market", {.top = 0}).size() << "\n";
}
