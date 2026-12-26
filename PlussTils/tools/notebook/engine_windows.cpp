// The PlussII notebook engine on Windows: clang's incremental interpreter, as the engine of the other systems (engine.cpp),
// and it does the same for a notebook: an error a cell throws and does not catch is reported and the engine carries on, a
// cell can catch what it throws, and Stop ends a running cell with everything earlier cells made still there.
//
// What Windows needs that the other systems do not:
//   - The JIT's code has to be known to the system's unwinder, or no exception can pass through a cell (or be caught in
//     one). Each object the JIT loads has its function tables registered, and its code and data are placed so that the
//     32-bit offsets the exception tables are made of (from the object's lowest section) are valid: code below data, and no
//     type description at offset 0, which the runtime reads as "no type".
//   - `throw` in a cell is raised with the object's own base, as the ORC runtime of LLVM does, because the system finds the
//     base of a thrown type's description from the module that holds it and JIT memory is no module.
//   - Stop is a Win32 event the kernel sets (as Jupyter does for Python kernels on Windows). A thread here waits for it
//     and, when the cell runs code of the JIT's own, returns the cell's thread to the line that started the cell.
//
// It reads what the kernel sends one line at a time: "%lib <path>" loads a DLL, "%userlib <key> <path>" loads a DLL of the
// user's own code under a key (the same key again replaces it), anything else is compiled and run. Compiler arguments come
// after the program's name; "-Xcc" before one is accepted and dropped. It is built by build_windows_engine.py against the
// LLVM libraries and shipped with the download.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Interpreter/Interpreter.h>
#include <llvm/ExecutionEngine/JITEventListener.h>
#include <llvm/ExecutionEngine/Orc/Core.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/ExecutionEngine/Orc/RTDyldObjectLinkingLayer.h>
#include <llvm/ExecutionEngine/RTDyldMemoryManager.h>
#include <llvm/ExecutionEngine/RuntimeDyld.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/Module.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/Support/DynamicLibrary.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>

#include <windows.h>
#include <psapi.h>
#include <fcntl.h>
#include <io.h>

#include <cstdint>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <typeinfo>
#include <vector>

namespace {

// What the kernel reads as "the cell threw this": the same markers the prelude's last-resort handler writes.
void report_thrown(const std::string& what) {
  std::cerr << "\x1e<<pluss-uncaught>>" << what << "\x1e<<pluss-uncaught-end>>" << std::endl;
}

bool report_error(llvm::Error error) {
  if (!error) return false;
  llvm::logAllUnhandledErrors(std::move(error), llvm::errs(), "error: ");
  llvm::errs().flush();
  return true;
}

// A library of the user's own code as the JIT sees it: it gives the JIT the library's functions when a cell asks for them,
// and remembers which names it gave, so that loading a newer library under the same key can take them back.
class UserLibrary final : public llvm::orc::DefinitionGenerator {
 public:
  UserLibrary(llvm::sys::DynamicLibrary library, char prefix) : library_(library), prefix_(prefix) {}

  llvm::Error tryToGenerate(llvm::orc::LookupState&, llvm::orc::LookupKind, llvm::orc::JITDylib& dylib,
                            llvm::orc::JITDylibLookupFlags, const llvm::orc::SymbolLookupSet& symbols) override {
    llvm::orc::SymbolMap found;
    for (const auto& entry : symbols) {
      llvm::StringRef text = *entry.first;
      if (prefix_ != '\0' && !text.empty() && text.front() == prefix_) text = text.drop_front();
      if (void* address = library_.getAddressOfSymbol(text.str().c_str())) {
        found[entry.first] = {llvm::orc::ExecutorAddr::fromPtr(address), llvm::JITSymbolFlags::Exported};
        defined_.insert(entry.first);
      }
    }
    if (found.empty()) return llvm::Error::success();
    return dylib.define(llvm::orc::absoluteSymbols(std::move(found)));
  }

  const llvm::orc::SymbolNameSet& defined() const { return defined_; }

