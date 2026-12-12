// A Linux download is built against glibc 2.28, but some compilers link against an older one of their own whatever the
// system has (conda's is 2.17). The third-party libraries then miss the two functions below, so the download supplies
// them. Each is weak: a definition the program brings itself wins. The C headers that declare them are left out on
// purpose, so that these definitions cannot disagree with whichever declaration an older or newer header gives.
#if defined(__linux__)

#include <sys/syscall.h>

#include <cstdarg>
#include <cstddef>

extern "C" long syscall(long number, ...) noexcept;

// The same call as fcntl on a 64-bit system (glibc 2.28).
extern "C" __attribute__((weak)) int fcntl64(int descriptor, int command, ...) {
  va_list arguments;
  va_start(arguments, command);
  void* argument = va_arg(arguments, void*);
  va_end(arguments);
  return static_cast<int>(::syscall(SYS_fcntl, descriptor, command, argument));
}

// Clears memory in a way the compiler may not remove (glibc 2.25).
extern "C" __attribute__((weak)) void explicit_bzero(void* memory, std::size_t size) noexcept {
  volatile unsigned char* byte = static_cast<volatile unsigned char*>(memory);
  while (size-- > 0) *byte++ = 0;
}

#endif
