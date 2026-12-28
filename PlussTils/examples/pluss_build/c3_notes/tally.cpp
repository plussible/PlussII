#include "tally.h"

double total_hours(const pluss::Series& hours) { return hours.sum().item<double>(); }
