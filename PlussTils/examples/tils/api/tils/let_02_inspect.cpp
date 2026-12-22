#include <pluss/tils/let.h>

int main() {
  let scores = pluss::make_series({10.0, 20.0, 30.0});
  inspect(scores);
}
