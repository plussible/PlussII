// The Ice models that model_parity.py compares with the reference implementations.
//
// Each line of the cases file is a kind followed by key=value settings:
//   ice.resnet   depth= classes= channels=
//   ice.unet     classes= channels= width= depth=
//   ice.vit      classes= image= patch= channels= width= depth= heads= mlp=
//   in=file        the input tensor
//   w=file         a .safetensors file whose names are the model's own (see the harness for the mapping)
//   out=prefix     writes prefix.y.bin (the output), prefix.f<i>.bin (further outputs, e.g. the stage features)
// The model is built in float64 on the CPU, put in evaluation mode, given the weights (every parameter and buffer must be
// present with the right shape: a missing or mismatched name is an error), and run once.
#include <pluss/ai.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include "pluss/ai/ice/io.h"
#include "pluss/ai/ice/models.h"
#include "Ice/models/ts/tft_blocks.h"
#include "tools/parity/tensor_file.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace ice = pluss::ai::ice;
using pluss::Series;

namespace {

using Settings = std::map<std::string, std::string>;

std::int64_t integer(const Settings& s, const std::string& key, std::int64_t fallback) {
  const auto it = s.find(key);
  return it == s.end() ? fallback : std::stoll(it->second);
}


// device=cpu|mps|cuda: a training kind asks for a GPU (CUDA where there is one, else Metal; a missing GPU is an error, not a fallback).
ice::TrainPlatform train_platform(const Settings& s) {
  const auto it = s.find("device");
  return it == s.end() || it->second == "cpu" ? ice::TrainPlatform::CPU : ice::TrainPlatform::GPU;
}
pluss::Platform device_of(const Settings& s) {
  const auto it = s.find("device");
  return it == s.end() || it->second == "cpu" ? pluss::pCPU : it->second == "mps" ? pluss::pMPS : pluss::pCUDA;
}
std::string platform_name(const Series& x) { return x.platform() == pluss::pCPU ? "cpu" : x.platform() == pluss::pMPS ? "mps" : "cuda"; }

void load_all(pluss::nn::Module& net, const std::string& path) {
  const auto saved = ice::io::read_safetensors(path);
  pluss::nn::Module::Snapshot snapshot = net.snapshot();
  std::string problems;
  const auto take = [&](std::vector<pluss::nn::Module::SnapshotEntry>& entries) {
    for (auto& entry : entries) {
      const auto found = saved.find(entry.name);
      if (found == saved.end()) {
        problems += " missing:" + entry.name;
        continue;
      }
      if (found->second.sizes() != entry.value.sizes()) {
        problems += " shape:" + entry.name;
        continue;
      }
      entry.value = found->second.to(entry.value.platform(), entry.value.scalar_type());
    }
  };
  take(snapshot.parameters);
  take(snapshot.buffers);
  PLUSS_CHECK(problems.empty(), "weights do not fit the model:" + problems);
  net.restore(snapshot);
}

std::vector<std::string> split(const std::string& text, char sep) {
  std::vector<std::string> out;
  std::stringstream stream(text);
  for (std::string item; std::getline(stream, item, sep);) out.push_back(item);
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <cases file>\n";
    return 2;
  }
  std::ifstream cases(argv[1]);
  for (std::string line; std::getline(cases, line);) {
    std::stringstream stream(line);
    std::string kind;
    stream >> kind;
    Settings s;
    for (std::string token; stream >> token;) {
      const std::size_t at = token.find('=');
      s[token.substr(0, at)] = token.substr(at + 1);
    }
    const std::string out = s.at("out");
    try {
      if (kind == "ice.bench_mlp") {
        // ice.bench_mlp rows= features= width= batch= epochs= reps=: Model::learn on random data with a three-layer network, Adam,
        // mean squared error, no validation and no clipping; writes the median seconds of one whole learn() call.
        const std::int64_t rows = integer(s, "rows", 20000), features = integer(s, "features", 32), width = integer(s, "width", 128);
        const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU);
        const Series x = pluss::series::randn({rows, features}, cfg, 1);
        const Series y = pluss::series::randn({rows, 1}, cfg, 2);
        std::vector<double> seconds;
        for (int r = -1; r < integer(s, "reps", 5); ++r) {
          ice::Outline model(pluss::nn::Fusion(features, width), pluss::nn::ReLU(), pluss::nn::Fusion(width, width), pluss::nn::ReLU(),
                             pluss::nn::Fusion(width, 1));
          ice::TrainOptions o;
          o.batch_size = integer(s, "batch", 256);
          o.shuffle = false;
          o.loss = ice::LossKind::MSE;
          o.learning_rate = 1e-3;
          o.validation.split_ratio = 0.0;
          o.execution.max_epochs = integer(s, "epochs", 5);
          o.execution.grad_clip = {.mode = pluss::nn::optim::GradientClipMode::None};
          o.loop_regularization.early_stopping = false;
          const auto start = std::chrono::steady_clock::now();
          model.learn(x, y, o);
          const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
          if (r >= 0) seconds.push_back(took.count());
        }
        std::sort(seconds.begin(), seconds.end());
        std::ofstream(out + ".time") << seconds[seconds.size() / 2] << "\n";
        continue;
      }
      if (kind == "ice.outline") {
        // ice.outline features= width= seed= epochs= batch= lr= mode=(frame|split) patience= min_delta= restore=(0|1) + files x y [xv yv] xt:
        // trains Outline(Fusion(f, w), ReLU, Fusion(w, 1)) with mean squared error and Adam (no shuffling, no clipping).
        //   mode=frame: one DataFrame (columns c0.., label) trained with standardize=true and no validation;
        //   mode=split: Series pairs for training and validation, early stopping on val_loss with the given patience, min_delta and restore.
        // Saves the model to <out>.model, writes the prediction on xt to <out>.pred.bin, the same prediction from a freshly built model
        // that loaded the saved file to <out>.loaded.bin, the epochs run to <out>.epochs and the validation losses to <out>.val.
        const std::int64_t f = integer(s, "features", 3), w = integer(s, "width", 6);
        const auto build = [&] {
          const auto seed = static_cast<std::uint64_t>(integer(s, "seed", 0));
          return ice::Outline(pluss::nn::Fusion(pluss::nn::FusionOptions{.in_features = f, .out_features = w, .bias = true, .seed = seed}),
                              pluss::nn::ReLU(),
                              pluss::nn::Fusion(pluss::nn::FusionOptions{.in_features = w, .out_features = 1, .bias = true, .seed = seed + 1}));
        };
        auto model = build();
        ice::TrainOptions o;
        o.batch_size = integer(s, "batch", 8);
        o.learning_rate = std::stod(s.at("lr"));
        o.shuffle = false;
        o.loss = ice::LossKind::MSE;
        o.execution.max_epochs = integer(s, "epochs", 1);
        o.execution.grad_clip = {.mode = pluss::nn::optim::GradientClipMode::None};
        const auto platform = [&] {
          const std::string d = s.count("device") ? s.at("device") : "cpu";
          return d == "cpu" ? ice::TrainPlatform::CPU : ice::TrainPlatform::GPU;  // GPU is CUDA where there is one, else Metal
        }();
        o.execution.platform = platform;
        Series pred;
        if (s.at("mode") == "frame") {
          o.validation.split_ratio = 0.0;
          o.loop_regularization.early_stopping = false;
          o.standardize = true;
          std::vector<std::pair<std::string, pluss::table::Shelf>> columns;
          std::vector<std::pair<std::string, pluss::table::Shelf>> test_columns;
          for (std::int64_t j = 0; j < f; ++j) {
            columns.emplace_back("c" + std::to_string(j), pluss::table::Shelf(parity::read(s.at("x") + std::to_string(j))));
            test_columns.emplace_back("c" + std::to_string(j), pluss::table::Shelf(parity::read(s.at("xt") + std::to_string(j))));
          }
          columns.emplace_back("label", pluss::table::Shelf(parity::read(s.at("y"))));
          model.learn(pluss::table::DataFrame(columns), "label", o);
          pred = model.infer(pluss::table::DataFrame(test_columns));
          model.save(out + ".model");
          auto again = build();
          again.load(out + ".model");
          parity::write(out + ".loaded.bin", again.infer(pluss::table::DataFrame(test_columns)));
        } else {
          const Series xt = parity::read(s.at("xt"));
          o.validation.split_ratio = 0.0;
          o.validation.monitor = "val_loss";
          o.loop_regularization.early_stopping = true;
          o.loop_regularization.patience = integer(s, "patience", 3);
          o.loop_regularization.min_delta = std::stod(s.at("min_delta"));
          o.loop_regularization.restore_best_weights = integer(s, "restore", 0) != 0;
          model.learn(parity::read(s.at("x")), parity::read(s.at("y")), parity::read(s.at("xv")), parity::read(s.at("yv")), o);
          pred = model.infer(xt);
          model.save(out + ".model");
          auto again = build();
          again.load(out + ".model");
          parity::write(out + ".loaded.bin", again.infer(xt));
        }
        std::ofstream(out + ".device") << (pred.platform() == pluss::pCPU ? "cpu" : pred.platform() == pluss::pMPS ? "mps" : "cuda") << "\n";
        parity::write(out + ".pred.bin", pred);
        std::ofstream(out + ".epochs") << model.training_report().epochs.size() << "\n";
        std::ofstream val(out + ".val");
        val << std::setprecision(17);
        for (const auto& e : model.training_report().epochs) val << (e.val_loss ? *e.val_loss : -1.0) << "\n";
        continue;
      }
      if (kind == "ice.tft") {
        // ice.tft enc_len= dec_len= hidden= heads= epochs= batch= lr= seed= + files s e d t (training) vs ve vd vt (validation) ts te td (test):
        // trains a TemporalFusionTransformer on the training windows, writes its forecast of the test windows to <out>.q.bin
        // ([N, decoder_length, quantiles]) and the attention weights to <out>.attn.bin.
        ice::models::TemporalFusionTransformer model(ice::models::TFTOptions{
            .static_size = 1, .encoder_size = 1, .decoder_size = integer(s, "dec_size", 2), .encoder_length = integer(s, "enc_len", 12),
            .decoder_length = integer(s, "dec_len", 6), .hidden_size = integer(s, "hidden", 16), .lstm_layers = 1,
            .attention_heads = integer(s, "heads", 2), .dropout = 0.0, .quantiles = {0.1, 0.5, 0.9},
            .seed = static_cast<std::uint64_t>(integer(s, "seed", 0))});
        const auto batch_of = [&](const char* st, const char* en, const char* de, const char* ta) {
          ice::models::TFTBatch b;
          b.static_inputs = parity::read(s.at(st));
          b.encoder_inputs = parity::read(s.at(en));
          b.decoder_inputs = parity::read(s.at(de));
          if (ta != nullptr) b.target = parity::read(s.at(ta));
          return b;
        };
        ice::models::TFTTrainOptions o;
        o.batch_size = integer(s, "batch", 64);
        o.learning_rate = std::stod(s.at("lr"));
        o.seed = static_cast<std::uint64_t>(integer(s, "seed", 0));
        o.execution.max_epochs = integer(s, "epochs", 30);
        const auto platform = [&] {
          const std::string d = s.count("device") ? s.at("device") : "cpu";
          return d == "cpu" ? ice::TrainPlatform::CPU : ice::TrainPlatform::GPU;  // GPU is CUDA where there is one, else Metal
        }();
        o.execution.platform = platform;
        o.validation.split_ratio = 0.0;
        model.learn(batch_of("s", "e", "d", "t"), batch_of("vs", "ve", "vd", "vt"), o);
        const auto forecast = model.predict(batch_of("ts", "te", "td", nullptr));
        std::ofstream(out + ".device") << (forecast.quantiles.platform() == pluss::pCPU ? "cpu" : forecast.quantiles.platform() == pluss::pMPS ? "mps" : "cuda") << "\n";
        parity::write(out + ".q.bin", forecast.quantiles);
        if (forecast.attention_weights.defined()) parity::write(out + ".attn.bin", forecast.attention_weights);
        continue;
      }
      if (kind == "ice.text_judge") {
        // ice.text_judge texts=<file, one per line> labels=<file, one per line> width= seed= epochs= lr=: trains a TextJudge
        // (full batch, no validation) and saves it to <out>.judge.
        const auto lines = [](const std::string& path) {
          std::vector<std::string> v;
          std::ifstream f(path);
          for (std::string l; std::getline(f, l);) v.push_back(l);
          return v;
        };
        ice::models::TextJudge judge(ice::models::TextJudgeOptions{.width = integer(s, "width", 8), .dropout = 0.0, .use_lemmas = false,
                                                                    .skip_punct = true, .lowercase = true, .seed = static_cast<std::uint64_t>(integer(s, "seed", 0))});
        ice::models::TextJudgeTrainOptions o;
        o.learning_rate = std::stod(s.at("lr"));
        o.shuffle = false;
        o.validation.split_ratio = 0.0;
        o.execution.max_epochs = integer(s, "epochs", 1);
        o.execution.platform = train_platform(s);
        o.loop_regularization.min_delta = 0.0;
        judge.learn(lines(s.at("texts")), lines(s.at("labels")), o);
        judge.save(out + ".judge");
        continue;
      }
      if (kind == "ice.gather_grad") {
        Series x = parity::read(s.at("in"));
        x.tracks_slope_(true);
        const Series idx = parity::read(s.at("idx"));
        const Series w = parity::read(s.at("w"));
        (x.gather(1, idx.reshape({idx.sizes()[0], 1})).reshape({idx.sizes()[0]}) * w).sum().reverse();
        parity::write(out + ".y.bin", x.sensitivity());
        continue;
      }
      if (kind == "ice.forecaster") {
        // ice.forecaster enc= dec= enc_len= dec_len= hidden= layers= seed= epochs= batch= lr= + files o d et t: trains an
        // AutoregressiveForecaster (no shuffling, no clipping, no validation), saves it to <out>.fc and writes the free-running
        // forecast of the training windows to <out>.mean.bin and <out>.scale.bin.
        ice::models::AutoregressiveForecaster model(ice::models::AutoregressiveForecasterOptions{
            .encoder_size = integer(s, "enc", 2), .decoder_size = integer(s, "dec", 2), .encoder_length = integer(s, "enc_len", 5),
            .decoder_length = integer(s, "dec_len", 3), .hidden_size = integer(s, "hidden", 6), .rnn_layers = integer(s, "layers", 1),
            .dropout = 0.0, .seed = static_cast<std::uint64_t>(integer(s, "seed", 0))});
        ice::models::AutoregressiveTrainOptions o;
        o.batch_size = integer(s, "batch", 8);
        o.learning_rate = std::stod(s.at("lr"));
        o.shuffle = false;
        o.validation.split_ratio = 0.0;
        o.execution.max_epochs = integer(s, "epochs", 1);
        o.execution.grad_clip = {.mode = pluss::nn::optim::GradientClipMode::None};
        o.loop_regularization.early_stopping = false;
        o.execution.platform = train_platform(s);
        ice::models::AutoregressiveBatch batch;
        batch.encoder_inputs = parity::read(s.at("o"));
        batch.decoder_inputs = parity::read(s.at("d"));
        batch.encoder_target = parity::read(s.at("et"));
        batch.target = parity::read(s.at("t"));
        model.learn(batch, o);
        model.save(out + ".fc");
        const auto forecast = model.predict(batch);
        std::ofstream(out + ".device") << platform_name(forecast.mean) << "\n";
        parity::write(out + ".mean.bin", forecast.mean);
        parity::write(out + ".scale.bin", forecast.scale);
        std::ofstream(out + ".assess.txt") << std::setprecision(17) << model.assess(batch) << "\n";
        continue;
      }
      if (kind == "ice.agent") {
        // ice.agent obs= actions= hidden= layers= discount= double= sync= seed= epochs= batch= lr= huber= + the five batch files:
        // trains an ActionValueAgent on the transitions (no shuffling, no clipping) and saves it to <out>.agent.
        ice::models::ActionValueAgent agent(ice::models::ActionValueAgentOptions{
            .observation_size = integer(s, "obs", 4), .action_count = integer(s, "actions", 3), .hidden_size = integer(s, "hidden", 8),
            .hidden_layers = integer(s, "layers", 2), .discount = std::stod(s.at("discount")), .double_estimate = integer(s, "double", 1) != 0,
            .target_sync_every = integer(s, "sync", 4), .seed = static_cast<std::uint64_t>(integer(s, "seed", 0))});
        ice::models::ActionValueTrainOptions o;
        o.batch_size = integer(s, "batch", 8);
        o.learning_rate = std::stod(s.at("lr"));
        o.shuffle = false;
        o.use_huber = integer(s, "huber", 1) != 0;
        o.validation.split_ratio = 0.0;
        o.execution.max_epochs = integer(s, "epochs", 1);
        o.execution.platform = train_platform(s);
        o.execution.grad_clip = {.mode = pluss::nn::optim::GradientClipMode::None};
        o.loop_regularization.early_stopping = false;
        agent.learn(ice::models::ActionValueBatch{.observation = parity::read(s.at("o")), .action = parity::read(s.at("a")),
                                                  .reward = parity::read(s.at("r")), .next_observation = parity::read(s.at("n")),
                                                  .done = parity::read(s.at("d"))}, o);
        agent.save(out + ".agent");
        const Series q = agent.predict(parity::read(s.at("o")));
        std::ofstream(out + ".device") << platform_name(q) << "\n";
        parity::write(out + ".q.bin", q);
        continue;
      }
      const Series x = parity::read(s.at("in")).to(device_of(s), device_of(s) == pluss::pCPU ? pluss::ScalarType::Float64 : pluss::ScalarType::Float32);
      const pluss::nn::DisableGrad no_grad;
      if (kind == "ice.tft_grn") {
        // ice.tft_grn input= hidden= output= context=: the gated residual network of the temporal fusion transformer
        const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
        ice::models::detail::GatedResidualNetwork m(ice::models::detail::GatedResidualNetworkOptions{
            .input_size = integer(s, "input", 4), .hidden_size = integer(s, "hidden", 8), .output_size = integer(s, "output", 4),
            .context_size = integer(s, "context", 0), .cfg = cfg});
        load_all(*m.get(), s.at("w"));
        const Series context = s.count("ctx") ? parity::read(s.at("ctx")) : pluss::series::undefined();
        parity::write(out + ".y.bin", m->forward(x, context));
      } else if (kind == "ice.tft_gate") {
        const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
        ice::models::detail::GatedAddNorm m(ice::models::detail::GatedAddNormOptions{.size = integer(s, "size", 4), .cfg = cfg});
        load_all(*m.get(), s.at("w"));
        parity::write(out + ".y.bin", m->forward(x, parity::read(s.at("skip"))));
      } else if (kind == "ice.tft_quantile") {
        std::vector<double> q;
        for (const auto& v : split(s.at("q"), ',')) q.push_back(std::stod(v));
        parity::write(out + ".y.bin", ice::models::detail::quantile_loss(x, parity::read(s.at("target")), q));
      } else if (kind == "ice.resnet") {
        ice::models::ResNet model(ice::models::ResNetOptions{.depth = static_cast<int>(integer(s, "depth", 18)),
                                                             .classes = integer(s, "classes", 10),
                                                             .channels = integer(s, "channels", 3)});
        model.to(device_of(s), device_of(s) == pluss::pCPU ? pluss::ScalarType::Float64 : pluss::ScalarType::Float32);
        load_all(model.module(), s.at("w"));
        model.eval();
        std::ofstream(out + ".device") << platform_name(model.forward(x)) << "\n";
        parity::write(out + ".y.bin", model.forward(x));
        const auto stages = model.features(x);
        for (std::size_t i = 0; i < stages.size(); ++i) parity::write(out + ".f" + std::to_string(i) + ".bin", stages[i]);
      } else if (kind == "ice.vit") {
        ice::models::VisionTransformer model(ice::models::VisionTransformerOptions{
            .classes = integer(s, "classes", 10), .image = integer(s, "image", 32), .patch = integer(s, "patch", 8),
            .channels = integer(s, "channels", 3), .width = integer(s, "width", 16), .depth = integer(s, "depth", 2),
            .heads = integer(s, "heads", 2), .mlp = integer(s, "mlp", 32)});
        model.to(device_of(s), device_of(s) == pluss::pCPU ? pluss::ScalarType::Float64 : pluss::ScalarType::Float32);
        load_all(model.module(), s.at("w"));
        model.eval();
        std::ofstream(out + ".device") << platform_name(model.forward(x)) << "\n";
        parity::write(out + ".y.bin", model.forward(x));
        parity::write(out + ".f0.bin", model.features(x));
      } else if (kind == "ice.unet") {
        ice::models::UNet model(ice::models::UNetOptions{.classes = integer(s, "classes", 2), .channels = integer(s, "channels", 3),
                                                         .width = integer(s, "width", 8), .depth = static_cast<int>(integer(s, "depth", 2))});
        model.to(device_of(s), device_of(s) == pluss::pCPU ? pluss::ScalarType::Float64 : pluss::ScalarType::Float32);
        load_all(model.module(), s.at("w"));
        model.eval();
        std::ofstream(out + ".device") << platform_name(model.forward(x)) << "\n";
        parity::write(out + ".y.bin", model.forward(x));
      } else {
        PLUSS_FAIL("unknown kind " + kind);
      }
    } catch (const pluss::Error& e) {
      std::ofstream(out + ".err") << e.message();
    } catch (const std::exception& e) {
      std::ofstream(out + ".err") << e.what();
    }
  }
  return 0;
}