 private:
  llvm::sys::DynamicLibrary library_;
  char prefix_;
  llvm::orc::SymbolNameSet defined_;
};

// ---- Where the JIT's code and data go ------------------------------------------------------------------------------
//
// One block of address space, reserved once. Code is in its lower half and data in its upper half: the linker takes the
// lowest section of an object as the base its 32-bit offsets count from, and with code lowest that base is never the start of
// a type's description (which the runtime would read as "catch anything").
struct Arena {
  std::uint8_t* base = nullptr;
  std::size_t half = 0;
  std::size_t used[2] = {0, 0}, committed[2] = {0, 0};

  // The exception tables hold 32-bit offsets, and the runtime's handler and the standard library's type descriptions are in
  // DLLs: the block is placed just below the handler, so that all of them are within reach.
  Arena() {
    half = std::size_t(256) << 20;
    HMODULE runtime = GetModuleHandleA("vcruntime140_1.dll");
    if (runtime == nullptr) runtime = LoadLibraryA("vcruntime140_1.dll");
    const auto handler = reinterpret_cast<std::uintptr_t>(GetProcAddress(runtime, "__CxxFrameHandler4"));
    const std::uintptr_t lowest = handler > (std::size_t(3500) << 20) ? handler - (std::size_t(3500) << 20) : 0;
    for (std::uintptr_t at = (handler - (std::size_t(512) << 20)) & ~std::uintptr_t(0xFFFF); at > lowest && base == nullptr; at -= std::size_t(16) << 20) {
      base = static_cast<std::uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(at), half * 2, MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    }
  }
  // Each half is filled from its top downwards, so that what a later cell links against (an earlier cell's function or table)
  // is always above the later cell's own lowest section, the base its 32-bit offsets are counted from: an offset never
  // comes out negative.
  std::uint8_t* take(std::size_t bytes, std::size_t align, bool code) {
    const int which = code ? 0 : 1;
    if (base == nullptr) return nullptr;
    std::uint8_t* region = base + (code ? 0 : half);
    if (used[which] + bytes + align > half) return nullptr;
    used[which] += bytes;
    std::uint8_t* top = region + half;
    std::uint8_t* at = reinterpret_cast<std::uint8_t*>((reinterpret_cast<std::uintptr_t>(top - used[which])) & ~(std::uintptr_t(align) - 1));
    used[which] = static_cast<std::size_t>(top - at);
    if (used[which] > committed[which]) {
      const std::size_t want = (used[which] + 0xFFFFF) & ~std::size_t(0xFFFFF);
      const std::size_t more = (want > half ? half : want) - committed[which];
      VirtualAlloc(top - (committed[which] + more), more, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
      committed[which] += more;
    }
    return at;
  }
  bool holds(std::uintptr_t address) const {
    return base != nullptr && address >= reinterpret_cast<std::uintptr_t>(base) && address < reinterpret_cast<std::uintptr_t>(base) + half * 2;
  }
};
Arena& arena() {
  static Arena block;
  return block;
}

struct Placement : llvm::RTDyldMemoryManager {
  std::uint8_t* allocateCodeSection(std::uintptr_t size, unsigned align, unsigned, llvm::StringRef) override {
    return arena().take(size, align ? align : 16, true);
  }
  std::uint8_t* allocateDataSection(std::uintptr_t size, unsigned align, unsigned, llvm::StringRef, bool) override {
    return arena().take(size, align ? align : 16, false);
  }
  bool finalizeMemory(std::string* = nullptr) override { return false; }
  void registerEHFrames(std::uint8_t*, std::uint64_t, std::size_t) override {}
  void deregisterEHFrames() override {}
};

// The Interpreter with a JIT of our own (its constructor takes one; `create` does not).
struct Interpreter : clang::Interpreter {
  Interpreter(std::unique_ptr<clang::CompilerInstance> instance, llvm::Error& error, std::unique_ptr<llvm::orc::LLJITBuilder> builder)
      : clang::Interpreter(std::move(instance), error, std::move(builder)) {}
};

// ---- Exceptions in the JIT's code --------------------------------------------------------------------------------------

struct Section {
  std::uint64_t low, high, base;
};
std::vector<Section> g_sections;  // every loaded section and the base of its object
std::mutex g_sections_mutex;

// What a cell calls for `throw`. The description of the thrown type is a table of 32-bit offsets from a base; the system
// finds that base from the module holding the table, and JIT memory is no module, so the cell's own base is passed.
extern "C" void __stdcall pluss_cxx_throw(void* object, void* info) {
  std::uint64_t base = 0;
  {
    std::lock_guard<std::mutex> lock(g_sections_mutex);
    for (const auto& s : g_sections) {
      if (reinterpret_cast<std::uint64_t>(info) >= s.low && reinterpret_cast<std::uint64_t>(info) < s.high) base = s.base;
    }
  }
  if (base == 0) {  // a throw that is not the cell's own (a rethrow, a description held by a library)
    using Real = void(__stdcall*)(void*, void*);
    static Real real = reinterpret_cast<Real>(GetProcAddress(GetModuleHandleA("vcruntime140.dll"), "_CxxThrowException"));
    real(object, info);
    std::abort();
  }
  if (std::getenv("PLUSS_ENGINE_TRACE") != nullptr) std::fprintf(stderr, "throw: object %p info %p base %llx\n", object, info, static_cast<unsigned long long>(base));
  if (std::getenv("PLUSS_ENGINE_TRACE_THROW") != nullptr) {  // what the system reads to copy or match the thrown object: all offsets from the base
    struct Catchable { int properties, type, mdisp, pdisp, vdisp, size, copy; };
    const int* throw_info = static_cast<const int*>(info);
    const int* array = reinterpret_cast<const int*>(base + static_cast<unsigned>(throw_info[3]));
    std::fprintf(stderr, "throwinfo %p base %llx attributes %x unwind %x forward %x array %x count %d\n", info, static_cast<unsigned long long>(base),
                 throw_info[0], throw_info[1], throw_info[2], throw_info[3], array[0]);
    for (int i = 0; i < array[0] && i < 6; ++i) {
      const Catchable* c = reinterpret_cast<const Catchable*>(base + static_cast<unsigned>(array[1 + i]));
      std::fprintf(stderr, "  catchable %d: properties %x type %x (%llx) size %d copy %x (%llx)\n", i, c->properties, c->type,
                   static_cast<unsigned long long>(base + static_cast<unsigned>(c->type)), c->size, c->copy, static_cast<unsigned long long>(base + static_cast<unsigned>(c->copy)));
    }
  }
  ULONG_PTR arguments[4] = {0x19930520, reinterpret_cast<ULONG_PTR>(object), reinterpret_cast<ULONG_PTR>(info), static_cast<ULONG_PTR>(base)};
  RaiseException(0xE06D7363, EXCEPTION_NONCONTINUABLE, 4, arguments);
  std::abort();
}

// The runtime copies a thrown object (std::current_exception, std::make_exception_ptr, std::rethrow_exception) by asking the
// system which module holds the object's description, and builds addresses from that module's base. JIT memory is no module,
// so the question gets no answer and the copy goes wrong: current_exception() is empty, make_exception_ptr crashes, and a
// parfor that catches what its body threw loses the error. Every module's import of the question is pointed here; an address
// the JIT holds is answered with the base of its object (the same base `throw` above passes), any other goes to the system.
using PcToFileHeader = PVOID(NTAPI*)(PVOID, PVOID*);
PcToFileHeader g_real_pc_to_file_header = nullptr;

PVOID NTAPI pluss_pc_to_file_header(PVOID pc, PVOID* base) {
  const auto at = reinterpret_cast<std::uint64_t>(pc);
  {
    std::lock_guard<std::mutex> lock(g_sections_mutex);
    for (const auto& s : g_sections) {
      if (at >= s.low && at < s.high) {
        if (base != nullptr) *base = reinterpret_cast<PVOID>(s.base);
        return reinterpret_cast<PVOID>(s.base);
      }
    }
  }
  return g_real_pc_to_file_header(pc, base);
}

void patch_module_imports(HMODULE module) {
  auto* image = reinterpret_cast<unsigned char*>(module);
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew);
  const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (directory.VirtualAddress == 0) return;
  for (auto* descriptor = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(image + directory.VirtualAddress); descriptor->Name != 0; ++descriptor) {
    auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(image + descriptor->FirstThunk);
    const auto* named = reinterpret_cast<const IMAGE_THUNK_DATA*>(image + (descriptor->OriginalFirstThunk != 0 ? descriptor->OriginalFirstThunk : descriptor->FirstThunk));
    for (; named->u1.AddressOfData != 0; ++named, ++thunk) {
      if (IMAGE_SNAP_BY_ORDINAL(named->u1.Ordinal)) continue;
      const auto* name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(image + named->u1.AddressOfData);
      if (std::strcmp(name->Name, "RtlPcToFileHeader") != 0) continue;
      if (thunk->u1.Function == reinterpret_cast<ULONGLONG>(&pluss_pc_to_file_header)) continue;
      DWORD old = 0;
      if (VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), PAGE_READWRITE, &old)) {
        thunk->u1.Function = reinterpret_cast<ULONGLONG>(&pluss_pc_to_file_header);
        VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), old, &old);
      }
    }
  }
}

