// Runs each NodeB text model on the platform named by argv[1] (cpu, mps or cuda) and prints one line per model.
// Not part of the CMake build; compile with the flags of any PlussAI test.
#include <pluss/nlp.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace nb = pluss::ai::nodeb;

namespace {

pluss::ai::TrainPlatform platform_of(const std::string& target) {
  return target == "cpu" ? pluss::ai::TrainPlatform::CPU : pluss::ai::TrainPlatform::GPU;
}

std::vector<std::string> corpus() {
  std::vector<std::string> docs{};
  for (int i = 0; i < 60; ++i) {
    docs.push_back("cat dog pet animal");
    docs.push_back("dog cat animal pet");
    docs.push_back("car truck vehicle machine");
    docs.push_back("truck car machine vehicle");
  }
  return docs;
}

double cosine(const std::vector<double>& a, const std::vector<double>& b) {
  double dot = 0, na = 0, nb2 = 0;
  for (std::size_t i = 0; i < a.size(); ++i) { dot += a[i] * b[i]; na += a[i] * a[i]; nb2 += b[i] * b[i]; }
  return dot / std::sqrt(na * nb2);
}

}  // namespace

int main(int argc, char** argv) {
  const std::string target = argc > 1 ? argv[1] : "cpu";
  const std::string only = argc > 2 ? argv[2] : "";
  const auto platform = platform_of(target);
  std::cout << "resolved platform: " << pluss::ai::detail::platform_text(pluss::ai::resolve_platform(platform)) << std::endl;
  int failures = 0;
  const auto run = [&](const char* name, const std::function<std::string()>& body) {
    if (!only.empty() && std::string(name).find(only) == std::string::npos) return;
    try {
      std::cout << name << " | " << body() << std::endl;
    } catch (const std::exception& e) {
      ++failures;
      std::string message = e.what();
      // The reason is on the last line of the trace.
      const auto last = message.find_last_of('\n', message.size() > 1 ? message.size() - 2 : 0);
      std::cout << name << " | FAIL " << message.substr(last == std::string::npos ? 0 : last + 1, 400) << std::endl;
    }
  };
  nb::Workflow tokenizer{.lang = nb::Language::English, .stages = {nb::stage::tokenize()}};
  const auto docs = tokenizer.infer(corpus());

  run("embed Embedder", [&]() -> std::string {
    nb::embed::EmbedOptions o{};
    o.width = 16; o.window = 3; o.negative_samples = 5; o.epochs = 150; o.batch_size = 64;
    o.learning_rate = 0.05; o.seed = 42; o.lowercase = false; o.platform = platform;
    nb::embed::Embedder e(o);
    const auto status = e.learn(docs);
    if (!status.ok()) return "FAIL " + status.message;
    const auto cat = e.vector_of("cat"), dog = e.vector_of("dog"), car = e.vector_of("car");
    const double near = cosine(cat.value(), dog.value()), far = cosine(cat.value(), car.value());
    const auto truck = e.vector_of("truck");
    std::cout << "  car~truck=" << cosine(car.value(), truck.value()) << " cat~truck=" << cosine(cat.value(), truck.value())
              << " dog~car=" << cosine(dog.value(), car.value()) << " dog~truck=" << cosine(dog.value(), truck.value()) << "\n";
    return std::string(near > far ? "OK" : "FAIL") + " cat~dog=" + std::to_string(near) + " cat~car=" + std::to_string(far);
  });
  run("embed ContextualEmbedder", [&]() -> std::string {
    nb::embed::ContextualEmbedOptions o{};
    o.width = 24; o.num_layers = 2; o.num_heads = 4; o.feedforward_width = 48; o.epochs = 60;
    o.learning_rate = 5e-3; o.seed = 3; o.platform = platform;
    nb::embed::ContextualEmbedder e(o);
    const auto status = e.learn(docs);
    if (!status.ok()) return "FAIL learn " + status.message;
    const auto encoded = e.encode(docs.front());
    if (!encoded.ok()) return "FAIL encode " + encoded.status().message;
    const auto words = e.generate(docs.front(), nb::embed::GenerateOptions{.max_new_tokens = 3});
    if (!words.ok()) return "FAIL generate " + words.status().message;
    const auto sampled = e.generate(docs.front(), nb::embed::GenerateOptions{.max_new_tokens = 3, .greedy = false, .temperature = 0.8, .top_k = 3});
    if (!sampled.ok()) return "FAIL sample " + sampled.status().message;
    // Saved, then loaded back onto the same platform: the loaded model must give the same encoding.
    const std::string path = (std::filesystem::temp_directory_path() / "pluss_probe_contextual.bin").string();
    e.save(path);
    const auto loaded = nb::embed::ContextualEmbedder::load(path, platform);
    std::filesystem::remove(path);
    const auto again = loaded.encode(docs.front());
    if (!again.ok()) return "FAIL loaded encode " + again.status().message;
    double drift = 0.0;
    for (std::size_t i = 0; i < encoded.value().size(); ++i)
      for (std::size_t j = 0; j < encoded.value()[i].size(); ++j)
        drift = std::max(drift, std::abs(encoded.value()[i][j] - again.value()[i][j]));
    return std::string(drift < 1e-4 ? "OK" : "FAIL") + " tokens=" + std::to_string(encoded.value().size()) +
        " generated=" + std::to_string(words.value().size()) + " loaded_drift=" + std::to_string(drift);
  });
  const std::vector<std::string> cat_docs = {"Compiler warnings break builds", "Unit tests guard regressions",
                                              "Beaches make quiet holidays", "Flights land near coastal towns"};
  run("tagger Workflow save/load", [&]() -> std::string {
    std::vector<std::string> texts{};
    for (int i = 0; i < 30; ++i) { texts.push_back("the cat sleeps"); texts.push_back("the dog runs"); }
    auto d = tokenizer.infer(texts);
    for (auto& doc : d) { doc.tokens[0].pos = "DET"; doc.tokens[1].pos = "NOUN"; doc.tokens[2].pos = "VERB"; }
    nb::Workflow w{.lang = nb::Language::English,
                   .stages = {nb::stage::tagger(nb::TaggerOptions{.prefer_learned = false, .use_heuristics = false,
                                                                  .backend = nb::TaskBackend::Sequence, .sequence_width = 24,
                                                                  .sequence_seed = 5, .platform = platform})}};
    w.learn(d, nb::TrainOptions{});
    const std::string path = (std::filesystem::temp_directory_path() / "pluss_probe_workflow.bin").string();
    w.save(path);
    const auto loaded = nb::Workflow::load(path, platform);
    std::filesystem::remove(path);
    auto test = tokenizer.infer("the cat runs");
    loaded.stages.front()->apply(test);
    const bool ok = test.tokens[0].pos == "DET" && test.tokens[1].pos == "NOUN" && test.tokens[2].pos == "VERB";
    return std::string(ok ? "OK " : "FAIL ") + test.tokens[0].pos + test.tokens[1].pos + test.tokens[2].pos;
  });
  run("textcat Sequence single", [&]() -> std::string {
    nb::Workflow w{.lang = nb::Language::English,
                   .stages = {nb::stage::tokenize(), nb::stage::lemmatize(),
                              nb::stage::textcat(nb::TextCatOptions{.backend = nb::TaskBackend::Sequence, .sequence_width = 24,
                                                                    .sequence_seed = 7, .platform = platform})}};
    w.learn(cat_docs, std::vector<std::string>{"tech", "tech", "travel", "travel"});
    const auto out = w.infer(cat_docs);
    const bool ok = out[0].doc_label == "tech" && out[1].doc_label == "tech" && out[2].doc_label == "travel" && out[3].doc_label == "travel";
    return std::string(ok ? "OK " : "FAIL ") + out[0].doc_label + "," + out[2].doc_label;
  });
  run("textcat Sequence multi", [&]() -> std::string {
    nb::Workflow w{.lang = nb::Language::English,
                   .stages = {nb::stage::tokenize(), nb::stage::lemmatize(),
                              nb::stage::textcat(nb::TextCatOptions{.multi_label = true, .backend = nb::TaskBackend::Sequence,
                                                                    .sequence_width = 24, .sequence_seed = 11, .platform = platform})}};
    const std::vector<std::string> d = {"Compiler warnings break the build", "The urgent compiler warnings need a hotfix tonight",
                                        "Beaches make quiet holidays", "The urgent flight delay ruined the holiday"};
    w.learn(d, std::vector<std::string>{"tech", "tech|urgent", "travel", "travel|urgent"});
    const auto out = w.infer(d);
    return "OK labels0=" + std::to_string(out[0].doc_labels.size()) + " labels1=" + std::to_string(out[1].doc_labels.size());
  });
  run("tagger Sequence", [&]() -> std::string {
    std::vector<std::string> texts{};
    for (int i = 0; i < 30; ++i) { texts.push_back("the cat sleeps"); texts.push_back("the dog runs"); }
    auto d = tokenizer.infer(texts);
    for (auto& doc : d) { doc.tokens[0].pos = "DET"; doc.tokens[1].pos = "NOUN"; doc.tokens[2].pos = "VERB"; }
    nb::TaggerStage tagger(nb::TaggerOptions{.prefer_learned = false, .use_heuristics = false, .backend = nb::TaskBackend::Sequence,
                                              .sequence_width = 24, .sequence_seed = 5, .platform = platform});
    tagger.learn(d, nb::TrainOptions{});
    auto test = tokenizer.infer("the cat runs");
    tagger.apply(test);
    const bool ok = test.tokens[0].pos == "DET" && test.tokens[1].pos == "NOUN" && test.tokens[2].pos == "VERB";
    return std::string(ok ? "OK " : "FAIL ") + test.tokens[0].pos + test.tokens[1].pos + test.tokens[2].pos;
  });
  run("ner Sequence", [&]() -> std::string {
    std::vector<std::string> texts{};
    for (int i = 0; i < 30; ++i) { texts.push_back("alice works at acme"); texts.push_back("bob works at initech"); }
    auto d = tokenizer.infer(texts);
    for (auto& doc : d) doc.entities.push_back(nb::Span{.token_start = 3, .token_end = 4, .label = "ORG"});
    nb::NerStage ner({}, nb::NerOptions{.allow_overlap = false, .use_heuristics = false, .prefer_learned = false,
                                         .backend = nb::TaskBackend::Sequence, .sequence_width = 24, .sequence_max_span_width = 3,
                                         .sequence_min_score = 0.0, .sequence_seed = 9, .platform = platform});
    ner.learn(d, nb::TrainOptions{});
    auto test = tokenizer.infer("carol works at acme");
    ner.apply(test);
    return "OK entities=" + std::to_string(test.entities.size());
  });
  return failures == 0 ? 0 : 1;
}
