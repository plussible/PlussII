#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 0.0, 1.0}))},
      {"y", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"z", Stream(pluss::make_series({1.0, 3.0, 2.0, 4.0, 6.0, 5.0, 7.0, 8.0, 9.0}))},
  });
  const std::vector<std::pair<std::string, pluss::table::GroupOp>> ops = {{"count", pluss::table::GroupOp::Count}, {"ndistinct", pluss::table::GroupOp::Ndistinct}, {"sum", pluss::table::GroupOp::Sum}, {"mean", pluss::table::GroupOp::Mean}, {"median", pluss::table::GroupOp::Median}, {"min", pluss::table::GroupOp::Min}, {"max", pluss::table::GroupOp::Max}, {"std", pluss::table::GroupOp::Std}, {"var", pluss::table::GroupOp::Var}, {"mode", pluss::table::GroupOp::Mode}};
  for (const auto& [name, op] : ops) {
    data.plot3d().wireframe("x", "y", "z", op).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
