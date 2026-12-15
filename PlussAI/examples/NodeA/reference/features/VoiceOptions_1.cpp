#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::VoiceOptions o;
  std::cout << "trigger " << o.trigger_level << " after " << o.trigger_time << " s, search back " << o.search_time << " s\n";
  std::cout << "gap " << o.allowed_gap << ", lead " << o.lead_time << ", boot " << o.boot_time << "\n";
  std::cout << "noise up " << o.noise_up_time << " down " << o.noise_down_time << " reduction " << o.noise_reduction << "\n";
  std::cout << "rate " << o.measure_rate << ", smooth " << o.smooth_time << "\n";
  std::cout << "band " << o.highpass_hz << " to " << o.lowpass_hz << ", pitch " << o.low_pitch_hz << " to " << o.high_pitch_hz << "\n";
}
