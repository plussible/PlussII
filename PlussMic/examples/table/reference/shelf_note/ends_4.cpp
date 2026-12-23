#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  Shelf bad;
  try {
    auto out = bad.nt().ends(".pdf");
  } catch (const pluss::Error& e) {
    std::cout << "ends: " << e.message() << "\n";
  }
  return 0;
}
