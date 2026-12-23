#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-07-15T09:15:30Z"}));

  // A real zone the database holds, with its half-hour offset.
  std::cout << events.tl().tz("Asia/Kolkata");

  // A name that is in no zone database.
  try {
    auto bad = events.tl().tz("Mars/Olympus_Mons");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
}
