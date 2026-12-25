#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pluss::loader {

// One table a SQL dump defines: its name, its columns in order, and how many rows the dump inserts into it.
struct SqlDumpTable {
  std::string name;
  std::vector<std::string> columns;
  std::size_t rows{0};
};

struct SqlDumpOptions {
  // Threads that convert the table's INSERT statements; empty uses the machine's cores. 1 converts on the calling thread.
  std::optional<std::size_t> threads{};
};

// The tables a SQL dump (the text of CREATE TABLE and INSERT INTO statements, as database export tools write it)
// defines, in the order the dump creates them. A table that is created and never filled has 0 rows.
// Raises pluss::Error when the text holds no table.
std::vector<SqlDumpTable> sql_dump_tables(std::string_view dump);

// The rows one table of the dump holds, as CSV text with the column names as its header line. A NULL becomes an empty
// cell, so it reads as a missing value; text keeps its characters, with the dump's escapes undone.
// Raises pluss::Error when the dump has no such table, or a row has a different number of values from the columns.
std::string sql_dump_csv(std::string_view dump, std::string_view table, const SqlDumpOptions& options = {});

}  // namespace pluss::loader