// Called at start and after every library is loaded: a module loaded since is patched too.
void patch_runtime_imports() {
  if (g_real_pc_to_file_header == nullptr) {
    g_real_pc_to_file_header = reinterpret_cast<PcToFileHeader>(GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlPcToFileHeader"));
    if (g_real_pc_to_file_header == nullptr) return;
  }
  HMODULE modules[1024];
  DWORD needed = 0;
  if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed)) return;
  for (DWORD i = 0; i < needed / sizeof(HMODULE) && i < 1024; ++i) patch_module_imports(modules[i]);
}

// Tells the system where each object's functions are, and remembers where each section is (for `throw` above).
struct Unwind : llvm::JITEventListener {
  void notifyObjectLoaded(ObjectKey, const llvm::object::ObjectFile& object, const llvm::RuntimeDyld::LoadedObjectInfo& info) override {
    std::uint64_t base = ~0ull;  // the linker's own choice of base: its lowest loaded section
    for (const auto& section : object.sections()) {
      const std::uint64_t at = info.getSectionLoadAddress(section);
      if (at != 0 && at < base) base = at;
    }
    if (base == ~0ull) return;
    if (std::getenv("PLUSS_ENGINE_TRACE") != nullptr) {  // the names and addresses of what this object holds, for finding a crash
      std::fprintf(stderr, "object base %llx\n", static_cast<unsigned long long>(base));
      for (const auto& symbol : object.symbols()) {
        auto name = symbol.getName();
        auto section = symbol.getSection();
        auto value = symbol.getValue();
        if (!name || !section || !value || *section == object.section_end()) continue;
        std::fprintf(stderr, "sym %llx %s\n", static_cast<unsigned long long>(info.getSectionLoadAddress(**section) + *value), name->str().c_str());
      }
    }
    for (const auto& section : object.sections()) {
      const std::uint64_t at = info.getSectionLoadAddress(section);
      if (at == 0 || section.getSize() == 0) continue;
      {
        std::lock_guard<std::mutex> lock(g_sections_mutex);
        g_sections.push_back({at, at + section.getSize(), base});
      }
      auto name = section.getName();
      if (!name) {
        llvm::consumeError(name.takeError());
        continue;
      }
      if (*name == ".pdata") {
        RtlAddFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(at), static_cast<DWORD>(section.getSize() / sizeof(RUNTIME_FUNCTION)), base);
      }
    }
  }
  void notifyFreeingObject(ObjectKey) override {}
};
Unwind g_unwind;

