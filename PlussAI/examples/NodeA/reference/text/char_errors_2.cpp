#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Over several texts the edits are added up before dividing, so long texts weigh more.
  const std::vector<std::string> truth{"a long sentence with many words in it", "no"};
  const std::vector<std::string> heard{"a long sentence with many words in it", "yes"};
  std::cout << sonic::char_errors(heard, truth) << "\n";
  // Extra words can take the rate above 1.
  std::cout << sonic::char_errors({"yes indeed it is"}, {"yes"}) << "\n";
}
