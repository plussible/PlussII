#include <pluss/pluss.h>

#include <iostream>

namespace {

void heading(const char* label) {
  std::cout << "=== " << label << " ===\n";
}

} // namespace

int main() {
  heading("no_grad_evaluation");
  auto weights = pluss::make_series({2.0, 3.0, 4.0}, pluss::cfg::tracks_slope());
  auto prediction = pluss::series::undefined();
  {
    pluss::DisableGrad guard;
    prediction = weights.square();
  }
  std::cout << "weights track: " << weights.tracks_slope() << "\n";
  std::cout << "prediction tracks: " << prediction.tracks_slope() << "\n";
  pluss::series::print(std::cout, prediction) << "\n\n";

  heading("recording_resumes");
  auto x = pluss::make_series({1.0, 2.0, 3.0}, pluss::cfg::tracks_slope());
  auto report = pluss::series::undefined();
  {
    pluss::DisableGrad guard;
    report = x.mul(10.0);
  }
  x.square().sum().reverse();
  std::cout << "report tracks: " << report.tracks_slope() << "\n";
  pluss::series::print(std::cout, x.sensitivity()) << "\n\n";

  heading("pause_recording");
  auto paused = pluss::make_series({-2.0, 1.0, 4.0}, pluss::cfg::tracks_slope());
  auto positive_mask = pluss::series::undefined();
  {
    pluss::PauseRecording pause;
    positive_mask = paused.gt(0.0);
  }
  paused.square().sum().reverse();
  std::cout << "mask tracks: " << positive_mask.tracks_slope() << "\n";
  pluss::series::print(std::cout, positive_mask) << "\n";
  pluss::series::print(std::cout, paused.sensitivity()) << "\n";
}
