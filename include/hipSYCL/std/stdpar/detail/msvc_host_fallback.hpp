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
#ifndef HIPSYCL_PSTL_MSVC_HOST_FALLBACK_HPP
#define HIPSYCL_PSTL_MSVC_HOST_FALLBACK_HPP

#include "execution_fwd.hpp"

// Requires that <execution> has already been included.
namespace hipsycl::stdpar {

// The Microsoft STL accepts all types as policies that provide the
// members of its own policies.
struct par_unseq_host_fallback_policy : public par_unseq {};
struct par_host_fallback_policy : public par {};

inline constexpr par_unseq_host_fallback_policy par_unseq_host_fallback {};
inline constexpr par_host_fallback_policy par_host_fallback {};

}

#endif
