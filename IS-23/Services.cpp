#include "Services.h"

#include "Utils.h"

#include <cstdio>
#include <cstring>

namespace OnlineStore
{
    namespace
    {
        bool containsAtSign(const char* value)
        {
            if (value == nullptr)
            {
                return false;
            }

            return std::strchr(value, '@') != nullptr;
        }

        std::uint64_t fnv1a(const char* value, std::uint64_t hash)
        {
            if (value == nullptr)
            {
                return hash;
            }

            while (*value != '\0')
            {
                hash ^= static_cast<unsigned char>(*value);
                hash *= 1099511628211ull;
                ++value;
            }

            return hash;
        }

        void makePasswordHash(const char* email, const char* password, char* destination, std::size_t destination_size)
        {
            const std::uint64_t offset = 1469598103934665603ull;
            std::uint64_t hash = fnv1a(email, offset);
            hash = fnv1a(":", hash);
            hash = fnv1a(password, hash);

            char buffer[32]{};
            std::snprintf(buffer, sizeof(buffer), "%016llx", static_cast<unsigned long long>(hash));
            copyText(destination, destination_size, buffer);
        }

        void appendOrIncrease(std::vector<OrderRequestItem>& items, OrderRequestItem new_item)
        {
            for (auto& item : items)
            {
                if (item.product_id == new_item.product_id)
                {
                    item.quantity += new_item.quantity;
                    return;
                }
            }

            items.push_back(new_item);
        }
    }

    ServiceResult makeResult(bool success, const char* message)
    {
        ServiceResult result{};
        result.success = success;
        copyText(result.message, sizeof(result.message), message);
        return result;
    }

    UserService::UserService(UserStorage& users)
        : users_(users)
    {
    }

    ServiceResult UserService::registerClient(const char* username, const char* email, const char* password, User& created_user)
    {
        return createUser(username, email, password, UserRole::Client, created_user);
    }

    ServiceResult UserService::createAdmin(const char* username, const char* email, const char* password, User& created_user)
    {
        return createUser(username, email, password, UserRole::Admin, created_user);
    }

    ServiceResult UserService::authenticate(const char* email, const char* password, User& authenticated_user) const
    {
        if (isEmptyText(email) || isEmptyText(password))
        {
            return makeResult(false, "Email and password are required.");
        }

        User user{};
        if (!findByEmail(email, user))
        {
            return makeResult(false, "User was not found.");
        }

        if (user.is_blocked)
        {
            return makeResult(false, "User is blocked.");
        }

        char password_hash[PasswordHashLength]{};
        makePasswordHash(user.email, password, password_hash, sizeof(password_hash));
        if (!textEquals(user.password_hash, password_hash))
        {
            return makeResult(false, "Invalid password.");
        }

        authenticated_user = user;
        return makeResult(true, "Authentication completed.");
    }

    ServiceResult UserService::updateUser(const User& user, const char* new_password, bool change_password)
    {
        if (user.id <= 0)
        {
            return makeResult(false, "User id is invalid.");
        }

        if (isEmptyText(user.username) || isEmptyText(user.email))
        {
            return makeResult(false, "Username and email are required.");
        }

        if (!containsAtSign(user.email))
        {
            return makeResult(false, "Email format is invalid.");
        }

        if (user.role != UserRole::Client && user.role != UserRole::Admin)
        {
            return makeResult(false, "User role is invalid.");
        }

        if (user.created_at < 0)
        {
            return makeResult(false, "Created time is invalid.");
        }

        User existing{};
        if (!users_.findById(user.id, existing))
        {
            return makeResult(false, "User was not found.");
        }

        User duplicate{};
        if (findByUsername(user.username, duplicate) && duplicate.id != user.id)
        {
            return makeResult(false, "Username already exists.");
        }

        if (findByEmail(user.email, duplicate) && duplicate.id != user.id)
        {
            return makeResult(false, "Email already exists.");
        }

        std::vector<User> users;
        if (!users_.readAll(users))
        {
            return makeResult(false, "Cannot read users.");
        }

        int admin_count_after_update = 0;
        for (const auto& current : users)
        {
            const UserRole role_after_update = current.id == user.id ? user.role : current.role;
            if (role_after_update == UserRole::Admin)
            {
                ++admin_count_after_update;
            }
        }

        if (admin_count_after_update == 0)
        {
            return makeResult(false, "At least one admin must remain.");
        }

        User updated = user;
        if (change_password)
        {
            if (isEmptyText(new_password))
            {
                return makeResult(false, "New password is required.");
            }

            makePasswordHash(updated.email, new_password, updated.password_hash, sizeof(updated.password_hash));
        }
        else
        {
            copyText(updated.password_hash, sizeof(updated.password_hash), existing.password_hash);
        }

        if (!users_.updateById(updated.id, updated))
        {
            return makeResult(false, "User update failed.");
        }

        return makeResult(true, "User updated.");
    }

