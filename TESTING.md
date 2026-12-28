# Testing the recommendation engine

Run the Release executable after completing the database and build setup in README.md.

## Manual verification

| Scenario | Input | Expected / observed result |
| --- | --- | --- |
| Known user | Menu 1, ID 101 | Top five: Laptop Stand, Webcam, Headphones, Portable SSD, Bluetooth Speaker. Verified before the menu upgrade. |
| Cold-start user | Menu 1, ID 999 or 5 | Ranked popular products (Keyboard 16, Mouse 14, Laptop Stand 9, USB-C Hub 6, Headphones 6). Verified. |
| Popular products | Menu 2 | Same weighted popularity ordering. Verified. |
| Invalid menu choice | 5 | Invalid choice message; menu continues. Verified. |
| Evaluate K=3 | Menu 3, then 3 | 4/5 hits; precision 26.67%, recall and hit rate 80%. Verified. |
| Evaluate K=4 | Menu 3, then 4 | 5/5 hits; precision 25%, recall and hit rate 100%. Verified. |
| Timing | Menu 1, ID 5 | One measured cold-start result: 31.5 microseconds, recommendation generation only. |
| Exit | Menu 4 | Exits normally. Verified. |

Scores and timing formatting can vary between builds or runs. Results are for the original 17-interaction demo dataset.

Check the seed data without changing it:

```sql
SELECT (SELECT COUNT(*) FROM recommendation_db.users) AS users,
       (SELECT COUNT(*) FROM recommendation_db.products) AS products,
       (SELECT COUNT(*) FROM recommendation_db.interactions) AS interactions;
```

Expected 5, 8, 17 for the unmodified seed database.

## Further validation (not yet completed)

- Empty dataset and zero vector handling.
- Repeated interactions and ties at the Top-K boundary.
- Non-numeric inputs and EOF.
- Larger synthetic or public dataset with reproducible train/test splitting.
- Repeated latency measurements (median and percentile), with machine and workload documented.
- Automated tests for cosine similarity, fallback and heap ranking.

Do not rerun schema.sql merely to test the program if existing project data matters.
