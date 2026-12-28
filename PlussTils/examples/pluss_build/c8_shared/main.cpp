#include <iostream>

#include <pcfile/pcfile.h>
#include <plain/plain.h>
#include <records/records.h>

int main() {
  std::cout << "records " << records_level() << "\n";
  std::cout << "pcfile " << pcfile_mode() << "\n";
  std::cout << "plain " << plain_answer() << "\n";
}
