// Family "text": the text accessor of Shelf and DataFrame. Text results are compared through a checksum of each string.
// Included inside main() of bench.cpp.
if (want("text")) {
  using pluss::table::TextAlign;
  using pluss::table::TextOptions;
  using pluss::table::UnicodeForm;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  std::vector<std::string> t_values, u_values, g_values;
  static const char* kTags[] = {"red", "green", "blue", "cyan", "amber", "plum"};
  std::vector<bool> t_valid(static_cast<std::size_t>(rows));
  static const char* kForms[] = {"  Item-%d alpha_%d  ", "  ITEM-%d Alpha_%d  ", " item-%d ALPHA_%d "};
  for (std::int64_t i = 0; i < rows; ++i) {
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), kForms[i % 3], static_cast<int>((i * 7919) % 1000), static_cast<int>(i % 7));
    t_values.emplace_back(buffer);
    t_valid[static_cast<std::size_t>(i)] = (i % 50) != 49;
    std::snprintf(buffer, sizeof(buffer), (i % 2 == 0) ? "cafe\xCC\x81 %d" : "caf\xC3\xA9 %d", static_cast<int>((i * 7919) % 1000));
    u_values.emplace_back(buffer);
    g_values.emplace_back(std::string(kTags[i % 6]) + "|" + kTags[(i * 7 + 3) % 6]);
  }
  auto to_note = [&](const std::vector<std::string>& values) {
    std::vector<std::string_view> views(values.begin(), values.end());
    return pluss::make_note(std::span<const std::string_view>(views.data(), views.size()));
  };
  const Shelf t(to_note(t_values), pluss::make_series(t_valid));
  const Shelf u(to_note(u_values));
  const Shelf g(to_note(g_values));
  const DataFrame tf({{"t", t}, {"u", u}});
#define TOP(name, expr) run_with("series", name, [&] { return expr; }, tvec)
#define TFR(name, expr) run_with("series", name, [&] { return expr; }, text_cols)
#define XOP(name, expr) run_with("frame", name, [&] { return expr; }, text_cols)

  TOP("strip__plain", t.nt().strip());           TOP("strip__chars", t.nt().strip(" Ii"));
  TOP("lstrip__plain", t.nt().lstrip());         TOP("lstrip__chars", t.nt().lstrip(" Ii"));
  TOP("rstrip__plain", t.nt().rstrip());         TOP("rstrip__chars", t.nt().rstrip(" 3"));
  TOP("lower__plain", t.nt().lower());           TOP("upper__plain", t.nt().upper());
  TOP("casefold__plain", t.nt().casefold());     TOP("titlecase__plain", t.nt().titlecase());
  TOP("length__plain", t.nt().length());
  TOP("starts__plain", t.nt().starts("  Item"));  TOP("ends__plain", t.nt().ends("  "));
  TOP("has__literal", t.nt().has("alpha"));
  TOP("has__ignorecase", t.nt().has("alpha", TextOptions{false, false}));
  TOP("has__regex", t.nt().has("item-[0-9]+ ", TextOptions{true, false}));
  TOP("count__literal", t.nt().count("a"));
  TOP("count__regex", t.nt().count("[0-9]+", TextOptions{true, true}));
  TOP("matches__search", t.nt().matches("  Item"));
  TOP("matches__full", t.nt().matches("  Item-[0-9]+ alpha_[0-9]  ", true));
  TOP("fullmatch__plain", t.nt().fullmatch(" *[Ii][Tt][Ee][Mm]-[0-9]+ [A-Za-z]+_[0-9] *"));
  TOP("replace__literal", t.nt().replace("Item", "Thing"));
  TOP("replace__regex", t.nt().replace("[0-9]+", "#", TextOptions{true, true}));
  TOP("pad__left", t.nt().pad(30));               TOP("pad__right", t.nt().pad(30, TextAlign::Right, '*'));
  TOP("pad__center", t.nt().pad(30, TextAlign::Center, '*'));
  TOP("chars__window", t.nt().chars(2, 10));      TOP("chars__tail", t.nt().chars(-5));
  TOP("chars__step", t.nt().chars(0, std::nullopt, 2));
  TOP("normalize__nfc", u.nt().normalize(UnicodeForm::NFC));
  TOP("normalize__nfd", u.nt().normalize(UnicodeForm::NFD));
  TOP("normalize__nfkc", u.nt().normalize(UnicodeForm::NFKC));
  TOP("normalize__nfkd", u.nt().normalize(UnicodeForm::NFKD));
  TOP("encode__base64", u.nt().encode("base64"));
  TFR("split__delimiter", t.nt().strip().split("_"));
  TFR("split__limit", t.nt().strip().split("-", 1));
  TFR("split__regex", t.nt().strip().split("[-_ ]", TextOptions{true, true}));
  TFR("partition__plain", t.nt().strip().partition("-"));
  TFR("extract__plain", t.nt().extract("([A-Za-z]+)-([0-9]+)", {"name", "number"}));
  TFR("findall__plain", t.nt().findall("[0-9]+"));
  TFR("indicate__plain", g.nt().indicate("|"));

  XOP("strip__plain", tf.nt().strip());           XOP("lstrip__plain", tf.nt().lstrip());
  XOP("rstrip__plain", tf.nt().rstrip());         XOP("lower__plain", tf.nt().lower());
  XOP("upper__plain", tf.nt().upper());           XOP("casefold__plain", tf.nt().casefold());
  XOP("titlecase__plain", tf.nt().titlecase());   XOP("length__plain", tf.nt().length());
  XOP("starts__plain", tf.nt().starts("  Item"));  XOP("ends__plain", tf.nt().ends("  "));
  XOP("has__literal", tf.nt().has("alpha"));      XOP("count__literal", tf.nt().count("a"));
  XOP("replace__literal", tf.nt().replace("Item", "Thing"));
  XOP("pad__left", tf.nt().pad(30));              XOP("chars__window", tf.nt().chars(2, 10));
  XOP("normalize__nfd", tf.nt().normalize(UnicodeForm::NFD));
  XOP("encode__base64", tf.nt().encode("base64"));
  // the text methods that split a column into several need a table of one column; the others also run on both columns
  const DataFrame t1({{"t", t}});
  const DataFrame g1({{"g", g}});
