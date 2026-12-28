# Intelligent Product Recommendation Engine

A C++17 recommendation engine that retrieves user-product interactions from MySQL and ranks unseen products using user-based collaborative filtering, cosine similarity and a bounded Top-K heap. When an unknown user has no interaction history, the engine recommends popular products instead.

This is a command-line software engineering portfolio project, intended to demonstrate algorithm design, sparse data representation, database integration and reproducible evaluation.

## Features

- Weighted user-product interaction data loaded from a relational database.
- Sparse user profiles represented using nested hash maps.
- User-based collaborative filtering with cosine similarity.
- Top-K ranking using a bounded priority queue with deterministic tie-breaking by product ID.
- Exclusion of previously interacted products for known users.
- Weighted popularity fallback for unknown users or insufficient personalized candidates.
- Interactive menu, input validation, leave-one-out evaluation and recommendation latency measurement.

## Architecture

```mermaid
flowchart TD
    U["Interactive CLI"] --> M["main.cpp"]
    M --> D["Database"]
    D --> X["MySQL Connector/C++ X DevAPI"]
    X --> DB[("recommendation_db")]
    M --> R["Recommender"]
    DB --> D
    D --> M
    R --> S["Sparse interaction maps"]
    S --> C["Cosine similarity and candidate scores"]
    S --> P["Weighted popularity fallback"]
    C --> H["Bounded Top-K heap"]
    P --> H
    H --> M
    M --> E["Evaluation and timing"]
```

The application loads interactions and the product catalog on startup. Recommendations and evaluation run against that in-memory snapshot; a database connection is not opened for each scoring operation.

### Database model

```mermaid
erDiagram
    USERS ||--o{ INTERACTIONS : performs
    PRODUCTS ||--o{ INTERACTIONS : receives
    USERS {
        int user_id PK
        varchar user_name
    }
    PRODUCTS {
        int product_id PK
        varchar product_name
        varchar category
    }
    INTERACTIONS {
        bigint interaction_id PK
        int user_id FK
        int product_id FK
        enum interaction_type
        decimal weight
        timestamp created_at
    }
```

## Recommendation algorithm

A user profile maps product IDs to the sum of their interaction weights. For a target user and another user, cosine similarity measures the overlap of their weighted profiles:

```text
similarity(A, B) = dot(A, B) / (norm(A) * norm(B))
score(product)  = sum(similarity(target, other) * other_product_weight)
```

Only candidates not previously interacted with by the target user are eligible for personalized ranking. The bounded heap retains the best K candidates. Popularity scores are calculated as the sum of interaction weights across users and fill missing recommendation slots. Popularity and similarity-weighted scores have different meanings and are not directly compared; fallback results are appended.

Scanning the catalog costs O(P), where P is the number of products. For C scored candidates, bounded-heap ranking costs O(C log K) and O(K) heap space (plus the candidate-score map). This is a ranking-stage bound, not an end-to-end complexity claim. Similarity calculation and candidate accumulation still depend on the user profiles and interactions.

## Technologies

| Component | Technology |
| --- | --- |
| Core | C++17, STL, OOP |
| Algorithms | Collaborative filtering, cosine similarity, hash maps, min heap |
| Database | MySQL 8.0 and X DevAPI |
| Build | CMake, MSVC x64 |
| Development | Git, VS Code |

The tested environment used Visual Studio Build Tools 2026, CMake 4.5.2, MySQL Server 8.0.43 and Connector/C++ 26.10.0. The supplied Windows build links the Connector's `mysqlcppconnx.lib`, not the older `mysqlcppconn8` name. Other platforms and Connector versions are unverified.

## Repository layout

```text
.
├── include/
│   ├── database.hpp
│   └── recommender.hpp
├── src/
│   ├── database.cpp
│   ├── main.cpp
│   └── recommender.cpp
├── sql/
│   └── schema.sql
├── CMakeLists.txt
├── build.ps1
├── README.md
└── TESTING.md
```

## Build and run (Windows)

### 1. Install prerequisites

