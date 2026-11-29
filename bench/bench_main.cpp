// Micro-benchmarks for the claims this repository makes.
//
// Design rules, because a benchmark that lies is worse than no benchmark:
//   * every measurement is the *minimum* of several repetitions (the minimum is
//     the least noisy estimator when the noise is one-sided: other processes
//     stealing CPU can only make a run slower);
//   * every input is built before the timer starts, and the result is consumed
//     through an asm barrier so the optimiser cannot delete the loop;
//   * nothing here is a promise about *your* machine. The numbers answer
//     "which of these two is faster, and by roughly how much", not
//     "how many nanoseconds does this instruction take".
//
// Output is either a human table (default) or CSV (--csv) for
// scripts/bench.py, which regenerates docs/benchmarks.md.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <list>
#include <deque>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Measurement plumbing
// ---------------------------------------------------------------------------

template <typename T>
inline void DoNotOptimize(const T& value) {
#if defined(__GNUC__) || defined(__clang__)
  asm volatile("" : : "r,m"(value) : "memory");
#else
  volatile const T* sink = &value;
  (void)sink;
#endif
}

struct Measurement {
  std::string suite;
  std::string name;
  double value = 0.0;
  std::string unit;
  std::uint64_t ops = 0;
};

std::vector<Measurement>& Results() {
  static std::vector<Measurement> results;
  return results;
}

void Record(std::string suite, std::string name, double value, std::string unit,
            std::uint64_t ops) {
  Results().push_back(
      Measurement{std::move(suite), std::move(name), value, std::move(unit), ops});
}

// Returns the best (minimum) total time in nanoseconds for one execution of
// `fn`, after one untimed warm-up run.
template <typename Fn>
double BestTotalNs(Fn&& fn, int repetitions = 5) {
  fn();  // warm up: page faults, caches, branch predictors
  double best = std::numeric_limits<double>::max();
  for (int r = 0; r < repetitions; ++r) {
    const auto start = std::chrono::steady_clock::now();
    fn();
    const auto stop = std::chrono::steady_clock::now();
    const double ns = std::chrono::duration<double, std::nano>(stop - start).count();
    best = std::min(best, ns);
  }
  return best;
}

template <typename Fn>
double BestNsPerOp(std::uint64_t ops, Fn&& fn, int repetitions = 5) {
  return BestTotalNs(std::forward<Fn>(fn), repetitions) / static_cast<double>(ops);
}