// ---- Stopping a running cell without losing the session ------------------------------------------------------------------
//
// The kernel sets a Win32 event when the user stops a cell. A thread waits for it. The cell's thread is sent back to the line
// that started the cell, but only when it is in code of the JIT's own and no function of PlussII is waiting below it (a
// library that calls back into the cell has work in progress that a jump would skip). When it is inside a library (a long
// matrix product, say) the library is asked to stop at its next safe point and the thread tries again a moment later.

CONTEXT g_cell_start;                       // the state of the cell's thread when the cell started
HANDLE g_cell_thread = nullptr;
volatile LONG g_cell_running = 0;
volatile LONG g_interrupt_wanted = 0;
volatile LONG g_jumped = 0;
void (*g_request_stop)(int) = nullptr;     // what PlussII offers, found by name once its library is loaded
int (*g_in_parallel)() = nullptr;
void (*g_after_stop)() = nullptr;
std::vector<std::pair<std::uintptr_t, std::uintptr_t>> g_pluss_code;  // where PlussII's own code is

void find_library_code() {
  g_pluss_code.clear();
  HMODULE modules[1024];
  DWORD needed = 0;
  if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed)) return;
  for (DWORD i = 0; i < needed / sizeof(HMODULE) && i < 1024; ++i) {
    char name[MAX_PATH];
    if (!GetModuleFileNameA(modules[i], name, sizeof(name))) continue;
    if (std::string(name).find("pluss_all") == std::string::npos) continue;
    MODULEINFO details{};
    if (GetModuleInformation(GetCurrentProcess(), modules[i], &details, sizeof(details))) {
      g_pluss_code.emplace_back(reinterpret_cast<std::uintptr_t>(details.lpBaseOfDll), reinterpret_cast<std::uintptr_t>(details.lpBaseOfDll) + details.SizeOfImage);
    }
    g_request_stop = reinterpret_cast<void (*)(int)>(GetProcAddress(modules[i], "pluss_request_stop"));
    g_in_parallel = reinterpret_cast<int (*)()>(GetProcAddress(modules[i], "pluss_in_parallel"));
    g_after_stop = reinterpret_cast<void (*)()>(GetProcAddress(modules[i], "pluss_after_stop"));
  }
}