- Microsoft Visual Studio 2026 Build Tools with Desktop development with C++ and a Windows SDK.
- CMake with support for the Visual Studio 18 2026 generator.
- MySQL Server 8.0 with X Plugin enabled; MySQL Workbench is optional.
- MySQL Connector/C++ Windows x64 package. Extract it so `include/mysqlx/xdevapi.h`, `lib64/vs14/mysqlcppconnx.lib` and runtime DLLs are available.

Connect to MySQL in Workbench or an SQL client and verify:

```sql
SHOW VARIABLES LIKE 'mysqlx_port';
```

The default X Protocol port is 33060. The standard SQL protocol port 3306 is not used by this application.

### 2. Initialize the sample database

Run [sql/schema.sql](sql/schema.sql) in an authorized MySQL admin connection.

**Fresh demonstration database only:** the script drops and recreates the project's tables. Do not run it against existing project data unless you intentionally want to reset it and have a backup.

Create a dedicated database account using a strong private password. If the account already exists, skip the CREATE USER statement and use the existing credentials.

```sql
CREATE USER 'cpp_user'@'localhost' IDENTIFIED BY 'replace-with-your-own-password';
GRANT SELECT ON recommendation_db.* TO 'cpp_user'@'localhost';
```

The current application requires only SELECT access to its data. Never commit your real password.

### 3. Configure the build

In Windows Command Prompt, from the repository root:

```cmd
set "MYSQL_CONCPP_DIR=C:\path\to\extracted\connector"
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 "-DMYSQL_CONCPP_DIR=%MYSQL_CONCPP_DIR%"
cmake --build build --config Release
```

Replace the example Connector path with your actual package root. Use a working MSVC environment (run the x64 developer prompt if necessary). The Visual Studio build generator creates the Release executable under `build\Release`. Ensure the Connector runtime DLL folder is visible at run time; the CMake configuration also copies available DLLs beside the executable.

### 4. Run the application

Set credentials in the same session only:

```cmd
set "MYSQL_HOST=localhost"
set "MYSQL_PORT=33060"
set "MYSQL_USER=cpp_user"
set "MYSQL_PASSWORD=replace-with-your-own-password"
set "PATH=%MYSQL_CONCPP_DIR%\lib64;%MYSQL_CONCPP_DIR%\bin;%PATH%"
build\Release\recommendation_engine.exe
```

The example uses an environment variable rather than a password in source code. Do not share terminal output that includes actual credentials.

## Example

The included sample database contains five users, eight products and 17 interactions. For user 101 the earlier full-precision output was:

| Rank | Product | Score (approx.) |
| --- | --- | --- |
| 1 | Laptop Stand | 5.57273 |
| 2 | Webcam | 2.92435 |
| 3 | Noise Cancelling Headphones | 2.64516 |
| 4 | Portable SSD | 0.97092 |
| 5 | Bluetooth Speaker | 0.490196 |

Select menu option 1 for personalized recommendations, 2 for popular products, 3 for evaluation or 4 to exit.

## Evaluation results

The menu implements leave-one-out testing: for each eligible user, hide one relevant product (highest combined weight, at least 4), train using the remaining interactions, and check whether the hidden product appears in the Top-K list.

| Metric | K = 3 | K = 4 |
| --- | ---: | ---: |
| Users evaluated | 5 | 5 |
| Successful predictions | 4 | 5 |
| Precision@K | 26.67% | 25.00% |
| Recall@K | 80.00% | 100.00% |
| Hit Rate@K | 80.00% | 100.00% |

These are actual results from the sample data, not claims about real-world predictive accuracy. Precision is calculated using K slots; with only one hidden relevant item per user, recall and hit rate are identical. A single cold-start request measured 31.5 microseconds in one local execution, excluding database loading; that is a demonstration measurement, not a robust latency benchmark.

See [TESTING.md](TESTING.md) for validation steps and remaining tests.

## Limitations and next steps

- Small synthetic dataset; no production performance or real-world accuracy claims.
- Recommendations use an in-memory snapshot and only user-based collaborative filtering; no training pipeline or service API.
- Unknown IDs are treated as cold-start users without a registration lookup.
- Popularity is a weighted sum, not a calibrated likelihood.
- Future work: larger dataset, temporal evaluation split, automated unit/integration tests, benchmark repeated requests and optional item-based recommendation.
