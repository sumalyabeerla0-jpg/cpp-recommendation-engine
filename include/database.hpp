#pragma once
#include <string>
#include <vector>
#include <mysqlx/xdevapi.h>

struct Interaction {
    int userId{};
    int productId{};
    double weight{};
};

struct Product {
    int id{};
    std::string name;
};

class Database {
public:
    Database();
    std::vector<Interaction> loadInteractions();
    std::vector<Product> loadProducts();
private:
    mysqlx::Session session_;
};
