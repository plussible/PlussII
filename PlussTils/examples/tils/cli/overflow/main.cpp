#include <climits>

int main(int argc, char**) {
  int total = INT_MAX;
  total += argc;  // signed overflow: the undefined behaviour checker stops here
  return 0;
}
