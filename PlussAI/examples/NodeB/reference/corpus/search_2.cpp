#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");

  // Case is ignored and a word repeated in the query counts once.
  std::cout << chord.search("risk").front().score << "\n";
  std::cout << chord.search("RISK Risk risk").front().score << "\n";
  std::cout << chord.search("volcano").size() << " matches for volcano\n";
}
