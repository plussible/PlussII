// Family "io": reading and writing delimited text and JSON files, against the pandas readers and writers. Included inside main() of bench.cpp.
// The input files (200,000 rows: an id, a city, an amount with an empty cell in one row of 17, a quantity) are written by pandas before the run, so every reader
// reads a file made by the other library. Each writer saves the table it read from the CSV file; the Python side reads the saved file with pandas and compares it
// with the values that were saved.
if (want("io")) {
  const std::string in_csv = folder + "/io_in.csv", in_txt = folder + "/io_in.txt", in_json = folder + "/io_in.json";
  const std::string out_csv = folder + "/pluss_io_save.csv", out_txt = folder + "/pluss_io_save.txt", out_json = folder + "/pluss_io_save.json";
  const std::string out_as = folder + "/pluss_io_save_as.csv";
  auto io_cols = [](const DataFrame& d) -> Columns {
    Columns out;
    for (const auto& name : d.features()) {
      const auto column = d.features(name);
      out.emplace_back(name, column.kind() == pluss::table::ShelfKind::Note ? text_vec(column) : to_vec(column));
    }
    return out;
  };
  const DataFrame saved = DataFrame::load_csv(in_csv);
  run_with("frame", "load_csv__plain", [&] { return DataFrame::load_csv(in_csv); }, io_cols);
  run_with("frame", "load__csv", [&] { return DataFrame::load("csv", in_csv); }, io_cols);
  run_with("frame", "load_txt__tab", [&] { return DataFrame::load_txt(in_txt, pluss::loader::Config{{"sep", std::string("\t")}}); }, io_cols);
  run_with("frame", "load_json__records", [&] { return DataFrame::load_json(in_json); }, io_cols);
  run_with("frame", "save_csv__plain", [&] { saved.save_csv(out_csv); return saved; }, io_cols);
  run_with("frame", "save_as__csv", [&] { saved.save_as("csv", out_as); return saved; }, io_cols);
  run_with("frame", "save_txt__tab", [&] { saved.save_txt(out_txt); return saved; }, io_cols);
  run_with("frame", "save_json__records", [&] { saved.save_json(out_json); return saved; }, io_cols);
}
