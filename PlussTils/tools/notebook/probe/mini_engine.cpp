// A temporary probe: does a C++ exception thrown by a cell reach the program that runs the cell, on Windows?
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Interpreter/Interpreter.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/Support/DynamicLibrary.h>
#include <llvm/ExecutionEngine/JITEventListener.h>
#include <llvm/ExecutionEngine/RuntimeDyld.h>
#include <llvm/ExecutionEngine/RTDyldMemoryManager.h>
#include <llvm/ExecutionEngine/Orc/RTDyldObjectLinkingLayer.h>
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
// The memory cells' code and data go in. The exception handler's address sits in a cell's unwind data as a 32-bit offset
// from the cell's base, so the code must lie below the runtime that holds the handler, within 4 GB of it.
struct Arena {
  uint8_t* base = nullptr;
  size_t size = 0;
  size_t code_used = 0, code_committed = 0, data_used = 0, data_committed = 0, half = 0;
  Arena() {
    auto handler = reinterpret_cast<uintptr_t>(GetProcAddress(GetModuleHandleA("vcruntime140_1.dll"), "__CxxFrameHandler4"));
    size = size_t(256) << 20;
    half = size / 2;
    for (uintptr_t at = (handler - (size_t(512) << 20)) & ~uintptr_t(0xFFFF); at > handler - (size_t(3500) << 20); at -= size_t(16) << 20) {
      base = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(at), size, MEM_RESERVE, PAGE_EXECUTE_READWRITE));
      if (base) break;
    }
    std::cerr << "arena " << (void*)base << " handler " << (void*)handler << std::endl;
  }
  // Code goes in the lower half and data in the upper, so that an object's lowest section, the image base the linker
  // measures its 32-bit offsets from, is always code: no type description can sit at offset 0, which the runtime reads as
  // "no type" (catch anything).
  uint8_t* take(size_t bytes, size_t align, bool code) {
    size_t& used = code ? code_used : data_used;
    size_t& committed = code ? code_committed : data_committed;
    uint8_t* region = base + (code ? 0 : half);
    used = (used + align - 1) & ~(align - 1);
    if (!base || used + bytes > half) return nullptr;
    uint8_t* at = region + used;
    used += bytes;
    if (used > committed) {
      size_t want = (used + 0xFFFF) & ~size_t(0xFFFF);
      VirtualAlloc(region + committed, want - committed, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
      committed = want;
    }
    return at;
  }
};
Arena& arena() { static Arena a; return a; }

struct Near : llvm::RTDyldMemoryManager {
  uint8_t* allocateCodeSection(uintptr_t size, unsigned align, unsigned, llvm::StringRef) override { return arena().take(size, align ? align : 16, true); }
  uint8_t* allocateDataSection(uintptr_t size, unsigned align, unsigned, llvm::StringRef, bool) override { return arena().take(size, align ? align : 16, false); }
  bool finalizeMemory(std::string* = nullptr) override { return false; }
  void registerEHFrames(uint8_t*, uint64_t, size_t) override {}
  void deregisterEHFrames() override {}
};

struct Windows : clang::Interpreter {
  Windows(std::unique_ptr<clang::CompilerInstance> ci, llvm::Error& err, std::unique_ptr<llvm::orc::LLJITBuilder> builder)
      : clang::Interpreter(std::move(ci), err, std::move(builder)) {}
};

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
  {
    auto* ti = static_cast<uint32_t*>(info);  // attributes, unwind, forward compat, catchable array (offsets from base)
    std::cerr << "throw: base " << (void*)base << " object " << object << " attrs " << ti[0] << " unwind " << ti[1] << " array " << ti[3] << std::endl;
    std::cerr << "  object bytes " << *reinterpret_cast<int32_t*>(object) << std::endl;
    auto* array = reinterpret_cast<int32_t*>(base + ti[3]);
    for (int i = 0; i < array[0] && i < 6; ++i) {
      auto* ct = reinterpret_cast<int32_t*>(base + array[1 + i]);  // properties, type, this-displacement (3), size, copy
      auto* type = reinterpret_cast<const char*>(base + ct[1]);
      std::cerr << "  catchable " << i << ": props " << ct[0] << " type@" << (void*)type << " name " << (type + 16) << " size " << ct[5] << " copy " << ct[6] << std::endl;
    }
  }
  {
    CONTEXT ctx;
    RtlCaptureContext(&ctx);
    DWORD64 image = 0;
    PVOID data = nullptr;
    DWORD64 establisher = 0;
    for (int hop = 0; hop < 3; ++hop) {
      PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(ctx.Rip, &image, nullptr);
      if (!rf) { std::cerr << "  no function entry for " << (void*)ctx.Rip << std::endl; break; }
      DWORD64 rbp_before = ctx.Rbp, rsp_before = ctx.Rsp;
      RtlVirtualUnwind(UNW_FLAG_EHANDLER, image, ctx.Rip, rf, &ctx, &data, &establisher, nullptr);
      std::cerr << "  unwind hop " << hop << ": image " << (void*)image << " fn [" << rf->BeginAddress << "," << rf->EndAddress << ") establisher " << (void*)establisher
                << " rbp " << (void*)rbp_before << " rsp " << (void*)rsp_before << std::endl;
    }
  }
  ULONG_PTR args[4] = {0x19930520, reinterpret_cast<ULONG_PTR>(object), reinterpret_cast<ULONG_PTR>(info), static_cast<ULONG_PTR>(base)};
  RaiseException(0xE06D7363, EXCEPTION_NONCONTINUABLE, 4, args);
  std::abort();
}

