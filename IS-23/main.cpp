#include "Models.h"
#include "Services.h"
#include "Storage.h"
#include "Utils.h"

#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace OnlineStore;

namespace
{
    std::string readLine(const char* prompt)
    {
        std::cout << prompt;
        std::string value;
        std::getline(std::cin, value);
        return value;
    }

    std::int32_t readInt(const char* prompt)
    {
        while (true)
        {
            const auto line = readLine(prompt);
            std::stringstream stream(line);
            std::int32_t value = 0;
            if (stream >> value)
            {
                return value;
            }

            std::cout << "Invalid number. Try again.\n";
        }
    }

    double readDouble(const char* prompt)
    {
        while (true)
        {
            const auto line = readLine(prompt);
            std::stringstream stream(line);
            double value = 0.0;
            if (stream >> value)
            {
                return value;
            }

            std::cout << "Invalid number. Try again.\n";
        }
    }

    std::int64_t readInt64(const char* prompt)
    {
        while (true)
        {
            const auto line = readLine(prompt);
            std::stringstream stream(line);
            std::int64_t value = 0;
            if (stream >> value)
            {
                return value;
            }

            std::cout << "Invalid number. Try again.\n";
        }
    }

    void waitForEnter()
    {
        std::cout << "\nPress Enter to continue...";
        std::string ignored;
        std::getline(std::cin, ignored);
    }

    const char* roleName(UserRole role)
    {
        switch (role)
        {
        case UserRole::Admin:
            return "admin";
        case UserRole::Client:
            return "client";
        default:
            return "unknown";
        }
    }

    const char* statusName(OrderStatus status)
    {
        switch (status)
        {
        case OrderStatus::Created:
            return "created";
        case OrderStatus::Processing:
            return "processing";
        case OrderStatus::Completed:
            return "completed";
        case OrderStatus::Cancelled:
            return "cancelled";
        default:
            return "unknown";
        }
    }

    std::string formatTime(std::int64_t unix_time)
    {
        std::time_t raw_time = static_cast<std::time_t>(unix_time);
        std::tm time_info{};

#if defined(_WIN32)
        localtime_s(&time_info, &raw_time);
#else
        localtime_r(&raw_time, &time_info);
#endif

        std::ostringstream output;
        output << std::put_time(&time_info, "%Y-%m-%d %H:%M");
        return output.str();
    }

    void printResult(const ServiceResult& result)
    {
        std::cout << (result.success ? "OK: " : "Error: ") << result.message << "\n";
    }

    void printCategories(ProductService& product_service)
    {
        std::vector<Category> categories;
        if (!product_service.listCategories(categories))
        {
            std::cout << "Cannot read categories.\n";
            return;
        }

        if (categories.empty())
        {
            std::cout << "No categories.\n";
            return;
        }

        std::cout << "\nCategories:\n";
        for (const auto& category : categories)
        {
            std::cout << "  #" << category.id << " " << category.name << "\n";
        }
    }

    void printCatalog(ProductService& product_service)
    {
        std::vector<Product> products;
        if (!product_service.listProducts(products))
        {
            std::cout << "Cannot read products.\n";
            return;
        }

        if (products.empty())
        {
            std::cout << "Catalog is empty.\n";
            return;
        }

        std::cout << "\nCatalog:\n";
        std::cout << std::left
            << std::setw(5) << "ID"
            << std::setw(22) << "Name"
            << std::setw(14) << "Category"
            << std::setw(9) << "Size"
            << std::setw(12) << "Color"
            << std::setw(10) << "Price"
            << std::setw(8) << "Stock"
            << "\n";

        for (const auto& product : products)
        {
            Category category{};
            const char* category_name = "unknown";
            if (product_service.getCategory(product.category_id, category))
            {
                category_name = category.name;
            }

            std::cout << std::left
                << std::setw(5) << product.id
                << std::setw(22) << product.name
                << std::setw(14) << category_name
                << std::setw(9) << product.size
                << std::setw(12) << product.color
                << std::setw(10) << std::fixed << std::setprecision(2) << product.price
                << std::setw(8) << product.stock_quantity
                << "\n";
        }
    }

