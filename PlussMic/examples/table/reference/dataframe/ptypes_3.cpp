#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  const auto pt = users.ptypes();

  std::vector<std::string> numeric;
  std::vector<std::string> text;
  for (const auto& [name, family] : pt) {
    if (family == "Series") numeric.push_back(name);
    else if (family == "Note") text.push_back(name);
  }

  std::cout << "numeric:";
  for (const auto& n : numeric) std::cout << " " << n;
  std::cout << "\ntext:";
  for (const auto& n : text) std::cout << " " << n;
  std::cout << "\n";
  return 0;
}
