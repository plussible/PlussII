#include <bank/data.h>
#include <pluss/tils.h>

int main() {
#ifdef BANK_CHECKED
  pluss::tils::println("checked build: {} accounts audited", bank::balances().numel());
#else
  pluss::tils::println("{} accounts audited", bank::balances().numel());
#endif
#if PLUSS_HAVE_TURBO
  pluss::tils::println("turbo is on");
#endif
}
