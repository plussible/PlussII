// A temporary probe: does a C++ exception thrown by a cell reach the program that runs the cell, on Windows?
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Interpreter/Interpreter.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/Support/DynamicLibrary.h>
#include <llvm/ExecutionEngine/JITEventListener.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/ExecutionEngine/Orc/RTDyldObjectLinkingLayer.h>
#include <windows.h>
#include <algorithm>
#include <iostream>
#include <typeinfo>
#include <string>
#include <vector>

#include <mutex>
#include <vector>
struct Range { uint64_t lo, hi, base; };
std::vector<Range> g_ranges;
std::mutex g_ranges_mutex;

// What cells call for `throw`. The thrown type's description is a table of 32-bit offsets from the base of the module that
// holds it; the system looks that module up by address, and memory the JIT made is no module. The cell's own base is known
// here, so the exception is raised with it, as the runtime does with a module's.
extern "C" void __stdcall pluss_cxx_throw(void* object, void* info) {
  uint64_t base = 0;
  {
    std::lock_guard<std::mutex> lock(g_ranges_mutex);
    for (const auto& r : g_ranges) if (reinterpret_cast<uint64_t>(info) >= r.lo && reinterpret_cast<uint64_t>(info) < r.hi) base = r.base;
  }
  if (base == 0) {
    using Real = void(__stdcall*)(void*, void*);
    static Real real = reinterpret_cast<Real>(GetProcAddress(GetModuleHandleA("vcruntime140.dll"), "_CxxThrowException"));
    real(object, info);
    std::abort();
  }
  ULONG_PTR args[4] = {0x19930520, reinterpret_cast<ULONG_PTR>(object), reinterpret_cast<ULONG_PTR>(info), static_cast<ULONG_PTR>(base)};
  RaiseException(0xE06D7363, EXCEPTION_NONCONTINUABLE, 4, args);
  std::abort();
}

struct Unwind : llvm::JITEventListener {
  void notifyObjectLoaded(ObjectKey, const llvm::object::ObjectFile& obj, const llvm::RuntimeDyld::LoadedObjectInfo& info) override {
    uint64_t text = 0, text_size = 0, pdata = 0, pdata_size = 0;
    uint64_t lowest = ~0ull;
    for (const auto& section : obj.sections()) {
      auto name = section.getName();
      if (!name) { llvm::consumeError(name.takeError()); continue; }
      uint64_t at = info.getSectionLoadAddress(section);
      if (at && at < lowest) lowest = at;
      std::cerr << "section " << name->str() << " at " << (void*)at << " size " << section.getSize() << std::endl;
      if (*name == ".text") { text = at; text_size = section.getSize(); }
      if (*name == ".pdata") { pdata = at; pdata_size = section.getSize(); }
    }
    if (!pdata || !pdata_size) return;
    auto* entries = reinterpret_cast<uint32_t*>(pdata);
    size_t count = pdata_size / 12;
    for (size_t i = 0; i < count && i < 2; ++i) std::cerr << "pdata " << i << ": " << entries[3 * i] << " " << entries[3 * i + 1] << " " << entries[3 * i + 2] << std::endl;
    uint64_t candidates[] = {lowest, text, pdata};
    for (uint64_t base : candidates) {
      bool ok = count > 0;
      for (size_t i = 0; i < count && ok; ++i) {
        uint64_t b = base + entries[3 * i], e = base + entries[3 * i + 1];
        ok = b >= text && e <= text + text_size && b < e;
      }
      std::cerr << "base " << (void*)base << (ok ? " fits" : " does not fit") << std::endl;
      if (ok) {
        {
          uint64_t hi = lowest;
          for (const auto& section : obj.sections()) hi = std::max<uint64_t>(hi, info.getSectionLoadAddress(section) + section.getSize());
          std::lock_guard<std::mutex> lock(g_ranges_mutex);
          g_ranges.push_back({lowest, hi, base});
        }
        BOOLEAN done = RtlAddFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(pdata), static_cast<DWORD>(count), base);
        std::cerr << "RtlAddFunctionTable " << (int)done << " entries " << count << std::endl;
        return;
      }
    }
  }
  void notifyFreeingObject(ObjectKey) override {}
};
Unwind g_unwind;

int main(int argc, const char** argv) {
  llvm::sys::DynamicLibrary::AddSymbol("??_7type_info@@6B@", *reinterpret_cast<void**>(const_cast<std::type_info*>(&typeid(int))));
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();
  std::vector<const char*> args;
  for (int i = 1; i < argc; ++i) if (std::string(argv[i]) != "-Xcc") args.push_back(argv[i]);
  clang::IncrementalCompilerBuilder builder;
  builder.SetCompilerArgs(args);
  auto compiler = builder.CreateCpp();
  if (!compiler) { llvm::errs() << "compiler: " << llvm::toString(compiler.takeError()) << "\n"; return 1; }
  auto interpreter = clang::Interpreter::create(std::move(*compiler));
  if (!interpreter) { llvm::errs() << "interpreter: " << llvm::toString(interpreter.takeError()) << "\n"; return 1; }
  {
    auto jit = (*interpreter)->getExecutionEngine();
    if (jit) {
      static_cast<llvm::orc::RTDyldObjectLinkingLayer&>(jit->getObjLinkingLayer()).registerJITEventListener(g_unwind);
      void* vt = *reinterpret_cast<void**>(const_cast<std::type_info*>(&typeid(int)));
      llvm::orc::SymbolMap map;
      map[jit->mangleAndIntern("??_7type_info@@6B@")] = {llvm::orc::ExecutorAddr::fromPtr(vt), llvm::JITSymbolFlags::Exported};
      map[jit->mangleAndIntern("_CxxThrowException")] = {llvm::orc::ExecutorAddr::fromPtr(&pluss_cxx_throw), llvm::JITSymbolFlags::Exported};
      if (auto e = jit->getMainJITDylib().define(llvm::orc::absoluteSymbols(std::move(map)))) llvm::errs() << "define: " << llvm::toString(std::move(e)) << "\n";
    } else llvm::errs() << "no jit\n";
  }
  std::cerr << "engine ready" << std::endl;
  for (std::string line; std::getline(std::cin, line);) {
    if (line.empty()) continue;
    if (line.rfind("%lib ", 0) == 0) { if (auto e = (*interpreter)->LoadDynamicLibrary(line.substr(5).c_str())) llvm::errs() << "lib error " << line << ": " << llvm::toString(std::move(e)) << "\n"; continue; }
    try {
      if (auto e = (*interpreter)->ParseAndExecute(line)) llvm::errs() << "error: " << llvm::toString(std::move(e)) << "\n";
      std::cerr << "cell done" << std::endl;
    } catch (const std::exception& e) {
      std::cerr << "CAUGHT " << e.what() << std::endl;
    } catch (...) {
      std::cerr << "CAUGHT unknown" << std::endl;
    }
  }
  return 0;
}
