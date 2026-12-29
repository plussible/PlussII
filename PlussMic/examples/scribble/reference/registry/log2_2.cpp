#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"n", Slot(pluss::make_series(std::vector<std::int64_t>{1, 8, 1024, 1025}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.log2();
  out.writeln(result.tracks("n").tabelize());
  return 0;
}
