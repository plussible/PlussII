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
#include <iostream>
#include <typeinfo>
#include <string>
#include <vector>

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
