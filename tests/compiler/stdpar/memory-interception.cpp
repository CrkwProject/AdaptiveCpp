// RUN: %acpp %s -o %t --acpp-targets=generic --acpp-stdpar --acpp-stdpar-unconditional-offload \
// RUN:   -D_GLIBCXX_USE_TBB_PAR_BACKEND=0
// RUN: %t | FileCheck %s
// RUN: %acpp %s -o %t --acpp-targets=generic -O3 --acpp-stdpar --acpp-stdpar-unconditional-offload \
// RUN:   -D_GLIBCXX_USE_TBB_PAR_BACKEND=0
// RUN: %t | FileCheck %s

// Test a regular application that accesses memory from new, malloc and the
// containers of the standard library in offloaded algorithms.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <execution>
#include <memory>
#include <new>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

struct alignas(256) overaligned {
  int value;
};

int throw_after_offload(std::vector<int>& data) {
  std::string message(100, 'x');
  std::for_each(std::execution::par_unseq, data.begin(), data.end(),
                [](int& x) { x *= 2; });
  if(data[1] == 2)
    throw std::runtime_error{message + std::to_string(data[2])};
  return 0;
}

int main() {
  // Show the progress if the application crashes or hangs
  std::setvbuf(stdout, nullptr, _IONBF, 0);

  // CHECK: vector: 499500
  std::vector<int> data(1000);
  std::iota(data.begin(), data.end(), 0);
  std::printf("vector: %d\n",
              std::reduce(std::execution::par_unseq, data.begin(), data.end(), 0));

  // CHECK: exception: 101 4
  try {
    throw_after_offload(data);
  } catch(const std::exception& e) {
    std::string what = e.what();
    std::printf("exception: %d %c\n", static_cast<int>(what.size()), what.back());
  }

  // CHECK: indirect: 7
  auto value = std::make_unique<int>(3);
  std::vector<int*> pointers(100, value.get());
  std::vector<int> out(100);
  std::transform(std::execution::par_unseq, pointers.begin(), pointers.end(),
                 out.begin(), [](int* p) { return *p + 4; });
  std::printf("indirect: %d\n", out[99]);

  // CHECK: malloc: 5 5
  int* c_memory = static_cast<int*>(std::malloc(1000 * sizeof(int)));
  std::fill(std::execution::par_unseq, c_memory, c_memory + 1000, 5);
  std::printf("malloc: %d %d\n", c_memory[0], c_memory[999]);
  std::free(c_memory);
  std::free(nullptr);

  // CHECK: overaligned: 0 9
  bool is_aligned = true;
  for(int i = 1; i < 50; ++i) {
    auto ptr = std::make_unique<overaligned[]>(i);
    if(reinterpret_cast<std::uintptr_t>(ptr.get()) % 256 != 0)
      is_aligned = false;
  }
  overaligned* aligned = new overaligned[64];
  std::for_each(std::execution::par_unseq, aligned, aligned + 64,
                [](overaligned& x) { x.value = 9; });
  std::printf("overaligned: %d %d\n",
              is_aligned ? static_cast<int>(
                  reinterpret_cast<std::uintptr_t>(aligned) % 256) : -1,
              aligned[63].value);
  delete[] aligned;

  // CHECK: nothrow: 6
  int* nothrow = new(std::nothrow) int[10];
  std::fill(std::execution::par_unseq, nothrow, nothrow + 10, 6);
  std::printf("nothrow: %d\n", nothrow[9]);
  delete[] nothrow;

  // Memory that passes between the application and the standard library
  // CHECK: library: 1000 v999
  std::unordered_map<int, std::string> map;
  for(int i = 0; i < 1000; ++i) {
    std::ostringstream stream;
    stream << "v" << i;
    map[i] = stream.str();
  }
  std::printf("library: %d %s\n", static_cast<int>(map.size()), map[999].c_str());

  // CHECK: threads: 4000
  std::vector<std::thread> threads;
  std::vector<int> results(4);
  for(int t = 0; t < 4; ++t)
    threads.emplace_back([&results, t] {
      for(int i = 0; i < 10; ++i) {
        std::vector<int> local(1000, 1);
        results[t] = std::reduce(std::execution::par_unseq, local.begin(),
                                 local.end(), 0);
      }
    });
  for(auto& thread : threads)
    thread.join();
  std::printf("threads: %d\n", std::accumulate(results.begin(), results.end(), 0));
}
