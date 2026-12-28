
#include "database.hpp"
#include "recommender.hpp"

#include <iostream>
#include <chrono>
#include <iomanip>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <limits>

using namespace std;

// Display recommendation results.
void displayRecommendations(
    const vector<Recommendation>& results
) {
    if (results.empty()) {
        cout << "No recommendations available.\n";
        return;
    }

    int rank = 1;

    for (const auto& item : results) {
        cout << rank++ << ". "
             << item.productName
             << " (ID: " << item.productId
             << ", Score: " << item.score
             << ")\n";
    }
}

// Evaluate using leave-one-out testing.
void evaluate(
    const vector<Interaction>& interactions,
    const vector<Product>& products,
    size_t k
) {
    unordered_map<int, unordered_map<int, double>> userItems;

    for (const auto& item : interactions) {
        userItems[item.userId][item.productId]
            += item.weight;
    }

    double precisionSum = 0.0;
    double recallSum = 0.0;
    int hits = 0;
    int testedUsers = 0;

    for (const auto& [userId, items] : userItems) {

        if (items.size() < 2) {
            continue;
        }

        // Select one relevant product to hide.
        int hiddenProduct = -1;
        double highestWeight = 0.0;

        for (const auto& [productId, weight] : items) {
            if (weight > highestWeight ||
                (weight == highestWeight &&
                 productId < hiddenProduct)) {

                highestWeight = weight;
                hiddenProduct = productId;
            }
        }

        // Treat strong interactions as relevant.
        if (highestWeight < 4.0) {
            continue;
        }

        vector<Interaction> trainingData;

        for (const auto& item : interactions) {
            if (item.userId == userId &&
                item.productId == hiddenProduct) {
                continue;
            }

            trainingData.push_back(item);
        }

        Recommender testEngine(trainingData);

        auto results = testEngine.recommend(
            userId, products, k
        );

        bool found = false;

        for (const auto& item : results) {
            if (item.productId == hiddenProduct) {
                found = true;
                break;
            }
        }

        testedUsers++;

        if (found) {
            hits++;
            precisionSum += 1.0 / k;
            recallSum += 1.0;
        }

        cout << "User " << userId
             << " | Hidden product: " << hiddenProduct
             << " | Result: "
             << (found ? "HIT" : "MISS")
             << '\n';
    }

    if (testedUsers == 0) {
        cout << "Not enough evaluation data.\n";
        return;
    }

    cout << fixed << setprecision(2);

    cout << "\n=== Evaluation Results ===\n";

    cout << "Users evaluated: "
         << testedUsers << '\n';

    cout << "Successful predictions: "
         << hits << '\n';

    cout << "Precision@" << k << ": "
         << (precisionSum / testedUsers) * 100
         << "%\n";

    cout << "Recall@" << k << ": "
         << (recallSum / testedUsers) * 100
         << "%\n";

    cout << "Hit Rate@" << k << ": "
         << (static_cast<double>(hits)
             / testedUsers) * 100
         << "%\n";
}

int main() {
    try {
        Database db;

        const auto interactions =
            db.loadInteractions();

        const auto products =
            db.loadProducts();

        Recommender engine(interactions);

        cout << "=== Intelligent Product "
             << "Recommendation Engine V2 ===\n";

        cout << "Loaded " << interactions.size()
             << " interactions and "
             << products.size()
             << " products.\n";

        while (true) {
            cout << "\n========== MENU ==========\n";
            cout << "1. Personalized recommendations\n";
            cout << "2. Popular products\n";
            cout << "3. Evaluate recommendation accuracy\n";
            cout << "4. Exit\n";
            cout << "Enter choice: ";

            int choice;

            if (!(cin >> choice)) {
                if (cin.eof()) {
                    break;
                }

                cin.clear();
                cin.ignore(
                    numeric_limits<streamsize>::max(),
                    '\n'
                );

                cout << "Invalid input.\n";
                continue;
            }

            if (choice == 1) {
                int userId;

                cout << "Enter user ID: ";

                if (!(cin >> userId)) {
                    if (cin.eof()) {
                        break;
                    }

                    cin.clear();
                    cin.ignore(
                        numeric_limits<streamsize>::max(),
                        '\n'
                    );

                    cout << "Invalid user ID.\n";
                    continue;
                }

                auto start =
                    chrono::steady_clock::now();

                auto results = engine.recommend(
                    userId, products, 5
                );

                auto end =
                    chrono::steady_clock::now();

                cout << "\nTop recommendations:\n";

                displayRecommendations(results);

                auto duration =
                    chrono::duration<double, micro>(
                        end - start
                    ).count();

                cout << fixed << setprecision(2);

                cout << "\nExecution time: "
                     << duration
                     << " microseconds\n";
            }

            else if (choice == 2) {
                cout << "\nPopular products:\n";

                displayRecommendations(
                    engine.popularRecommendations(
                        products, 5
                    )
                );
            }

            else if (choice == 3) {
                int k;

                cout << "Enter K (1-5): ";

                if (!(cin >> k)) {
                    if (cin.eof()) {
                        break;
                    }

                    cin.clear();
                    cin.ignore(
                        numeric_limits<streamsize>::max(),
                        '\n'
                    );

                    cout << "Invalid input.\n";
                    continue;
                }

                if (k < 1 || k > 5) {
                    cout << "Invalid K value.\n";
                    continue;
                }

                evaluate(
                    interactions,
                    products,
                    static_cast<size_t>(k)
                );
            }

            else if (choice == 4) {
                cout << "Exiting application.\n";
                break;
            }

            else {
                cout << "Invalid choice.\n";
            }
        }
    }

    catch (const exception& ex) {
        cerr << "Application error: "
             << ex.what() << '\n';

        return 1;
    }

    return 0;
}
