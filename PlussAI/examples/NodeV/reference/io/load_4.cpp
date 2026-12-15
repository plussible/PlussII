#include <pluss/ai/insight.h>

#include <fstream>
#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  std::ofstream("empty.png").close();
  std::ofstream("notes.png") << "this is not an image";
  attempt([] { (void)insight::load("missing.png"); });
  attempt([] { (void)insight::load("empty.png"); });
  attempt([] { (void)insight::load("notes.png"); });
}
