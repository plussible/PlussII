#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <speed/speed.h>
#include <units/length.h>

int main() {
  pluss::tils::println("speed up {}x, {} metres", speed::speed_up(12.0, 3.0), units::metres_from_feet(10.0));
#if PLUSS_HAVE_TURBO
  pluss::tils::println("turbo is on");
#else
  pluss::tils::println("turbo is off, using the plain path");
#endif
}
