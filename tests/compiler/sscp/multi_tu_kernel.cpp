
// Inlining the launch code causes the translation units to use different HCF objects
// RUN: %acpp %s -c -o %t.o --acpp-targets=generic -O3 -mllvm -inline-threshold=100000 -DSECOND_TU
// RUN: %acpp %s %t.o -o %t --acpp-targets=generic -O3 -mllvm -inline-threshold=100000
// RUN: rm -rf %t.appdb && mkdir -p %t.appdb
// RUN: env ACPP_APPDB_DIR=%t.appdb ACPP_ADAPTIVITY_LEVEL=0 %t | FileCheck %s
// RUN: env ACPP_APPDB_DIR=%t.appdb ACPP_ADAPTIVITY_LEVEL=1 %t | FileCheck %s

// Tests that a kernel can be launched from multiple translation units
// that each also contain other kernels.

#include <iostream>
#include <sycl/sycl.hpp>
#include "common.hpp"

__attribute__((always_inline)) inline void run_shared(sycl::queue &q, int *data) {
  q.single_task([=]() { data[0] += 1; }).wait();
}

void run_second_tu(sycl::queue &q, int *data);

#ifdef SECOND_TU

void run_second_tu(sycl::queue &q, int *data) {
  run_shared(q, data);
  q.single_task([=]() { data[1] += 20; }).wait();
}

#else

int main() {
  sycl::queue q = get_queue();
  int *data = sycl::malloc_shared<int>(3, q);
  for(int i = 0; i < 3; ++i)
    data[i] = 0;

  run_shared(q, data);
  q.single_task([=]() { data[2] += 300; }).wait();
  run_second_tu(q, data);
  run_shared(q, data);

  // CHECK: 3
  // CHECK: 20
  // CHECK: 300
  for(int i = 0; i < 3; ++i)
    std::cout << data[i] << std::endl;

  sycl::free(data, q);
}

#endif