    ServiceResult UserService::removeUser(std::int32_t user_id)
    {
        User user{};
        if (!users_.findById(user_id, user))
        {
            return makeResult(false, "User was not found.");
        }

        if (user.role == UserRole::Admin)
        {
            std::vector<User> users;
            if (!users_.readAll(users))
            {
                return makeResult(false, "Cannot read users.");
            }

            int other_admins = 0;
            for (const auto& current : users)
            {
                if (current.id != user_id && current.role == UserRole::Admin)
                {
                    ++other_admins;
                }
            }

            if (other_admins == 0)
            {
                return makeResult(false, "Cannot delete the last admin.");
            }
        }

        if (!users_.removeById(user_id))
        {
            return makeResult(false, "User remove failed.");
        }

        return makeResult(true, "User removed.");
    }

    ServiceResult UserService::setBlocked(std::int32_t user_id, bool is_blocked)
    {
        User user{};
        if (!users_.findById(user_id, user))
        {
            return makeResult(false, "User was not found.");
        }

        user.is_blocked = is_blocked;
        if (!users_.updateById(user.id, user))
        {
            return makeResult(false, "User update failed.");
        }

        return makeResult(true, "User status updated.");
    }

    bool UserService::getById(std::int32_t user_id, User& user) const
    {
        return users_.findById(user_id, user);
    }

    bool UserService::listUsers(std::vector<User>& users) const
    {
        return users_.readAll(users);
    }

    ServiceResult UserService::createUser(const char* username, const char* email, const char* password, UserRole role, User& created_user)
    {
        if (isEmptyText(username) || isEmptyText(email) || isEmptyText(password))
        {
            return makeResult(false, "Username, email and password are required.");
        }

        if (!containsAtSign(email))
        {
            return makeResult(false, "Email format is invalid.");
        }

        User existing{};
        if (findByUsername(username, existing))
        {
            return makeResult(false, "Username already exists.");
        }

        if (findByEmail(email, existing))
        {
            return makeResult(false, "Email already exists.");
        }

        User user{};
        user.id = users_.nextId();
        copyText(user.username, sizeof(user.username), username);
        copyText(user.email, sizeof(user.email), email);
        makePasswordHash(email, password, user.password_hash, sizeof(user.password_hash));
        user.role = role;
        user.created_at = currentUnixTime();
        user.is_blocked = false;

        if (!users_.append(user))
        {
            return makeResult(false, "User save failed.");
        }

        created_user = user;
        return makeResult(true, "User created.");
    }

    bool UserService::findByEmail(const char* email, User& user) const
    {
        std::vector<User> users;
        if (!users_.readAll(users))
        {
            return false;
        }

        for (const auto& current : users)
        {
            if (textEqualsIgnoreCase(current.email, email))
            {
                user = current;
                return true;
            }
        }

        return false;
    }

    bool UserService::findByUsername(const char* username, User& user) const
    {
        std::vector<User> users;
        if (!users_.readAll(users))
        {
            return false;
        }

        for (const auto& current : users)
        {
            if (textEqualsIgnoreCase(current.username, username))
            {
                user = current;
                return true;
            }
        }

        return false;
    }

    ProductService::ProductService(CategoryStorage& categories, ProductStorage& products)
        : categories_(categories), products_(products)
    {
    }

    ServiceResult ProductService::createCategory(const char* name, Category& created_category)
    {
        if (isEmptyText(name))
        {
            return makeResult(false, "Category name is required.");
        }

        Category existing{};
        if (findCategoryByName(name, existing))
        {
            return makeResult(false, "Category already exists.");
        }

        Category category{};
        category.id = categories_.nextId();
        copyText(category.name, sizeof(category.name), name);

        if (!categories_.append(category))
        {
            return makeResult(false, "Category save failed.");
        }

        created_category = category;
        return makeResult(true, "Category created.");
    }

