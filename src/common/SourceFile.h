#pragma once

#include "common/SourceLocation.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bminor {

class SourceFile {
public:
    SourceFile(std::string name, std::string text);

    static std::optional<SourceFile> load(const std::string& utf8Path, std::string& errorMessage);

    const std::string& name() const { return *name_; }
    const std::shared_ptr<const std::string>& sharedName() const { return name_; }
    const std::string& text() const { return text_; }

    int lineCount() const;
    std::string_view lineText(int line) const;
    SourceLocation locationAt(std::size_t offset) const;

private:
    std::shared_ptr<const std::string> name_;
    std::string text_;
    std::vector<std::size_t> lineStarts_;
};

}
