Catalog::Catalog() = default;
Catalog::Catalog(std::vector<std::pair<std::string, Stream>> streams)
    : impl_(pluss::msharp::make_intrusive<detail::CatalogImpl>(std::move(streams))) {}
Catalog::Catalog(std::initializer_list<std::pair<std::string, Stream>> streams)
    : Catalog(std::vector<std::pair<std::string, Stream>>(streams)) {}
Catalog::Catalog(std::initializer_list<NamedStream> streams) {
  std::vector<std::pair<std::string, Stream>> items;
  items.reserve(streams.size());
  for (const auto& kv : streams) {
    items.emplace_back(std::string(kv.key), kv.value);
  }
  impl_ = pluss::msharp::make_intrusive<detail::CatalogImpl>(std::move(items));
}
Catalog::Catalog(const Catalog& other) = default;
Catalog::Catalog(Catalog&& other) noexcept = default;
Catalog& Catalog::operator=(const Catalog& other) = default;
Catalog& Catalog::operator=(Catalog&& other) noexcept = default;
Catalog::~Catalog() = default;

Catalog::Catalog(pluss::msharp::intrusive_ptr<detail::CatalogImpl> impl) : impl_(std::move(impl)) {}

Catalog Catalog::load(std::string_view source_type, std::string_view filepath) try {
  const auto source = lowercase_copy(trim_copy(source_type));
  if (source == "csv") {
    return load_csv(filepath);
  }
  if (source == "txt" || source == "text") {
    return load_txt(filepath);
  }
  if (source == "excel" || source == "xlsx") {
    return load_excel(filepath);
  }
  if (source == "parquet") {
    return load_parquet(filepath);
  }
  if (source == "json") {
    return load_json(filepath);
  }
  return load(source_type, filepath, pluss::loader::Config{});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

Catalog Catalog::load(std::string_view source_type,
                      std::string_view filepath,
                      const pluss::loader::Config& config) try {
  const auto source = lowercase_copy(trim_copy(source_type));
  if (source == "csv") {
    const auto options = pluss::loader::csv_options_from_config(config);
    return catalog_from_raw_batch(pluss::loader::read_csv_raw_batch(filepath, options), options);
  }
  if (source == "txt" || source == "text") {
    return load_txt(filepath, config);
  }
  if (source == "excel" || source == "xlsx") {
    auto xopts = pluss::loader::excel_options_from_config(config);
    auto infer_options = pluss::loader::csv_options_from_config(config);
    infer_options.header = xopts.header;
    return catalog_from_raw_batch(pluss::loader::read_excel_raw_batch(filepath, xopts), infer_options);
  }
  if (source == "parquet") {
    return load_parquet(filepath, config);
  }
  if (source == "json") {
    return load_json(filepath, config);
  }
  PLUSS_FAIL("Catalog::load: unsupported source type '" + std::string(source_type) + "'");
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

Catalog Catalog::load_csv(std::string_view filepath) try {
  pluss::loader::ReadCsvOptions options;
  return catalog_from_raw_batch(pluss::loader::read_csv_raw_batch(filepath, options), options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_csv");
}

Catalog Catalog::load_csv(std::string_view filepath, const pluss::loader::ReadCsvOptions& options) try {
  return catalog_from_raw_batch(pluss::loader::read_csv_raw_batch(filepath, options), options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_csv");
}

Catalog Catalog::load_txt(std::string_view filepath) try {
  return load_txt(filepath, pluss::loader::Config{});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_txt");
}

Catalog Catalog::load_txt(std::string_view filepath, const pluss::loader::Config& config) try {
  const auto infer_options = pluss::loader::csv_options_from_config(config);
  return catalog_from_raw_batch(pluss::loader::read_txt_raw_batch(filepath, config), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_txt");
}

Catalog Catalog::load_excel(std::string_view filepath) try {
  pluss::loader::ReadExcelOptions options;
  pluss::loader::ReadCsvOptions infer_options;
  infer_options.header = options.header;
  infer_options.ragged = options.ragged;
  return catalog_from_raw_batch(pluss::loader::read_excel_raw_batch(filepath, options), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_excel");
}

Catalog Catalog::load_excel(std::string_view filepath, const pluss::loader::ReadExcelOptions& options) try {
  pluss::loader::ReadCsvOptions infer_options;
  infer_options.header = options.header;
  infer_options.ragged = options.ragged;
  return catalog_from_raw_batch(pluss::loader::read_excel_raw_batch(filepath, options), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_excel");
}

Catalog Catalog::load_parquet(std::string_view filepath) try {
  return load_parquet(filepath, pluss::loader::Config{});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_parquet");
}

Catalog Catalog::load_parquet(std::string_view filepath, const pluss::loader::Config& config) try {
  auto infer_options = pluss::loader::csv_options_from_config(config);
  return catalog_from_raw_batch(pluss::loader::read_parquet_raw_batch(filepath, config), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_parquet");
}

Catalog Catalog::load_json(std::string_view filepath) try {
  return load_json(filepath, pluss::loader::Config{});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_json");
}

Catalog Catalog::load_json(std::string_view filepath, const pluss::loader::Config& config) try {
  auto infer_options = pluss::loader::csv_options_from_config(config);
  return catalog_from_raw_batch(pluss::loader::read_json_raw_batch(filepath, config), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_json");
}

Catalog Catalog::load_labeled(std::string_view filepath,
                              std::string_view label_field,
                              const pluss::loader::ReadCsvOptions& options) try {
  auto raw = pluss::loader::read_csv_raw_batch(filepath, options);
  const auto key = trim_copy(label_field);
  PLUSS_CHECK(!key.empty(), "Catalog::load_labeled: label field cannot be empty");
  auto it = std::find_if(raw.features.begin(),
                         raw.features.end(),
                         [&](const auto& col) { return col.name == key; });
  PLUSS_CHECK(it != raw.features.end(),
              "Catalog::load_labeled: label field not found '" + key + "'");
  raw.cases = std::move(*it);
  raw.features.erase(it);
  KindelizePolicy policy;
  policy.attach_labels = true;
  policy.materialize_label = true;
  policy.label_key = "_label";
  return catalog_from_raw_batch(std::move(raw), options, policy);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "load_labeled");
}

Catalog Catalog::from_json(std::string_view json_text) try {
  const pluss::loader::Config config{};
  const auto infer_options = pluss::loader::csv_options_from_config(config);
  return catalog_from_raw_batch(pluss::loader::read_json_raw_text(json_text, config), infer_options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_io(e, "Catalog", "from_json");
}

bool Catalog::defined() const noexcept { return static_cast<bool>(impl_); }
const void* Catalog::identity() const noexcept { return impl_.get(); }

std::uint64_t Catalog::stamp() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  std::uint64_t h = 0xcbf29ce484222325ULL;
  const auto mix = [&](std::uint64_t v) { h = (h ^ v) * 0x100000001b3ULL; h ^= h >> 29; };
  // The stored streams themselves: keys(key) returns a renamed copy whose
  // storage address is a temporary's, which a later copy may reuse.
  const auto& src = impl_ref_();
  for (std::size_t i = 0; i < src.keys_.size(); ++i) {
    mix(std::hash<std::string>{}(src.keys_[i]));
    mix(src.streams_[i].stamp());
  }
  return h;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}
std::uint64_t Catalog::fingerprint() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  std::uint64_t h = 0xcbf29ce484222325ULL;
  const auto mix = [&](std::uint64_t v) { h = (h ^ v) * 0x100000001b3ULL; h ^= h >> 29; };
  for (const auto& key : keys()) {
    mix(std::hash<std::string>{}(key));
    mix(this->keys(key).fingerprint());
  }
  return h;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}
bool Catalog::unique() const noexcept { return defined() && impl_.use_count() == 1; }

std::int64_t Catalog::nstreams() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  return static_cast<std::int64_t>(impl_ref_().streams_.size());
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::int64_t Catalog::nkeys() const try {
  return nstreams();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::int64_t Catalog::minentries() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  if (impl_ref_().streams_.empty()) return 0;
  std::int64_t out = impl_ref_().streams_.front().size();
  for (const auto& stream : impl_ref_().streams_) {
    out = std::min(out, stream.size());
  }
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::int64_t Catalog::maxentries() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  std::int64_t out = 0;
  for (const auto& stream : impl_ref_().streams_) {
    out = std::max(out, stream.size());
  }
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::int64_t Catalog::nentries() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  if (impl_ref_().streams_.empty()) return 0;
  const auto n = impl_ref_().streams_.front().size();
  for (const auto& stream : impl_ref_().streams_) {
    PLUSS_CHECK(stream.size() == n,
                "Catalog::nentries: catalog has ragged stream lengths; use minentries()/maxentries() or tabelize()");
  }
  return n;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::pair<std::int64_t, std::int64_t> Catalog::shape() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  return {maxentries(), nkeys()};
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

bool Catalog::empty() const { return nkeys() == 0; }

const std::vector<std::string>& Catalog::keys() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  return impl_ref_().keys_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

bool Catalog::contains(std::string_view key) const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  return impl_ref_().key_to_pos_.find(key) != impl_ref_().key_to_pos_.end();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

Stream Catalog::at(std::string_view key) const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  auto it = impl_ref_().key_to_pos_.find(key);
  PLUSS_CHECK(it != impl_ref_().key_to_pos_.end(), "Catalog: key '" + std::string(key) + "' not found", key, keys());
  return impl_ref_().streams_[static_cast<std::size_t>(it->second)];
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::optional<Stream> Catalog::get(std::string_view key) const try {
  if (!defined()) return std::nullopt;
  auto it = impl_ref_().key_to_pos_.find(key);
  if (it == impl_ref_().key_to_pos_.end()) return std::nullopt;
  return impl_ref_().streams_[static_cast<std::size_t>(it->second)];
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}

std::vector<Stream> Catalog::streams() const try {
  PLUSS_CHECK(defined(), "Catalog: undefined handle");
  return impl_ref_().streams_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Catalog");
}
