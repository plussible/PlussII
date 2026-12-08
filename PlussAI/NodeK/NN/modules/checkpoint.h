#pragma once

// A model's learned values in a file: its parameters and buffers (such as BatchNorm's running statistics), under their
// names. The file holds values only: build the same model, then load into it.

#include "Module.h"

#include <pluss/coden/note_factory.h>
#include <pluss/io.h>

#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

namespace pluss::ai::nn {

template <class Model>
void save(const Model& model, const std::string& path) {
  const Module::Snapshot snapshot = model->snapshot();
  std::vector<std::string> names;
  std::vector<Series> values;
  for (const auto* entries : {&snapshot.parameters, &snapshot.buffers}) {
    for (const auto& entry : *entries) {
      names.push_back(entry.name);
      values.push_back(entry.value.to(::pluss::pCPU));
    }
  }
  PLUSS_CHECK(!values.empty(), "nn::save: the model has nothing to save");

  std::ofstream out(path, std::ios::binary);
  PLUSS_CHECK(out.good(), "nn::save: cannot write " + path);
  ::pluss::io::save(::pluss::note::make(names, {static_cast<std::int64_t>(names.size())}), out);
  ::pluss::io::save(values, out);
}

// The values go to the model's own platform and dtype. A file from a model of another shape raises.
template <class Model>
void load(Model& model, const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  PLUSS_CHECK(in.good(), "nn::load: cannot read " + path);
  const auto names = ::pluss::io::load<::pluss::Note>(in);
  const auto values = ::pluss::io::load<std::vector<Series>>(in);
  PLUSS_CHECK(static_cast<std::size_t>(names.numel()) == values.size(), "nn::load: " + path + " is damaged");

  Module::Snapshot snapshot = model->snapshot();
  std::size_t found = 0;
  for (auto* entries : {&snapshot.parameters, &snapshot.buffers}) {
    for (auto& entry : *entries) {
      PLUSS_CHECK(found < values.size() && names.cell(static_cast<std::int64_t>(found)).str() == entry.name,
                  "nn::load: " + path + " was saved from a different model (no value for " + entry.name + ")");
      entry.value = values[found++];
    }
  }
  PLUSS_CHECK(found == values.size(), "nn::load: " + path + " was saved from a model with more layers");
  model->restore(snapshot);
}

}  // namespace pluss::ai::nn