#define XFR(name, expr) run_with("frame", name, [&] { return expr; }, text_cols)
  XFR("split__delimiter", t1.nt().strip().nt().split("_"));
  XFR("split__limit", t1.nt().strip().nt().split("-", 1));
  XFR("split__regex", t1.nt().strip().nt().split("[-_ ]", TextOptions{true, true}));
  XFR("partition__plain", t1.nt().strip().nt().partition("-"));
  XFR("extract__plain", t1.nt().extract("([A-Za-z]+)-([0-9]+)", {"name", "number"}));
  XFR("findall__plain", t1.nt().findall("[0-9]+"));
  XFR("indicate__plain", g1.nt().indicate("|"));
  XOP("matches__search", tf.nt().matches("  Item"));
  XOP("fullmatch__plain", tf.nt().fullmatch(" *[Ii][Tt][Ee][Mm]-[0-9]+ [A-Za-z]+_[0-9] *"));
#undef XFR
  // the same text calls made on the Shelf itself, without the accessor
  TOP("direct_strip__plain", t.strip());          TOP("direct_lstrip__plain", t.lstrip());      TOP("direct_rstrip__plain", t.rstrip());
  TOP("direct_lower__plain", t.lower());          TOP("direct_upper__plain", t.upper());        TOP("direct_casefold__plain", t.casefold());
  TOP("direct_titlecase__plain", t.titlecase());  TOP("direct_starts__plain", t.starts("  Item")); TOP("direct_ends__plain", t.ends("  "));
  TOP("direct_matches__search", t.matches("  Item"));
  TOP("direct_fullmatch__plain", t.fullmatch(" *[Ii][Tt][Ee][Mm]-[0-9]+ [A-Za-z]+_[0-9] *"));
  TOP("direct_pad__left", t.pad(30));             TOP("direct_chars__window", t.chars(2, 10));
  TOP("direct_normalize__nfd", u.normalize(UnicodeForm::NFD));
  TFR("direct_split__delimiter", t.strip().split("_"));
  TFR("direct_partition__plain", t.strip().partition("-"));
  TFR("direct_extract__plain", t.extract("([A-Za-z]+)-([0-9]+)", {"name", "number"}));
  TFR("direct_indicate__plain", g.indicate("|"));
#undef TOP
#undef TFR
#undef XOP
}