std::uint64_t NextRandom(std::uint64_t& state) {
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

// ---------------------------------------------------------------------------
// 1. Sequence containers: traversal and front insertion
// ---------------------------------------------------------------------------

void BenchSequenceTraversal() {
  constexpr std::size_t kElements = 2'000'000;

  std::vector<int> vector_data(kElements);
  for (std::size_t i = 0; i < kElements; ++i) {
    vector_data[i] = static_cast<int>(i % 1024);
  }
  const std::list<int> list_data(vector_data.begin(), vector_data.end());
  const std::deque<int> deque_data(vector_data.begin(), vector_data.end());

  const auto sum_vector = [&] {
    long long total = 0;
    for (const int value : vector_data) total += value;
    DoNotOptimize(total);
  };
  const auto sum_list = [&] {
    long long total = 0;
    for (const int value : list_data) total += value;
    DoNotOptimize(total);
  };
  const auto sum_deque = [&] {
    long long total = 0;
    for (const int value : deque_data) total += value;
    DoNotOptimize(total);
  };

  Record("sequence", "traverse vector (2M int)", BestNsPerOp(kElements, sum_vector), "ns/elem",
         kElements);
  Record("sequence", "traverse deque (2M int)", BestNsPerOp(kElements, sum_deque), "ns/elem",
         kElements);
  Record("sequence", "traverse list (2M int)", BestNsPerOp(kElements, sum_list), "ns/elem",
         kElements);
}

void BenchFrontInsertion() {
  constexpr std::size_t kInserts = 20'000;

  const auto build_vector = [&] {
    std::vector<int> v;
    for (std::size_t i = 0; i < kInserts; ++i) v.insert(v.begin(), static_cast<int>(i));
    DoNotOptimize(v.size());
  };
  const auto build_deque = [&] {
    std::deque<int> d;
    for (std::size_t i = 0; i < kInserts; ++i) d.push_front(static_cast<int>(i));
    DoNotOptimize(d.size());
  };
  const auto build_list = [&] {
    std::list<int> l;
    for (std::size_t i = 0; i < kInserts; ++i) l.push_front(static_cast<int>(i));
    DoNotOptimize(l.size());
  };

  Record("front-insert", "20k inserts at front: vector", BestNsPerOp(kInserts, build_vector),
         "ns/insert", kInserts);
  Record("front-insert", "20k inserts at front: deque", BestNsPerOp(kInserts, build_deque),
         "ns/insert", kInserts);
  Record("front-insert", "20k inserts at front: list", BestNsPerOp(kInserts, build_list),
         "ns/insert", kInserts);
}

// ---------------------------------------------------------------------------
// 2. Associative lookup: map vs unordered_map
// ---------------------------------------------------------------------------

void BenchLookup() {
  constexpr std::size_t kKeys = 200'000;
  constexpr std::size_t kProbes = 2'000'000;

  std::map<int, int> ordered;
  std::unordered_map<int, int> hashed;
  hashed.reserve(kKeys * 2);
  for (std::size_t i = 0; i < kKeys; ++i) {
    ordered.emplace(static_cast<int>(i), static_cast<int>(i));
    hashed.emplace(static_cast<int>(i), static_cast<int>(i));
  }

  std::uint64_t state = 0x2545F4914F6CDD1Dull;
  std::vector<int> probes(kProbes);
  for (int& key : probes) key = static_cast<int>(NextRandom(state) % kKeys);

  const auto probe_ordered = [&] {
    long long total = 0;
    for (const int key : probes) {
      const auto it = ordered.find(key);
      if (it != ordered.end()) total += it->second;
    }
    DoNotOptimize(total);
  };
  const auto probe_hashed = [&] {
    long long total = 0;
    for (const int key : probes) {
      const auto it = hashed.find(key);
      if (it != hashed.end()) total += it->second;
    }
    DoNotOptimize(total);
  };

  Record("lookup", "2M hits in map (200k keys)", BestNsPerOp(kProbes, probe_ordered), "ns/lookup",
         kProbes);
  Record("lookup", "2M hits in unordered_map (200k keys)", BestNsPerOp(kProbes, probe_hashed),
         "ns/lookup", kProbes);
}

// ---------------------------------------------------------------------------
// 3. vector growth: reserve vs repeated reallocation
// ---------------------------------------------------------------------------

void BenchVectorGrowth() {
  constexpr std::size_t kElements = 1'000'000;

  const auto grow_without_reserve = [&] {
    std::vector<int> v;
    for (std::size_t i = 0; i < kElements; ++i) v.push_back(static_cast<int>(i));
    DoNotOptimize(v.size());
  };
  const auto grow_with_reserve = [&] {
    std::vector<int> v;
    v.reserve(kElements);
    for (std::size_t i = 0; i < kElements; ++i) v.push_back(static_cast<int>(i));
    DoNotOptimize(v.size());
  };

  Record("growth", "1M push_back without reserve", BestNsPerOp(kElements, grow_without_reserve),
         "ns/elem", kElements);
  Record("growth", "1M push_back with reserve", BestNsPerOp(kElements, grow_with_reserve),
         "ns/elem", kElements);
}

// ---------------------------------------------------------------------------
// 4. noexcept move: the one that changes what std::vector dares to do
// ---------------------------------------------------------------------------

struct NoexceptMove {
  NoexceptMove() : data(new int[64]{}), size(64) {}
  NoexceptMove(const NoexceptMove& other) : data(new int[other.size]), size(other.size) {
    std::memcpy(data.get(), other.data.get(), size * sizeof(int));
    ++copies;
  }
  NoexceptMove& operator=(const NoexceptMove& other) {
    if (this != &other) {
      std::unique_ptr<int[]> fresh(new int[other.size]);
      std::memcpy(fresh.get(), other.data.get(), other.size * sizeof(int));
      data = std::move(fresh);
      size = other.size;
      ++copies;
    }
    return *this;
  }
  NoexceptMove(NoexceptMove&&) noexcept = default;
  NoexceptMove& operator=(NoexceptMove&&) noexcept = default;
  ~NoexceptMove() = default;

  std::unique_ptr<int[]> data;
  std::size_t size = 0;

  inline static long long copies = 0;
  inline static long long moves = 0;
};

struct ThrowingMove {
  ThrowingMove() : data(new int[64]{}), size(64) {}
  ThrowingMove(const ThrowingMove& other) : data(new int[other.size]), size(other.size) {
    std::memcpy(data.get(), other.data.get(), size * sizeof(int));
    ++copies;
  }
  ThrowingMove& operator=(const ThrowingMove& other) {
    if (this != &other) {
      std::unique_ptr<int[]> fresh(new int[other.size]);
      std::memcpy(fresh.get(), other.data.get(), other.size * sizeof(int));
      data = std::move(fresh);
      size = other.size;
      ++copies;
    }
    return *this;
  }
  // Deliberately *not* noexcept: move_if_noexcept will now prefer the copy.
  // NOLINTNEXTLINE(performance-noexcept-move-constructor) -- the missing noexcept is the experiment.
  ThrowingMove(ThrowingMove&& other) : data(std::move(other.data)), size(other.size) { ++moves; }
  // NOLINTNEXTLINE(performance-noexcept-move-constructor)
  ThrowingMove& operator=(ThrowingMove&& other) {
    data = std::move(other.data);
    size = other.size;
    ++moves;
    return *this;
  }

  std::unique_ptr<int[]> data;
  std::size_t size = 0;

  inline static long long copies = 0;
  inline static long long moves = 0;

  ~ThrowingMove() = default;
};

template <typename T>
double GrowVectorAndCount(std::size_t elements, long long& copies, long long& moves,
                          std::string& label) {
  T::copies = 0;
  T::moves = 0;
  const auto grow = [&] {
    std::vector<T> v;
    for (std::size_t i = 0; i < elements; ++i) v.emplace_back();
    DoNotOptimize(v.size());
  };
  const double ns = BestNsPerOp(elements, grow);
  copies = T::copies;
  moves = T::moves;
  label = (copies == 0 ? "no copies" : "copies on reallocation");
  return ns;
}

void BenchNoexceptMove() {
  constexpr std::size_t kElements = 100'000;

  long long copies = 0;
  long long moves = 0;
  std::string label;

  const double ns_noexcept = GrowVectorAndCount<NoexceptMove>(kElements, copies, moves, label);
  Record("noexcept-move", "vector<NoexceptMove> growth (" + label + ")", ns_noexcept, "ns/elem",
         kElements);

  const double ns_throwing = GrowVectorAndCount<ThrowingMove>(kElements, copies, moves, label);
  Record("noexcept-move", "vector<ThrowingMove> growth (" + label + ")", ns_throwing, "ns/elem",
         kElements);
}

// ---------------------------------------------------------------------------
// 5. std::string copy cost vs length (and where SSO stops helping)
// ---------------------------------------------------------------------------

void BenchStringCopy() {
  constexpr std::size_t kStrings = 20'000;
  constexpr std::size_t kRepetitions = 5;

  for (const std::size_t length : {7u, 15u, 16u, 64u, 1024u}) {
    std::vector<std::string> source(kStrings, std::string(length, 'x'));
    double best = std::numeric_limits<double>::max();
    for (std::size_t r = 0; r < kRepetitions; ++r) {
      const auto start = std::chrono::steady_clock::now();
      // NOLINTNEXTLINE(performance-unnecessary-copy-initialization) -- the copy is the measurement.
      std::vector<std::string> copy = source;
      const auto stop = std::chrono::steady_clock::now();
      DoNotOptimize(copy.size());
      const double ns =
          std::chrono::duration<double, std::nano>(stop - start).count() / kStrings;
      best = std::min(best, ns);
    }
    Record("string", "copy 20k strings of length " + std::to_string(length), best, "ns/string",
           kStrings);
  }
}

// ---------------------------------------------------------------------------
// 6. Comparator type: lambda vs function pointer
// ---------------------------------------------------------------------------

bool LessByValue(int a, int b) { return a < b; }

void BenchSort() {
  constexpr std::size_t kElements = 200'000;

  std::mt19937 rng(42);
  std::vector<int> base(kElements);
  for (int& value : base) value = static_cast<int>(rng() % 1'000'000);

  std::vector<int> buffer;

  // Copying `base` into `buffer` is deliberately outside the timed region:
  // we want the cost of the comparator, not of the memcpy.
  const auto time_sort = [&](auto comparator) {
    double best = std::numeric_limits<double>::max();
    for (int r = 0; r < 5; ++r) {
      buffer = base;
      const auto start = std::chrono::steady_clock::now();
      std::sort(buffer.begin(), buffer.end(), comparator);
      const auto stop = std::chrono::steady_clock::now();
      DoNotOptimize(buffer.front());
      best = std::min(best, std::chrono::duration<double, std::milli>(stop - start).count());
    }
    return best;
  };

  Record("sort", "sort 200k int with std::less", time_sort(std::less<int>{}), "ms/sort",
         kElements);
  Record("sort", "sort 200k int with lambda", time_sort([](int a, int b) { return a < b; }),
         "ms/sort", kElements);
  Record("sort", "sort 200k int with function pointer", time_sort(&LessByValue), "ms/sort",
         kElements);
}

// ---------------------------------------------------------------------------
// 7. Facts: sizes and the SSO boundary, measured rather than assumed
// ---------------------------------------------------------------------------

std::size_t DetectSsoCapacity() {
  std::string text;
  const char* const base = text.data();
  while (text.size() < 4096) {
    text.push_back('x');
    if (text.data() != base) return text.size() - 1;  // reallocation: SSO buffer is full
  }
  return 0;
}

void ReportFacts() {
  Record("facts", "sizeof(std::string)", static_cast<double>(sizeof(std::string)), "B", 1);
  Record("facts", "sizeof(std::optional<int>)", static_cast<double>(sizeof(std::optional<int>)),
         "B", 1);
  Record("facts", "sizeof(std::unique_ptr<int>)",
         static_cast<double>(sizeof(std::unique_ptr<int>)), "B", 1);
  Record("facts", "sizeof(std::shared_ptr<int>)",
         static_cast<double>(sizeof(std::shared_ptr<int>)), "B", 1);
  Record("facts", "sizeof(std::vector<int>)", static_cast<double>(sizeof(std::vector<int>)), "B",
         1);
  Record("facts", "sizeof(std::map<int,int>)", static_cast<double>(sizeof(std::map<int, int>)),
         "B", 1);
  Record("facts", "libstdc++ SSO capacity (chars)",
         static_cast<double>(DetectSsoCapacity()), "chars", 1);
}

// ---------------------------------------------------------------------------
// Output
// ---------------------------------------------------------------------------

std::string EnvironmentLine() {
#if defined(__clang__)
  const std::string compiler = "Clang " + std::string(__clang_version__);
#elif defined(__GNUC__)
  const std::string compiler = "GCC " + std::string(__VERSION__);
#elif defined(_MSC_VER)
  const std::string compiler = "MSVC " + std::to_string(_MSC_VER);
#else
  const std::string compiler = "unknown";
#endif
  std::string line = compiler + " | C++" + std::to_string(__cplusplus / 100 % 100) + " | " +
                     std::to_string(sizeof(void*) * 8) + "-bit | " +
                     std::to_string(std::thread::hardware_concurrency()) + " hw threads";
#if defined(NDEBUG)
  line += " | NDEBUG";
#endif
  return line;
}

void PrintTable() {
  std::cout << "suite            case                                                  value  unit\n";
  std::cout << "-------------------------------------------------------------------------------\n";
  for (const Measurement& m : Results()) {
    std::cout << std::left << std::setw(17) << m.suite << std::setw(48) << m.name << std::right
              << std::setw(9) << std::fixed << std::setprecision(2) << m.value << "  " << m.unit
              << '\n';
  }
}

void PrintCsv() {
  std::cout << "suite,case,value,unit,ops\n";
  for (const Measurement& m : Results()) {
    std::cout << m.suite << ',' << '"' << m.name << '"' << ',' << std::fixed
              << std::setprecision(3) << m.value << ',' << m.unit << ',' << m.ops << '\n';
  }
}

}  // namespace