    bool ProductService::getCategory(std::int32_t category_id, Category& category) const
    {
        return categories_.findById(category_id, category);
    }

    bool ProductService::listCategories(std::vector<Category>& categories) const
    {
        return categories_.readAll(categories);
    }

    ServiceResult ProductService::addProduct(
        const char* name,
        std::int32_t category_id,
        const char* size,
        const char* color,
        double price,
        std::int32_t stock_quantity,
        const char* description,
        const char* image_url,
        Product& created_product)
    {
        if (isEmptyText(name) || isEmptyText(size) || isEmptyText(color))
        {
            return makeResult(false, "Product name, size and color are required.");
        }

        if (price <= 0.0)
        {
            return makeResult(false, "Product price must be positive.");
        }

        if (stock_quantity < 0)
        {
            return makeResult(false, "Stock quantity cannot be negative.");
        }

        Category category{};
        if (!categories_.findById(category_id, category))
        {
            return makeResult(false, "Category was not found.");
        }

        Product product{};
        product.id = products_.nextId();
        copyText(product.name, sizeof(product.name), name);
        product.category_id = category_id;
        copyText(product.size, sizeof(product.size), size);
        copyText(product.color, sizeof(product.color), color);
        product.price = price;
        product.stock_quantity = stock_quantity;
        copyText(product.description, sizeof(product.description), description);
        copyText(product.image_url, sizeof(product.image_url), image_url);

        if (!products_.append(product))
        {
            return makeResult(false, "Product save failed.");
        }

        created_product = product;
        return makeResult(true, "Product created.");
    }

    ServiceResult ProductService::updateProduct(const Product& product)
    {
        if (product.id <= 0)
        {
            return makeResult(false, "Product id is invalid.");
        }

        if (isEmptyText(product.name) || isEmptyText(product.size) || isEmptyText(product.color))
        {
            return makeResult(false, "Product name, size and color are required.");
        }

        if (product.price <= 0.0)
        {
            return makeResult(false, "Product price must be positive.");
        }

        if (product.stock_quantity < 0)
        {
            return makeResult(false, "Stock quantity cannot be negative.");
        }

        Category category{};
        if (!categories_.findById(product.category_id, category))
        {
            return makeResult(false, "Category was not found.");
        }

        Product existing{};
        if (!products_.findById(product.id, existing))
        {
            return makeResult(false, "Product was not found.");
        }

        if (!products_.updateById(product.id, product))
        {
            return makeResult(false, "Product update failed.");
        }

        return makeResult(true, "Product updated.");
    }

    ServiceResult ProductService::removeProduct(std::int32_t product_id)
    {
        Product existing{};
        if (!products_.findById(product_id, existing))
        {
            return makeResult(false, "Product was not found.");
        }

        if (!products_.removeById(product_id))
        {
            return makeResult(false, "Product remove failed.");
        }

        return makeResult(true, "Product removed.");
    }

    ServiceResult ProductService::changeStock(std::int32_t product_id, std::int32_t new_stock_quantity)
    {
        if (new_stock_quantity < 0)
        {
            return makeResult(false, "Stock quantity cannot be negative.");
        }

        Product product{};
        if (!products_.findById(product_id, product))
        {
            return makeResult(false, "Product was not found.");
        }

        product.stock_quantity = new_stock_quantity;
        if (!products_.updateById(product.id, product))
        {
            return makeResult(false, "Stock update failed.");
        }

        return makeResult(true, "Stock updated.");
    }

    bool ProductService::getProduct(std::int32_t product_id, Product& product) const
    {
        return products_.findById(product_id, product);
    }

    bool ProductService::listProducts(std::vector<Product>& products) const
    {
        return products_.readAll(products);
    }

    bool ProductService::findCategoryByName(const char* name, Category& category) const
    {
        std::vector<Category> categories;
        if (!categories_.readAll(categories))
        {
            return false;
        }

        for (const auto& current : categories)
        {
            if (textEqualsIgnoreCase(current.name, name))
            {
                category = current;
                return true;
            }
        }

        return false;
    }

