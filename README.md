# quant-cpp

Option pricing and a limit order book in C++20.

## Contents

- **Payoffs**: European call and put behind a common `Payoff` interface.
- **Black–Scholes**: closed-form European call and put.
- **Greeks**: closed-form Black–Scholes delta, gamma, vega, theta and rho, as
  raw per-unit derivatives (theta per year, vega and rho per 1.0 change).
- **Monte Carlo**: European pricer for any `Payoff`, returning the price and its standard error.
- **Order book**: price-time priority limit order book with limit orders, market
  orders (IOC: any unfilled remainder is dropped) and cancel by ID. The price
  level container is a template parameter: `std::map` or a sorted `std::vector`.

## Build and test

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Validation

Black–Scholes prices are checked against Hull's worked examples and put–call
parity. Monte Carlo call and put prices are checked against the closed form to
within three standard errors (100,000 paths, fixed seed).

Greeks are checked against central finite differences of the closed-form price
(a second difference for gamma) and against put–call parity: call minus put
must match a forward ($\Delta = 1$, $\Gamma = 0$, vega $= 0$,
$\rho = KTe^{-rT}$, $\Theta = -rKe^{-rT}$). Non-positive or NaN $S$, $K$,
$\sigma$ or $T$ throw `std::invalid_argument`; negative rates are allowed.

Order book tests cover time priority within a level, multi-level sweeps, partial
fills, cancels, market orders and invalid input. All tests also run under ASan
and UBSan (`-DSANITIZER=address`). Every book test runs against both level containers, and a 100,000-message
stream replayed into both books must produce identical trades.

## Benchmark

`book_bench` replays 1,000,000 pre-generated messages (50% limits, 45% cancels,
5% markets, prices clustered near a fixed mid) into a fresh book per run.
Per-op times include one clock call (about 16 ns).

```
cmake -S . -B build-bench -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench --target book_bench
./build-bench/bench/book_bench
```

Median of three runs:

| Levels               | Batch mean  | p50   | p99    |
|----------------------|-------------|-------|--------|
| `std::map`           | 75.7 ns/op  | 83 ns | 209 ns |
| sorted `std::vector` | 74.0 ns/op  | 83 ns | 220 ns |

No meaningful difference. Each side holds a few dozen levels, so both containers
stay in L1. The cost is in per-order allocations (list node, index node) and
hashing the order ID, which both books share.

## References

- J. C. Hull, *Options, Futures, and Other Derivatives*, 9th ed. (Global Edition) — Black–Scholes pricing and Greeks.
- M. S. Joshi, *C++ Design Patterns and Derivatives Pricing*, 2nd ed. — pricer design, rewritten in modern C++.
