/*
 * This file is part of AdaptiveCpp, an implementation of SYCL and C++ standard
 * parallelism for CPUs and GPUs.
 *
 * Copyright The AdaptiveCpp Contributors
 *
 * AdaptiveCpp is released under the BSD 2-Clause "Simplified" License.
 * See file LICENSE in the project root for full license details.
 */
// SPDX-License-Identifier: BSD-2-Clause

// Tests that multiple instances of the same application can run the same kernel
// while other instances still have the JIT-compiled kernel loaded. All instances
// share one JIT cache, and Windows does not allow replacing loaded libraries.

#include <cstdlib>
#include <iostream>
#include <string>

#include <sycl/sycl.hpp>

static bool run_kernel() {
  constexpr std::size_t size = 1024;
  sycl::queue q{sycl::property::queue::in_order{}};
  int *data = sycl::malloc_shared<int>(size, q);
  q.parallel_for(sycl::range{size}, [=](sycl::id<1> idx) {
     data[idx] = static_cast<int>(idx[0]) + 1;
   }).wait();

  bool correct = true;
  for (std::size_t i = 0; i < size; ++i)
    if (data[i] != static_cast<int>(i) + 1)
      correct = false;
  sycl::free(data, q);
  return correct;
}

int main(int argc, char **argv) {
  // Each instance runs the kernel, and then starts the next one while still
  // having the kernel loaded.
  const int remaining_instances = argc > 1 ? std::atoi(argv[1]) : 3;

  if (!run_kernel()) {
    std::cerr << "Incorrect kernel result" << std::endl;
    return EXIT_FAILURE;
  }

  if (remaining_instances > 1) {
    std::string command = "\"" + std::string{argv[0]} + "\" " +
                          std::to_string(remaining_instances - 1);
#ifdef _WIN32
    // cmd.exe strips the outermost quotes
    command = "\"" + command + "\"";
#endif
    if (int ret = std::system(command.c_str())) {
      std::cerr << "Nested instance failed with " << ret << std::endl;
      return EXIT_FAILURE;
    }
  } else {
    std::cout << "All instances succeeded" << std::endl;
  }
  return EXIT_SUCCESS;
}
