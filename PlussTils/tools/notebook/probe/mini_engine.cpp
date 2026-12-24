// A temporary probe: does a C++ exception thrown by a cell reach the program that runs the cell, on Windows?
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Interpreter/Interpreter.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/Support/DynamicLibrary.h>
#include <llvm/ExecutionEngine/SectionMemoryManager.h>
#include <llvm/ExecutionEngine/Orc/RTDyldObjectLinkingLayer.h>
#include <windows.h>
#include <iostream>
#include <typeinfo>
#include <string>
#include <vector>

struct Manager : llvm::SectionMemoryManager {
  uint8_t* allocateCodeSection(uintptr_t size, unsigned align, unsigned id, llvm::StringRef name) override {
    auto* p = SectionMemoryManager::allocateCodeSection(size, align, id, name);
    std::cerr << "code " << name.str() << " size " << size << " at " << (void*)p << std::endl;
    return p;
  }
  uint8_t* allocateDataSection(uintptr_t size, unsigned align, unsigned id, llvm::StringRef name, bool ro) override {
    auto* p = SectionMemoryManager::allocateDataSection(size, align, id, name, ro);
    std::cerr << "data " << name.str() << " size " << size << " at " << (void*)p << (ro ? " ro" : " rw") << std::endl;
    return p;
  }
  void registerEHFrames(uint8_t* addr, uint64_t load, size_t size) override {
    std::cerr << "registerEHFrames " << (void*)addr << " size " << size << std::endl;
  }
};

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
  auto interpreter = clang::Interpreter::create(std::move(*compiler), [] {
    auto builder = std::make_unique<llvm::orc::LLJITBuilder>();
    builder->setObjectLinkingLayerCreator([](llvm::orc::ExecutionSession& es, const llvm::Triple&) -> llvm::Expected<std::unique_ptr<llvm::orc::ObjectLayer>> {
      return std::make_unique<llvm::orc::RTDyldObjectLinkingLayer>(es, [] { return std::make_unique<Manager>(); });
    });
    return builder;
  }());
  if (!interpreter) { llvm::errs() << "interpreter: " << llvm::toString(interpreter.takeError()) << "\n"; return 1; }
  {
    auto jit = (*interpreter)->getExecutionEngine();
    if (jit) {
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
