#pragma once

// The program side of a parity or timing run (harness.py is the other). Each line of the cases file is an operation name
// followed by key=value settings; in= and out= name tensor files, and a case that throws writes its message to <out>.err
// instead. With a second argument of mps or cuda the input is moved there first, so the operation runs on that device.

#include "tensor_file.h"

#include "CodeM/native/mps/MPSRuntime.h"

#include <chrono>
#include <iostream>
#include <map>
#include <sstream>

namespace parity {

using Settings = std::map<std::string, std::string>;

inline std::vector<double> numbers(const std::string& text) {
  std::vector<double> out;
  std::stringstream stream(text);
  for (std::string item; std::getline(stream, item, ',');) out.push_back(std::stod(item));
  return out;
}

inline std::int64_t integer(const Settings& s, const std::string& key) { return std::stoll(s.at(key)); }

inline std::array<std::int64_t, 2> pair_of(const Settings& s, const std::string& key) {
  const std::vector<double> v = numbers(s.at(key));
  return {static_cast<std::int64_t>(v[0]), static_cast<std::int64_t>(v[1])};
}

inline void wait_for(const pluss::Series& y) {
  if (y.platform() == pluss::Platform::MPS) pluss::codem::native::mps::wait_for_all_submitted_work();
  if (y.platform() == pluss::Platform::CUDA) y.to(pluss::pCPU);
}

// `run(op, settings, input)` is the library's side of one case.
template <class Run>
int run_cases(int argc, char** argv, Run&& run) {
  if (argc != 2 && argc != 3) {
    std::cerr << "usage: " << argv[0] << " <cases file> [cpu|mps|cuda]\n";
    return 2;
  }
  const std::string device = argc == 3 ? argv[2] : "cpu";
  const pluss::Platform platform = device == "mps" ? pluss::Platform::MPS
                                   : device == "cuda" ? pluss::Platform::CUDA : pluss::Platform::CPU;
  std::ifstream cases(argv[1]);
  for (std::string line; std::getline(cases, line);) {
    std::stringstream stream(line);
    std::string op;
    stream >> op;
    Settings s;
    for (std::string token; stream >> token;) {
      const std::size_t at = token.find('=');
      s[token.substr(0, at)] = token.substr(at + 1);
    }
    try {
      pluss::Series x = read(s.at("in")).to(platform);
      const bool gradient = s.count("grad") != 0;
      if (gradient) x.tracks_slope_(true);
      if (s.count("repeat")) {  // timing: the best of `repeat` runs, in milliseconds
        double best = 1e300;
        pluss::Series y;
        for (std::int64_t i = 0; i < integer(s, "repeat"); ++i) {
          const auto start = std::chrono::steady_clock::now();
          y = run(op, s, x);
          wait_for(y);  // the device must have finished before the clock stops
          best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        std::cout << s.at("out") << ' ' << best << '\n';
        write(s.at("out"), y.to(pluss::pCPU));
        continue;
      }
      const pluss::Series y = run(op, s, x);
      write(s.at("out"), y.to(pluss::pCPU));
      if (gradient) {
        (y * read(s.at("sens")).to(platform)).sum().reverse();
        write(s.at("grad"), x.sensitivity().to(pluss::pCPU));
      }
    } catch (const pluss::Error& e) {
      std::ofstream(s.at("out") + ".err") << e.message();
    } catch (const std::exception& e) {
      std::ofstream(s.at("out") + ".err") << e.what();
    }
  }
  return 0;
}

}  // namespace parity
