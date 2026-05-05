#pragma once

#include <cstddef>
#include <cstdint>

namespace OnlineStore
{
    void copyText(char* destination, std::size_t destination_size, const char* source);
    bool isEmptyText(const char* value);
    bool textEquals(const char* left, const char* right);
    bool textEqualsIgnoreCase(const char* left, const char* right);
    std::int64_t currentUnixTime();
}