    void printUsersDatabase(UserService& user_service)
    {
        std::vector<User> users;
        if (!user_service.listUsers(users))
        {
            std::cout << "Cannot read users.\n";
            return;
        }

        if (users.empty())
        {
            std::cout << "Users table is empty.\n";
            return;
        }

        std::cout << "\nUsers table:\n";
        for (const auto& user : users)
        {
            std::cout << "User #" << user.id << "\n"
                << "  username: " << user.username << "\n"
                << "  email: " << user.email << "\n"
                << "  password_hash: " << user.password_hash << "\n"
                << "  role: " << roleName(user.role) << "\n"
                << "  created_at: " << user.created_at << " (" << formatTime(user.created_at) << ")\n"
                << "  is_blocked: " << (user.is_blocked ? "true" : "false") << "\n";
        }
    }

    void printProductsDatabase(ProductService& product_service)
    {
        std::vector<Product> products;
        if (!product_service.listProducts(products))
        {
            std::cout << "Cannot read products.\n";
            return;
        }

        if (products.empty())
        {
            std::cout << "Products table is empty.\n";
            return;
        }

        std::cout << "\nProducts table:\n";
        for (const auto& product : products)
        {
            Category category{};
            const char* category_name = "unknown";
            if (product_service.getCategory(product.category_id, category))
            {
                category_name = category.name;
            }

            std::cout << "Product #" << product.id << "\n"
                << "  name: " << product.name << "\n"
                << "  category_id: " << product.category_id << " (" << category_name << ")\n"
                << "  size: " << product.size << "\n"
                << "  color: " << product.color << "\n"
                << "  price: " << std::fixed << std::setprecision(2) << product.price << "\n"
                << "  stock_quantity: " << product.stock_quantity << "\n"
                << "  description: " << product.description << "\n"
                << "  image_url: " << product.image_url << "\n";
        }
    }

    void printOrdersDatabase(UserService& user_service, ProductService& product_service, OrderService& order_service)
    {
        std::vector<Order> orders;
        if (!order_service.listOrders(orders))
        {
            std::cout << "Cannot read orders.\n";
            return;
        }

        if (orders.empty())
        {
            std::cout << "Orders table is empty.\n";
            return;
        }

        std::cout << "\nOrders table:\n";
        for (const auto& order : orders)
        {
            User user{};
            const char* username = "deleted or unknown user";
            if (user_service.getById(order.user_id, user))
            {
                username = user.username;
            }

            std::cout << "Order #" << order.id << "\n"
                << "  user_id: " << order.user_id << " (" << username << ")\n"
                << "  created_at: " << order.created_at << " (" << formatTime(order.created_at) << ")\n"
                << "  total_price: " << std::fixed << std::setprecision(2) << order.total_price << "\n"
                << "  status: " << statusName(order.status) << "\n";

            std::vector<OrderItem> items;
            if (order_service.listItemsByOrder(order.id, items))
            {
                for (const auto& item : items)
                {
                    Product product{};
                    const char* product_name = "deleted or unknown product";
                    if (product_service.getProduct(item.product_id, product))
                    {
                        product_name = product.name;
                    }

                    std::cout << "  item #" << item.id
                        << ": product_id=" << item.product_id << " (" << product_name << ")"
                        << ", quantity=" << item.quantity
                        << ", price=" << std::fixed << std::setprecision(2) << item.price
                        << "\n";
                }
            }
        }
    }

    void printOrderItemsDatabase(ProductService& product_service, OrderService& order_service)
    {
        std::vector<OrderItem> items;
        if (!order_service.listOrderItems(items))
        {
            std::cout << "Cannot read order items.\n";
            return;
        }

        if (items.empty())
        {
            std::cout << "OrderItems table is empty.\n";
            return;
        }

        std::cout << "\nOrderItems table:\n";
        for (const auto& item : items)
        {
            Product product{};
            const char* product_name = "deleted or unknown product";
            if (product_service.getProduct(item.product_id, product))
            {
                product_name = product.name;
            }

            std::cout << "OrderItem #" << item.id << "\n"
                << "  order_id: " << item.order_id << "\n"
                << "  product_id: " << item.product_id << " (" << product_name << ")\n"
                << "  quantity: " << item.quantity << "\n"
                << "  price: " << std::fixed << std::setprecision(2) << item.price << "\n";
        }
    }

