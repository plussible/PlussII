#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto trivial = files.nt().ends("");
  std::cout << trivial; std::cout << "\n";
  return 0;
}
