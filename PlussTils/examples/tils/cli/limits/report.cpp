// Both tests write the same file, so they must not run beside each other.
#include <cstdio>
#include <fstream>

int main() {
  if (std::ifstream("report.tmp")) return 1;
  std::ofstream("report.tmp") << "busy";
  std::remove("report.tmp");
}
