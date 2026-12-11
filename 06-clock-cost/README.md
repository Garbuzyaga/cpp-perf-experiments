# Cost of asking the time

How much does one call to a clock cost, and what's the smallest step it
can see?

![code and results](post_image.png)

## Results

i7-11700F (turbo on), Windows, g++ 13.1 -O2, 10M calls per measurement,
median of 5.

| clock        | ns per call | resolution |
|--------------|------------:|-----------:|
| steady_clock | 21.3        | 100 ns     |
| system_clock | 22.3        | 100 ns     |
| rdtsc        | 6.4         | ~6 ns      |
| rdtscp       | 8.2         | ~6 ns      |

TSC frequency: 2.50 GHz.

On Windows, steady_clock goes through QueryPerformanceCounter, which ticks
at 10 MHz here. So anything shorter than 100 ns measures as either 0 or
100. Averaging many runs still works, single measurements don't.

rdtsc reads the CPU's time stamp counter directly. It ticks at the base
frequency, 2.5 GHz on this CPU, so one tick is 0.4 ns. The ~6 ns step I
measured is just the time between two calls.

In a Linux VM steady_clock (clock_gettime through vDSO) returned
nanoseconds, and its step was limited by the cost of the call itself, about
20 ns there.

## Things to know about rdtsc

- It gives ticks, not nanoseconds. You have to measure the TSC frequency
  once and convert.
- On modern x86 CPUs the TSC is invariant: it runs at a constant rate no
  matter the current CPU frequency or power state.
- The CPU can reorder rdtsc with nearby instructions. rdtscp waits for
  earlier instructions to finish, which matters when you time a short
  piece of code.

## Build

```
g++ -std=c++20 -O2 clock_cost.cpp -o clock_cost
./clock_cost
```

Post: [LinkedIn](https://lnkd.in/p/df-i76bt)
