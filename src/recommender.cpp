
#include "recommender.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

Recommender::Recommender(
    const std::vector<Interaction>& interactions
) {
    for (const auto& interaction : interactions) {
        userItems_[interaction.userId]
                  [interaction.productId] += interaction.weight;

        popularity_[interaction.productId] += interaction.weight;
    }
}

double Recommender::cosineSimilarity(
    const std::unordered_map<int, double>& a,
    const std::unordered_map<int, double>& b
) {
    double dot = 0.0;
    double normA = 0.0;
    double normB = 0.0;

    for (const auto& [productId, weight] : a) {
        normA += weight * weight;

        const auto it = b.find(productId);

        if (it != b.end()) {
            dot += weight * it->second;
        }
    }

    for (const auto& item : b) {
        normB += item.second * item.second;
    }

    if (normA == 0.0 || normB == 0.0) {
        return 0.0;
    }

    return dot / (std::sqrt(normA) * std::sqrt(normB));
}

std::vector<Recommendation> Recommender::topK(
    const std::unordered_map<int, double>& scores,
    const std::vector<Product>& products,
    std::size_t limit
) {
    if (limit == 0) {
        return {};
    }

    auto better = [](const Recommendation& a,
                     const Recommendation& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }

        return a.productId < b.productId;
    };

    std::priority_queue<
        Recommendation,
        std::vector<Recommendation>,
        decltype(better)
    > heap(better);

    for (const auto& product : products) {
        const auto it = scores.find(product.id);

        if (it == scores.end()) {
            continue;
        }

        Recommendation candidate{
            product.id,
            product.name,
            it->second
        };

        if (heap.size() < limit) {
            heap.push(candidate);
        }
        else if (better(candidate, heap.top())) {
            heap.pop();
            heap.push(candidate);
        }
    }

    std::vector<Recommendation> output;

    while (!heap.empty()) {
        output.push_back(heap.top());
        heap.pop();
    }

    std::reverse(output.begin(), output.end());

    return output;
}

std::vector<Recommendation>
Recommender::popularRecommendations(
    const std::vector<Product>& products,
    std::size_t limit
) const {
    return topK(popularity_, products, limit);
}

std::vector<Recommendation> Recommender::recommend(
    int targetUserId,
    const std::vector<Product>& products,
    std::size_t limit
) const {
    if (limit == 0) {
        return {};
    }

    const auto targetIt = userItems_.find(targetUserId);

    // Cold-start handling for unknown users.
    if (targetIt == userItems_.end()) {
        return popularRecommendations(products, limit);
    }

    const auto& targetItems = targetIt->second;

    std::unordered_map<int, double> scores;

    for (const auto& [otherUserId, otherItems] : userItems_) {

        if (otherUserId == targetUserId) {
            continue;
        }

        double similarity =
            cosineSimilarity(targetItems, otherItems);

        if (similarity <= 0.0) {
            continue;
        }

        for (const auto& [productId, weight] : otherItems) {

            if (!targetItems.count(productId)) {
                scores[productId] += similarity * weight;
            }
        }
    }

    auto output = topK(scores, products, limit);

    // Fill missing recommendations using popularity.
    if (output.size() < limit) {

        std::unordered_map<int, double> fallbackScores;

        for (const auto& [productId, score] : popularity_) {

            if (targetItems.count(productId)) {
                continue;
            }

            bool alreadyRecommended = false;

            for (const auto& item : output) {
                if (item.productId == productId) {
                    alreadyRecommended = true;
                    break;
                }
            }

            if (!alreadyRecommended) {
                fallbackScores[productId] = score;
            }
        }

        auto fallback = topK(
            fallbackScores,
            products,
            limit - output.size()
        );

        output.insert(
            output.end(),
            fallback.begin(),
            fallback.end()
        );
    }

    return output;
}
