#pragma once

#include "Models.h"
#include "Storage.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace OnlineStore
{
    constexpr int ResultMessageLength = 160;

    struct ServiceResult
    {
        bool success;
        char message[ResultMessageLength];
    };

    class UserService
    {
    public:
        explicit UserService(UserStorage& users);

        ServiceResult registerClient(const char* username, const char* email, const char* password, User& created_user);
        ServiceResult createAdmin(const char* username, const char* email, const char* password, User& created_user);
        ServiceResult authenticate(const char* email, const char* password, User& authenticated_user) const;
        ServiceResult updateUser(const User& user, const char* new_password, bool change_password);
        ServiceResult removeUser(std::int32_t user_id);
        ServiceResult setBlocked(std::int32_t user_id, bool is_blocked);

        bool getById(std::int32_t user_id, User& user) const;
        bool listUsers(std::vector<User>& users) const;

    private:
        UserStorage& users_;

        ServiceResult createUser(const char* username, const char* email, const char* password, UserRole role, User& created_user);
        bool findByEmail(const char* email, User& user) const;
        bool findByUsername(const char* username, User& user) const;
    };

    class ProductService
    {
    public:
        ProductService(CategoryStorage& categories, ProductStorage& products);

        ServiceResult createCategory(const char* name, Category& created_category);
        bool getCategory(std::int32_t category_id, Category& category) const;
        bool listCategories(std::vector<Category>& categories) const;

        ServiceResult addProduct(
            const char* name,
            std::int32_t category_id,
            const char* size,
            const char* color,
            double price,
            std::int32_t stock_quantity,
            const char* description,
            const char* image_url,
            Product& created_product);

        ServiceResult updateProduct(const Product& product);
        ServiceResult removeProduct(std::int32_t product_id);
        ServiceResult changeStock(std::int32_t product_id, std::int32_t new_stock_quantity);

        bool getProduct(std::int32_t product_id, Product& product) const;
        bool listProducts(std::vector<Product>& products) const;

    private:
        CategoryStorage& categories_;
        ProductStorage& products_;

        bool findCategoryByName(const char* name, Category& category) const;
    };

    class OrderService
    {
    public:
        OrderService(
            UserStorage& users,
            ProductStorage& products,
            OrderStorage& orders,
            OrderItemStorage& order_items);

        ServiceResult createOrder(
            std::int32_t user_id,
            const OrderRequestItem* request_items,
            std::size_t item_count,
            Order& created_order);

        ServiceResult updateStatus(std::int32_t order_id, OrderStatus status);
        bool listOrders(std::vector<Order>& orders) const;
        bool listOrdersByUser(std::int32_t user_id, std::vector<Order>& orders) const;
        bool listOrderItems(std::vector<OrderItem>& items) const;
        bool listItemsByOrder(std::int32_t order_id, std::vector<OrderItem>& items) const;

    private:
        UserStorage& users_;
        ProductStorage& products_;
        OrderStorage& orders_;
        OrderItemStorage& order_items_;
    };

    ServiceResult makeResult(bool success, const char* message);
}
