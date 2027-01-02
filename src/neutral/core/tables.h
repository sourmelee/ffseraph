#pragma once
// The packed tables of a game module (format module/1, file tables.ffmd).
//
// A module brings its numbers and names as tables; a provider asks for a
// table and a column by name once and then reads plain values. The file is
// little-endian, every part begins at a multiple of 4 and is filled up with
// zeros, and the reader refuses a file in which a byte belongs to no part or
// to two. Written by FFSentinel tools/module_check.py --pack.
//
//   0   "FFMD", version 1 (u16), zero (u16), size of the file, number of
//       tables, where the texts begin, their size (they end the file)
//   24  16 bytes a table, in the order of their names: name, number of
//       columns, number of rows, where its columns are listed
//   ..  20 bytes a column: name, kind, kind of a list's elements, table a
//       ref leads to (FFFFh none), where its values are, where a list's
//       elements are (else 0), number of values or of all elements
//   ..  the values; then the texts, UTF-8, each ended by a zero
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::neutral {
enum class ColumnKind:std::uint8_t {u8,i8,u16,i16,u32,i32,text,ref,list};
inline constexpr std::int64_t noRow=-1; // a ref that names no row

struct Column {
    std::string name;
    ColumnKind kind=ColumnKind::u8;
    ColumnKind element=ColumnKind::u8; // of a list
    int target=-1;                     // the table a ref (or a list of refs) leads to
    // Numbers and refs: one value a row. A list: all elements, with `starts`.
    std::vector<std::int64_t> numbers;
    std::vector<std::string> texts;    // a text column: one a row
    std::vector<std::uint32_t> starts; // a list column: rows + 1 places in `numbers`

    std::int64_t number(std::size_t row) const {return numbers.at(row);}
    const std::string& text(std::size_t row) const {return texts.at(row);}
    std::size_t listSize(std::size_t row) const {return starts.at(row+1)-starts.at(row);}
    std::int64_t listValue(std::size_t row,std::size_t index) const;
};

struct Table {
    std::string name;
    std::size_t rows=0;
    std::vector<Column> columns;
    const Column* find(std::string_view column) const;
    // Throws with a sentence that names table and column.
    const Column& column(std::string_view column,ColumnKind kind) const;
};

class Tables {
public:
    // Throws std::runtime_error with a sentence for the player.
    static Tables read(const std::vector<std::uint8_t>& bytes);
    Tables()=default;
    explicit Tables(std::vector<Table>); // made in the program itself: put in the order of their names, and nothing is checked
    const std::vector<Table>& all() const {return tables_;}
    const Table* find(std::string_view table) const;
    const Table& table(std::string_view table) const; // throws by name
private:
    std::vector<Table> tables_;
};
const char* columnKindName(ColumnKind);
}
