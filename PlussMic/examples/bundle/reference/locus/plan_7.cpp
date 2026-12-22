#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto taken = std::move(data);
  try {
    const auto plan = data.plan("orders", "cities");
    std::cout << plan.root_table << " as " << plan.result_name << ": " << plan.steps.size() << " steps\n";
    for (const auto& step : plan.steps) std::cout << step.left_table << " -> " << step.right_table << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "plan: " << e.message() << "\n";
  }
  return 0;
}
