#pragma once

#include <cstdint>

namespace OnlineStore
{
    constexpr int UserNameLength = 64;
    constexpr int EmailLength = 96;
    constexpr int PasswordHashLength = 128;
    constexpr int ProductNameLength = 96;
    constexpr int CategoryNameLength = 64;
    constexpr int SizeLength = 24;
    constexpr int ColorLength = 40;
    constexpr int DescriptionLength = 256;
    constexpr int ImageUrlLength = 160;

    enum class UserRole : std::int32_t
    {
        Client = 1,
        Admin = 2
    };

    enum class OrderStatus : std::int32_t
    {
        Created = 1,
        Processing = 2,
        Completed = 3,
        Cancelled = 4
    };

    struct User
    {
        std::int32_t id;
        char username[UserNameLength];
        char email[EmailLength];
        char password_hash[PasswordHashLength];
        UserRole role;
        std::int64_t created_at;
        bool is_blocked;
    };

    struct Category
    {
        std::int32_t id;
        char name[CategoryNameLength];
    };

    struct Product
    {
        std::int32_t id;
        char name[ProductNameLength];
        std::int32_t category_id;
        char size[SizeLength];
        char color[ColorLength];
        double price;
        std::int32_t stock_quantity;
        char description[DescriptionLength];
        char image_url[ImageUrlLength];
    };

    struct Order
    {
        std::int32_t id;
        std::int32_t user_id;
        std::int64_t created_at;
        double total_price;
        OrderStatus status;
    };

    struct OrderItem
    {
        std::int32_t id;
        std::int32_t order_id;
        std::int32_t product_id;
        std::int32_t quantity;
        double price;
    };

    struct OrderRequestItem
    {
        std::int32_t product_id;
        std::int32_t quantity;
    };
}
