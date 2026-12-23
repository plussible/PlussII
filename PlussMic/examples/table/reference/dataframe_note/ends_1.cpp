#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << files; std::cout << "\n";

  auto out = files.nt().ends(".pdf");
  std::cout << out; std::cout << "\n";
  return 0;
}
