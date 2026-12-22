#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto extra = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
      {"name", Slot(pluss::make_note({"one", "two"}))},
  });
  pluss::scribble::RegistrySqlOptions options;
  options.sources.emplace_back("extra", &extra);
  std::cout << data.sql(options).execute("SELECT df.v, extra.name FROM df JOIN extra ON df.v = extra.v") << "\n";
  return 0;
}
