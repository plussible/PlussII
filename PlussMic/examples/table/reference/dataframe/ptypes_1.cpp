#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });

  auto out = users.ptypes();
  std::cout << out; std::cout << "\n";
  return 0;
}
