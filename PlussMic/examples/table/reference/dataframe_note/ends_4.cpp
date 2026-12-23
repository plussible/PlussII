#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().ends(".pdf");
  } catch (const pluss::Error& e) {
    std::cout << "ends: " << e.message() << "\n";
  }
  return 0;
}
