#include "database.hpp"
#include <cstdlib>
#include <stdexcept>

namespace {
std::string envOr(const char* key, const char* fallback) {
    const char* value = std::getenv(key);
    return value && *value ? value : fallback;
}
}

Database::Database()
    : session_(
        envOr("MYSQL_HOST", "127.0.0.1"),
        static_cast<unsigned int>(std::stoul(envOr("MYSQL_PORT", "33060"))),
        envOr("MYSQL_USER", "root"),
        envOr("MYSQL_PASSWORD", "")
      ) {
    // The schema must already exist. See sql/schema.sql.
    session_.sql("SELECT 1").execute();
}

std::vector<Interaction> Database::loadInteractions() {
    std::vector<Interaction> rows;
    auto result = session_.sql(
        "SELECT user_id, product_id, weight FROM recommendation_db.interactions"
    ).execute();

    for (auto row : result) {
        rows.push_back({
            row[0].get<int>(),
            row[1].get<int>(),
            row[2].get<double>()
        });
    }
    return rows;
}

std::vector<Product> Database::loadProducts() {
    std::vector<Product> products;
    auto result = session_.sql(
        "SELECT product_id, product_name FROM recommendation_db.products"
    ).execute();

    for (auto row : result) {
        products.push_back({
            row[0].get<int>(),
            row[1].get<std::string>()
        });
    }
    return products;
}
