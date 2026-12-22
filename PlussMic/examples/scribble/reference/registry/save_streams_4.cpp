#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_streams("registry_streams_none");
  } catch (const pluss::Error& e) {
    std::cout << "save_streams: " << e.message() << "\n";
  }
  return 0;
}
