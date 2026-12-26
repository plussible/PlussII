CELLS = [
"#md # 07 Plotting\nEvery plot kind that a data scientist reaches for, from DataFrames loaded off disk, shown inline and saved as SVG/PDF.",
'#include <pluss/pluss.h>\n#include "07_plotting/frames/market_frames.h"\nusing pluss::table::DataFrame;',
'auto housing = DataFrame::load_csv("../../data/market/housing.csv");\nauto fig = housing.plot().hist("median_house_value", 40);\nfig.show();',
'auto scatter = housing.plot().scatter("median_income", "median_house_value");\nscatter.show();\nscatter.save_svg("../output/income_vs_value.svg");',
'auto by_zone = housing.group({.dropnull = true, .sort = true}).by({"ocean_proximity"}).agg({{"mean_value", "median_house_value", DataFrame::GroupOp::Mean}});\nby_zone.plot().bar("mean_value").show();',
'auto series = market::returns_and_variance("../../data/market");\nstd::cout << series.ncases() << " days with returns and variance" << std::endl;\nseries.plot().line("rv5").show();',
'series.plot().hist("exret", 80).show();',
'series.plot().scatter("abs_return", "rv5").show();',
'housing.corr()',
'housing.describe(true)',
'auto figure = housing.plot().hist("median_income", 30);\nfigure.save_svg("../output/income_hist.svg");\nfigure.save_pdf("../output/income_hist.pdf");\nstd::cout << "saved" << std::endl;',
'std::cout << std::filesystem::file_size("../output/income_hist.svg") << " bytes svg, " << std::filesystem::file_size("../output/income_hist.pdf") << " bytes pdf" << std::endl;',
]
