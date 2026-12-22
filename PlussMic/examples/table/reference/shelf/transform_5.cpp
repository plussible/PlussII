#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  try {
    auto out = scores.transform([](const Shelf& t) {
      return Shelf(pluss::make_series({t.sum().to_dbl()}));
    });
  } catch (const pluss::Error& e) {
    std::string message(e.message());
    std::cout << message.substr(0, message.find('\n'));
  }
  return 0;
}
