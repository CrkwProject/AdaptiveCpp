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
#ifndef HIPSYCL_LLVMUTILS_HPP
#define HIPSYCL_LLVMUTILS_HPP

#include <llvm/ADT/StringRef.h>
#include <llvm/ADT/Twine.h>
#include <llvm/IR/Comdat.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/Module.h>
#if LLVM_VERSION_MAJOR >= 17
#include <llvm/TargetParser/Triple.h>
#else
#include <llvm/ADT/Triple.h>
#endif
#if LLVM_VERSION_MAJOR < 16
#define IS_OPAQUE(pointer) (pointer->isOpaquePointerTy())
#define HAS_TYPED_PTR 1
#else
#define IS_OPAQUE(pointer) constexpr(true || pointer) /* Use `pointer` to silence warnings */
#define HAS_TYPED_PTR 0
#endif

namespace hipsycl::llvmutils {

inline bool starts_with(llvm::StringRef String, llvm::StringRef Prefix) {
#if LLVM_VERSION_MAJOR < 18
  return String.startswith(Prefix);
#else
  return String.starts_with(Prefix);
#endif
}

inline bool ends_with(llvm::StringRef String, llvm::StringRef Prefix) {
#if LLVM_VERSION_MAJOR < 18
  return String.endswith(Prefix);
#else
  return String.ends_with(Prefix);
#endif
}

inline auto makeInsertionPoint(llvm::Instruction *InsertionPt) {
#if LLVM_VERSION_MAJOR < 20
  return InsertionPt;
#else
  return InsertionPt->getIterator();
#endif
}

inline llvm::Instruction *getNextNonDebugInstruction(llvm::Instruction *I) {
#if LLVM_VERSION_MAJOR < 22
  return I->getNextNonDebugInstruction();
#else
  return I->getNextNode();
#endif
}

// Puts the function into its own COMDAT, such that the linker can merge or discard it
// independently of functions with other names. On COFF, this is also required for
// all function definitions that may exist in multiple translation units.
inline void assignOwnComdat(llvm::Function *F) {
  llvm::Module *M = F->getParent();
  if (F->isDeclarationForLinker() || F->hasLocalLinkage() ||
      !llvm::Triple(M->getTargetTriple()).supportsCOMDAT())
    return;
  F->setComdat(M->getOrInsertComdat(F->getName()));
}

// Renames the function and, if it is part of a COMDAT, also changes the COMDAT.
// Otherwise, the linker might discard the function in favor of one that still
// uses the original name.
inline void renameFunction(llvm::Function *F, const llvm::Twine &NewName) {
  bool HasComdat = F->hasComdat();
  F->setName(NewName);
  if (HasComdat)
    assignOwnComdat(F);
}
} // namespace hipsycl::llvmutils

#endif // HIPSYCL_LLVMUTILS_HPP
