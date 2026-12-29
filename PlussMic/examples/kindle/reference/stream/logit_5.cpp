#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.1, 0.5, 0.9}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.logit());
  return 0;
}
