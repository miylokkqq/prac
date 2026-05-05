#pragma once

#include "Models.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <utility>
#include <vector>

namespace OnlineStore
{
    template <typename T>
    class BinaryStorage
    {
    public:
        explicit BinaryStorage(std::filesystem::path file_path)
            : file_path_(std::move(file_path))
        {
        }

        const std::filesystem::path& filePath() const
        {
            return file_path_;
        }

        bool append(const T& record)
        {
            ensureDirectory();

            std::ofstream file(file_path_, std::ios::binary | std::ios::app);
            if (!file)
            {
                return false;
            }

            file.write(reinterpret_cast<const char*>(&record), sizeof(T));
            return static_cast<bool>(file);
        }

        bool readAll(std::vector<T>& records) const
        {
            records.clear();

            if (!std::filesystem::exists(file_path_))
            {
                return true;
            }

            std::ifstream file(file_path_, std::ios::binary);
            if (!file)
            {
                return false;
            }

            T record{};
            while (file.read(reinterpret_cast<char*>(&record), sizeof(T)))
            {
                records.push_back(record);
            }

            return file.eof();
        }

        bool findById(std::int32_t id, T& found) const
        {
            std::vector<T> records;
            if (!readAll(records))
            {
                return false;
            }

            for (const auto& record : records)
            {
                if (record.id == id)
                {
                    found = record;
                    return true;
                }
            }

            return false;
        }

        bool updateById(std::int32_t id, const T& updated)
        {
            std::vector<T> records;
            if (!readAll(records))
            {
                return false;
            }

            bool was_found = false;
            for (auto& record : records)
            {
                if (record.id == id)
                {
                    record = updated;
                    record.id = id;
                    was_found = true;
                    break;
                }
            }

            if (!was_found)
            {
                return false;
            }

            return rewrite(records);
        }

        bool removeById(std::int32_t id)
        {
            std::vector<T> records;
            if (!readAll(records))
            {
                return false;
            }

            std::vector<T> kept;
            kept.reserve(records.size());

            bool was_found = false;
            for (const auto& record : records)
            {
                if (record.id == id)
                {
                    was_found = true;
                }
                else
                {
                    kept.push_back(record);
                }
            }

            if (!was_found)
            {
                return false;
            }

            return rewrite(kept);
        }

        std::int32_t nextId() const
        {
            std::vector<T> records;
            if (!readAll(records))
            {
                return 1;
            }

            std::int32_t max_id = 0;
            for (const auto& record : records)
            {
                if (record.id > max_id)
                {
                    max_id = record.id;
                }
            }

            return max_id + 1;
        }

    private:
        std::filesystem::path file_path_;

        void ensureDirectory() const
        {
            const auto parent = file_path_.parent_path();
            if (!parent.empty())
            {
                std::filesystem::create_directories(parent);
            }
        }

        bool rewrite(const std::vector<T>& records)
        {
            ensureDirectory();

            const auto temp_path = file_path_.string() + ".tmp";
            {
                std::ofstream file(temp_path, std::ios::binary | std::ios::trunc);
                if (!file)
                {
                    return false;
                }

                for (const auto& record : records)
                {
                    file.write(reinterpret_cast<const char*>(&record), sizeof(T));
                    if (!file)
                    {
                        return false;
                    }
                }
            }

            std::error_code error;
            if (std::filesystem::exists(file_path_, error))
            {
                std::filesystem::remove(file_path_, error);
                if (error)
                {
                    std::filesystem::remove(temp_path);
                    return false;
                }
            }

            std::filesystem::rename(temp_path, file_path_, error);
            if (error)
            {
                std::filesystem::remove(temp_path);
                return false;
            }

            return true;
        }
    };

    using UserStorage = BinaryStorage<User>;
    using CategoryStorage = BinaryStorage<Category>;
    using ProductStorage = BinaryStorage<Product>;
    using OrderStorage = BinaryStorage<Order>;
    using OrderItemStorage = BinaryStorage<OrderItem>;
}
