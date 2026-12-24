// A temporary probe: does a C++ exception thrown by a cell reach the program that runs the cell, on Windows?
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Interpreter/Interpreter.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/Support/DynamicLibrary.h>
#include <iostream>
#include <typeinfo>
#include <string>
#include <vector>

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