    OrderService::OrderService(
        UserStorage& users,
        ProductStorage& products,
        OrderStorage& orders,
        OrderItemStorage& order_items)
        : users_(users), products_(products), orders_(orders), order_items_(order_items)
    {
    }

    ServiceResult OrderService::createOrder(
        std::int32_t user_id,
        const OrderRequestItem* request_items,
        std::size_t item_count,
        Order& created_order)
    {
        if (request_items == nullptr || item_count == 0)
        {
            return makeResult(false, "Order must contain at least one item.");
        }

        User user{};
        if (!users_.findById(user_id, user))
        {
            return makeResult(false, "User was not found.");
        }

        if (user.role != UserRole::Client)
        {
            return makeResult(false, "Only clients can create orders.");
        }

        if (user.is_blocked)
        {
            return makeResult(false, "User is blocked.");
        }

        std::vector<OrderRequestItem> normalized_items;
        normalized_items.reserve(item_count);
        for (std::size_t index = 0; index < item_count; ++index)
        {
            if (request_items[index].product_id <= 0 || request_items[index].quantity <= 0)
            {
                return makeResult(false, "Product id and quantity must be positive.");
            }

            appendOrIncrease(normalized_items, request_items[index]);
        }

        std::vector<Product> products;
        products.reserve(normalized_items.size());

        double total_price = 0.0;
        for (const auto& requested : normalized_items)
        {
            Product product{};
            if (!products_.findById(requested.product_id, product))
            {
                return makeResult(false, "Requested product was not found.");
            }

            if (product.stock_quantity < requested.quantity)
            {
                return makeResult(false, "Not enough product stock.");
            }

            total_price += product.price * requested.quantity;
            product.stock_quantity -= requested.quantity;
            products.push_back(product);
        }

        Order order{};
        order.id = orders_.nextId();
        order.user_id = user_id;
        order.created_at = currentUnixTime();
        order.total_price = total_price;
        order.status = OrderStatus::Created;

        if (!orders_.append(order))
        {
            return makeResult(false, "Order save failed.");
        }

        std::int32_t next_item_id = order_items_.nextId();
        for (std::size_t index = 0; index < normalized_items.size(); ++index)
        {
            const auto& requested = normalized_items[index];
            const auto& product = products[index];

            OrderItem item{};
            item.id = next_item_id++;
            item.order_id = order.id;
            item.product_id = requested.product_id;
            item.quantity = requested.quantity;
            item.price = product.price;

            if (!order_items_.append(item))
            {
                return makeResult(false, "Order item save failed.");
            }
        }

        for (const auto& product : products)
        {
            if (!products_.updateById(product.id, product))
            {
                return makeResult(false, "Product stock update failed.");
            }
        }

        created_order = order;
        return makeResult(true, "Order created.");
    }

    ServiceResult OrderService::updateStatus(std::int32_t order_id, OrderStatus status)
    {
        Order order{};
        if (!orders_.findById(order_id, order))
        {
            return makeResult(false, "Order was not found.");
        }

        order.status = status;
        if (!orders_.updateById(order.id, order))
        {
            return makeResult(false, "Order status update failed.");
        }

        return makeResult(true, "Order status updated.");
    }

    bool OrderService::listOrders(std::vector<Order>& orders) const
    {
        return orders_.readAll(orders);
    }

    bool OrderService::listOrdersByUser(std::int32_t user_id, std::vector<Order>& orders) const
    {
        orders.clear();

        std::vector<Order> all_orders;
        if (!orders_.readAll(all_orders))
        {
            return false;
        }

        for (const auto& order : all_orders)
        {
            if (order.user_id == user_id)
            {
                orders.push_back(order);
            }
        }

        return true;
    }

    bool OrderService::listOrderItems(std::vector<OrderItem>& items) const
    {
        return order_items_.readAll(items);
    }

    bool OrderService::listItemsByOrder(std::int32_t order_id, std::vector<OrderItem>& items) const
    {
        items.clear();

        std::vector<OrderItem> all_items;
        if (!order_items_.readAll(all_items))
        {
            return false;
        }

        for (const auto& item : all_items)
        {
            if (item.order_id == order_id)
            {
                items.push_back(item);
            }
        }

        return true;
    }
}
