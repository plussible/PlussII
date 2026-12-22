#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  auto out = users.ptypes();
  if (out.contains("signup_note")) {
    std::cout << out["signup_note"] << "\n";  // "Note"
  }
  return 0;
}