bool in_pluss(std::uintptr_t address) {
  for (const auto& range : g_pluss_code) {
    if (address >= range.first && address < range.second) return true;
  }
  return false;
}

// Whether a function of PlussII's is waiting somewhere below the interrupted one, found by unwinding the thread's stack.
bool pluss_on_the_stack(CONTEXT context) {
  for (int depth = 0; depth < 2048 && context.Rip != 0; ++depth) {
    if (in_pluss(context.Rip)) return true;
    DWORD64 image = 0;
    PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry(context.Rip, &image, nullptr);
    if (entry == nullptr) {  // a function with no table is a leaf: its return address is on top of the stack
      context.Rip = *reinterpret_cast<DWORD64*>(context.Rsp);
      context.Rsp += 8;
      continue;
    }
    PVOID data = nullptr;
    DWORD64 frame = 0;
    RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, context.Rip, entry, &context, &data, &frame, nullptr);
  }
  return false;
}

// Tries to send the cell's thread back to where the cell started. True when it did.
bool try_to_jump() {
  if (g_in_parallel != nullptr && g_in_parallel() != 0) return false;
  if (SuspendThread(g_cell_thread) == static_cast<DWORD>(-1)) return false;
  CONTEXT now{};
  now.ContextFlags = CONTEXT_FULL;
  bool jumped = false;
  if (GetThreadContext(g_cell_thread, &now) && arena().holds(now.Rip) && !pluss_on_the_stack(now) && g_cell_running) {
    g_cell_running = 0;
    g_interrupt_wanted = 0;
    g_jumped = 1;
    jumped = SetThreadContext(g_cell_thread, &g_cell_start) != 0;
    if (!jumped) g_jumped = 0;
  }
  ResumeThread(g_cell_thread);
  return jumped;
}

DWORD WINAPI watch_for_stop(void* name) {
  HANDLE stop = OpenEventA(SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, static_cast<const char*>(name));
  if (stop == nullptr) return 1;
  for (;;) {
    if (WaitForSingleObject(stop, INFINITE) != WAIT_OBJECT_0) return 1;
    g_interrupt_wanted = 1;
    bool first = true;
    while (g_interrupt_wanted && g_cell_running) {
      if (try_to_jump()) break;
      if (g_request_stop != nullptr) g_request_stop(1);
      Sleep(first ? 100 : 5);
      first = false;
    }
  }
}

