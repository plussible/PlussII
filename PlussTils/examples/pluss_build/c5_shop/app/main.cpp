#include <pluss/pluss.h>

#include <report/summary.h>

int main() { report::print_basket(pluss::make_series({10.0, 24.0, 6.0}), 0.125); }
