#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  auto out = files.nt().ends(".pdf");
  std::cout << out; std::cout << "\n";
  return 0;
}
