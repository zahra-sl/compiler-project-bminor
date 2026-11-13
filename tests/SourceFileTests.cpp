#include "TestFramework.h"

#include "common/SourceFile.h"

#include <filesystem>
#include <fstream>
#include <string>

using bminor::SourceFile;

TEST_CASE(source_file_counts_lines_for_unix_and_windows_newlines) {
    SourceFile unix("a.bminor", "x: integer;\ny: integer;\n");
    CHECK_EQ(unix.lineCount(), 3);
    CHECK_EQ(std::string(unix.lineText(1)), std::string("x: integer;"));
    CHECK_EQ(std::string(unix.lineText(2)), std::string("y: integer;"));
    CHECK_EQ(std::string(unix.lineText(3)), std::string(""));

    SourceFile windows("b.bminor", "a\r\nbb\r\n");
    CHECK_EQ(windows.lineCount(), 3);
    CHECK_EQ(std::string(windows.lineText(1)), std::string("a"));
    CHECK_EQ(std::string(windows.lineText(2)), std::string("bb"));
}

TEST_CASE(source_file_line_text_out_of_range_is_empty) {
    SourceFile source("c.bminor", "only line");
    CHECK_EQ(source.lineCount(), 1);
    CHECK(source.lineText(0).empty());
    CHECK(source.lineText(2).empty());
}

TEST_CASE(location_at_offset_gives_one_based_line_and_column) {
    SourceFile source("d.bminor", "x: integer = 5@;\ny: integer = 10;");
    const bminor::SourceLocation at = source.locationAt(14);
    CHECK_EQ(at.line, 1);
    CHECK_EQ(at.column, 15);
    CHECK_EQ(at.offset, static_cast<std::size_t>(14));
    CHECK_EQ(at.fileName(), std::string("d.bminor"));

    const bminor::SourceLocation second = source.locationAt(17);
    CHECK_EQ(second.line, 2);
    CHECK_EQ(second.column, 1);
}

TEST_CASE(location_columns_count_characters_not_bytes) {
    SourceFile source("e.bminor", "s = \"\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85\"; x");
    const bminor::SourceLocation at = source.locationAt(source.text().size() - 1);
    CHECK_EQ(at.column, 13);
}

TEST_CASE(location_ignores_utf8_byte_order_mark) {
    SourceFile source("f.bminor", "\xEF\xBB\xBFx: integer;");
    const bminor::SourceLocation at = source.locationAt(3);
    CHECK_EQ(at.line, 1);
    CHECK_EQ(at.column, 1);
    CHECK_EQ(std::string(source.lineText(1)), std::string("x: integer;"));
}

TEST_CASE(source_file_load_reads_exact_bytes) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "bminor_source_file_test.bminor";
    const std::string content = "a: integer = 1;\r\n// comment\n";
    {
        std::ofstream output(path, std::ios::binary);
        output << content;
    }
    std::string error;
    const auto loaded = SourceFile::load(path.u8string(), error);
    REQUIRE(loaded.has_value());
    CHECK_EQ(loaded->text(), content);
    CHECK(error.empty());
    std::filesystem::remove(path);
}

TEST_CASE(source_file_load_reports_missing_file) {
    std::string error;
    const auto loaded = SourceFile::load("this_file_does_not_exist.bminor", error);
    CHECK(!loaded.has_value());
    CHECK(error.find("cannot open file") != std::string::npos);
}

TEST_CASE(source_file_load_rejects_directory) {
    std::string error;
    const auto loaded = SourceFile::load(std::filesystem::temp_directory_path().u8string(), error);
    CHECK(!loaded.has_value());
    CHECK(error.find("directory") != std::string::npos);
}
