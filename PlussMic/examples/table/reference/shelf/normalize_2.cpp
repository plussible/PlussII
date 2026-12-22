#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto titles = Shelf(pluss::make_note({"Hello World", "ASCII text only", "x"}),
      pluss::make_series(std::vector<bool>{true, true, false}));
  auto nfc = titles.normalize(UnicodeForm::NFC);
  auto nfd = titles.normalize(UnicodeForm::NFD);
  auto nfkc = titles.normalize(UnicodeForm::NFKC);
  auto nfkd = titles.normalize(UnicodeForm::NFKD);
  // nfc, nfd, nfkc, and nfkd are all identical to titles here.
  std::cout << nfkd << "\n";
  return 0;
}
