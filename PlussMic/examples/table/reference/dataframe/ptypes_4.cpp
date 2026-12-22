#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  DataFrame bad;
  try {
    auto out = bad.ptypes();
  } catch (const pluss::Error& e) {
    std::cout << "ptypes: " << e.message() << "\n";
  }
  return 0;
}
