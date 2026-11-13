#pragma once

#include <cstddef>
#include <string_view>

namespace bminor::utf8 {

inline bool isContinuationByte(unsigned char byte) {
    return (byte & 0xC0u) == 0x80u;
}

inline std::size_t sequenceLength(unsigned char leadByte) {
    if (leadByte < 0x80u) {
        return 1;
    }
    if ((leadByte & 0xE0u) == 0xC0u) {
        return 2;
    }
    if ((leadByte & 0xF0u) == 0xE0u) {
        return 3;
    }
    if ((leadByte & 0xF8u) == 0xF0u) {
        return 4;
    }
    return 1;
}

inline constexpr std::string_view byteOrderMark = "\xEF\xBB\xBF";

inline bool startsWithByteOrderMark(std::string_view text) {
    return text.substr(0, byteOrderMark.size()) == byteOrderMark;
}

}