// Runs one line the way the loop does and says whether it was stopped from outside. The line that captures the thread's
// state is the one a stopped cell returns to, with `g_jumped` set.
__declspec(noinline) bool run_stoppable(void (*body)(void*), void* argument) {
  g_jumped = 0;
  RtlCaptureContext(&g_cell_start);
  if (g_jumped) {
    g_jumped = 0;
    return true;
  }
  g_interrupt_wanted = 0;
  if (g_after_stop != nullptr) g_after_stop();  // a request left from before must not stop this cell
  g_cell_running = 1;
  body(argument);
  g_cell_running = 0;
  return false;
}

// The cell is over, however it ended: no jump may happen and no stop request may linger.
void cell_over() {
  g_cell_running = 0;
  g_interrupt_wanted = 0;
  if (g_after_stop != nullptr) g_after_stop();
}

// The tables a `throw` and a `dynamic_cast` read (the thrown type's description, its list of catchable types, a class's
// hierarchy) hold 32-bit offsets from the base of the object that holds them. The JIT lets a later cell use an earlier cell's
// copy of such a table, which the system would then read with the later cell's base. Each cell keeps its own copies.
void keep_tables_private(llvm::Module& module) {
  for (llvm::GlobalVariable& global : module.globals()) {
    if (!global.hasLinkOnceLinkage() && !global.hasWeakLinkage()) continue;
    const llvm::StringRef name = global.getName();
    if (name.starts_with("_TI") || name.starts_with("_CT") || name.starts_with("??_R0") || name.starts_with("??_R1") || name.starts_with("??_R2") ||
        name.starts_with("??_R3") || name.starts_with("??_R4")) {
      global.setLinkage(llvm::GlobalValue::InternalLinkage);
      global.setComdat(nullptr);
    }
  }
}

struct Line {
  Interpreter* interpreter;
  const std::string* text;
};
void run_line(void* argument) {
  auto* line = static_cast<Line*>(argument);
  auto unit = line->interpreter->Parse(*line->text);
  if (!unit) {
    report_error(unit.takeError());
    return;
  }
  if (unit->TheModule) keep_tables_private(*unit->TheModule);
  report_error(line->interpreter->Execute(*unit));
}

}  // namespace

LONG WINAPI crash_report(EXCEPTION_POINTERS* info) {
  const DWORD code = info->ExceptionRecord->ExceptionCode;
  if (code != 0xE06D7363 && code != 0x406D1388 && code != EXCEPTION_ACCESS_VIOLATION && (code & 0xF0000000) == 0xC0000000) {
    std::fprintf(stderr, "crash: exception %lx at %p\n", static_cast<unsigned long>(code), info->ExceptionRecord->ExceptionAddress);
  }
  if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
    char text[512];
    const auto rip = reinterpret_cast<std::uintptr_t>(info->ExceptionRecord->ExceptionAddress);
    HMODULE module = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(rip), &module);
    char name[MAX_PATH] = "(jit)";
    if (module) GetModuleFileNameA(module, name, sizeof(name));
    std::snprintf(text, sizeof(text), "crash: access violation at %p (%s +%llx) touching %p (%llu); arena %p", reinterpret_cast<void*>(rip), name,
                  static_cast<unsigned long long>(module ? rip - reinterpret_cast<std::uintptr_t>(module) : 0), reinterpret_cast<void*>(info->ExceptionRecord->ExceptionInformation[1]),
                  static_cast<unsigned long long>(info->ExceptionRecord->ExceptionInformation[0]), static_cast<void*>(arena().base));
    std::fprintf(stderr, "%s\n", text);
    const CONTEXT& c = *info->ContextRecord;
    std::fprintf(stderr, "crash: rax %llx rcx %llx rdx %llx rbx %llx rsi %llx rdi %llx rbp %llx rsp %llx r8 %llx\ncrash: bytes", c.Rax, c.Rcx, c.Rdx, c.Rbx, c.Rsi, c.Rdi, c.Rbp, c.Rsp, c.R8);
    for (int i = -24; i < 8; ++i) std::fprintf(stderr, " %02x", reinterpret_cast<const unsigned char*>(rip)[i]);
    std::fprintf(stderr, "\n");
  }
  return EXCEPTION_CONTINUE_SEARCH;
}