int main(int argc, char** argv) {
  bool csv = false;
  std::string filter;
  std::vector<std::string> skip;
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg = argv[i];
    if (arg == "--csv") {
      csv = true;
    } else if (arg == "--filter" && i + 1 < argc) {
      filter = argv[++i];
    } else if (arg.rfind("--skip=", 0) == 0) {
      std::string list(arg.substr(7));
      std::size_t start = 0;
      while (start <= list.size()) {
        const std::size_t comma = list.find(',', start);
        skip.push_back(list.substr(start, comma == std::string::npos ? std::string::npos
                                                                     : comma - start));
        if (comma == std::string::npos) break;
        start = comma + 1;
      }
    } else if (arg == "--help") {
      std::cout << "usage: cs106l_bench [--csv] [--filter=<suite>] [--skip=<a,b>]\n";
      return 0;
    } else {
      std::cerr << "unknown argument: " << arg << "\n";
      return 2;
    }
  }

  const auto want = [&](std::string_view suite) {
    if (!filter.empty() && suite.find(filter) == std::string_view::npos) return false;
    for (const std::string& skipped : skip) {
      if (!skipped.empty() && suite.find(skipped) != std::string_view::npos) return false;
    }
    return true;
  };

  if (want("sequence")) BenchSequenceTraversal();
  if (want("front-insert")) BenchFrontInsertion();
  if (want("lookup")) BenchLookup();
  if (want("growth")) BenchVectorGrowth();
  if (want("noexcept-move")) BenchNoexceptMove();
  if (want("string")) BenchStringCopy();
  if (want("sort")) BenchSort();
  if (want("facts")) ReportFacts();

  // Environment goes to stderr so --csv stdout stays machine-parseable.
  std::cerr << "cs106l_bench: " << EnvironmentLine() << '\n';
  if (csv) {
    PrintCsv();
  } else {
    std::cout << EnvironmentLine() << "\n\n";
    PrintTable();
    std::cout << "\nmin of 5 runs; inputs built outside the timed region; "
                 "numbers are machine-specific.\n";
  }
  return 0;
}
