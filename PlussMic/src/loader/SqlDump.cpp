#include "loader/SqlDump.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <utility>

#include <pluss/tils/kit/parallel.h>

#include "CodeM/core/Errors.h"

namespace pluss::loader {
namespace {

// Statements are grouped into runs of about this many bytes, the unit one thread converts at a time.
constexpr std::size_t min_bytes_per_chunk = std::size_t{1} << 20;
// A cell is appended to the output straight from the dump unless it holds one of these.
constexpr std::string_view csv_special = ",\"\r\n";

using Text = std::string_view;

bool blank(char c) noexcept { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
bool word_char(char c) noexcept { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$'; }

// A position in the dump. Everything below moves a pointer; nothing is copied until it is part of a result.
struct Cursor {
  const char* at;
  const char* end;

  bool done() const noexcept { return at >= end; }
  char peek() const noexcept { return at < end ? *at : '\0'; }

  void skip_blank() noexcept {
    while (at < end) {
      if (blank(*at)) { ++at; continue; }
      if (*at == '#' || (*at == '-' && end - at >= 2 && at[1] == '-')) { skip_line(); continue; }
      if (*at == '/' && end - at >= 2 && at[1] == '*') {
        const char* close = nullptr;
        for (const char* p = at + 2; p + 1 < end; ++p) if (p[0] == '*' && p[1] == '/') { close = p; break; }
        at = close ? close + 2 : end;
        continue;
      }
      break;
    }
  }
  void skip_line() noexcept {
    const void* found = at < end ? std::memchr(at, '\n', static_cast<std::size_t>(end - at)) : nullptr;
    at = found ? static_cast<const char*>(found) + 1 : end;
  }
  // Just after an opening quote: moves past the closing one. A backslash escapes the next character, a doubled quote is one quote.
  void skip_quoted(char quote) noexcept {
    const bool escapes = quote != '`';
    while (at < end) {
      const char* p = at;
      while (p < end && *p != quote && !(escapes && *p == '\\')) ++p;
      if (p >= end) { at = end; return; }
      if (*p == '\\') { at = p + 2 <= end ? p + 2 : end; continue; }
      at = p + 1;
      if (at < end && *at == quote) { ++at; continue; }
      return;
    }
  }
  bool keyword(Text word) noexcept {
    if (static_cast<std::size_t>(end - at) < word.size()) return false;
    for (std::size_t i = 0; i < word.size(); ++i)
      if (std::toupper(static_cast<unsigned char>(at[i])) != word[i]) return false;
    const char* after = at + word.size();
    if (after < end && word_char(*after)) return false;
    at = after;
    return true;
  }
  // A name written plain or between back quotes; a database prefix (db.table) is dropped.
  std::string name() {
    skip_blank();
    std::string out;
    if (peek() == '`') {
      ++at;
      while (at < end && *at != '`') out.push_back(*at++);
      if (at < end) ++at;
    } else {
      while (at < end && word_char(*at)) out.push_back(*at++);
    }
    if (peek() == '.') { ++at; return name(); }
    return out;
  }
};

struct Insert {
  std::string table;
  Text values;           // from the first '(' of the first row to the end of the statement
  std::size_t rows{0};
};

// Moves past the end of the statement the cursor is in (its ';'), counting the '(' that open a row.
std::size_t skip_statement(Cursor& cur, bool count_rows) noexcept {
  std::size_t rows = 0;
  while (cur.at < cur.end) {
    const char c = *cur.at++;
    if (c == '\'' || c == '"' || c == '`') cur.skip_quoted(c);
    else if (c == ';') break;
    else if (count_rows && c == '(') ++rows;
  }
  return rows;
}

std::vector<std::string> read_columns(Cursor& cur) {
  std::vector<std::string> columns;
  cur.skip_blank();
  if (cur.peek() != '(') throw pluss::Error("A CREATE TABLE statement in the dump has no column list");
  ++cur.at;
  int depth = 1;
  bool item_start = true;
  while (!cur.done() && depth > 0) {
    cur.skip_blank();
    if (item_start) {
      std::string first = cur.name();
      std::string upper = first;
      for (auto& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      static constexpr std::string_view keys[] = {"PRIMARY", "KEY", "UNIQUE", "CONSTRAINT", "FOREIGN", "FULLTEXT", "SPATIAL", "INDEX", "CHECK"};
      const bool is_key = cur.at > cur.end ? true : std::find(std::begin(keys), std::end(keys), upper) != std::end(keys);
      if (!first.empty() && !is_key) columns.push_back(std::move(first));
      item_start = false;
      continue;
    }
    const char c = *cur.at++;
    if (c == '(') ++depth;
    else if (c == ')') --depth;
    else if (c == ',' && depth == 1) item_start = true;
    else if (c == '\'' || c == '"' || c == '`') cur.skip_quoted(c);
  }
  return columns;
}

struct Parsed {
  std::vector<SqlDumpTable> tables;
  std::vector<Insert> inserts;   // every INSERT into a table the dump creates, in dump order
};

// One pass over the dump: the tables it creates and where each one's INSERT statements are.
Parsed scan(Text dump) {
  Parsed parsed;
  const auto find = [&](const std::string& name) -> SqlDumpTable* {
    for (auto& table : parsed.tables) if (table.name == name) return &table;
    return nullptr;
  };
  Cursor cur{dump.data(), dump.data() + dump.size()};
  while (true) {
    cur.skip_blank();
    if (cur.done()) break;
    if (cur.keyword("CREATE")) {
      cur.skip_blank();
      if (cur.keyword("TABLE")) {
        cur.skip_blank();
        if (cur.keyword("IF")) { cur.skip_blank(); cur.keyword("NOT"); cur.skip_blank(); cur.keyword("EXISTS"); }
        SqlDumpTable table;
        table.name = cur.name();
        table.columns = read_columns(cur);
        if (!table.name.empty() && !find(table.name)) parsed.tables.push_back(std::move(table));
      }
      skip_statement(cur, false);
    } else if (cur.keyword("INSERT")) {
      cur.skip_blank();
      cur.keyword("IGNORE");
      cur.skip_blank();
      if (!cur.keyword("INTO")) { skip_statement(cur, false); continue; }
      Insert insert;
      insert.table = cur.name();
      cur.skip_blank();
      if (cur.peek() == '(') {   // an explicit column list before VALUES
        while (!cur.done() && *cur.at != ')') ++cur.at;
        if (!cur.done()) ++cur.at;
        cur.skip_blank();
      }
      auto* table = find(insert.table);
      if (!table || !cur.keyword("VALUES")) { skip_statement(cur, false); continue; }
      const char* begin = cur.at;
      insert.rows = skip_statement(cur, true);
      insert.values = Text(begin, static_cast<std::size_t>(cur.at - begin));
      table->rows += insert.rows;
      parsed.inserts.push_back(std::move(insert));
    } else {
      skip_statement(cur, false);
    }
  }
  if (parsed.tables.empty()) throw pluss::Error("The file holds no table: no CREATE TABLE statement was found");
  return parsed;
}

// A cell as CSV: plain text is copied from the dump as it stands; only a cell with a comma, a quote or a line break is quoted.
void append_cell(std::string& out, Text value, bool quoted_in_dump) {
  if (!quoted_in_dump || value.find_first_of(csv_special) == Text::npos) { out.append(value); return; }
  out.push_back('"');
  for (const char c : value) {
    if (c == '"') out.push_back('"');
    out.push_back(c);
  }
  out.push_back('"');
}

char unescape(char e) noexcept {
  switch (e) {
    case 'n': return '\n';
    case 'r': return '\r';
    case 't': return '\t';
    case '0': return '\0';
    case 'b': return '\b';
    case 'Z': return '\x1a';
    default: return e;   // \\ \' \" \% \_ stand for the character itself
  }
}

// Writes the rows of one INSERT statement to `out`, one CSV line each. `scratch` holds a cell that needs its escapes undone.
void convert(Text values, std::size_t width, std::string_view table, std::string& out, std::string& scratch) {
  Cursor cur{values.data(), values.data() + values.size()};
  while (true) {
    cur.skip_blank();
    if (cur.peek() != '(') return;
    ++cur.at;
    std::size_t count = 0;
    while (true) {
      cur.skip_blank();
      if (count++) out.push_back(',');
      const char c = cur.peek();
      if (c == '\'' || c == '"') {
        const char quote = *cur.at++;
        // Most text has no escape: its slice is appended as it is.
        const char* begin = cur.at;
        const char* p = begin;
        while (p < cur.end && *p != quote && *p != '\\') ++p;
        if (p < cur.end && *p == quote && !(p + 1 < cur.end && p[1] == quote)) {
          append_cell(out, Text(begin, static_cast<std::size_t>(p - begin)), true);
          cur.at = p + 1;
        } else {
          scratch.clear();
          cur.at = begin;
          while (cur.at < cur.end) {
            const char d = *cur.at++;
            if (d == '\\') { if (cur.at < cur.end) scratch.push_back(unescape(*cur.at++)); continue; }
            if (d == quote) {
              if (cur.at < cur.end && *cur.at == quote) { scratch.push_back(*cur.at++); continue; }
              break;
            }
            scratch.push_back(d);
          }
          append_cell(out, scratch, true);
        }
      } else {
        const char* begin = cur.at;
        while (cur.at < cur.end && *cur.at != ',' && *cur.at != ')') ++cur.at;
        Text bare(begin, static_cast<std::size_t>(cur.at - begin));
        while (!bare.empty() && blank(bare.back())) bare.remove_suffix(1);
        if (!(bare == "NULL" || bare == "null")) append_cell(out, bare, false);   // NULL is an empty cell
      }
      cur.skip_blank();
      if (cur.done()) throw pluss::Error("A row of " + std::string(table) + " in the dump is cut short");
      const char next = *cur.at++;
      if (next == ')') break;
      if (next != ',') throw pluss::Error("A row of " + std::string(table) + " in the dump is not written as a list of values");
    }
    if (count != width)
      throw pluss::Error("A row of " + std::string(table) + " has " + std::to_string(count) + " values for " + std::to_string(width) + " columns");
    out.push_back('\n');
    cur.skip_blank();
    if (cur.peek() == ',') ++cur.at;
    else return;
  }
}

}  // namespace

std::vector<SqlDumpTable> sql_dump_tables(std::string_view dump) { return scan(dump).tables; }

std::string sql_dump_csv(std::string_view dump, std::string_view table, const SqlDumpOptions& options) {
  const auto parsed = scan(dump);
  const auto found = std::find_if(parsed.tables.begin(), parsed.tables.end(), [&](const auto& t) { return t.name == table; });
  if (found == parsed.tables.end()) throw pluss::Error("The dump has no table named " + std::string(table));
  const auto width = found->columns.size();
  std::string header;
  for (std::size_t i = 0; i < width; ++i) {
    if (i) header.push_back(',');
    append_cell(header, found->columns[i], true);
  }
  header.push_back('\n');

  std::vector<const Insert*> mine;
  std::size_t bytes = 0;
  for (const auto& insert : parsed.inserts)
    if (insert.table == table) { mine.push_back(&insert); bytes += insert.values.size(); }

  // Statements are grouped into runs of about min_bytes_per_chunk; the runs are converted side by side with parfor, each
  // into its own text, and the texts are joined in dump order.
  std::vector<std::pair<std::size_t, std::size_t>> runs;
  for (std::size_t from = 0, to = 0; from < mine.size(); from = to) {
    std::size_t taken = 0;
    for (to = from; to < mine.size() && taken < min_bytes_per_chunk; ++to) taken += mine[to]->values.size();
    runs.emplace_back(from, to);
  }
  std::vector<std::string> parts(runs.size());
  // A run that fails keeps its own message, so the error the caller sees is the dump's, not the pool's, and the first
  // failing run in dump order is the one reported.
  std::vector<std::string> failures(runs.size());
  const auto work = [&](std::int64_t run) {
    const auto [from, to] = runs[static_cast<std::size_t>(run)];
    std::string scratch;
    auto& part = parts[static_cast<std::size_t>(run)];
    try {
      std::size_t expected = 0;
      for (std::size_t i = from; i < to; ++i) expected += mine[i]->values.size();
      part.reserve(expected + expected / 8);
      for (std::size_t i = from; i < to; ++i) convert(mine[i]->values, width, table, part, scratch);
    } catch (const pluss::Error& e) {
      failures[static_cast<std::size_t>(run)] = e.message();
    } catch (const std::exception& e) {
      failures[static_cast<std::size_t>(run)] = std::string("The dump could not be read: ") + e.what();
    }
  };
  const auto count = static_cast<std::int64_t>(runs.size());
  if (count > 1 && options.threads.value_or(2) > 1) {
    pluss::tils::ParforOptions parallel;
    parallel.ordered = false;   // nothing is printed here
    if (options.threads) parallel.workers = static_cast<std::int64_t>(*options.threads);
    pluss::tils::parfor(count, work, parallel);
  } else {
    for (std::int64_t run = 0; run < count; ++run) work(run);
  }

  for (const auto& failure : failures)
    if (!failure.empty()) throw pluss::Error(failure);

  std::size_t total = header.size();
  for (const auto& part : parts) total += part.size();
  std::string out;
  out.reserve(total);
  out += header;
  for (auto& part : parts) { out += part; std::string().swap(part); }
  return out;
}

}  // namespace pluss::loader
