# Power-of-two strides

Transposing an N x N float matrix. A bigger matrix does more work, but
with N = 2049 it was about 3x faster per element than with N = 2048.

![code and results](post_image.png)

When you read a column, every next element is N * 4 bytes away. For
N = 2048 that's exactly 8192 bytes, a power of two. Addresses with such a
stride map to only a few cache sets, so the lines of one column keep
evicting each other. With N = 2049 the stride is 8196 bytes and the lines
spread across the cache.

## Results

i7-11700F (turbo on), Windows, g++ 13.1 -O2, median of 7 runs.

| N    | ms per transpose | ns per element |
|------|-----------------:|---------------:|
| 1000 | 0.73             | 0.73           |
| 1023 | 1.93             | 1.84           |
| 1024 | 2.24             | 2.13           |
| 1025 | 2.03             | 1.93           |
| 2047 | 7.92             | 1.89           |
| 2048 | 23.45            | 5.59           |
| 2049 | 8.02             | 1.91           |

On this CPU 1024 vs 1025 is only ~10% different, the big jump is at 2048.
On a machine with smaller caches I saw 1024 already about 4x slower than
1025, so where it breaks depends on the cache size and associativity.

## Fix

Pad the row so its size in bytes is not a power of two, for example
allocate rows of 2048 + 16 floats and use 2048 of them. The extra memory
is small compared to the time you save.

Power-of-two sizes are popular because `% N` becomes `& (N - 1)`. That's
still fine for a single buffer. The problem is jumping through memory
with a power-of-two stride, like walking a column.

## Build

```
g++ -std=c++20 -O2 power_of_two.cpp -o power_of_two
./power_of_two
```

Post: [LinkedIn](https://lnkd.in/p/dKQ9F_4n)
