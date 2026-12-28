#include <bank/data.h>

int main() { return bank::balances().numel() == 6 && bank::loans().numel() == 4 ? 0 : 1; }
