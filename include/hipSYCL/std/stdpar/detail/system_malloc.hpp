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
#ifndef HIPSYCL_PSTL_SYSTEM_MALLOC_HPP
#define HIPSYCL_PSTL_SYSTEM_MALLOC_HPP

#include <cstddef>
#include <cstdlib>

#ifdef _WIN32
#include <malloc.h>
#ifdef _DEBUG
#include <crtdbg.h>
#endif
#else
#include <unistd.h>

extern "C" void *__libc_malloc(size_t);
extern "C" void __libc_free(void*);
#endif

// Memory management functions of the C runtime that remain available
// when malloc() and friends are replaced by stdpar.
namespace hipsycl::stdpar::detail {

#ifdef _WIN32

inline void* system_malloc(std::size_t n) {
#ifdef _DEBUG
  // The debug runtime adds a header to all allocations
  return _malloc_dbg(n, _NORMAL_BLOCK, nullptr, 0);
#else
  return _malloc_base(n);
#endif
}

inline void system_free(void* ptr) {
#ifdef _DEBUG
  _free_dbg(ptr, _NORMAL_BLOCK);
#else
  _free_base(ptr);
#endif
}

// Unlike on other platforms, aligned allocations must not be passed to free()
inline void* system_aligned_malloc(std::size_t alignment, std::size_t n) {
  return _aligned_malloc(n, alignment);
}

inline void system_aligned_free(void* ptr) {
  _aligned_free(ptr);
}

inline std::size_t get_page_size() {
  return 4096;
}

#else

inline void* system_malloc(std::size_t n) {
  return __libc_malloc(n);
}

inline void system_free(void* ptr) {
  __libc_free(ptr);
}

inline void* system_aligned_malloc(std::size_t alignment, std::size_t n) {
  void *ptr = nullptr;
  posix_memalign(&ptr, alignment, n);
  return ptr;
}

inline void system_aligned_free(void* ptr) {
  __libc_free(ptr);
}

inline std::size_t get_page_size() {
  return static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
}

#endif

}

#endif