    void databaseMenu(UserService& user_service, ProductService& product_service, OrderService& order_service)
    {
        while (true)
        {
            std::cout << "\nDatabase view\n"
                << "1. Users table\n"
                << "2. Categories table\n"
                << "3. Products table\n"
                << "4. Orders table\n"
                << "5. OrderItems table\n"
                << "0. Back\n";

            const auto choice = readInt("Choice: ");
            if (choice == 0)
            {
                return;
            }
            if (choice == 1)
            {
                printUsersDatabase(user_service);
                waitForEnter();
            }
            else if (choice == 2)
            {
                printCategories(product_service);
                waitForEnter();
            }
            else if (choice == 3)
            {
                printProductsDatabase(product_service);
                waitForEnter();
            }
            else if (choice == 4)
            {
                printOrdersDatabase(user_service, product_service, order_service);
                waitForEnter();
            }
            else if (choice == 5)
            {
                printOrderItemsDatabase(product_service, order_service);
                waitForEnter();
            }
            else
            {
                std::cout << "Unknown menu item.\n";
            }
        }
    }

    void printOrderDetails(OrderService& order_service, ProductService& product_service, const Order& order)
    {
        std::cout << "\nOrder #" << order.id
            << " | user #" << order.user_id
            << " | " << statusName(order.status)
            << " | " << formatTime(order.created_at)
            << " | total " << std::fixed << std::setprecision(2) << order.total_price << "\n";

        std::vector<OrderItem> items;
        if (!order_service.listItemsByOrder(order.id, items))
        {
            std::cout << "  Cannot read order items.\n";
            return;
        }

        for (const auto& item : items)
        {
            Product product{};
            const char* product_name = "unknown";
            if (product_service.getProduct(item.product_id, product))
            {
                product_name = product.name;
            }

            std::cout << "  - " << product_name
                << " x" << item.quantity
                << " at " << std::fixed << std::setprecision(2) << item.price << "\n";
        }
    }

    void seedInitialData(UserService& user_service, ProductService& product_service)
    {
        std::vector<User> users;
        if (user_service.listUsers(users) && users.empty())
        {
            User admin{};
            user_service.createAdmin("admin", "admin@store.local", "admin123", admin);
        }

        std::vector<Category> categories;
        if (product_service.listCategories(categories) && categories.empty())
        {
            Category tshirts{};
            Category jeans{};
            Category jackets{};
            product_service.createCategory("T-shirts", tshirts);
            product_service.createCategory("Jeans", jeans);
            product_service.createCategory("Jackets", jackets);

            Product product{};
            product_service.addProduct("Basic white tee", tshirts.id, "M", "white", 499.00, 20, "Cotton basic t-shirt", "", product);
            product_service.addProduct("Slim blue jeans", jeans.id, "32", "blue", 1499.00, 10, "Classic denim jeans", "", product);
            product_service.addProduct("Light jacket", jackets.id, "L", "black", 2299.00, 7, "Spring jacket", "", product);
        }
    }

    void registerClient(UserService& user_service)
    {
        const auto username = readLine("Username: ");
        const auto email = readLine("Email: ");
        const auto password = readLine("Password: ");

        User user{};
        printResult(user_service.registerClient(username.c_str(), email.c_str(), password.c_str(), user));
    }

    void createUserByAdmin(UserService& user_service, UserRole role)
    {
        const auto username = readLine("Username: ");
        const auto email = readLine("Email: ");
        const auto password = readLine("Password: ");

        User user{};
        if (role == UserRole::Admin)
        {
            printResult(user_service.createAdmin(username.c_str(), email.c_str(), password.c_str(), user));
        }
        else
        {
            printResult(user_service.registerClient(username.c_str(), email.c_str(), password.c_str(), user));
        }
    }

