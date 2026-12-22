#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"x", "score", pluss::table::DataFrame::SummaryOp::Mean}};
    std::cout << data.aggregate(specs) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate: " << e.message() << "\n";
  }
  return 0;
}
