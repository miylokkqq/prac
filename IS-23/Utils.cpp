#include "Utils.h"

#include <chrono>
#include <cctype>
#include <cstring>

namespace OnlineStore
{
    void copyText(char* destination, std::size_t destination_size, const char* source)
    {
        if (destination == nullptr || destination_size == 0)
        {
            return;
        }

        destination[0] = '\0';

        if (source == nullptr)
        {
            return;
        }

        std::size_t index = 0;
        while (index + 1 < destination_size && source[index] != '\0')
        {
            destination[index] = source[index];
            ++index;
        }

        destination[index] = '\0';
    }

    bool isEmptyText(const char* value)
    {
        return value == nullptr || value[0] == '\0';
    }

    bool textEquals(const char* left, const char* right)
    {
        if (left == nullptr || right == nullptr)
        {
            return false;
        }

        return std::strcmp(left, right) == 0;
    }

    bool textEqualsIgnoreCase(const char* left, const char* right)
    {
        if (left == nullptr || right == nullptr)
        {
            return false;
        }

        std::size_t index = 0;
        while (left[index] != '\0' && right[index] != '\0')
        {
            const auto left_char = static_cast<unsigned char>(left[index]);
            const auto right_char = static_cast<unsigned char>(right[index]);

            if (std::tolower(left_char) != std::tolower(right_char))
            {
                return false;
            }

            ++index;
        }

        return left[index] == right[index];
    }

    std::int64_t currentUnixTime()
    {
        const auto now = std::chrono::system_clock::now();
        return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    }
}