    bool login(UserService& user_service, User& current_user)
    {
        const auto email = readLine("Email: ");
        const auto password = readLine("Password: ");

        const auto result = user_service.authenticate(email.c_str(), password.c_str(), current_user);
        printResult(result);
        return result.success;
    }

    void createOrderForClient(const User& current_user, ProductService& product_service, OrderService& order_service)
    {
        printCatalog(product_service);
        std::cout << "\nAdd products to order. Enter product id 0 to finish.\n";

        std::vector<OrderRequestItem> items;
        while (true)
        {
            const auto product_id = readInt("Product id: ");
            if (product_id == 0)
            {
                break;
            }

            const auto quantity = readInt("Quantity: ");
            items.push_back(OrderRequestItem{ product_id, quantity });
        }

        Order order{};
        const auto result = order_service.createOrder(current_user.id, items.data(), items.size(), order);
        printResult(result);
        if (result.success)
        {
            printOrderDetails(order_service, product_service, order);
        }
    }

    void showClientOrders(const User& current_user, ProductService& product_service, OrderService& order_service)
    {
        std::vector<Order> orders;
        if (!order_service.listOrdersByUser(current_user.id, orders))
        {
            std::cout << "Cannot read orders.\n";
            return;
        }

        if (orders.empty())
        {
            std::cout << "No orders yet.\n";
            return;
        }

        for (const auto& order : orders)
        {
            printOrderDetails(order_service, product_service, order);
        }
    }

    void clientMenu(const User& current_user, ProductService& product_service, OrderService& order_service)
    {
        while (true)
        {
            std::cout << "\nClient: " << current_user.username << "\n"
                << "1. View catalog\n"
                << "2. Create order\n"
                << "3. Order history\n"
                << "0. Logout\n";

            const auto choice = readInt("Choice: ");
            if (choice == 0)
            {
                return;
            }
            if (choice == 1)
            {
                printCatalog(product_service);
                waitForEnter();
            }
            else if (choice == 2)
            {
                createOrderForClient(current_user, product_service, order_service);
                waitForEnter();
            }
            else if (choice == 3)
            {
                showClientOrders(current_user, product_service, order_service);
                waitForEnter();
            }
            else
            {
                std::cout << "Unknown menu item.\n";
            }
        }
    }

    void addCategory(ProductService& product_service)
    {
        const auto name = readLine("Category name: ");
        Category category{};
        printResult(product_service.createCategory(name.c_str(), category));
    }

    void addProduct(ProductService& product_service)
    {
        printCategories(product_service);

        const auto name = readLine("Name: ");
        const auto category_id = readInt("Category id: ");
        const auto size = readLine("Size: ");
        const auto color = readLine("Color: ");
        const auto price = readDouble("Price: ");
        const auto stock = readInt("Stock quantity: ");
        const auto description = readLine("Description: ");
        const auto image_url = readLine("Image URL: ");

        Product product{};
        printResult(product_service.addProduct(
            name.c_str(),
            category_id,
            size.c_str(),
            color.c_str(),
            price,
            stock,
            description.c_str(),
            image_url.c_str(),
            product));
    }

    void editProduct(ProductService& product_service)
    {
        printCatalog(product_service);
        const auto product_id = readInt("Product id to edit: ");

        Product product{};
        if (!product_service.getProduct(product_id, product))
        {
            std::cout << "Product was not found.\n";
            return;
        }

        std::cout << "Leave text empty to keep current value. Enter -1 for numeric fields to keep current value.\n";

        const auto name = readLine("Name: ");
        if (!name.empty())
        {
            copyText(product.name, sizeof(product.name), name.c_str());
        }

        printCategories(product_service);
        const auto category_id = readInt("Category id: ");
        if (category_id != -1)
        {
            product.category_id = category_id;
        }

        const auto size = readLine("Size: ");
        if (!size.empty())
        {
            copyText(product.size, sizeof(product.size), size.c_str());
        }

        const auto color = readLine("Color: ");
        if (!color.empty())
        {
            copyText(product.color, sizeof(product.color), color.c_str());
        }

        const auto price = readDouble("Price: ");
        if (price != -1.0)
        {
            product.price = price;
        }

        const auto stock = readInt("Stock quantity: ");
        if (stock != -1)
        {
            product.stock_quantity = stock;
        }

        const auto description = readLine("Description: ");
        if (!description.empty())
        {
            copyText(product.description, sizeof(product.description), description.c_str());
        }

        const auto image_url = readLine("Image URL: ");
        if (!image_url.empty())
        {
            copyText(product.image_url, sizeof(product.image_url), image_url.c_str());
        }

        printResult(product_service.updateProduct(product));
    }

