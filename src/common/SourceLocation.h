#pragma once

#include <cstddef>
#include <memory>
#include <string>

namespace bminor {

struct SourceLocation {
    std::shared_ptr<const std::string> file;
    int line = 0;
    int column = 0;
    std::size_t offset = 0;

    const std::string& fileName() const {
        static const std::string unknownFile;
        return file ? *file : unknownFile;
    }

    bool isValid() const {
        return line > 0 && column > 0;
    }

    std::string lineColumn() const {
        return std::to_string(line) + ":" + std::to_string(column);
    }
};

inline bool comesBefore(const SourceLocation& left, const SourceLocation& right) {
    if (left.line != right.line) {
        return left.line < right.line;
    }
    return left.column < right.column;
}

}
