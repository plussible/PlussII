#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  }, Stream(pluss::make_note({"mon", "tue"})));
  const auto data = Locus::from_archive(archive);
  std::cout << data.catalog("tue").maxentries() << "\n";
  std::cout << data.nrelationships() << "\n";
  return 0;
}