    void removeProduct(ProductService& product_service)
    {
        printCatalog(product_service);
        const auto product_id = readInt("Product id to remove: ");
        printResult(product_service.removeProduct(product_id));
    }

    void showAllOrders(UserService& user_service, ProductService& product_service, OrderService& order_service)
    {
        std::vector<Order> orders;
        if (!order_service.listOrders(orders))
        {
            std::cout << "Cannot read orders.\n";
            return;
        }

        if (orders.empty())
        {
            std::cout << "No orders yet.\n";
            return;
        }

        for (const auto& order : orders)
        {
            User user{};
            if (user_service.getById(order.user_id, user))
            {
                std::cout << "\nCustomer: " << user.username << " <" << user.email << ">";
            }

            printOrderDetails(order_service, product_service, order);
        }
    }

    void changeOrderStatus(OrderService& order_service)
    {
        const auto order_id = readInt("Order id: ");

        std::cout << "1. Created\n"
            << "2. Processing\n"
            << "3. Completed\n"
            << "4. Cancelled\n";
        const auto status_value = readInt("Status: ");

        if (status_value < 1 || status_value > 4)
        {
            std::cout << "Invalid status.\n";
            return;
        }

        printResult(order_service.updateStatus(order_id, static_cast<OrderStatus>(status_value)));
    }

    void blockOrUnblockUser(UserService& user_service)
    {
        printUsersDatabase(user_service);

        const auto user_id = readInt("User id: ");
        const auto blocked = readInt("Blocked? 1=yes, 0=no: ");
        printResult(user_service.setBlocked(user_id, blocked == 1));
    }

    void editUser(UserService& user_service)
    {
        printUsersDatabase(user_service);
        const auto user_id = readInt("User id to edit: ");

        User user{};
        if (!user_service.getById(user_id, user))
        {
            std::cout << "User was not found.\n";
            return;
        }

        std::cout << "Leave text empty to keep current value. Enter -1 for numeric fields to keep current value.\n";

        const auto username = readLine("Username: ");
        if (!username.empty())
        {
            copyText(user.username, sizeof(user.username), username.c_str());
        }

        const auto email = readLine("Email: ");
        if (!email.empty())
        {
            copyText(user.email, sizeof(user.email), email.c_str());
        }

        const auto password = readLine("New password: ");
        const bool change_password = !password.empty();

        std::cout << "1. Client\n"
            << "2. Admin\n";
        const auto role_value = readInt("Role: ");
        if (role_value != -1)
        {
            if (role_value < 1 || role_value > 2)
            {
                std::cout << "Invalid role.\n";
                return;
            }

            user.role = static_cast<UserRole>(role_value);
        }

        const auto created_at = readInt64("Created at unix time: ");
        if (created_at != -1)
        {
            user.created_at = created_at;
        }

        const auto blocked = readInt("Blocked? 1=yes, 0=no: ");
        if (blocked != -1)
        {
            if (blocked != 0 && blocked != 1)
            {
                std::cout << "Invalid blocked value.\n";
                return;
            }

            user.is_blocked = blocked == 1;
        }

        printResult(user_service.updateUser(user, password.c_str(), change_password));
    }

    void deleteUser(UserService& user_service)
    {
        printUsersDatabase(user_service);
        const auto user_id = readInt("User id to delete: ");
        printResult(user_service.removeUser(user_id));
    }

