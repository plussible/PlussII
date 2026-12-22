// Exercise the CLI and SDK together, without project settings or extra headers.
let grades(const let& scores) {
    let weights = pluss::make_series({0.5, 1.0});
    return scores * weights, weights, scores.mean();
}

int main() {
    auto scores = pluss::make_series({10.0, 20.0});
    let grades, _, average = grades(scores);
    static_assert(std::same_as<decltype(grades), const pluss::Series>);
    let _, _, mean = {grades, scores, average};
    let column = pluss::table::Shelf(grades);
    let df = pluss::table::DataFrame({{"grade", column}});
    let atlas = pluss::table::Atlas({df});
    let catalog = pluss::kindle::Catalog({{"grade", pluss::kindle::Stream(grades)}});
    let data = pluss::pl::flash::Dataset::from_table(df);
    if (!atlas.defined() || !catalog.defined() || data.frame().shape() != df.shape()) return 2;

    auto builder = pluss::pl::studio("Grades");
    builder.pane2("Results").trend(scores, grades);
    let chart = builder;
    if (chart.pane_count() != 1) return 3;
    let pane = chart.panes().front();
    if (pane.trace_count() != 1) return 4;
    static_assert(std::same_as<decltype(pane), const pluss::pl::Pane>);
    static_assert(!letpp::Payload<std::vector<int>>);
    return grades.sum().item<double>() != 25.0 ||
           average.item<double>() != 15.0 || mean.item<double>() != 15.0;
}
