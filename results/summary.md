## Büyük deney — n = 50.000 (3 tohum ortalaması)

| k | algoritma | register | spill sayısı | spill maliyeti | süre (ms) | bellek (KB) |
|---|---|---:|---:|---:|---:|---:|
| ∞ | Linear Scan | 20.3 | 0 | 0 | 14 | 782 |
| ∞ | Welsh-Powell | 19.3 | 0 | 0 | 65 | 4425 |
| 8 | Linear Scan | 8.0 | 3042 | 188336 | 13 | 782 |
| 8 | Linear Scan + Knapsack | 8.0 | 5157 | 18924 | 24 | 783 |
| 8 | Welsh-Powell | 8.0 | 8118 | 413106 | 53 | 4425 |
| 16 | Linear Scan | 16.0 | 49 | 2994 | 11 | 782 |
| 16 | Linear Scan + Knapsack | 16.0 | 51 | 98 | 12 | 785 |
| 16 | Welsh-Powell | 16.0 | 34 | 1739 | 58 | 4425 |

## Küçük deney — optimal çözüme oran (Σ maliyet / Σ optimal)

| k | n | Linear Scan | Linear Scan + Knapsack | Welsh-Powell | Backtracking (optimal) | optimal kanıtlanan |
|---|---:|---:|---:|---:|---:|---:|
| 3 | 10 | 7.92 | 1.01 | 6.70 | 1.00 | 10/10 |
| 3 | 15 | 9.48 | 1.52 | 11.67 | 1.00 | 10/10 |
| 3 | 20 | 6.39 | 1.21 | 11.51 | 1.00 | 10/10 |
| 3 | 25 | 5.98 | 2.07 | 18.00 | 1.00 | 10/10 |
| 3 | 30 | 4.12 | 1.31 | 9.97 | 1.00 | 10/10 |
| 3 | 35 | 4.51 | 1.26 | 6.69 | 1.00 | 9/10 |
| 4 | 10 | 7.53 | 1.11 | 1.53 | 1.00 | 10/10 |
| 4 | 15 | 21.08 | 1.53 | 6.64 | 1.00 | 10/10 |
| 4 | 20 | 10.25 | 1.53 | 9.42 | 1.00 | 10/10 |
| 4 | 25 | 7.89 | 1.25 | 26.47 | 1.00 | 10/10 |
| 4 | 30 | 7.55 | 1.28 | 17.84 | 1.00 | 9/10 |
| 4 | 35 | 11.43 | 1.45 | 17.32 | 1.00 | 7/10 |

## Küçük deney — spill'siz gereken register (ortalama)

| n | alt sınır | Linear Scan | Welsh-Powell | Backtracking (optimal) |
|---:|---:|---:|---:|---:|
| 10 | 5.10 | 5.10 | 5.10 | 5.10 |
| 15 | 6.30 | 6.50 | 6.30 | 6.30 |
| 20 | 6.60 | 7.00 | 6.60 | 6.60 |
| 25 | 7.00 | 7.50 | 7.10 | 7.10 |
| 30 | 7.80 | 8.10 | 7.80 | 7.80 |
| 35 | 8.30 | 8.80 | 8.30 | 8.30 |

## Teorik ve deneysel karmaşıklık (n = 1.000–50.000)

Artış = n=50.000 değerinin n=1.000 değerine oranı; üs = log-log en küçük kareler eğimi (1.00 doğrusal).

| algoritma | k | teorik zaman | süre artışı | süre üssü | teorik bellek | bellek artışı | bellek üssü |
|---|---|---|---:|---:|---|---:|---:|
| *referans: n* | | O(n) | 50× | 1.00 | O(n) | 50× | 1.00 |
| *referans: n log n* | | O(n log n) | 78× | 1.11 | | | |
| Linear Scan | ∞ | O(n log n + n·k) | 105× | 1.19 | O(n + k) | 49× | 1.00 |
| Linear Scan | 8 | O(n log n + n·k) | 97× | 1.15 | O(n + k) | 49× | 0.99 |
| Linear Scan | 16 | O(n log n + n·k) | 96× | 1.16 | O(n + k) | 49× | 1.00 |
| Linear Scan + Knapsack | 8 | O(n log n + n·k²) | 74× | 1.08 | O(n + k²) | 46× | 0.98 |
| Linear Scan + Knapsack | 16 | O(n log n + n·k²) | 100× | 1.17 | O(n + k²) | 49× | 0.99 |
| Welsh-Powell | ∞ | O(S log S + E + V·k) | 56× | 1.03 | O(V + E) | 49× | 0.99 |
| Welsh-Powell | 8 | O(S log S + E + V·k) | 52× | 1.00 | O(V + E) | 49× | 0.99 |
| Welsh-Powell | 16 | O(S log S + E + V·k) | 56× | 1.04 | O(V + E) | 49× | 0.99 |

Çakışma kenarı sayısı E: 4962 → 261955 (53×, üs 1.01).

