#include "common/SourceFile.h"

#include "common/Utf8.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace bminor {

SourceFile::SourceFile(std::string name, std::string text)
    : name_(std::make_shared<const std::string>(std::move(name))), text_(std::move(text)) {
    lineStarts_.push_back(0);
    for (std::size_t index = 0; index < text_.size(); ++index) {
        if (text_[index] == '\n') {
            lineStarts_.push_back(index + 1);
        }
    }
}

std::optional<SourceFile> SourceFile::load(const std::string& utf8Path, std::string& errorMessage) {
    const std::filesystem::path path = std::filesystem::u8path(utf8Path);
    std::error_code status;
    if (std::filesystem::is_directory(path, status)) {
        errorMessage = "'" + utf8Path + "' is a directory, not a source file";
        return std::nullopt;
    }
    std::ifstream input(path, std::ios::in | std::ios::binary);
    if (!input) {
        errorMessage = "cannot open file '" + utf8Path + "'";
        return std::nullopt;
    }
    std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (input.bad()) {
        errorMessage = "cannot read file '" + utf8Path + "'";
        return std::nullopt;
    }
    return SourceFile(utf8Path, std::move(content));
}

int SourceFile::lineCount() const {
    return static_cast<int>(lineStarts_.size());
}

std::string_view SourceFile::lineText(int line) const {
    if (line < 1 || line > lineCount()) {
        return {};
    }
    std::size_t begin = lineStarts_[static_cast<std::size_t>(line - 1)];
    std::size_t end = line < lineCount() ? lineStarts_[static_cast<std::size_t>(line)] : text_.size();
    std::string_view view(text_.data() + begin, end - begin);
    if (line == 1 && utf8::startsWithByteOrderMark(view)) {
        view.remove_prefix(utf8::byteOrderMark.size());
    }
    while (!view.empty() && (view.back() == '\n' || view.back() == '\r')) {
        view.remove_suffix(1);
    }
    return view;
}

SourceLocation SourceFile::locationAt(std::size_t offset) const {
    offset = std::min(offset, text_.size());
    auto next = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), offset);
    std::size_t lineIndex = static_cast<std::size_t>(std::distance(lineStarts_.begin(), next)) - 1;
    std::size_t begin = lineStarts_[lineIndex];
    if (lineIndex == 0 && utf8::startsWithByteOrderMark(text_) && offset >= utf8::byteOrderMark.size()) {
        begin = utf8::byteOrderMark.size();
    }
    int column = 1;
    for (std::size_t index = begin; index < offset; ++index) {
        if (!utf8::isContinuationByte(static_cast<unsigned char>(text_[index]))) {
            ++column;
        }
    }
    SourceLocation location;
    location.file = name_;
    location.line = static_cast<int>(lineIndex) + 1;
    location.column = column;
    location.offset = offset;
    return location;
}

}