int main(int argc, const char** argv) {
  AddVectoredExceptionHandler(1, crash_report);
  std::set_terminate([] {
    std::fprintf(stderr, "crash: terminate was called (an exception nothing caught)\n");
    std::fflush(stderr);
    std::abort();
  });
  _setmode(_fileno(stdout), _O_BINARY);  // what a cell prints reaches the kernel byte for byte
  _setmode(_fileno(stderr), _O_BINARY);
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();

  std::vector<std::string> owned;
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) != "-Xcc") owned.emplace_back(argv[i]);
  }
  std::vector<const char*> arguments;
  for (const auto& argument : owned) arguments.push_back(argument.c_str());

  clang::IncrementalCompilerBuilder builder;
  builder.SetCompilerArgs(arguments);
  auto compiler = builder.CreateCpp();
  if (!compiler) {
    report_error(compiler.takeError());
    return 1;
  }
  auto jit_builder = std::make_unique<llvm::orc::LLJITBuilder>();
  jit_builder->setObjectLinkingLayerCreator([](llvm::orc::ExecutionSession& session, const llvm::Triple&) -> llvm::Expected<std::unique_ptr<llvm::orc::ObjectLayer>> {
    auto layer = std::make_unique<llvm::orc::RTDyldObjectLinkingLayer>(session, [] { return std::make_unique<Placement>(); });
    // As the JIT's own layer is set up for this object format: constants the code generator makes (a floating-point
    // literal's pool entry) are in the object and in no module, so the layer claims them itself.
    layer->setOverrideObjectFlagsWithResponsibilityFlags(true);
    layer->setAutoClaimResponsibilityForObjectSymbols(true);
    return layer;
  });
  llvm::Error made = llvm::Error::success();
  auto interpreter_owner = std::make_unique<Interpreter>(std::move(*compiler), made, std::move(jit_builder));
  if (report_error(std::move(made))) return 1;
  Interpreter& interpreter = *interpreter_owner;

  auto jit = interpreter.getExecutionEngine();
  if (!jit) {
    report_error(jit.takeError());
    return 1;
  }
  static_cast<llvm::orc::RTDyldObjectLinkingLayer&>(jit->getObjLinkingLayer()).registerJITEventListener(g_unwind);
  {
    llvm::orc::SymbolMap symbols;
    const auto add = [&](const char* name, void* address) {
      symbols[jit->mangleAndIntern(name)] = {llvm::orc::ExecutorAddr::fromPtr(address), llvm::JITSymbolFlags::Exported};
    };
    // The vtable of std::type_info: every type description a cell makes points at it, and no DLL exports it.
    add("??_7type_info@@6B@", *reinterpret_cast<void**>(const_cast<std::type_info*>(&typeid(int))));
    // The head of the list `type_info::name()` keeps its decorated names in: the headers read it from every cell that asks a
    // type for its name, and no DLL exports it.
    static char type_info_root[2 * sizeof(void*)] = {};
    add("?__type_info_root_node@@3U__type_info_node@@A", type_info_root);
    add("_CxxThrowException", reinterpret_cast<void*>(&pluss_cxx_throw));
    report_error(jit->getMainJITDylib().define(llvm::orc::absoluteSymbols(std::move(symbols))));
  }

  std::map<std::string, UserLibrary*> user_libraries;  // key -> the library loaded under it (owned by the JIT)

  // "%userlib <key> <path>": loads the library, replacing the one loaded under the same key.
  const auto load_user_library = [&](const std::string& request) {
    const auto space = request.find(' ');
    if (space == std::string::npos) {
      std::cerr << "error: %userlib needs a key and a path\n";
      return;
    }
    const std::string key = request.substr(0, space), path = request.substr(space + 1);
    auto& dylib = jit->getMainJITDylib();
    if (const auto old = user_libraries.find(key); old != user_libraries.end()) {
      const llvm::orc::SymbolNameSet taken = old->second->defined();
      dylib.removeGenerator(*old->second);
      llvm::consumeError(dylib.remove(taken));  // names no cell asked for yet are simply not there
      user_libraries.erase(old);
    }
    std::string why;
    const auto library = llvm::sys::DynamicLibrary::getPermanentLibrary(path.c_str(), &why);
    if (!library.isValid()) {
      std::cerr << "error: could not load " << path << ": " << why << "\n";
      return;
    }
    auto generator = std::make_unique<UserLibrary>(library, jit->getDataLayout().getGlobalPrefix());
    user_libraries[key] = generator.get();
    dylib.addGenerator(std::move(generator));
  };

  patch_runtime_imports();
  DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_cell_thread, 0, FALSE, DUPLICATE_SAME_ACCESS);
  static std::string stop_event_name;
  if (const char* name = std::getenv("PLUSS_STOP_EVENT")) {
    stop_event_name = name;
    CreateThread(nullptr, 0, watch_for_stop, const_cast<char*>(stop_event_name.c_str()), 0, nullptr);
  }

  for (std::string line; std::getline(std::cin, line);) {
    if (line.empty()) continue;
    if (line == "%quit") break;
    try {
      if (line.rfind("%lib ", 0) == 0) {
        std::string path = line.substr(5);
        // A runtime DLL the process already holds under that name is the one to use: loaded by another path, the same name
        // would be a second copy with a second set of per-thread state, and the cell's code and the libraries would disagree
        // about which exception is being handled.
        const std::string name = path.substr(path.find_last_of("\\/") + 1);
        // Only the libraries that keep the exception state (the compiler runtime and the C runtime) are shared that way. The C++ library
        // (msvcp140 and its companions) keeps none, and a copy older than the headers the cells are compiled against lacks functions
        // they call (a sleep, a timed wait), so the one the kernel names is the one to load.
        std::string lowered = name;
        for (char& c : lowered) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const bool shared = lowered.rfind("vcruntime", 0) == 0 || lowered.rfind("ucrtbase", 0) == 0;
        if (HMODULE held = shared ? GetModuleHandleA(name.c_str()) : nullptr) {
          char held_path[MAX_PATH];
          if (GetModuleFileNameA(held, held_path, sizeof(held_path)) > 0) {
            if (std::getenv("PLUSS_ENGINE_TRACE_THROW") != nullptr && path != held_path) std::fprintf(stderr, "library %s is held as %s\n", path.c_str(), held_path);
            path = held_path;
          }
        }
        report_error(interpreter.LoadDynamicLibrary(path.c_str()));
        patch_runtime_imports();
        if (std::getenv("PLUSS_ENGINE_TRACE_THROW") != nullptr) {  // which copies of the runtime this process holds
          HMODULE listed[1024];
          DWORD size = 0;
          if (EnumProcessModules(GetCurrentProcess(), listed, sizeof(listed), &size)) {
            for (DWORD i = 0; i < size / sizeof(HMODULE) && i < 1024; ++i) {
              char file[MAX_PATH];
              if (GetModuleFileNameA(listed[i], file, sizeof(file)) == 0) continue;
              const std::string text = file;
              if (text.find("vcruntime") != std::string::npos || text.find("msvcp") != std::string::npos || text.find("ucrtbase") != std::string::npos)
                std::fprintf(stderr, "module %p %s\n", static_cast<void*>(listed[i]), file);
            }
          }
        }
        find_library_code();
      } else if (line.rfind("%userlib ", 0) == 0) {
        load_user_library(line.substr(9));
        patch_runtime_imports();
        find_library_code();
      } else {
        Line one{&interpreter, &line};
        const bool jumped = run_stoppable(run_line, &one);
        cell_over();
        if (jumped) {
          std::cerr << "\x1e<<pluss-interrupted>>" << std::endl;
          std::cout.clear();
          std::cerr.clear();
        }
      }
    } catch (const std::exception& e) {
      cell_over();
      if (std::string(e.what()).find("pluss: interrupted") != std::string::npos) {
        std::cerr << "\x1e<<pluss-interrupted>>" << std::endl;  // the library stopped where the cell asked it to
      } else {
        report_thrown(e.what());
      }
    } catch (...) {
      cell_over();
      report_thrown("an exception that is not a std::exception");
    }
    std::cout.flush();
    std::cerr.flush();
  }
  return 0;
}
