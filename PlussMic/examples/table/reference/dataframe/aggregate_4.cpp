#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  try {
    auto bad = orders.aggregate({
        {"bad", "region", DataFrame::SummaryOp::Sum},
    });
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    auto dup = orders.aggregate({
        {"x", "amount", DataFrame::SummaryOp::Sum},
        {"x", "amount", DataFrame::SummaryOp::Mean},
    });
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
