#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter reads the share back; 0 turns bubbles off and leaves the marker sizes as they were.
  auto fig = studio("bubbles_readback");
  auto& pane = fig.pane2("Readback");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
                            pluss::make_series(std::vector<double>{3, 9}));
  std::cout << "default: " << cloud.bubble_share() << "\n";
  cloud.bubbles(0.1);
  std::cout << "after bubbles(0.1): " << cloud.bubble_share() << "\n";
  cloud.bubbles(0.0);
  std::cout << "after bubbles(0): " << cloud.bubble_share() << "\n";
}
