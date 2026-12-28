#include <pluss/pluss.h>
#include <pluss/tils.h>

int main(int argc, char* argv[]) {
  const auto names = pluss::make_note({argc > 1 ? argv[1] : "everyone", argc > 2 ? argv[2] : "welcome"});
  pluss::tils::println("{}, {}", names.at(1), names.at(0));
}
