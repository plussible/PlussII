#pragma once

#include <table/DataFrame.h>

#include <string>
#include <string_view>
#include <variant>

namespace pluss::bi::editor {

using FormulaValue = std::variant<std::monostate, double, std::string, pluss::table::Shelf,
                                  pluss::table::DataFrame>;

const std::string& formula_functions_json();

// A formula returns a scalar, one column, or a table-shaped range. Evaluation delegates to
// vectorized PlussMic operations; syntax and type failures are pluss::Error.
FormulaValue evaluate_formula(std::string_view expression,
                              const pluss::table::DataFrame& frame);
double evaluate_measure(std::string_view expression,
                        const pluss::table::DataFrame& frame);

} // namespace pluss::bi::editor
