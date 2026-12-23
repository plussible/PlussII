// Family "sort": ordering a column or a table (arrange, sort().by(), then, desc, nulls_first, order, head, tail) on numbers with ties and
// missing cells, on two keys, and on text. Included inside main() of bench.cpp. Every sort is stable on both sides, so rows that tie keep
// their order and the whole result is compared row by row.
if (want("sort")) {
  using ArrangeSpec = pluss::table::DataFrame::ArrangeSpec;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  // names: 200,000 text values with many ties; `t` is the table of the text and its row number
  std::vector<std::string> name_values;
  std::vector<double> row_numbers(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "item-%d", static_cast<int>((i * 7919) % 5000));
    name_values.emplace_back(buffer);
    row_numbers[static_cast<std::size_t>(i)] = static_cast<double>(i);
  }
  std::vector<std::string_view> name_views(name_values.begin(), name_values.end());
  const Shelf names(pluss::make_note(std::span<const std::string_view>(name_views.data(), name_views.size())));
  const DataFrame tf({{"t", names}, {"row", Shelf(pluss::make_series(row_numbers))}});
  const DataFrame ab2 = df.features({"a", "b"});
  // the position of each row in the sorted order, as numbers
  const auto positions = [](const Shelf& order) { return Columns{{"value", to_vec(order)}}; };
#define QOP(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define QFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)

  // ---- Shelf
  QOP("arrange__plain", b.arrange());                        QOP("arrange__descending", b.arrange(false));
  QOP("arrange__ties", k.arrange());                         QOP("arrange__ties_descending", k.arrange(false));
  QOP("arrange__nulls_last", a.arrange(true, true));         QOP("arrange__nulls_first", a.arrange(true, false));
  QOP("arrange__descending_nulls_last", a.arrange(false, true));
  QOP("arrange__descending_nulls_first", a.arrange(false, false));
  run_with("series", "arrange__text", [&] { return names.arrange(); }, tvec);
  run_with("series", "arrange__text_descending", [&] { return names.arrange(false); }, tvec);

  // ---- the order of a table's rows, as positions
  run_with("series", "order__plain", [&] { return df.sort().by("b").order(); }, positions);
  run_with("series", "order__ties", [&] { return df.sort().by("k").order(); }, positions);
  run_with("series", "order__nulls_first", [&] { return df.sort().by("a").nulls_first().order(); }, positions);
  run_with("series", "order__two_keys", [&] { return df.sort().by({"k", "b"}).order(); }, positions);

  // ---- DataFrame
  QFR("sort__plain", df.sort().by("b").yield());
  QFR("sort__descending", df.sort().by("b").desc().yield());
  QFR("sort__ties", df.sort().by("k").yield());
  QFR("sort__ties_descending", df.sort().by("k").desc().yield());
  QFR("sort__nulls_last", df.sort().by("a").nulls_last().yield());
  QFR("sort__ascending", df.sort().by("b").asc().yield());
  QFR("sort__nulls_first", df.sort().by("a").nulls_first().yield());
  QFR("sort__descending_nulls_first", df.sort().by("a").desc().nulls_first().yield());
  QFR("sort__two_keys", df.sort().by({"k", "b"}).yield());
  QFR("sort__two_keys_descending", df.sort().by("k").desc().then("b").desc().yield());
  QFR("sort__then", df.sort().by("k").then("b").yield());
  QFR("sort__then_descending", df.sort().by("k").then("b").desc().yield());
  QFR("sort__head", df.sort().by("b").head(1000));
  QFR("sort__tail", df.sort().by("b").tail(1000));
  QFR("sort__two_keys_head", df.sort().by({"k", "b"}).head(1000));
  QFR("arrange__frame", df.arrange({"b"}));
  QFR("arrange__frame_two", df.arrange({"k", "b"}));
  QFR("arrange__frame_specs", df.arrange({ArrangeSpec{"k", true, true}, ArrangeSpec{"b", false, true}}));
  QFR("arrange__frame_nulls_first", ab2.arrange({"a"}, true, false));
  run_with("frame", "sort__text", [&] { return tf.sort().by("t").yield(); }, text_cols);
  run_with("frame", "sort__text_descending", [&] { return tf.sort().by("t").desc().yield(); }, text_cols);
#undef QOP
#undef QFR
}
