#include "test_framework.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace testfw {
namespace {

constexpr const char* kGreen = "\033[32m";
constexpr const char* kRed = "\033[31m";
constexpr const char* kYellow = "\033[33m";
constexpr const char* kReset = "\033[0m";

bool ColorEnabled() {
#ifdef _WIN32
  return false;  // Windows consoles need extra setup before ANSI works.
#else
  return true;
#endif
}

void Print(const std::string& text) { std::cout << text << '\n'; }

// Groups failures by (suite, name) so the summary tells you where to look.
struct Failure {
  std::string test;
  std::string message;
};

}  // namespace

std::vector<TestCase>& Registry() {
  static std::vector<TestCase> registry;
  return registry;
}

Registrar::Registrar(const char* suite, const char* name, std::function<void()> body) {
  Registry().push_back(TestCase{suite, name, std::move(body)});
}

void Fail(const char* file, int line, const std::string& message) {
  std::ostringstream os;
  os << file << ':' << line << ": " << message;
  throw AssertionFailure(os.str());
}

int RunAll(int argc, char** argv) {
  std::string filter;
  bool list_only = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--list") {
      list_only = true;
    } else if (arg == "--filter" && i + 1 < argc) {
      filter = argv[++i];
    } else if (arg.rfind("--filter=", 0) == 0) {
      filter = arg.substr(std::strlen("--filter="));
    } else {
      std::cerr << "unknown argument: " << arg
                << "\nusage: " << argv[0] << " [--list] [--filter=<substring>]\n";
      return 2;
    }
  }

  auto& registry = Registry();
  std::stable_sort(registry.begin(), registry.end(),
                   [](const TestCase& a, const TestCase& b) {
                     return a.suite != b.suite ? a.suite < b.suite : a.name < b.name;
                   });

  std::vector<Failure> failures;
  int run = 0;
  int skipped = 0;
  const auto start = std::chrono::steady_clock::now();

  for (const auto& test : registry) {
    const std::string full_name = test.suite + "." + test.name;
    if (list_only) {
      Print(full_name);
      continue;
    }
    if (!filter.empty() && full_name.find(filter) == std::string::npos) {
      ++skipped;
      continue;
    }
    ++run;
    Print(std::string("[ RUN      ] ") + full_name);
    const auto test_start = std::chrono::steady_clock::now();
    try {
      test.body();
      const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now() - test_start)
                          .count();
      Print(std::string(ColorEnabled() ? kGreen : "") + "[       OK ] " + full_name + " (" +
            std::to_string(ms) + " ms)" + (ColorEnabled() ? kReset : ""));
    } catch (const AssertionFailure& e) {
      failures.push_back({full_name, e.what()});
      Print(std::string(ColorEnabled() ? kRed : "") + "[  FAILED  ] " + full_name +
            (ColorEnabled() ? kReset : ""));
      Print("    " + std::string(e.what()));
    } catch (const std::exception& e) {
      failures.push_back({full_name, std::string("unexpected exception: ") + e.what()});
      Print(std::string(ColorEnabled() ? kRed : "") + "[  FAILED  ] " + full_name +
            (ColorEnabled() ? kReset : ""));
      Print("    unexpected exception: " + std::string(e.what()));
    } catch (...) {
      failures.push_back({full_name, "unexpected non-std exception"});
      Print(std::string(ColorEnabled() ? kRed : "") + "[  FAILED  ] " + full_name +
            (ColorEnabled() ? kReset : ""));
    }
  }

  if (list_only) return 0;

  const auto total_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - start)
                            .count();
  Print("");
  Print("[==========] " + std::to_string(run) + " tests ran. (" + std::to_string(total_ms) +
        " ms total)");
  if (skipped > 0) {
    Print(std::string(ColorEnabled() ? kYellow : "") + "[  SKIPPED ] " + std::to_string(skipped) +
          " tests filtered out." + (ColorEnabled() ? kReset : ""));
  }
  if (failures.empty()) {
    Print(std::string(ColorEnabled() ? kGreen : "") + "[  PASSED  ] " + std::to_string(run) +
          " tests." + (ColorEnabled() ? kReset : ""));
    return 0;
  }

  Print(std::string(ColorEnabled() ? kRed : "") + "[  FAILED  ] " +
        std::to_string(failures.size()) + " of " + std::to_string(run) + " tests:" +
        (ColorEnabled() ? kReset : ""));
  for (const auto& failure : failures) {
    Print("  " + failure.test);
  }
  return 1;
}

}  // namespace testfw
