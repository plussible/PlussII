#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.transform([](const Stream& all) { return all.head(2); }, pluss::table::ResultShape::Infer).to_string() << "\n";
  return 0;
}