extern "C" EXCEPTION_DISPOSITION __cdecl pluss_frame_handler(EXCEPTION_RECORD* record, void* rn, CONTEXT* context, DISPATCHER_CONTEXT* dc) {
  using Real = EXCEPTION_DISPOSITION(__cdecl*)(EXCEPTION_RECORD*, void*, CONTEXT*, DISPATCHER_CONTEXT*);
  static Real real = reinterpret_cast<Real>(GetProcAddress(GetModuleHandleA("vcruntime140.dll"), "__CxxFrameHandler3"));
  bool cxx = record->ExceptionCode == 0xE06D7363;
  if (cxx) {
    std::cerr << "  handler: flags " << record->ExceptionFlags << " rn-arg " << rn << " dc.Establisher " << (void*)dc->EstablisherFrame << " control pc " << (void*)dc->ControlPc
              << " image " << (void*)dc->ImageBase << " ctx.rsp " << (void*)context->Rsp << " ctx.rbp " << (void*)context->Rbp << " ptr-to-rn? " << (void*)(rn ? *(uintptr_t*)rn : 0) << std::endl;
  }
  auto result = real(record, rn, context, dc);
  if (cxx) std::cerr << "  handler returned " << result << std::endl;
  return result;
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
    for (size_t i = 0; i < count; ++i) {
      uint64_t where = lowest;  // placeholder so the dump can name the base once it is chosen
      (void)where;
    }
    uint64_t candidates[] = {lowest};
    for (uint64_t base : candidates) {
      bool ok = count > 0;
      for (size_t i = 0; i < count; ++i) { uint64_t b = base + entries[3 * i]; if (b < text || b >= text + text_size) std::cerr << "note: entry " << i << " lies outside .text" << std::endl; }
      ok = count > 0;
      for (size_t i = 0; i < count && ok; ++i) {
        uint64_t b = base + entries[3 * i], e = base + entries[3 * i + 1];
        ok = true;
      }
      std::cerr << "base " << (void*)base << (ok ? " fits" : " does not fit") << std::endl;
      if (ok) {
        {
          std::lock_guard<std::mutex> lock(g_ranges_mutex);
          for (const auto& section : obj.sections()) {
            uint64_t at = info.getSectionLoadAddress(section);
            if (at && section.getSize()) g_ranges.push_back({at, at + section.getSize(), base});
          }
        }
        for (size_t i = 0; i < count; ++i) {
          const uint8_t* u = reinterpret_cast<const uint8_t*>(base + entries[3 * i + 2]);
          std::cerr << "fn " << i << " [" << entries[3 * i] << "," << entries[3 * i + 1] << ") unwind@" << entries[3 * i + 2]
                    << " ver/flags " << int(u[0] & 7) << "/" << int(u[0] >> 3) << " prolog " << int(u[1]) << " codes " << int(u[2])
                    << " frame " << int(u[3] & 15) << "/" << int(u[3] >> 4) << " bytes";
          for (int k = 0; k < 40; ++k) std::cerr << ' ' << std::hex << int(u[k]) << std::dec;
          std::cerr << std::endl;
          if ((u[0] >> 3) & 3) {  // has an exception handler: decode the handler data after the codes
            const uint8_t* h = u + 4 + 2 * ((u[2] + 1) & ~1);
            uint32_t handler = *reinterpret_cast<const uint32_t*>(h), data = *reinterpret_cast<const uint32_t*>(h + 4);
            const int32_t* fi = reinterpret_cast<const int32_t*>(base + data);
            std::cerr << "   handler@" << handler << " funcinfo@" << data << ":";
            for (int k = 0; k < 10; ++k) std::cerr << ' ' << fi[k];
            std::cerr << std::endl;
            int tries = fi[3];
            const int32_t* tm = reinterpret_cast<const int32_t*>(base + fi[4]);
            for (int t = 0; t < tries && t < 3; ++t) {
              std::cerr << "   try " << t << ": low " << tm[5 * t] << " high " << tm[5 * t + 1] << " catchhigh " << tm[5 * t + 2] << " n " << tm[5 * t + 3] << std::endl;
              const int32_t* ha = reinterpret_cast<const int32_t*>(base + tm[5 * t + 4]);
              for (int c = 0; c < tm[5 * t + 3] && c < 3; ++c)
                std::cerr << "     catch: adjectives " << ha[5 * c] << " type@" << ha[5 * c + 1] << " obj-offset " << ha[5 * c + 2] << " handler@" << ha[5 * c + 3] << " frame " << ha[5 * c + 4] << std::endl;
            }
          }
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
  auto jit_builder = std::make_unique<llvm::orc::LLJITBuilder>();
  jit_builder->setObjectLinkingLayerCreator([](llvm::orc::ExecutionSession& es, const llvm::Triple&) -> llvm::Expected<std::unique_ptr<llvm::orc::ObjectLayer>> {
    return std::make_unique<llvm::orc::RTDyldObjectLinkingLayer>(es, [] { return std::make_unique<Near>(); });
  });
  llvm::Error make_error = llvm::Error::success();
  auto made = std::make_unique<Windows>(std::move(*compiler), make_error, std::move(jit_builder));
  if (make_error) { llvm::errs() << "interpreter: " << llvm::toString(std::move(make_error)) << "\n"; return 1; }
  auto& interpreter = *made;
  
  {
    auto jit = interpreter.getExecutionEngine();
    if (jit) {
      static_cast<llvm::orc::RTDyldObjectLinkingLayer&>(jit->getObjLinkingLayer()).registerJITEventListener(g_unwind);
      void* vt = *reinterpret_cast<void**>(const_cast<std::type_info*>(&typeid(int)));
      llvm::orc::SymbolMap map;
      map[jit->mangleAndIntern("??_7type_info@@6B@")] = {llvm::orc::ExecutorAddr::fromPtr(vt), llvm::JITSymbolFlags::Exported};
      map[jit->mangleAndIntern("__CxxFrameHandler3")] = {llvm::orc::ExecutorAddr::fromPtr(&pluss_frame_handler), llvm::JITSymbolFlags::Exported};
      map[jit->mangleAndIntern("_CxxThrowException")] = {llvm::orc::ExecutorAddr::fromPtr(&pluss_cxx_throw), llvm::JITSymbolFlags::Exported};
      if (auto e = jit->getMainJITDylib().define(llvm::orc::absoluteSymbols(std::move(map)))) llvm::errs() << "define: " << llvm::toString(std::move(e)) << "\n";
    } else llvm::errs() << "no jit\n";
  }
  std::cerr << "engine ready" << std::endl;
  for (std::string line; std::getline(std::cin, line);) {
    if (line.empty()) continue;
    if (line.rfind("%lib ", 0) == 0) { if (auto e = interpreter.LoadDynamicLibrary(line.substr(5).c_str())) llvm::errs() << "lib error " << line << ": " << llvm::toString(std::move(e)) << "\n"; continue; }
    try {
      if (auto e = interpreter.ParseAndExecute(line)) llvm::errs() << "error: " << llvm::toString(std::move(e)) << "\n";
      std::cerr << "cell done" << std::endl;
    } catch (const std::exception& e) {
      std::cerr << "CAUGHT " << e.what() << std::endl;
    } catch (...) {
      std::cerr << "CAUGHT unknown" << std::endl;
    }
  }
  return 0;
}