    void userManagementMenu(UserService& user_service)
    {
        while (true)
        {
            std::cout << "\nUser management\n"
                << "1. View users\n"
                << "2. Add client\n"
                << "3. Add admin\n"
                << "4. Edit user\n"
                << "5. Delete user\n"
                << "6. Block/unblock user\n"
                << "0. Back\n";

            const auto choice = readInt("Choice: ");
            if (choice == 0)
            {
                return;
            }
            if (choice == 1)
            {
                printUsersDatabase(user_service);
                waitForEnter();
            }
            else if (choice == 2)
            {
                createUserByAdmin(user_service, UserRole::Client);
                waitForEnter();
            }
            else if (choice == 3)
            {
                createUserByAdmin(user_service, UserRole::Admin);
                waitForEnter();
            }
            else if (choice == 4)
            {
                editUser(user_service);
                waitForEnter();
            }
            else if (choice == 5)
            {
                deleteUser(user_service);
                waitForEnter();
            }
            else if (choice == 6)
            {
                blockOrUnblockUser(user_service);
                waitForEnter();
            }
            else
            {
                std::cout << "Unknown menu item.\n";
            }
        }
    }

    void adminMenu(UserService& user_service, ProductService& product_service, OrderService& order_service, const User& current_user)
    {
        while (true)
        {
            std::cout << "\nAdmin: " << current_user.username << "\n"
                << "1. Database view\n"
                << "2. User management\n"
                << "3. Add category\n"
                << "4. Add product\n"
                << "5. Edit product\n"
                << "6. Remove product\n"
                << "7. Change order status\n"
                << "0. Logout\n";

            const auto choice = readInt("Choice: ");
            if (choice == 0)
            {
                return;
            }
            if (choice == 1)
            {
                databaseMenu(user_service, product_service, order_service);
            }
            else if (choice == 2)
            {
                userManagementMenu(user_service);
            }
            else if (choice == 3)
            {
                addCategory(product_service);
                waitForEnter();
            }
            else if (choice == 4)
            {
                addProduct(product_service);
                waitForEnter();
            }
            else if (choice == 5)
            {
                editProduct(product_service);
                waitForEnter();
            }
            else if (choice == 6)
            {
                removeProduct(product_service);
                waitForEnter();
            }
            else if (choice == 7)
            {
                changeOrderStatus(order_service);
                waitForEnter();
            }
            else
            {
                std::cout << "Unknown menu item.\n";
            }
        }
    }

    void mainMenu(UserService& user_service, ProductService& product_service, OrderService& order_service)
    {
        while (true)
        {
            std::cout << "\nOnline clothing store\n"
                << "1. View catalog as guest\n"
                << "2. Register\n"
                << "3. Login\n"
                << "0. Exit\n";

            const auto choice = readInt("Choice: ");
            if (choice == 0)
            {
                return;
            }
            if (choice == 1)
            {
                printCatalog(product_service);
                waitForEnter();
            }
            else if (choice == 2)
            {
                registerClient(user_service);
                waitForEnter();
            }
            else if (choice == 3)
            {
                User current_user{};
                if (login(user_service, current_user))
                {
                    if (current_user.role == UserRole::Admin)
                    {
                        adminMenu(user_service, product_service, order_service, current_user);
                    }
                    else
                    {
                        clientMenu(current_user, product_service, order_service);
                    }
                }
                waitForEnter();
            }
            else
            {
                std::cout << "Unknown menu item.\n";
            }
        }
    }
}

int main()
{
    const std::filesystem::path data_dir = "data";

    UserStorage user_storage(data_dir / "users.bin");
    CategoryStorage category_storage(data_dir / "categories.bin");
    ProductStorage product_storage(data_dir / "products.bin");
    OrderStorage order_storage(data_dir / "orders.bin");
    OrderItemStorage order_item_storage(data_dir / "order_items.bin");

    UserService user_service(user_storage);
    ProductService product_service(category_storage, product_storage);
    OrderService order_service(user_storage, product_storage, order_storage, order_item_storage);

    seedInitialData(user_service, product_service);

    std::cout << "Default admin: admin@store.local / admin123\n";
    mainMenu(user_service, product_service, order_service);
    return 0;
}
