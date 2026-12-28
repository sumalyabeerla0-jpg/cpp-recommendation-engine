
#pragma once

#include "database.hpp"
#include <vector>
#include <unordered_map>

struct Recommendation {
    int productId{};
    std::string productName;
    double score{};
};

class Recommender {
public:
    explicit Recommender(
        const std::vector<Interaction>& interactions
    );

    std::vector<Recommendation> recommend(
        int targetUserId,
        const std::vector<Product>& products,
        std::size_t limit = 5
    ) const;

    std::vector<Recommendation> popularRecommendations(
        const std::vector<Product>& products,
        std::size_t limit = 5
    ) const;

private:
    std::unordered_map<int,
        std::unordered_map<int, double>> userItems_;

    std::unordered_map<int, double> popularity_;

    static double cosineSimilarity(
        const std::unordered_map<int, double>& a,
        const std::unordered_map<int, double>& b
    );

    static std::vector<Recommendation> topK(
        const std::unordered_map<int, double>& scores,
        const std::vector<Product>& products,
        std::size_t limit
    );
};
