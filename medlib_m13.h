
#ifndef MEDLIB_IN_m13
#define MEDLIB_IN_m13

//**********************************************************************************//
//*****************************  MED 1.1.3 C Library  ******************************//
//**********************************************************************************//


// Multiscale Electrophysiology Data (MED) Format Software Library, Version 1.1.3
// Written by Matt Stead


// LICENSE & COPYRIGHT:

// MED library source code (medlib) is copyrighted by Dark Horse Neuro Inc, 2021-2026

// SPDX-License-Identifier: Apache-2.0

// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

//     http://www.apache.org/licenses/LICENSE-2.0

// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// We kindly ask you to acknowledge medlib in any program or publication in which you use it, but you are not required to do so.






// ACKNOWLEDGEMENTS:

// MED derives from the Multiscale Electrophysiology Format (MEF), versions 1-3.
// Many people contributed to the MEF effort, but special mention is owed to
// Greg Worrell, Casey Stengel, Andy Gardner, Mark Bower, Vince Vasoli, Ben Brinkmann,
// Dan Crepeau, Jan Cimbálnik, Jon Lange, Jon Halford, & Claude (Anthropic) for their contributions
// in design, coding, testing, implementation, and adoption.

// The encryption / decryption algorithm is the 256-bit AES standard ( http://www.csrc.nist.gov/publications/fips/fips197/fips-197.pdf ).
// AES routines (128 & 256 bit versions only) are included in the library, with attribution, for convenience.

// The hash algorithm is the SHA-256 standard ( http://csrc.nist.gov/publications/fips/fips180-4/fips-180-4.pdf ).
// Basic SHA-256 routines are included in the library, with attribution, for convenience.

// Strings are encoded in the Universal Character Set standard, ISO/IEC 10646:2012 otherwise known as UTF-8.
// ( http://standards.iso.org/ittf/PubliclyAvailableStandards/c056921_ISO_IEC_10646_2012.zip )
// Minimal UTF-8 manipulation routines are included in the library, for convenience.

// Error detection is implemented with 32-bit cyclic redundancy checksums (CRCs).
// Basic CRC-32 manipulation routines are included in the library, with attribution, for convenience.


// USAGE:

// The library is optimized for 64-bit operating systems on 64-bit processors with 64-bit words and addressing.
// However, it can be used with in 32-bit contexts without modification at a performance cost.

// The library is written with tab width = indent width = 8 spaces and a monospaced font.
// Tabs are tabs characters, not spaces.
// Set your editor preferences to these for intended alignment.

// The library utilizes some non-standard structures:
// 	required compiler option (gcc, clang): -fms-extensions
// 	suppress warnings with: -Wno-microsoft-anon-tag


// VERSIONING:

// All functions, constants, macros, and data types defined in the library are tagged
// with the suffix "_mFL" (for "MED major format 'F', library version 'L'").

// MED_FORMAT_VERSION_MAJOR is restricted to single digits 1 through 9
// MED_FORMAT_VERSION_MINOR is restricted to 0 through 254, minor version resets to zero with new major format version
// MED_LIBRARY_VERSION is restricted to 1 through 255, library version resets to one with new major format version

// MED_FULL_FORMAT_NAME == "<MED_VERSION_MAJOR>.<MED_VERSION_MINOR>"
// MED_FULL_LIBRARY_NAME == "<MED_FULL_FORMAT_NAME>.<MED_LIBRARY_VERSION>"
// MED_LIBRARY_TAG == "<MED_VERSION_MAJOR>.<MED_LIBRARY_VERSION>"

// Tag Examples:
// "_m13" indicates "MED format major version 1, library version 3"
// "_m21" indicates "MED format major version 2, library version 1" (for MED 2)
// "_m213" indicates "MED format major version 2, library version 13" (for MED 2)

// All library versions associated with a particular major format version are guaranteed to work on MED files of that major version.
// Minor format versions may add fields to the format in protected regions, but no preexisting fields will be removed or moved.
// Only library versions released on or afer a minor version will make use of new fields, and only if the minor version of the files contains them.
// Backward compatibility will be maintained between major versions if practical.



//**********************************************************************************//
//*******************************  Library Includes  *******************************//
//**********************************************************************************//

#include "targets_m13.h"

// session key cache (SKC) OS backend selection: the only platform test for it; gates the
// Security.framework include & the .c blocks
// never give a backend the value 0: an undefined macro evaluates to 0 in #if
#define SKC_BACKEND_NONE_m13		1	// no OS key store: get/put always miss & callers do the full KDF
#define SKC_BACKEND_KEYCHAIN_m13	2	// macOS Keychain (opt-in: -DMED_SKC_KEYCHAIN_m13, link -framework Security -framework CoreFoundation)
#define SKC_BACKEND_CREDMAN_m13		3	// Windows Credential Manager (DPAPI-backed, per-user)
#define SKC_BACKEND_KEYRING_m13		4	// Linux kernel session keyring

#if defined MACOS_m13 && defined MED_SKC_KEYCHAIN_m13
	#define SKC_BACKEND_m13		SKC_BACKEND_KEYCHAIN_m13
#elif defined WINDOWS_m13
	#define SKC_BACKEND_m13		SKC_BACKEND_CREDMAN_m13
#elif defined LINUX_m13
	#define SKC_BACKEND_m13		SKC_BACKEND_KEYRING_m13
#else
	#define SKC_BACKEND_m13		SKC_BACKEND_NONE_m13
#endif

#ifdef WINDOWS_m13
// the following is necessary to include <winsock2.h> (or can define WIN32_LEAN_AND_MEAN, but excludes a lot of stuff)
// winsock2.h has to be included before windows.h, but requires WIN32 to be defined, which is usually defined by windows.h
// WIN_SOCKETS_m13 is defined in "targets.h"
	#ifdef WIN_SOCKETS_m13
		#ifndef WIN32
			#define WIN32
		#endif // WIN32
		#include <winsock2.h>
  		// #pragma comment(lib, "Ws2_32.lib") // link with Ws2_32.lib (required, but repeated below for other libs)
	#endif // WIN_SOCKETS_m13
	#include <windows.h>
	#include <io.h>
	#include <direct.h>
	#include <fileapi.h>
	#include <share.h>
	#include <memoryapi.h>
	#include <synchapi.h>
	#include <stddef.h>
	#include <winsock.h>
	#include <ws2ipdef.h>
	#include <iphlpapi.h>
	#include <netioapi.h> // GetIfEntry2 / MIB_IF_ROW2 (duplex state - native NET backends)
	#include <ws2tcpip.h>
	#include <process.h>
	#include <processthreadsapi.h>
	#include <synchapi.h>
	#include <sysinfoapi.h>
	#include <intrin.h> // __cpuid()/__cpuidex() (hardware crypto detection)
	#include <wincred.h> // Credential Manager (session key cache backend)
	#include <conio.h> // _getch()/_putch() (console password entry, putch_m13())
	#pragma comment(lib, "Ws2_32.lib") // link with Ws2_32.lib
	#pragma comment(lib, "Iphlpapi.lib") // link with Iphlpapi.lib
	#pragma comment(lib, "Advapi32.lib") // link with Advapi32.lib (CredWriteA/CredReadA/CredDeleteA - session key cache)
	#define _USE_MATH_DEFINES // Needed for standard math constants. Must be defined before math.h included.
	#include <bcrypt.h>  // BCryptGenRandom: the system's random generator (G_random_bytes_m13)
	#pragma comment(lib, "Bcrypt.lib")  // linked, nothing loaded per call
#endif // WINDOWS_m13
#if defined MACOS_m13 || defined LINUX_m13
	#include <unistd.h>
	#include <sys/random.h> // getentropy(): G_random_bytes_m13()
	#include <dirent.h>
	#include <glob.h>  // G_file_list_m13() expands patterns in process (no fork)
	#include <sys/time.h>
	#include <sys/file.h> // flock() (multiprocess file locking)
	#include <sys/resource.h>
	#include <sys/mman.h>
	#include <pthread.h>
	#include <sched.h>
	#include <sys/mman.h>
	#include <arpa/inet.h>
	#include <sys/socket.h>
	#include <netinet/in.h>
	#include <netinet/tcp.h> // TCP_NODELAY
	#include <ifaddrs.h>
	#include <netdb.h>
	#include <net/if.h> // struct ifreq, IFF_* flags & if_nametoindex() (native NET backends)
	#include <sys/ioctl.h> // interface ioctls (SIOCGIFMTU et al - native NET backends)
	#include <sys/param.h>
	#include <sys/mount.h>
	#include <termios.h>
	#include <sys/wait.h>
	#include <poll.h>
	#include <semaphore.h>
	#include <spawn.h>  // system_pipe_m13() starts its child with posix_spawnp() (no fork)
#endif // MACOS_m13 || LINUX_m13
#ifdef MACOS_m13
	#include <malloc/malloc.h>
	#include <crt_externs.h> // _NSGetEnviron(): system_pipe_m13()'s child environment (SP_ENVIRON_m13)
	#include <sys/sysctl.h>
	#include <sys/sockio.h> // SIOC* ioctl codes (native NET backends)
	#include <net/if_dl.h> // sockaddr_dl / LLADDR (MAC address via getifaddrs)
	#include <net/if_media.h> // SIOCGIFMEDIA (duplex)
	#include <net/if_var.h> // struct if_data (link speed via ifa_data ifi_baudrate)
	#include <util.h>
	#include <libproc.h> // proc_pidinfo(): whether a thread id is alive (isem warnings)
	#include <mach/thread_act.h>
	#include <mach/mach_host.h>  // HW_cpu_monitor / HW_memory_usage (host_processor_info, host_statistics64)
	#include <mach/mach.h>  // vm_deallocate / task_info at first use: newer clang errors on implicit declarations
	#include <mach/mach_vm.h>  // the VM double-mapped ("magic") ring
	#include <net/if_types.h>  // IFT_*: the interface kind (NET)
	#include <net/route.h>  // rt_msghdr: the default route's gateway (NET: sysctl NET_RT_FLAGS)
	#include <netinet6/in6_var.h>  // SIOCGIFAFLAG_IN6: stable & temporary IPv6 addresses (NET)
	#include <mach/mach_time.h>  // mach_timebase_info(): proc_pid_rusage()'s times (PROC_process_rq_wait_usecs_m13)
	#if SKC_BACKEND_m13 == SKC_BACKEND_KEYCHAIN_m13
		#include <Security/Security.h>  // session key cache OS backend (link: -framework Security -framework CoreFoundation)
	#endif
#endif // MACOS_m13
#ifdef LINUX_m13
	#include <sys/statfs.h>
	#include <sys/sysinfo.h>
	#include <sys/auxv.h> // getauxval() (hardware crypto detection on ARM)
	#include <pty.h>
	#include <utmp.h>
	#include <sys/syscall.h>   // add_key()/keyctl() syscalls (session key cache)
	#include <linux/keyctl.h>  // KEYCTL_* ops (session key cache)
	#include <linux/capability.h>  // CAP_SYS_NICE & capget()'s structures (PROC_nice_floor_m13(): how far a thread may raise itself)
	#include <netpacket/packet.h> // sockaddr_ll (MAC address via getifaddrs)
	#include <linux/ethtool.h> // ETHTOOL_GSET (link speed & duplex without the ethtool binary)
	#include <linux/sockios.h> // SIOCETHTOOL
	#include <sys/uio.h> // process_vm_readv() - fault-safe readability probe in heap_allocated_m13()
	#include <net/if_arp.h>  // ARPHRD_*: the interface kind (NET)
	#include <net/route.h>  // RTF_GATEWAY (NET: /proc/net/route)
#endif // LINUX_m13

#if defined LINUX_m13 && !defined MADV_WIPEONFORK
#warning "MADV_WIPEONFORK is not defined (Linux headers before 4.14): the fork check compares the pid at every library lock (a getpid() per check)"
#endif
#if defined LINUX_m13 || defined WINDOWS_m13
	#include <malloc.h>
#endif // LINUX_m13 || WINDOWS_m13
#include <stdlib.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <math.h>
#include <float.h>
#include <time.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <errno.h>
#ifdef MATLAB_m13
	#include "mex.h"
	#include "matrix.h"
#endif // MATLAB_m13

// glibc symbol floor: Linux builds load on glibc 2.34 & later.
// glibc >= 2.38 redirects the scanf & strtol families to __isoc23_* (GLIBC_2.38); these bind them to the older versions (they differ only in "0b" input).
// libc only: a libm pin needs -lm at link time, so the library avoids libm functions glibc versioned after 2.34 (e.g. fmod).
#if defined LINUX_m13 && defined __GLIBC__ && defined __x86_64__
	__asm__(".symver __isoc23_fscanf, __isoc99_fscanf@GLIBC_2.7\n\t"
		".symver __isoc23_fwscanf, __isoc99_fwscanf@GLIBC_2.7\n\t"
		".symver __isoc23_scanf, __isoc99_scanf@GLIBC_2.7\n\t"
		".symver __isoc23_sscanf, __isoc99_sscanf@GLIBC_2.7\n\t"
		".symver __isoc23_strtoimax, strtoimax@GLIBC_2.2.5\n\t"
		".symver __isoc23_strtol, strtol@GLIBC_2.2.5\n\t"
		".symver __isoc23_strtol_l, strtol_l@GLIBC_2.3\n\t"
		".symver __isoc23_strtoll, strtoll@GLIBC_2.2.5\n\t"
		".symver __isoc23_strtoll_l, strtoll_l@GLIBC_2.3.3\n\t"
		".symver __isoc23_strtoul, strtoul@GLIBC_2.2.5\n\t"
		".symver __isoc23_strtoul_l, strtoul_l@GLIBC_2.3\n\t"
		".symver __isoc23_strtoull, strtoull@GLIBC_2.2.5\n\t"
		".symver __isoc23_strtoull_l, strtoull_l@GLIBC_2.3.3\n\t"
		".symver __isoc23_strtoumax, strtoumax@GLIBC_2.2.5\n\t"
		".symver __isoc23_swscanf, __isoc99_swscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vfscanf, __isoc99_vfscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vfwscanf, __isoc99_vfwscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vscanf, __isoc99_vscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vsscanf, __isoc99_vsscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vswscanf, __isoc99_vswscanf@GLIBC_2.7\n\t"
		".symver __isoc23_vwscanf, __isoc99_vwscanf@GLIBC_2.7\n\t"
		".symver __isoc23_wcstoimax, wcstoimax@GLIBC_2.2.5\n\t"
		".symver __isoc23_wcstol, wcstol@GLIBC_2.2.5\n\t"
		".symver __isoc23_wcstol_l, wcstol_l@GLIBC_2.3\n\t"
		".symver __isoc23_wcstoll, wcstoll@GLIBC_2.2.5\n\t"
		".symver __isoc23_wcstoll_l, wcstoll_l@GLIBC_2.3\n\t"
		".symver __isoc23_wcstoul, wcstoul@GLIBC_2.2.5\n\t"
		".symver __isoc23_wcstoul_l, wcstoul_l@GLIBC_2.3\n\t"
		".symver __isoc23_wcstoull, wcstoull@GLIBC_2.2.5\n\t"
		".symver __isoc23_wcstoull_l, wcstoull_l@GLIBC_2.3\n\t"
		".symver __isoc23_wcstoumax, wcstoumax@GLIBC_2.2.5\n\t"
		".symver __isoc23_wscanf, __isoc99_wscanf@GLIBC_2.7");
#endif // LINUX_m13 && __GLIBC__ && __x86_64__

// hardware crypto intrinsics (compile-time capability; runtime selection reads HW_params AES_accel / SHA256_accel)
// per-function target attributes: the hardware paths compile without global -maes/-msha/-march flags,
// & are only executed when HW_get_crypto_accel_m13() confirmed the instructions exist on this machine
#if (defined MACOS_m13 || defined LINUX_m13) && (defined __x86_64__ || defined __i386__) && !defined __INTEL_COMPILER
	#include <immintrin.h>
	#define HW_CRYPTO_m13
	#define HW_AES_FN_ATTR_m13	__attribute__((target("aes,sse2")))
	#define HW_SHA_FN_ATTR_m13	__attribute__((target("sha,sse4.1,ssse3,sse2")))
#endif
#if (defined MACOS_m13 || defined LINUX_m13) && defined __aarch64__
	#include <arm_neon.h>
	#ifdef __ARM_FEATURE_CRC32
		#include <arm_acle.h>  // __crc32c* (CRC: CRC-32C in hardware)
	#endif
	#define HW_CRYPTO_m13
	#ifdef MACOS_m13  // Apple silicon compiler targets enable the AES & SHA-2 features by default
		#define HW_AES_FN_ATTR_m13
		#define HW_SHA_FN_ATTR_m13
	#else  // UNVERIFIED (no ARM Linux test machine): generic aarch64 needs the crypto feature enabled per function
		#define HW_AES_FN_ATTR_m13	__attribute__((target("+crypto")))
		#define HW_SHA_FN_ATTR_m13	__attribute__((target("+crypto")))
	#endif
#endif
#ifdef DATABASE_m13
	#include <libpq-fe.h> // postgres header
#endif // DATABASE_m13



//**********************************************************************************//
//******************************  Elemental Typedefs  ******************************//
//**********************************************************************************//

#ifndef MED_PRIMITIVES_IN_m13
#define MED_PRIMITIVES_IN_m13

#include <stdint.h>

// THE TYPE RULE: library signatures, fields & data use the types below; OS / CRT types only at an OS call
// system-like _m13 wrappers return what LP64 Linux returns (exceptions: "RETURN WIDTHS", POSIX functions)
// never cast library data to (long) or (off_t): 32 bits on Windows (LLP64)
typedef uint8_t		ui1;
typedef char		si1; _Static_assert((si1) -1 < 0, "\"si1\" must be signed: compile with -fsigned-char"); // medlib chars must be signed; compile flag already set in mklibs_m13.sh
typedef int8_t		tern; // ternary type
typedef uint16_t	ui2;
typedef int16_t		si2;
typedef uint32_t	ui4;
typedef int32_t		si4;
#if defined FMT_DEBUG_m13 && defined WINDOWS_m13  // LP64 only: nothing enforced it & on Windows it made si8 32 bits
	#error "medlib_m13.h: FMT_DEBUG_m13 makes si8 / ui8 long / unsigned long - 32 bits on Windows (LLP64): define it only on LP64 macOS & Linux"
#endif
#ifdef FMT_DEBUG_m13  // LP64 platforms only: si8/ui8 as long so the codebase's %ld/%lu convention is exact & -Wformat reports only real bugs
typedef unsigned long	ui8;
typedef long		si8;
#else
typedef uint64_t	ui8;
typedef int64_t		si8;
#endif
_Static_assert(sizeof(si8) == 8 && sizeof(ui8) == 8, "\"si8\" & \"ui8\" must be 64 bits (FMT_DEBUG_m13: LP64 platforms only)");
_Static_assert(sizeof(void *) == 8, "medlib is 64-bit only: build for x64 or arm64 (a 32-bit toolset is selected - on Windows use the x64 developer prompt)");

// FMT_DEBUG_m13: printf-family format checking, LP64 macOS & Linux only (#error on Windows, above)
// the m13 printf wrappers are varargs: without this the compiler cannot check format vs
// arguments (a type CODE passed to %s crashes at runtime)
#ifdef FMT_DEBUG_m13
#define FMT_ATTR_m13(fmt_idx, va_idx)	__attribute__((format(printf, fmt_idx, va_idx)))
#else
#define FMT_ATTR_m13(fmt_idx, va_idx)
#endif
typedef float		sf4;
typedef double		sf8;
typedef long double	sf16;  // size varies by platform (8 or 16 bytes): unused; keep out of file formats & interfaces

// inter-thread publish / observe: release/acquire for lock-free handoff; "volatile" is NOT enough (no CPU barrier)
// on weakly ordered arm64 a consumer can see the published pointer before the data it vouches for
// RELEASE_STORE: prior writes visible first; ACQUIRE_LOAD: later reads not hoisted above; pair them

#if defined(MACOS_m13) || defined(LINUX_m13)
	#define RELEASE_STORE_m13(dst, val)	__atomic_store_n(&(dst), (val), __ATOMIC_RELEASE)
	#define ACQUIRE_LOAD_m13(src)		__atomic_load_n(&(src), __ATOMIC_ACQUIRE)
#elif defined(__clang__) || defined(__GNUC__)  // WINDOWS_m13 built by clang-cl (or MinGW gcc): the GCC builtins, as POSIX - clang-cl's volatile is
	// MSVC is ISO volatile only with an explicit /volatile:iso: the volatile form below would
	// compile there with no ordering
	#define RELEASE_STORE_m13(dst, val)	__atomic_store_n(&(dst), (val), __ATOMIC_RELEASE)
	#define ACQUIRE_LOAD_m13(src)		__atomic_load_n(&(src), __ATOMIC_ACQUIRE)
#else  // WINDOWS_m13, MSVC
	// MSVC /volatile:ms: volatile reads acquire, writes release; macros make the ACCESS volatile
	// needed for plain objects: MSVC /O2 deleted a spin on one (dev/tests/ordering_test.c); no bit-fields
	// /volatile:iso is refused; Windows-on-ARM defaults to it, so pass /volatile:ms for ARM64
	#ifdef _ISO_VOLATILE
		#error "medlib_m13.h: RELEASE_STORE_m13() / ACQUIRE_LOAD_m13() need MSVC /volatile:ms (the x86/x64 default; pass it explicitly for ARM64) - this build has /volatile:iso"
	#endif
	#define RELEASE_STORE_m13(dst, val)	(*(volatile __typeof_unqual__(dst) *) &(dst) = (val))
	#define ACQUIRE_LOAD_m13(src)		(*(volatile __typeof_unqual__(src) *) &(src))
#endif

// atomic add on plain integers: FETCH_ADD_m13() returns the value BEFORE, ADD_FETCH_m13() AFTER
// MSVC: operand width selects the Interlocked variant (result si8: cast for si4)
#if defined(MACOS_m13) || defined(LINUX_m13)
	#define FETCH_ADD_m13(dst, val)		__atomic_fetch_add(&(dst), (val), __ATOMIC_ACQ_REL)
	#define ADD_FETCH_m13(dst, val)		__atomic_add_fetch(&(dst), (val), __ATOMIC_ACQ_REL)
#else  // WINDOWS_m13
	#define FETCH_ADD_m13(dst, val)		((sizeof(dst) == 8) ? (si8) InterlockedExchangeAdd64((volatile LONG64 *) &(dst), (LONG64) (val)) : (si8) InterlockedExchangeAdd((volatile LONG *) &(dst), (LONG) (val)))
	#define ADD_FETCH_m13(dst, val)		((sizeof(dst) == 8) ? (si8) InterlockedAdd64((volatile LONG64 *) &(dst), (LONG64) (val)) : (si8) InterlockedAdd((volatile LONG *) &(dst), (LONG) (val)))
#endif

// relaxed store & load: atomic, no barrier; for telemetry snapshots & counters (any scalar of a
// word or less)
#if defined(MACOS_m13) || defined(LINUX_m13) || defined(__clang__) || defined(__GNUC__)
	#if defined(__clang__)
		#if !__is_identifier(__typeof_unqual__)  // (a keyword: this clang has it)
			#define RELAXED_TYPEOF_m13(x)	__typeof_unqual__(x)
		#endif
	#elif __GNUC__ >= 14
		#define RELAXED_TYPEOF_m13(x)	__typeof_unqual__(x)
	#endif
	#ifndef RELAXED_TYPEOF_m13
		#define RELAXED_TYPEOF_m13(x)	__typeof__(x)
	#endif
	#define RELAXED_STORE_m13(dst, val)	do { RELAXED_TYPEOF_m13(dst) _rs_m13 = (val); __atomic_store(&(dst), &_rs_m13, __ATOMIC_RELAXED); } while (0)
	#define RELAXED_LOAD_m13(src)		({ RELAXED_TYPEOF_m13(src) _rl_m13; __atomic_load(&(src), &_rl_m13, __ATOMIC_RELAXED); _rl_m13; })
#else  // WINDOWS_m13, MSVC: an aligned access of a word or less is atomic
	#define RELAXED_STORE_m13(dst, val)	(*(volatile __typeof_unqual__(dst) *) &(dst) = (val))
	#define RELAXED_LOAD_m13(src)		(*(volatile __typeof_unqual__(src) *) &(src))
#endif


#define TRUE_m13	((tern) 1)
#define UNKNOWN_m13	((tern) 0)
#define FALSE_m13	((tern) -1)
#define NOT_SET_m13	UNKNOWN_m13 // common use of tern zero
#define BOOL_FALSE_m13	UNKNOWN_m13

// Ternary Macros
#define TERN_TO_BOOL_m13(x)	(((x) == TRUE_m13) ? TRUE_m13 : BOOL_FALSE_m13) // convert ternary to boolean  (unknown/unset set to false)
#define BOOL_TO_TERN_m13(x)	(((x) == TRUE_m13) ? TRUE_m13 : FALSE_m13) // convert boolean to ternary  (unknown/unset not defined)

// Reserved si8 Values
#define NAN_SI8_m13		((si8) 0x8000000000000000)
#define NEG_INF_SI8_m13		((si8) 0x8000000000000001)
#define POS_INF_SI8_m13		((si8) 0x7FFFFFFFFFFFFFFF)
#define MAX_VAL_SI8_m13		((si8) 0x7FFFFFFFFFFFFFFE)
#define MIN_VAL_SI8_m13		((si8) 0x8000000000000002)

// Reserved ui8 Values
#define POS_INF_UI8_m13		((ui8) 0xFFFFFFFFFFFFFFFF)
#define MAX_VAL_UI8_m13		((ui8) 0x7FFFFFFFFFFFFFFE)
#define MIN_VAL_UI8_m13		((ui8) 0x0000000000000000)

// Reserved si4 Values
#define NAN_SI4_m13		((si4) 0x80000000)
#define NEG_INF_SI4_m13		((si4) 0x80000001)
#define POS_INF_SI4_m13		((si4) 0x7FFFFFFF)
#define MAX_VAL_SI4_m13		((si4) 0x7FFFFFFE)
#define MIN_VAL_SI4_m13		((si4) 0x80000002)

// Reserved ui4 Values
#define POS_INF_UI4_m13		((ui4) 0xFFFFFFFF)
#define MAX_VAL_UI4_m13		((ui4) 0xFFFFFFFE)
#define MIN_VAL_UI4_m13		((ui4) 0x00000000)

// Reserved si2 Values
#define NAN_SI2_m13		((si2) 0x8000)
#define NEG_INF_SI2_m13		((si2) 0x8001)
#define POS_INF_SI2_m13		((si2) 0x7FFF)
#define MAX_VAL_SI2_m13		((si2) 0x7FFE)
#define MIN_VAL_SI2_m13		((si2) 0x8002)

// Reserved ui2 Values
#define POS_INF_UI2_m13		((ui2) 0xFFFF)
#define MAX_VAL_UI2_m13		((ui2) 0xFFFE)
#define MIN_VAL_UI2_m13		((ui2) 0x0000)

#endif // MED_PRIMITIVES_IN_m13


//**********************************************************************************//
//****************************  Pascal Strings (PSTR)  *****************************//
//**********************************************************************************//

// Enhanced Pascal strings
// Useful for large strings, or strings whose length needs to be known often

// (Ultimately all medlib string (STR) functions will be adapted to accept these as void pointers.)

// pstr: memory-only (little-endian tag, holds a pointer): never write to disk or transmit; str[bytes] == 0
// THE TAG: 8 bytes 80..87 (byte 0 is never a utf8 first byte; the rest guard OUTPUT args); see G_generate_UID_m13()
// CALLER: a pstr target must be valid (PSTR_alloc_m13()); a standard-string output under 8 bytes needs byte 0 set

#define PSTR_TAG_BYTE_m13	((ui1) 0x80) // byte 0 of the tag
#define PSTR_TAG_m13		((ui8) 0x8786858483828180) // in memory: 80 81 82 83 84 85 86 87 (reserved in G_generate_UID_m13())
#define PSTR_MAX_BYTES_m13	((ui4) 0xFFFFFFFE) // max chars will be fewer if multibyte

// flags
#define PSTR_FLAG_ALLOCED_m13	((ui4) 1 << 8) // pstr structure was allocated (PSTR_free_m13() frees structure as well as string)
#define PSTR_FLAG_CONST_m13	((ui4) 1 << 9) // string is const (string functions will not modify, resize, or free it)
#define PSTR_FLAG_ASCII_m13	((ui4) 1 << 10) // string is pure ascii (no multibyte characters; chars == bytes)
#define PSTR_FLAGS_ALL_m13	(PSTR_FLAG_ALLOCED_m13 | PSTR_FLAG_CONST_m13 | PSTR_FLAG_ASCII_m13)

// "x" evaluated multiple times: no side effects
// address (8-aligned) & byte 0 gate the test, then the 8 tag bytes, then the rest of the
// structure is validated
#define PSTR_TEST_m13(x)	(((void *) (x) == NULL || ((ui8) (x) & (ui8) 7) != 0) ? FALSE_m13 : ((*((const ui1 *) (x)) != PSTR_TAG_BYTE_m13) ? FALSE_m13 : \
				((((const pstr *) (x))->tag == PSTR_TAG_m13 \
				&& (((const pstr *) (x))->flags & ~PSTR_FLAGS_ALL_m13) == 0 \
				&& ((const pstr *) (x))->str != NULL \
				&& ((const pstr *) (x))->bytes < ((const pstr *) (x))->msize) ? TRUE_m13 : FALSE_m13))) // TRUE_m13 if x is a pstr pointer
// known & ignorable under the memory sanitizer: the test reads uninitialized OUTPUT buffers by design (THE TAG)
// in such a build only, PSTR_m13() goes through PSTR_msan_m13(), which the tool is told not to check
#if defined(__has_feature)
	#if __has_feature(memory_sanitizer)
		#define PSTR_MSAN_m13
	#endif
#endif
#ifdef PSTR_MSAN_m13
	#define PSTR_m13(x)	PSTR_msan_m13((const void *) (x))
#else
	#define PSTR_m13(x)	PSTR_TEST_m13(x)
#endif

// typedefs
typedef struct {
	ui8	tag; // marker for pstr vs *si1 (see THE TAG)
	ui4	flags; // PSTR_FLAG_..._m13
	ui4	bytes; // string length in bytes (not necessarily characters), not including terminal zero
	ui4	chars; // string length in characters (not necessarily bytes), not including terminal zero
	ui4	msize; // bytes allocated to string (including terminal zero)
	si1	*str; // standard C string pointer (terminal zero required)
} pstr;  // (untagged & uncapitalized because it is treated as an elemental type)


// Prototypes
pstr		*PSTR_alloc_m13(si8 n_bytes, ...);  // n_bytes includes terminal zero (becomes msize); varargs(n_bytes negative): ui4 pstr_flags
si8		PSTR_char_count_m13(const si1 *s, si8 n_bytes);  // utf8 character count of first n_bytes of s
si1		*PSTR_ensure_m13(pstr *ps, si8 req_bytes);  // grow to req_bytes (incl. terminal zero); returns string (may move), NULL on failure
void		*PSTR_free_m13(void *ptr);  // pass pstr *, or address of pstr * to also null the local pointer; returns NULL for convenience
#ifdef PSTR_MSAN_m13
tern		PSTR_msan_m13(const void *x) __attribute__((no_sanitize("memory")));  // PSTR_m13() for builds under the uninitialized-memory sanitizer only (see its note)
#endif
void		PSTR_set_counts_m13(pstr *ps);  // set bytes & chars from string content (single pass; use after writing into str directly)

//**********************************************************************************//
//****************  Record Structures Integral to the MED Library  *****************//
//*************** (prototypes & constants declared in medrec_m13.h) ****************//
//**********************************************************************************//


//*************************************************************************************//
//*****************************   Sgmt: Segment Record   ******************************//
//*************************************************************************************//

// A segment record is entered at the Session and or Channel Level for each new segment
// The encryption level for these records is typically set to the same as for metadata section 2

// Structures
typedef struct {
	si8 	end_time;
	union {
		si8	start_samp_num; // session-relative (global indexing) (SAMPLE_NUMBER_NO_ENTRY_m13 for variable frequency, session level entries)
		si8	start_frame_num; // session-relative (global indexing) (FRAME_NUMBER_NO_ENTRY_m13 for variable frequency, session level entries)
		si8	start_idx; // generic sample / frame number
	};
	union {
		si8	end_samp_num; // session-relative (global indexing) (SAMPLE_NUMBER_NO_ENTRY_m13 for variable frequency, session level entries)
		si8	end_frame_num; // session-relative (global indexing) (FRAME_NUMBER_NO_ENTRY_m13 for variable frequency, session level entries)
		si8	end_idx; // generic sample / frame number
	};
	si4	seg_num;
	union {
		sf4	samp_freq; // channel sampling frequency (REC_Sgmt_v10_SAMPLING_FREQUENCY_VARIABLE_m13 in session level records, if sampling frequencies vary across time series channels)
		sf4	frame_rate; // channel frame rate (REC_Sgmt_v10_FRAME_RATE_VARIABLE_m13 in session level records, if frame rates vary across video channels)
		sf4	rate; // generic rate
	};
} REC_Sgmt_v11_m13;
// description follows sampling frequency / frame rate: arbitrary length, padded (with terminal
// zero) to 8-byte alignment

typedef struct {
	si8 end_time;
	union {
		si8	start_samp_num; // session-relative (global indexing)
		si8	start_frame_num; // session-relative (global indexing)
		si8	start_idx; // generic sample / frame number
	};
	union {
		si8	end_samp_num; // session-relative (global indexing)
		si8	end_frame_num; // session-relative (global indexing)
		si8	end_idx; // generic sample / frame number
	};
	ui8	seg_UID;
	si4	seg_num;
	si4	acq_chan_num; // REC_Sgmt_v10_ACQUISITION_CHANNEL_NUMBER_ALL_CHANNELS_m13 in session level records
	union {
		sf8	samp_freq; // channel sampling frequency (REC_Sgmt_v10_SAMPLING_FREQUENCY_VARIABLE_m13 in session level records, if sampling frequencies vary across time series channels)
		sf8	frame_rate; // channel frame rate (REC_Sgmt_v10_FRAME_RATE_VARIABLE_m13 in session level records, if frame rates vary across video channels)
		sf8	rate; // generic rate
	};
} REC_Sgmt_v10_m13; // version 1.0 included for backward compatibility
// Description follows sampling frequency / frame rate in structure.
// The description is an aribitrary length array of characters padded (including terminal zero) to 8 byte alignment (total of structure + string).



//*************************************************************************************//
//****************************   Stat: Statistics Record   ****************************//
//*************************************************************************************//

typedef struct {
	si4 minimum;
	si4 maximum;
	si4 mean;
	si4 median;
	si4 mode;
	sf4 variance;
	sf4 skewness;
	sf4 kurtosis;
} REC_Stat_v10_m13;



//*************************************************************************************//
//********************   CMP Structures required in MED section   *********************//
//*************************************************************************************//

#define CMP_FIXED_BH_BYTES_m13	56

typedef struct {
 // CMP block header fixed region start
	ui8 block_start_UID;
	ui4 block_CRC;
	ui4 block_flags;
	si8 start_time;
	si4 acquisition_channel_number;
	ui4 total_block_bytes;
	ui4 number_of_samples;
	ui2 number_of_records;
	ui2 record_region_bytes;
	ui4 parameter_flags;
	ui2 parameter_region_bytes;
	ui2 protected_region_bytes;
	ui2 discretionary_region_bytes;
	ui2 model_region_bytes;
	ui4 total_header_bytes;
 // CMP block header variable region start
} CMP_FIXED_BH_m13;

typedef struct {
	sf8	user_threshold;
	sf8	algorithm_threshold_LFP;
	sf8	algorithm_threshold_no_filt;
} CMP_VDS_THRESHOLD_MAP_ENTRY_m13;



//**********************************************************************************//
//**********************************  Encryption  **********************************//
//**********************************************************************************//

// Encryption & Password Constants
#define NO_ENCRYPTION_m13			0
#define LEVEL_0_ENCRYPTION_m13			NO_ENCRYPTION_m13
#define LEVEL_1_ENCRYPTION_m13			1
#define LEVEL_2_ENCRYPTION_m13			2
// -128: this header does not know that region's status (not "absent", not "varies")
// fine where the file does not own the region; invalid on disk for its OWN type (see _INVALID_ON_DISK_m13)
#define ENCRYPTION_LEVEL_UNKNOWN_m13		-128
#define LEVEL_0_ACCESS_m13			LEVEL_0_ENCRYPTION_m13
#define LEVEL_1_ACCESS_m13			LEVEL_1_ENCRYPTION_m13
#define LEVEL_2_ACCESS_m13			LEVEL_2_ENCRYPTION_m13
#define LEVEL_1_ENCRYPTION_DECRYPTED_m13	-LEVEL_1_ENCRYPTION_m13
#define LEVEL_2_ENCRYPTION_DECRYPTED_m13	-LEVEL_2_ENCRYPTION_m13
// never on disk in a file's own map entry: decrypted transients & "no entry" (fine in memory &
// in entries its type does not govern)
#define ENCRYPTION_LEVEL_INVALID_ON_DISK_m13(level)	((G_encryption_decrypted_state_m13(level) == TRUE_m13 || (level) == ENCRYPTION_LEVEL_UNKNOWN_m13) ? TRUE_m13 : FALSE_m13)
#define ENCRYPTION_BLOCK_BYTES_m13		16 // AES-128
#define ENCRYPTION_KEY_BYTES_m13		176 // AES-128 = ((AES_NR + 1) * AES_NK * AES_NB)
#define ENCRYPTION_KEY_BLOCKS_m13		(ENCRYPTION_KEY_BYTES_m13 >> 4)
#define ENCRYPTION_KEY_BYTES_256_m13		240 // AES-256 = ((AES_NR_256 + 1) * AES_NB * 4)
#define PASSWORD_BYTES_m13			64 // cap in UTF-8 BYTES (one SHA-256 block): longer is refused, never reduced
#define LEGACY_PASSWORD_BYTES_m13		ENCRYPTION_BLOCK_BYTES_m13 // schema 0 (READ-ONLY): the terminal-byte reduction cap, the unsalted hash input & the AES-128 key
						// the password bytes doubled as; also the transport's (TR_*) password key width - peer interop, legacy by design
#define GENERATED_PASSWORD_BYTES_m13		ENCRYPTION_BLOCK_BYTES_m13 // G_generate_password_m13(): a machine password is 16 typable CSPRNG bytes (~105 bits - its
						// KDF floor is CRYPTO_KDF_EXPONENT_MIN_GEN_m13); the key-ceremony library's L3 matrix is this width
#define MAX_PASSWORD_CHARACTERS_m13		64 // BUFFER sizing only (MAX_UTF8_PASSWORD_BYTES_m13 == x4): the acceptance cap is PASSWORD_BYTES_m13 BYTES of UTF-8, not characters
#define MIN_NEW_PASSWORD_CHARACTERS_m13		8 // enforced only when SETTING a password; reads accept any length (legacy files may be shorter)
#define MIN_NEW_L3_PASSWORD_CHARACTERS_m13	12 // floor for a human-entered L3 password (unlocks everything); machine-generated exempt
#define RECOMMENDED_PASSWORD_CHARACTERS_m13	12 // warn (do not reject) below this when setting a password
// creation-time character-class policy: opt-in, default NONE (length & KDF carry the strength);
// bitmask of required classes
// enforced only by G_check_new_password_m13(); reads never check
#define PW_CLASS_LOWER_m13	((ui1) 1 << 0) // a-z
#define PW_CLASS_UPPER_m13	((ui1) 1 << 1) // A-Z
#define PW_CLASS_DIGIT_m13	((ui1) 1 << 2) // 0-9
#define PW_CLASS_SYMBOL_m13	((ui1) 1 << 3) // any other byte (punctuation, & non-ASCII UTF-8)
#define PW_CLASS_ALL_m13	(PW_CLASS_LOWER_m13 | PW_CLASS_UPPER_m13 | PW_CLASS_DIGIT_m13 | PW_CLASS_SYMBOL_m13)
#define GLOBALS_NEW_PASSWORD_REQUIRED_CLASSES_DEFAULT_m13	((ui1) 0) // no composition rule (recommended)
#define GLOBALS_NEW_PASSWORD_MIN_CLASSES_DEFAULT_m13	((ui1) 0) // no minimum-category rule (recommended default: off)
#define GLOBALS_NEW_PASSWORD_MIN_CLASSES_STANDARD_m13	((ui1) 3) // the generally-accepted opt-in: >= 3 of the 4 categories (Active Directory complexity default)
#define MAX_ASCII_PASSWORD_STRING_BYTES_m13	(MAX_PASSWORD_CHARACTERS_m13 + 1) // 1 byte per character in ascii plus terminal zero
#define MAX_UTF8_PASSWORD_BYTES_m13		(MAX_PASSWORD_CHARACTERS_m13 * 4) // up to 4 bytes per character in UTF-8
#define MAX_PASSWORD_STRING_BYTES_m13		(MAX_UTF8_PASSWORD_BYTES_m13 + 1) // 1 byte for null-termination
#define PASSWORD_VALIDATION_FIELD_BYTES_m13	16 // pinned: the schema-0 field width (schema 1 raises PASSWORD_BYTES_m13)
#define PASSWORD_HINT_BYTES_m13			256
#define ENTER_PASSWORD_NAP_m13			"10 ms" // G_enter_password_m13() timeout wait: Windows has no poll() on a console handle, so it naps between _kbhit() tests
#define ENTER_PASSWORD_NAP_MS_m13		10 // ENTER_PASSWORD_NAP_m13 in milliseconds (the loop counts its own elapsed time)

// Crypto Schemas (universal header crypto_schema field; taken from UH protected region: zeros in older files == legacy)
#define CRYPTO_SCHEMA_LEGACY_m13	((ui1) 0) // MED 1.1 original: unsalted truncated SHA-256 validation fields, password bytes used directly as AES-128 key (READ-ONLY: no new files)
#define CRYPTO_SCHEMA_1_m13		((ui1) 1) // salted (session UID) PBKDF2-HMAC-SHA-256 master secret; HMAC-derived validation fields & AES-256 keys
#define CRYPTO_SCHEMA_DEFAULT_m13	CRYPTO_SCHEMA_1_m13

// SCHEMA 1 = THE SLOT TABLE (spec med_crypto_schema_1_spec.md §2-§5): a SLOT wraps K_1, K_2 or K_3
// K's are 32-byte CSPRNG draws, permanent for the file; rotation, revocation & grants are header-only
// a file is MODE P (passwords) or MODE K (keypairs), never both (§4)
#define CRYPTO_CTL_TAG_m13		"CRYP"		// the control header's tag (UH_CRYPTO_CTL_m13.tag)
#define CRYPTO_CTL_VERSION_m13		((ui1) 2) // 2: AES-256-XTS; 1 (development era: AES-256 ECB) - its encrypted data is refused
#define CRYPTO_MODE_NONE_m13		((ui1) 0)	// zero fill: no credentials (an unencrypted session)
#define CRYPTO_MODE_P_m13		((ui1) 1)	// passwords: 3 password slots + 2 chain slots carrying the fold (K_L || pw_L)
#define CRYPTO_MODE_K_m13		((ui1) 2)	// keypairs: 2 grant slots + 2 key-only chain slots
#define KEY_SRC_NONE_m13		((ui1) 0)	// zero fill: an empty slot
#define KEY_SRC_PASSWORD_m13		((ui1) 1)	// PBKDF2(password, SALT_BASE, 2^exponent)
#define KEY_SRC_LEVEL_ABOVE_m13		((ui1) 2)	// HMAC(K_A, "MED chain" || L), A = the next PRESENT level above L, not L + 1 (§3.1)
#define KEY_SRC_KEYPAIR_m13		((ui1) 3)	// sealed to a public key (the in-tree X25519 box); custody is not the format's business
#define KEY_SRC_EXTERNAL_m13		((ui1) 4)	// an opaque blob resolved by a registered callback (§3.4)
#define KEY_SRC_ARMED_m13		((ui1) 5)	// G_arm_session_key_m13(): nothing stored
#define UH_SLOT_ENABLED_m13		((ui1) 1)	// UH_SLOT_HDR_m13.flags: POSITIVE polarity - the zero fill is "off"
#define UH_SLOT_HYBRID_m13		((ui1) 2)	// UH_SLOT_HDR_m13.flags, keypair slots: the box secret also takes the ML-KEM shared secret whose ciphertext is in section 1 (§6)
#define CRYPTO_K_BYTES_m13		32		// K_L: one level's key, random, permanent; == CRYPTO_MASTER_BYTES_m13 (the secret a credential yields, the armed key, the cached key)
// anchor at a P -> K conversion: re-anchor or clear, never silently keep
#define CRYPTO_ANCHOR_REANCHOR_m13	0	// the default: the converter's armed anchor key seals K_3 (minted if the session had none); none armed => cleared
#define CRYPTO_ANCHOR_CLEAR_m13		1	// no anchor on the converted copy
#define CRYPTO_ANCHOR_KEEP_m13		2	// an explicit choice: the owner's anchor holder keeps recovery (& decrypt capability, §6.2) over this copy
#define CRYPTO_KEK_STRING_m13		"MED kek"	// KEK = HMAC(secret, "MED kek" || SALT_BASE || level || key_source || wrap_nonce); nonce fresh on every write
#define UH_VERIFIER_BYTES_m13		16		// verifier = HMAC(K_1, validate string)[0:16]; checked first: the CTR wrap is unauthenticated
#define UH_SLOT_WRAP_NONCE_BYTES_m13	3
#define UH_SLOT_HDR_BYTES_m13		8
#define UH_PW_SLOT_BYTES_m13		40		// header 8 + wrapped K_L 32
#define UH_CHAIN_P_SLOT_BYTES_m13	104		// header 8 + wrapped (K_L 32 || pw_L 64): THE FOLD - string recovery is the chain (§3.1)
#define UH_CHAIN_K_SLOT_BYTES_m13	40		// header 8 + wrapped K_L 32 (mode K: no strings exist to recover - a keys-only anchor, §6)
#define UH_KEYPAIR_SLOT_BYTES_m13	72		// header 8 + ephemeral public key 32 + sealed K_L 32
#define UH_CRYPTO_CTL_BYTES_m13		8
// byte map: key-slot runs A 568-823, B 864-903, C 926-965, D 966-1015; lib_mod_time 1016 LAST
// a slot's POSITION names its level; its header says what wraps it (key_source) & whether in use
// mode P: chain_l2|chain_l1|pw_l1 in A, pw_l2 in B, pw_l3 in C; mode K: kchain & grants in A; verifier in D
#define UH_CRYPTO_CTL_OFFSET_m13	568		// both modes
#define UH_CHAIN_L2_SLOT_OFFSET_m13	576		// mode P: K_2 || pw_2 under the next present level above (K_3)
#define UH_CHAIN_L1_SLOT_OFFSET_m13	680		// mode P: K_1 || pw_1 under the next present level above
#define UH_PW_L1_SLOT_OFFSET_m13	784		// mode P: K_1 under the level-1 password
#define UH_PW_L2_SLOT_OFFSET_m13	864		// mode P: K_2 under the level-2 password (run B)
#define UH_PW_L3_SLOT_OFFSET_m13	926		// mode P: K_3 under the level-3 password (run C)
#define UH_VERIFIER_OFFSET_m13		966		// the verifier (both modes; run D)
#define UH_RESERVED_OFFSET_m13		982		// the reserve: 34 bytes, zero (lib_mod_time follows at 1016, the LAST field)
#define UH_RESERVED_BYTES_m13		34
#define UH_CRYPTO_RUN_B_OFFSET_m13	864		// the key-slot runs a credential write zeroes, copies & compares as bytes: B = pw_l2
#define UH_CRYPTO_RUN_B_BYTES_m13	40
#define UH_CRYPTO_RUN_C_OFFSET_m13	926		// C = pw_l3
#define UH_CRYPTO_RUN_C_BYTES_m13	40
#define UH_CRYPTO_RUN_D_OFFSET_m13	966		// D = the verifier & the reserve
#define UH_CRYPTO_RUN_D_BYTES_m13	50
#define UH_KCHAIN_L2_SLOT_OFFSET_m13	576		// mode K: K_2 under K_3
#define UH_KCHAIN_L1_SLOT_OFFSET_m13	616		// mode K: K_1 under K_2
#define UH_GRANT_1_SLOT_OFFSET_m13	656		// mode K: a keypair grant
#define UH_GRANT_2_SLOT_OFFSET_m13	728		// mode K: a keypair grant (800-823 zero)
#define CRYPTO_KDF_EXPONENT_DEFAULT_m13	((ui1) 20) // KDF iterations == 2^n; 2^20 ~= 1.05M meets current external guidance (OWASP ~600k for PBKDF2-SHA256);
						// ~300-400 ms per password per session open with hardware SHA (longer in software); recorded per file
						// KDF exponent policy (G_suggest_kdf_exponent_m13()): constant total attack cost, so entropy + exponent matters
						// exponent frozen in the universal header at creation (WORM); wall-clock varies ~5-20x with hardware vs software SHA
#define CRYPTO_KDF_TARGET_BITS_m13	((si4) 20) // entropy + exponent target: suggested exponent = target - discounted estimate,
						// capped at CRYPTO_KDF_EXPONENT_DEFAULT_m13 (a weak password gets today's normal cost, never a punitive one)
#define CRYPTO_KDF_EXPONENT_MIN_m13	((ui1) 17) // hard floor for HUMAN-entered passwords - NOT overridable (enforced in G_generate_password_data_m13())
#define CRYPTO_KDF_EXPONENT_MIN_GEN_m13	((ui1) 10) // hard floor for LIBRARY-GENERATED passwords (entropy is known: ~105 bits of CSPRNG typable bytes)
#define CRYPTO_KDF_EXPONENT_MAX_m13	((ui1) 40) // sanity ceiling (2^40 iterations is already absurd; guards a fat-fingered override)
#define UH_KDF_EXPONENT_LEVELS_m13	4  // [0]=L1 [1]=L2 [2]=L3 [3]=reserved L4; filled from the password slots
#define CRYPTO_KDF_ESTIMATE_HAIRCUT_m13	((si4) 30) // bits subtracted from the estimate first: estimators over-credit outside their tables
#define CRYPTO_KDF_REWARD_DIVISOR_m13	((si4) 8) // entropy bits per exponent step down; a wide band avoids a cliff (estimates fail by over-crediting)
#define CRYPTO_KDF_CALIBRATION_ITERATIONS_m13	(1 << 14) // PBKDF2 is linear in iterations: time a short burst & extrapolate (see G_kdf_open_time_estimate_m13())
#define CRYPTO_KDF_SLOW_MACHINE_FACTOR_m13	((sf8) 8.0) // software-SHA machines run this much slower than hardware-SHA: the "up to" figure shown to users

#define CRYPTO_KDF_SALT_EXTENSION_BYTES_m13	8 // universal header kdf_salt_extension field: KDF salt = session UID (8) then extension (8)
#define CRYPTO_KDF_SALT_BYTES_m13	(UID_BYTES_m13 + CRYPTO_KDF_SALT_EXTENSION_BYTES_m13) // 16 bytes == 128 bits (NIST SP 800-132 requires >= 128-bit random salt)
#define CRYPTO_MASTER_BYTES_m13		CRYPTO_K_BYTES_m13 // the secret a credential yields = one level's K
#define CRYPTO_VALIDATE_STRING_m13	"MED validate" // HMAC context: master -> validation field
#define CRYPTO_ENCRYPT_STRING_m13	"MED encrypt" // HMAC context: master -> AES-256 key (XTS's data key, Key_1)
#define CRYPTO_TWEAK_STRING_m13		"MED tweak" // HMAC context: master -> XTS's tweak key (Key_2)
#define CRYPTO_VIDEO_STRING_m13		"MED video" // HMAC context: master -> video's AES-256-CTR key
#define CRYPTO_CHAIN_STRING_m13		"MED chain" // unused by the slot table (a chain KEK derives via CRYPTO_KEK_STRING_m13, LEVEL_ABOVE)
#define CRYPTO_ANCHOR_STRING_m13	"MED anchor" // HMAC context: X25519 shared secret -> a sealed slot's SECRET (then the KEK, as for every slot)
#define CRYPTO_ANCHOR_HYBRID_STRING_m13	"MED-kem-v1 anchor" // HMAC key of the bound hybrid combiner for the recovery anchor; this string IS format
#define CRYPTO_TR3_HYBRID_STRING_m13	"MED-kem-v1 TR3" // the same for TR version 3's key exchange (server connections)
#define CRYPTO_GRANT_HYBRID_STRING_m13	"MED-kem-v1 grant" // the same for a hybrid grant (mode K); this string IS format
#define GRANT_PUBLIC_KEY_BYTES_m13	(32 + 1184)	// a grantee's hybrid public key: X25519 (32) || ML-KEM-768 encapsulation key (1184)
#define GRANT_PRIVATE_KEY_BYTES_m13	(32 + 2400)	// its private key: X25519 (32) || ML-KEM-768 decapsulation key (2400)

// Recovery Anchor (spec §6): a KEYPAIR SLOT in metadata section 1 sealing K_3 to the holder's X25519 key
// HYBRID adds ML-KEM-768; an armed anchor can DECRYPT (§6.2); arming needs only public keys (air-gap ok)
// the kind is derived from the slot (G_anchor_type_m13()), never stored
#define ANCHOR_TYPE_NONE_m13		((ui1) 0) // no anchor slot: a lost top credential loses the data (nobody asked for recovery)
#define ANCHOR_TYPE_X25519_m13		((ui1) 2) // the anchor slot is sealed to an X25519 public key alone
#define ANCHOR_TYPE_X25519_MLKEM_m13	((ui1) 3) // HYBRID, default: curve alone or KEM alone opens nothing; no ML-KEM => holder-only, not malformed
#define ESCROW_FIELD_BYTES_m13		16 // pinned: the schema-0 field width (an AES block)
#define ANCHOR_ESCROW_FIELD_BYTES_m13	48 // schema 0 anchor box (ephemeral X25519 pub 32 + AES-256 sealed key 16): never written again

// Session Key Cache: schema-1 master-secret cache in the OS key store (see session_key_cache RC
// field)
#define SESSION_KEY_CACHE_ID_BYTES_m13		16					// SHA-256(KDF salt || the three password slots' exponents)[0:16] - identifies the session's crypto material
#define SESSION_KEY_CACHE_FP_BYTES_m13		8					// password fingerprint: validates a cache hit cheaply (~2^10 hashes) without the full KDF
#define SESSION_KEY_CACHE_FP_EXPONENT_m13	10					// 2^10 inner PBKDF2 iterations: invisible at the hit, restores a guessing floor if the OS store leaks
#define SESSION_KEY_CACHE_BOOT_ID_BYTES_m13	8					// boot the entry was cached in: a get in another boot evicts & misses (keys never survive reboot)
#define SESSION_KEY_CACHE_BLOB_BYTES_m13	(CRYPTO_MASTER_BYTES_m13 + 8 + SESSION_KEY_CACHE_FP_BYTES_m13 + SESSION_KEY_CACHE_BOOT_ID_BYTES_m13)	// stored: K (32) || si8 expiry (unix s) || password fingerprint (8) || boot id (8); derived, never a literal
#define SESSION_KEY_CACHE_SERVICE_m13		"MED session key cache"			// OS key-store service label
#define SESSION_KEY_CACHE_LOCK_NAME_m13		".med_skc.lock"				// (keychain & credential store) the per-user lock file beside ~/.medlibrc: the table's writers take it
#define SESSION_KEY_CACHE_LOCK_WAIT_MS_m13	2000					// a writer waits this long for the lock, then caches nothing (a later miss, never a wrong key)
#define SESSION_KEY_CACHE_ROW_BYTES_m13		(SESSION_KEY_CACHE_ID_BYTES_m13 + SESSION_KEY_CACHE_BLOB_BYTES_m13)	// a table row: cache id || blob = 72
#define SESSION_KEY_CACHE_TABLE_ACCOUNT_m13	"table"					// keychain & credential store: the ONE item per user; every cached master is a row
#if SKC_BACKEND_m13 == SKC_BACKEND_CREDMAN_m13
	#define SESSION_KEY_CACHE_TABLE_ROWS_m13	(CRED_MAX_CREDENTIAL_BLOB_SIZE / SESSION_KEY_CACHE_ROW_BYTES_m13)	// the most recent rows kept: what one credential holds (2560 / 72 = 35)
#else
	#define SESSION_KEY_CACHE_TABLE_ROWS_m13	64					// most recent rows kept
#endif

// Password Data Structure
typedef struct {
	ui1	level_1_encryption_key[ENCRYPTION_KEY_BYTES_m13]; // AES-128 expanded key (legacy crypto schema)
	ui1	level_2_encryption_key[ENCRYPTION_KEY_BYTES_m13]; // AES-128 expanded key (legacy crypto schema)
	ui1	level_1_encryption_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // AES-256 expanded key (crypto schema 1 & above)
	ui1	level_2_encryption_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // AES-256 expanded key (crypto schema 1 & above)
	ui1	level_1_decryption_key[ENCRYPTION_KEY_BYTES_m13]; // AES-128 equivalent-inverse-cipher schedule (see AES_inv_key_schedule_m13())
	ui1	level_2_decryption_key[ENCRYPTION_KEY_BYTES_m13]; // AES-128 equivalent-inverse-cipher schedule
	ui1	level_1_decryption_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // AES-256 equivalent-inverse-cipher schedule
	ui1	level_2_decryption_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // AES-256 equivalent-inverse-cipher schedule
	ui1	level_1_tweak_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // XTS tweak key (Key_2), expanded
	ui1	level_2_tweak_key_256[ENCRYPTION_KEY_BYTES_256_m13];
	ui1	level_1_video_key_256[ENCRYPTION_KEY_BYTES_256_m13]; // video's CTR key, expanded
	ui1	level_2_video_key_256[ENCRYPTION_KEY_BYTES_256_m13];
	si1	level_1_password_hint[PASSWORD_HINT_BYTES_m13];
	si1	level_2_password_hint[PASSWORD_HINT_BYTES_m13];
	ui1	K[3][CRYPTO_K_BYTES_m13]; // K_1, K_2, K_3 as reached by the credential [level - 1]; data keys derive from K[0] & K[1]; K[2] never touches data
	tern	K_valid[3];		// which K[] hold a key (a level-1 credential reaches K_1 only; level 2 reaches K_2 & K_1; level 3 or the anchor, all three)
	ui1	access_level;
	ui1	crypto_schema; // schema of the universal header the passwords were processed against
	tern	level_1_legacy_key_valid; // legacy AES-128 keys need the raw password bytes: not derivable via the other level
	tern	level_2_legacy_key_valid;
	tern	processed;
	tern 	hints_exist;  // if (*level_1_password_hint || *level_2_password_hint)
} PASSWORD_DATA_m13;

// filled by G_password_info_m13() from ONE metadata file's header + section 1 (no open, no side effects)
// password == NULL: learn whether / what to prompt (no KDF); call again with it to validate; records not consulted
typedef struct {
	tern	encrypted;	// password protection present (== a Level-1 password is set); FALSE => no password needed to open
	tern	level_2_exists;	// a Level-2 (full-access) password is also set
	tern	hints_exist;
	ui1	crypto_schema;	// CRYPTO_SCHEMA_LEGACY_m13 (0, read-only) or CRYPTO_SCHEMA_1_m13 (current)
	ui1	kdf_exponent[UH_KDF_EXPONENT_LEVELS_m13];	// per-level KDF iterations 2^n, [3]=reserved; 0 under legacy schema or with no password slot
	// encryption-level MAP (si1 codes: NO_ENCRYPTION_m13 / LEVEL_1/2_ENCRYPTION_m13; ENCRYPTION_LEVEL_UNKNOWN_m13 == unknown):
	// from this header's UH bytes for MED 1.1+, from metadata section 1 for MED 1.0. Records are NOT here (read a records header).
	si1	metadata_section_2_encryption;
	si1	metadata_section_3_encryption;
	si1	time_series_data_encryption;
	si1	video_data_encryption;
	si1	level_1_password_hint[PASSWORD_HINT_BYTES_m13];
	si1	level_2_password_hint[PASSWORD_HINT_BYTES_m13];
	ui1	access_level;	// meaningful ONLY when a password was supplied: LEVEL_1_ACCESS_m13 / LEVEL_2_ACCESS_m13, or 0 (none / incorrect)
} PASSWORD_INFO_m13;



//**********************************************************************************//
//********************************  MED Constants  *********************************//
//**********************************************************************************//

// Versioning Constants
#define MED_FORMAT_VERSION_MAJOR_m13		1 // restricted to single digits 1 through 9
#define MED_FORMAT_VERSION_MINOR_m13		1 // restricted to 0 through 254, minor version resets to zero with new major format version
#define MED_LIBRARY_VERSION_m13			3 // restricted to 1 through 254, library version resets to one with new major format version
#define MED_VERSION_NO_ENTRY_m13		0xFF
#define MED_FULL_FORMAT_NAME_m13		"\"" ## MED_VERSION_MAJOR_m13 ## "." ## MED_VERSION_MINOR_m13 ## "\""
#define MED_FULL_LIBRARY_NAME_m13		"\"" ## MED_FULL_FORMAT_NAME_m13 ## "." ## MED_LIBRARY_VERSION_m13 ## "\""
#define MED_LIBRARY_TAG_m13			"\"_m" ## MED_VERSION_MAJOR_m13 ## MED_LIBRARY_VERSION_m13 ## "\""

// Miscellaneous Constants
#define NAME_BYTES_m13				256 // utf8[63]
#define SEG_NAME_BYTES_m13 			(NAME_BYTES_m13 + 8)
#define SESS_NAME_BY_CODE_BYTES_m13		14 // G_session_name_by_code_m13(): "Sess_" & 8 hex digits & its terminal zero
#define SESS_NAME_BY_TIME_BYTES_m13		32 // G_session_name_by_time_m13(): "Sess_Www_dd_Mmm_yyyy_hh-mm-ss" & its terminal zero
#define VID_NAME_BYTES_m13 			(SEG_NAME_BYTES_m13 + 8)
#define MAX_NAME_BYTES_m13			VID_NAME_BYTES_m13
#define PATH_BYTES_m13				1024 // utf8[255]
#define INDEX_BYTES_m13				24
#define BIG_ENDIAN_m13				0
#define LITTLE_ENDIAN_m13			1
#define TYPE_BYTES_m13				5
#define TYPE_STRLEN_m13				4
#define UID_BYTES_m13				8
#define UID_NO_ENTRY_m13			0
#define PAD_BYTE_VALUE_m13			0x7e // ascii tilde ("~") as si1
#define FILE_NUMBERING_DIGITS_m13		4
#define RATE_NO_ENTRY_m13			-1.0
#define SAMPLING_FREQUENCY_NO_ENTRY_m13		RATE_NO_ENTRY_m13
#define FRAME_RATE_NO_ENTRY_m13			RATE_NO_ENTRY_m13
#define RATE_VARIABLE_m13			-2.0
#define SAMPLING_FREQUENCY_RATE_VARIABLE_m13	RATE_VARIABLE_m13
#define FRAME_RATE_VARIABLE_m13			RATE_VARIABLE_m13
#define UNKNOWN_NUMBER_OF_ENTRIES_m13		-1
#define SEGMENT_NUMBER_NO_ENTRY_m13		0 // segments number from one
#define FIRST_OPEN_SEG_m13			-1
#define CHANNEL_NUMBER_NO_ENTRY_m13		-1
#define CHANNEL_NUMBER_ALL_CHANNELS_m13		-2
#define DOES_NOT_EXIST_m13			FALSE_m13 // -1
#define EXISTS_ERR_m13				UNKNOWN_m13 // 0
#define FILE_EXISTS_m13				TRUE_m13 // 1
#define DIR_EXISTS_m13				((si1) 2)
#define SIZE_STRING_BYTES_m13			32
#define UNKNOWN_SEARCH_m13			0
#define TIME_SEARCH_m13				1
#define INDEX_SEARCH_m13			2
#define NO_OVERFLOWS_m13			4 // e.g. in find_index_m13(), restrict returned index to valid segment values
#define IPV4_ADDRESS_BYTES_m13			4
#define POSTAL_CODE_BYTES_m13			16
#define LOCALITY_BYTES_m13			64  // ascii[63]
#define ORGANIZATION_BYTES_m13		128  // ipinfo "org" (ASN + operator)
#define THREAD_NAME_BYTES_m13			64
#define SAMPLE_NUMBER_EPS_m13			((sf8) 0.0001)
#define FRAME_NUMBER_EPS_m13			((sf8) 0.001)
#define UNMAPPED_CHAN_m13			((si4) -1)
#define NO_FLAGS_m13				0

// compile-time structure layout check: a wrong layout or packing fails the BUILD at the field
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
	#define LAYOUT_ASSERT_m13(cond, msg)	_Static_assert(cond, msg)
#else  // C89-portable: a negative array size is a compile error (unique typedef name per line)
	#define LAYOUT_CAT2_m13(a, b)		a##b
	#define LAYOUT_CAT_m13(a, b)		LAYOUT_CAT2_m13(a, b)
	#define LAYOUT_ASSERT_m13(cond, msg)	typedef si1 LAYOUT_CAT_m13(LAYOUT_ASSERT_failed_line_, __LINE__)[(cond) ? 1 : -1]
#endif
#define LAYOUT_FIELD_m13(type, field, off)	LAYOUT_ASSERT_m13(offsetof(type, field) == (size_t) (off), #type "." #field " is misaligned (see adjacent offset defines)")
#define LAYOUT_SIZE_m13(type, bytes)		LAYOUT_ASSERT_m13(sizeof(type) == (size_t) (bytes), #type " size differs from its defined byte count")

#if defined MACOS_m13 || defined LINUX_m13
	#define NULL_DEVICE_m13					"/dev/null"
	#define DIR_BREAK_m13					'/'
	#define GLOBALS_FILE_CREATION_UMASK_DEFAULT_m13		S_IWOTH // removes write permission for "other" (defined in <sys/stat.h>)
#endif // MACOS_m13 || LINUX_m13
#ifdef WINDOWS_m13
	#define NULL_DEVICE_m13					"NUL"
	#define DIR_BREAK_m13					'\\'
	#define GLOBALS_FILE_CREATION_UMASK_DEFAULT_m13		0 // full permissions for everyone (Windows does not support "other" category)
	#define PRINTF_BUF_LEN_m13				1024

 // MacOS / Linux constants for mprotect_m13()
	#define PROT_NONE	((si4) 0) // page can not be accessed
	#define PROT_READ	((si4) 1 << 0) // page can be read
	#define PROT_WRITE	((si4) 1 << 1) // page can be written
	#define PROT_EXEC	((si4) 1 << 2) // page can be executed
#endif

// Pipes
#define READ_END_m13		0
#define WRITE_END_m13		1

// Target Value Constants (ui4)
#define NO_IDX_m13			-1 // assigned to signed values (si4 or si8)
#define FIND_DEFAULT_MODE_m13		0
#define FIND_START_m13			(1 << 0)
#define FIND_END_m13			(1 << 1)
#define FIND_CENTER_m13			(1 << 2)
#define FIND_PREVIOUS_m13		(1 << 3)
#define FIND_CURRENT_m13		(1 << 4)
#define FIND_NEXT_m13			(1 << 5)
#define FIND_CLOSEST_m13		(1 << 6)
#define FIND_LAST_BEFORE_m13		(1 << 7)
#define FIND_FIRST_ON_OR_AFTER_m13	(1 << 8)
#define FIND_LAST_ON_OR_BEFORE_m13	(1 << 9)
#define FIND_FIRST_AFTER_m13		(1 << 10)
#define FIND_ABSOLUTE_m13		(1 << 30) // session relative sample numbering
#define FIND_RELATIVE_m13		((ui4) 1 << 31) // segment relative sample numbering

// Text Color Constant Strings
#ifdef MATLAB_m13 // Matlab doesn't do text coloring this way (can be done with CPRINTF())
	#define TC_BLACK_m13		""
	#define TC_RED_m13		""
	#define TC_GREEN_m13		""
	#define TC_YELLOW_m13		""
	#define TC_BLUE_m13		""
	#define TC_MAGENTA_m13		""
	#define TC_CYAN_m13		""
	#define TC_LIGHT_GRAY_m13	""
	#define TC_DARK_GRAY_m13	""
	#define TC_LIGHT_RED_m13	""
	#define TC_LIGHT_GREEN_m13	""
	#define TC_LIGHT_YELLOW_m13	""
	#define TC_LIGHT_BLUE_m13	""
	#define TC_LIGHT_MAGENTA_m13	""
	#define TC_LIGHT_CYAN_m13	""
	#define TC_WHITE_m13		""
	#define TC_BRIGHT_BLACK_m13	""
	#define TC_BRIGHT_RED_m13	""
	#define TC_BRIGHT_GREEN_m13	""
	#define TC_BRIGHT_YELLOW_m13	""
	#define TC_BRIGHT_BLUE_m13	""
	#define TC_BRIGHT_MAGENTA_m13	""
	#define TC_BRIGHT_CYAN_m13	""
	#define TC_BRIGHT_WHITE_m13	""
	#define TC_RESET_m13		""
 // non-color constants
	#define TC_BOLD_m13		""
	#define TC_BOLD_RESET_m13	""
	#define TC_UNDERLINE_m13	""
	#define TC_UNDERLINE_RESET_m13	""
#else // MATLAB_m13
	#define TC_BLACK_m13		"\033[30m"
	#define TC_RED_m13		"\033[31m"
	#define TC_GREEN_m13		"\033[32m"
	#define TC_YELLOW_m13		"\033[33m"
	#define TC_BLUE_m13		"\033[34m"
	#define TC_MAGENTA_m13		"\033[35m"
	#define TC_CYAN_m13		"\033[36m"
	#define TC_LIGHT_GRAY_m13	"\033[37m"
	#define TC_DARK_GRAY_m13	"\033[90m"
	#define TC_LIGHT_RED_m13	"\033[91m"
	#define TC_LIGHT_GREEN_m13	"\033[92m"
	#define TC_LIGHT_YELLOW_m13	"\033[93m"
	#define TC_LIGHT_BLUE_m13	"\033[94m"
	#define TC_LIGHT_MAGENTA_m13	"\033[95m"
	#define TC_LIGHT_CYAN_m13	"\033[96m"
	#define TC_WHITE_m13		"\033[97m"
	#define TC_BRIGHT_BLACK_m13	"\033[30;1m"
	#define TC_BRIGHT_RED_m13	"\033[31;1m"
	#define TC_BRIGHT_GREEN_m13	"\033[32;1m"
	#define TC_BRIGHT_YELLOW_m13	"\033[33;1m"
	#define TC_BRIGHT_BLUE_m13	"\033[34;1m"
	#define TC_BRIGHT_MAGENTA_m13	"\033[35;1m"
	#define TC_BRIGHT_CYAN_m13	"\033[36;1m"
	#define TC_BRIGHT_WHITE_m13	"\033[37;1m"
	#define TC_RESET_m13		"\033[0m"
 // non-color constants
	#define TC_BOLD_m13		"\033[1m"
	#define TC_BOLD_RESET_m13	"\033[21m"
	#define TC_UNDERLINE_m13	"\033[4m"
	#define TC_UNDERLINE_RESET_m13	"\033[24m"
#endif // not MATLAB_m13

// Time Related Constants
#define TIMEZONE_ACRONYM_BYTES_m13		8 // ascii[7]
#define TIMEZONE_STRING_BYTES_m13		64 // ascii[63]
#define MAXIMUM_STANDARD_UTC_OFFSET_m13		((si4) 86400)
#define MINIMUM_STANDARD_UTC_OFFSET_m13		((si4) -86400)
#define STANDARD_UTC_OFFSET_NO_ENTRY_m13	((si4) 0x7FFFFFFF)
#define MAXIMUM_DST_OFFSET_m13			7200
#define MINIMUM_DST_OFFSET_m13			0
#define DST_OFFSET_NO_ENTRY_m13			-1
#define TIME_STRING_BYTES_m13			128
#define NUMBER_OF_INDICES_NO_ENTRY_m13		-1
#define NUMBER_OF_SAMPLES_NO_ENTRY_m13		NUMBER_OF_INDICES_NO_ENTRY_m13
#define NUMBER_OF_FRAMES_NO_ENTRY_m13		NUMBER_OF_SAMPLES_NO_ENTRY_m13
#define EMPTY_SLICE_m13				-1
#define INDEX_NO_ENTRY_m13			((si8) 0x8000000000000000)
#define SAMPLE_NUMBER_NO_ENTRY_m13		INDEX_NO_ENTRY_m13
#define FRAME_NUMBER_NO_ENTRY_m13		INDEX_NO_ENTRY_m13
#define BEGINNING_OF_INDICES_m13		((si8) 0x0000000000000000)
#define BEGINNING_OF_SAMPLE_NUMBERS_m13		BEGINNING_OF_INDICES_m13
#define BEGINNING_OF_FRAME_NUMBERS_m13		BEGINNING_OF_INDICES_m13
#define END_OF_INDICES_m13			((si8) 0x7FFFFFFFFFFFFFFF)
#define END_OF_SAMPLE_NUMBERS_m13		END_OF_INDICES_m13
#define END_OF_FRAME_NUMBERS_m13		END_OF_INDICES_m13
#define TIME_NO_ENTRY_m13			((si8) 0x8000000000000000)
#define UUTC_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define TIMELESS_RECORDS_m13			(UUTC_NO_ENTRY_m13 + 1) // a records read starting here returns the timeless (no time) records alone
#define UUTC_EARLIEST_TIME_m13			((si8) 0x0000000000000000) // 00:00:00.000000 Thursday, 1 Jan 1970, UTC
#define UUTC_LATEST_TIME_m13			((si8) 0x7FFFFFFFFFFFFFFF) // 04:00:54.775808 Sunday, 10 Jan 29424, UTC
#define BEGINNING_OF_TIME_m13			UUTC_EARLIEST_TIME_m13
#define END_OF_TIME_m13				UUTC_LATEST_TIME_m13
#define G_OUTC_PLAUSIBLE_USECS_m13		((si8) 366 * (si8) 86400 * (si8) 1000000) // G_plausible_oUTC_m13(): a year either side of the reference (a uUTC time given for an oUTC one sits decades away)
#define CURRENT_TIME_m13			((si8) 0xFFFFFFFFFFFFFFFF) // used with time_string_m13() & generate_recording_time_offset_m13()
#define TWENTY_FOURS_HOURS_m13			((si8) 86400000000)
#define Y2K_m13					((si8) 0x00035D013B37E000) // 00:00:00.000000 Saturday, 1 Jan 2000, UTC (946684800000000 decimal)
#define WIN_TICKS_PER_USEC_m13			((si8) 10)
#define WIN_USECS_TO_EPOCH_m13			((si8) 11644473600000000)

// Time Change Code Constants
#define DTCC_VALUE_NOT_OBSERVED_m13			0
#define DTCC_VALUE_NO_ENTRY_m13				-1
#define DTCC_VALUE_DEFAULT_m13				DTCC_VALUE_NO_ENTRY_m13
#define DTCC_DST_END_CODE				-1
#define DTCC_DST_START_CODE				1
#define DTCC_DST_NOT_OBSERVED_CODE			0
#define DTCC_DAY_OF_WEEK_NO_ENTRY			-1	// (POSIX tm_wday: 0-6 = Sunday-Saturday)
#define DTCC_FIRST_RELATIVE_WEEKDAY_OF_MONTH		1
#define DTCC_LAST_RELATIVE_WEEKDAY_OF_MONTH		5	// (POSIX TZ Mm.w.d; MED 1.0 files store 6 - read as last)
#define DTCC_RELATIVE_WEEKDAY_OF_MONTH_NO_ENTRY		0
#define DTCC_DAY_OF_MONTH_NO_ENTRY			0
#define DTCC_MONTH_NO_ENTRY				-1
#define DTCC_HOURS_OF_DAY_NO_ENTRY			-128
#define DTCC_LOCAL_REFERENCE_TIME			0
#define DTCC_UTC_REFERENCE_TIME				1
#define DTCC_REFERENCE_TIME_NO_ENTRY			-1
#define DTCC_SHIFT_MINUTES_TIME_NO_ENTRY		-128
#define DTCC_START_DATE_NO_ENTRY			-1 // NO_ENTRY indicates it is the only historical rule for this timezone in the table

// Global Defaults
#define GLOBALS_BEHAVIOR_DEFAULT_m13		 		DEFAULT_BEHAVIOR_m13
#define GLOBALS_FILE_LOCK_MODE_DEFAULT_m13			FLOCK_MODE_NONE_m13
#define GLOBALS_FILE_LOCK_TIMEOUT_DEFAULT_m13			"1 ms"
#define GLOBALS_FILE_LOCK_MULTIPROCESS_DEFAULT_m13		FALSE_m13 // extend locks across concurrent library instances (os level locks)
#define GLOBALS_ACCESS_TIMES_DEFAULT_m13			FALSE_m13
#define GLOBALS_CRC_MODE_DEFAULT_m13				CRC_CALCULATE_m13
#define GLOBALS_WRITE_SORTED_RECORDS_DEFAULT_m13		TRUE_m13
#define GLOBALS_WRITE_CORRECTED_HEADERS_DEFAULT_m13		TRUE_m13
#define GLOBALS_UPDATE_FILE_SYSTEM_NAMES_DEFAULT_m13		TRUE_m13
#define GLOBALS_UPDATE_HEADER_NAMES_DEFAULT_m13			TRUE_m13
#define GLOBALS_UPDATE_MED_VERSION_DEFAULT_m13			FALSE_m13 // MED 1.0 -> 1.1 in-place upgrade on open; leave off except when testing the upgrade path
									  // (all m1x libraries read all MED 1.x data - upgrade is never required for reading)
#define GLOBALS_FILE_CONFIRM_DEFAULT_m13			UNKNOWN_m13 // confirmed writes on network file systems
#define GLOBALS_FILE_CONFIRM_CAP_SECS_DEFAULT_m13		((si4) 60) // oldest unconfirmed byte this old turns confirms off
#define GLOBALS_VIDEO_PCRC_DEFAULT_m13				TRUE_m13 // unused: video pcrc is unconditional (GLOBAL_MISC_m13.video_pcrc)
#define GLOBALS_WRITE_CSIGS_DEFAULT_m13				TRUE_m13
#define GLOBALS_CSIG_REREAD_MAX_GB_DEFAULT_m13			((si8) 16) // dirty-stream fallback: re-read files <= this many GB, skip + warn above (RC field in GB; stored as bytes)
#define GLOBALS_SESSION_KEY_CACHE_DEFAULT_m13			FALSE_m13 // HIGH-SECURITY default: no derived-key caching (opt-in via "Session Key Cache" RC field)
#define GLOBALS_SESSION_KEY_CACHE_TIMEOUT_DEFAULT_m13		((si4) 3600) // cached session key lifetime, seconds
#define GLOBALS_SESSION_KEY_CACHE_TIMEOUT_MAX_m13		((si4) 7200) // hard cap, clamped in SKC_put_m13(): a longer-lived cached key is a risk
#define GLOBALS_RERAISE_SIGNALS_DEFAULT_m13			FALSE_m13 // rc "Re-raise Fatal Signals": a fatal signal ends the process quietly (E_SIG_m13, no core)
#define GLOBALS_PRIORITY_CEILING_DEFAULT_m13			PROC_CEILING_AS_REQUESTED_m13 // rc "Priority Ceiling" (replaces "Increase Priority" & "Background Processing")
#define GLOBALS_PROC_GLOBS_LIST_SIZE_INCREMENT_m13		1 // number of processes
#define GLOBALS_BEHAVIOR_STACK_SIZE_INCREMENT_m13		16 // number of behaviors
#define GLOBALS_BEHAVIOR_STACK_DEPTH_WARNING_m13		64 // depth at first growth warning (usually indicates a push/pop leak; growth continues regardless)
#define GLOBALS_FUNCTION_STACK_SIZE_INCREMENT_m13		16 // number of functions
#define GLOBALS_FUNCTION_STACKS_LIST_SIZE_INCREMENT_m13		32 // number of threads
#define GLOBALS_FLOCK_LIST_SIZE_INCREMENT_m13			512 // number of open files
#define GLOBALS_THREAD_LIST_SIZE_INCREMENT_m13			32 // number of threads
#define GLOBALS_SGMT_LIST_SIZE_INCREMENT_m13			8 // number of rates
#define GLOBALS_AT_LIST_SIZE_INCREMENT_m13			8096 // number of allocations
#define GLOBALS_REFERENCE_CHANNEL_IDX_NO_ENTRY_m13		-1
#define GLOBALS_MMAP_BLOCK_BYTES_NO_ENTRY_m13			((ui4) 0)
#define GLOBALS_MMAP_BLOCK_BYTES_DEFAULT_m13			4096 // 4 KiB
#define GLOBALS_THREADING_DEFAULT_m13				TRUE_m13
#define GLOBALS_MEMORY_MAPPING_DEFAULT_m13			FALSE_m13

// Global Time Defaults
#define GLOBALS_OBSERVE_DST_DEFAULT_m13				FALSE_m13
// recording_time_offset validity is implied by time_constants.set (see TIME_CONSTANTS_m13)
#define GLOBALS_SESSION_START_TIME_DEFAULT_m13			TIME_NO_ENTRY_m13
#define GLOBALS_SESSION_END_TIME_DEFAULT_m13			TIME_NO_ENTRY_m13
#define GLOBALS_RECORDING_TIME_OFFSET_DEFAULT_m13		0
#define GLOBALS_RECORDING_TIME_OFFSET_NO_ENTRY_m13		-1 // negative values are not valid
#define GLOBALS_STANDARD_UTC_OFFSET_DEFAULT_m13			0
#define GLOBALS_STANDARD_UTC_OFFSET_NO_ENTRY_m13		86400 // 24 hours, in seconds (valid range -12 to +14 hours)
#define GLOBALS_STANDARD_TIMEZONE_ACRONYM_DEFAULT_m13		"oUTC"
#define GLOBALS_STANDARD_TIMEZONE_STRING_DEFAULT_m13		"Offset Coordinated Universal Time"
#define GLOBALS_DAYLIGHT_TIMEZONE_ACRONYM_DEFAULT_m13		"" // UTC does not observe DST
#define GLOBALS_DAYLIGHT_TIMEZONE_STRING_DEFAULT_m13		"" // UTC does not observe DST

// Hierarchy Type Constants
#define NO_TYPE_CODE_m13			((ui4) 0x00000000) // ui4 (big & little endian)
#define UNKNOWN_TYPE_CODE_m13			NO_TYPE_CODE_m13
#define NO_TYPE_STR_m13				"" // ascii[4]
#define ALL_TYPES_STRING_m13			"allt" // ascii[4]
#define ALL_TYPES_CODE_m13			((ui4) 0x746C6C61) // ui4 (little endian)
// #define ALL_TYPES_CODE_m13			((ui4) 0x616C6C74) // ui4 (big endian)
#define PROC_GLOBS_TYPE_STR_m13			"pglb" // ascii[4]
#define PROC_GLOBS_TYPE_CODE_m13		((ui4) 0x626C6770) // ui4 (little endian)
// #define PROC_GLOBS_TYPE_CODE_m13		((ui4) 0x70676C62) // ui4 (big endian)
#define SESS_TYPE_STR_m13			"medd" // ascii[4]
#define SESS_TYPE_CODE_m13			((ui4) 0x6464656D) // ui4 (little endian)
// #define SESS_TYPE_CODE_m13			((ui4) 0x6D656464) // ui4 (big endian)
#define TS_CHAN_TYPE_STR_m13			"ticd" // ascii[4]
#define TS_CHAN_TYPE_CODE_m13			((ui4) 0x64636974) // ui4 (little endian)
// #define TS_CHAN_TYPE_CODE_m13		((ui4) 0x74696364) // ui4 (big endian)
#define TS_SEG_TYPE_STR_m13			"tisd" // ascii[4]
#define TS_SEG_TYPE_CODE_m13			((ui4) 0x64736974) // ui4 (little endian)
// #define TS_SEG_TYPE_CODE_m13			((ui4) 0x74697364) // ui4 (big endian)
#define TS_METADATA_TYPE_STR_m13		"tmet" // ascii[4]
#define TS_METADATA_TYPE_CODE_m13		((ui4) 0x74656D74) // ui4 (little endian)
// #define TS_METADATA_TYPE_CODE_m13		((ui4) 0x746D6574) // ui4 (big endian)
#define TS_DATA_TYPE_STR_m13			"tdat" // ascii[4]
#define TS_DATA_TYPE_CODE_m13			((ui4) 0x74616474) // ui4 (little endian)
// #define TS_DATA_TYPE_CODE_m13		((ui4) 0x74646174) // ui4 (big endian)
#define TS_INDS_TYPE_STR_m13			"tidx" // ascii[4]
#define TS_INDS_TYPE_CODE_m13			((ui4) 0x78646974) // ui4 (little endian)
// #define TS_INDS_TYPE_CODE_m13		((ui4) 0x74696478) // ui4 (big endian)
#define VID_SEG_TYPE_STR_m13			"visd" // ascii[4]
#define VID_SEG_TYPE_CODE_m13			((ui4) 0x64736976) // ui4 (little endian)
// #define VID_SEG_TYPE_CODE_m13		((ui4) 0x76697364) // ui4 (big endian)
#define VID_CHAN_TYPE_STR_m13			"vicd" // ascii[4]
#define VID_CHAN_TYPE_CODE_m13			((ui4) 0x64636976) // ui4 (little endian)
// #define VID_CHAN_TYPE_CODE_m13		((ui4) 0x76696364) // ui4 (big endian)
#define VID_METADATA_TYPE_STR_m13		"vmet" // ascii[4]
#define VID_METADATA_TYPE_CODE_m13		((ui4) 0x74656D76) // ui4 (little endian)
// #define VID_METADATA_TYPE_CODE_m13		((ui4) 0x766D6574) // ui4 (big endian)
#define VID_DATA_TYPE_STR_m13			"vdat" // ascii[4]; the video data TYPE tag (level & universal headers) - actual video data files keep native
						// container extensions (.mp4 etc.) so players recognize & play them (UH at file END, content at offset 0)
						// as an extension "vdat" names video data PARITY files (member's extension): PRTY_is_parity_m13() disambiguates by name
#define VID_DATA_TYPE_CODE_m13			((ui4) 0x74616476) // ui4 (little endian)
// #define VID_DATA_TYPE_CODE_m13		((ui4) 0x76646174) // ui4 (big endian)
#define VID_INDS_TYPE_STR_m13			"vidx" // ascii[4]
#define VID_INDS_TYPE_CODE_m13			((ui4) 0x78646976) // ui4 (little endian)
// no VID_PARITY type: video data parity files use the member extension ("vdat"), like all other
// parity files
#define SSR_TYPE_STR_m13			"recd" // ascii[4]
#define SSR_TYPE_CODE_m13			((ui4) 0x64636572) // ui4 (little endian)
// #define SSR_TYPE_CODE_m13			((ui4) 0x72656364) // ui4 (big endian)
#define REC_DATA_TYPE_STR_m13			"rdat" // ascii[4]
#define REC_DATA_TYPE_CODE_m13			((ui4) 0x74616472) // ui4 (little endian)
// #define REC_DATA_TYPE_CODE_m13		((ui4) 0x72646174) // ui4 (big endian)
#define REC_INDS_TYPE_STR_m13			"ridx" // ascii[4]
#define REC_INDS_TYPE_CODE_m13			((ui4) 0x78646972) // ui4 (little endian)
// #define REC_INDS_TYPE_CODE_m13		((ui4) 0x72696478) // ui4 (big endian)

// Channel Types
#define UNKNOWN_CHANNEL_TYPE_m13	NO_TYPE_CODE_m13
#define TS_CHAN_TYPE_m13		TS_CHAN_TYPE_CODE_m13
#define VID_CHAN_TYPE_m13		VID_CHAN_TYPE_CODE_m13

// Reference Channel Types (used in change_index_chan_m13())
#define DEFAULT_CHAN_m13		0
#define DEFAULT_TS_CHAN_m13		1
#define DEFAULT_VID_CHAN_m13		2
#define HIGHEST_RATE_TS_CHAN_m13	3
#define LOWEST_RATE_TS_CHAN_m13		4
#define HIGHEST_RATE_VID_CHAN_m13	5
#define LOWEST_RATE_VID_CHAN_m13	6

// Generate File List flags
 // Path Parts
#define GFL_PATH_m13 			((ui4) 1)
#define GFL_NAME_m13 			((ui4) 2)
#define GFL_EXTENSION_m13 		((ui4) 4)
#define GFL_FULL_PATH_m13 		(GFL_PATH_m13 | GFL_NAME_m13 | GFL_EXTENSION_m13)
#define GFL_PATH_PARTS_MASK_m13 	GFL_FULL_PATH_m13
 // Other Options
#define GFL_FREE_INPUT_LIST_m13		((ui4) 16)
#define GFL_INCLUDE_PARITY_m13		((ui4) 32) // files or directories
#define GFL_INCLUDE_INVISIBLE_m13	((ui4) 64) // files or directories

// System Pipe flags
#define SP_DEFAULT_m13			0 // no flags set (default)
#define SP_TEE_TO_TERMINAL_m13		1 // print buffer(s) to terminal in addition to returning
#define SP_BEHAVIOR_PASSED_m13		2 // behavior passed as first vararg
#define SP_SEPARATE_STREAMS_m13		4 // return seprate "stdout" & "stderr" buffers (buffer = stdout, e_buffer = stderr), otherwise ganged
#if defined MACOS_m13
	#define SP_ENVIRON_m13		(*_NSGetEnviron()) // child's environment (posix_spawnp()): a macOS bundle has no "environ" symbol
#elif defined LINUX_m13
	extern char		**environ; // (<unistd.h> declares it only under _GNU_SOURCE)
	#define SP_ENVIRON_m13		environ // child's environment (posix_spawnp())
#endif
// SP_MAY_REPLACE_*: "you may GROW my buffer & replace my pointer"; UNSET (safe default) leaves the pointer alone
// opposite of CPS_DF_CALLER_OWNS_*: the buffer is the caller's (maybe static or stack): no realloc() by default
// setting one REQUIRES a non-zero length or a library-allocated buffer (AT map); neither => error
#define SP_MAY_REPLACE_BUFFER_m13	8 // library may grow buffer & assign *buffer_ptr
#define SP_MAY_REPLACE_E_BUFFER_m13	16 // library may grow e_buffer & assign *e_buffer_ptr

// Spaces Constants
#define NO_SPACES_m13			((ui4) 0)
#define ESCAPED_SPACES_m13		((ui4) 1)
#define UNESCAPED_SPACES_m13		((ui4) 2)
#define ALL_SPACES_m13			(ESCAPED_SPACES_m13 | UNESCAPED_SPACES_m13)

// Universal Header: File Format Constants
#define UH_OFFSET_m13						0  // except video data files where it is after video data & before pcrc data (if it exists)
#define UH_BYTES_m13						1024 // 1 KiB
#define UH_HEADER_CRC_OFFSET_m13				0 // ui4
#define UH_BODY_CRC_OFFSET_m13					4 // ui4
#define UH_HEADER_CRC_START_OFFSET_m13				UH_BODY_CRC_OFFSET_m13
#define UH_BODY_CRC_START_OFFSET_m13				UH_BYTES_m13
#define UH_FILE_END_TIME_OFFSET_m13				8 // si8 - true to THIS file's data span (== segment end only for whole-segment files: ts triple, records; NOT video - see UH_m13)
#define UH_NUMBER_OF_ENTRIES_OFFSET_m13				16 // si8
#define UH_NUMBER_OF_ENTRIES_NO_ENTRY_m13			-1
#define UH_MAXIMUM_ENTRY_SIZE_OFFSET_m13			24 // ui4
#define UH_MAXIMUM_ENTRY_SIZE_NO_ENTRY_m13			0
#define UH_SEGMENT_NUMBER_OFFSET_m13				28 // si4
#define UH_SEGMENT_NUMBER_NO_ENTRY_m13				SEGMENT_NUMBER_NO_ENTRY_m13
#define UH_SEGMENT_LEVEL_CODE_m13				-1
#define UH_CHANNEL_LEVEL_CODE_m13				-2
#define UH_SESSION_LEVEL_CODE_m13				-3
#define UH_TYPE_STR_OFFSET_m13				32 // ascii[4]
#define UH_TYPE_CODE_OFFSET_m13					UH_TYPE_STR_OFFSET_m13 // ui4
#define UH_TYPE_NO_ENTRY_m13					0 // zero as ui4 or zero-length string as ascii[4]
#define UH_MED_VERSION_MAJOR_OFFSET_m13				37 // ui1
#define UH_MED_VERSION_MAJOR_NO_ENTRY_m13			MED_VERSION_NO_ENTRY_m13
#define UH_MED_VERSION_MINOR_OFFSET_m13				38 // ui1
#define UH_MED_VERSION_MINOR_NO_ENTRY_m13			MED_VERSION_NO_ENTRY_m13
#define UH_BYTE_ORDER_CODE_OFFSET_m13				39 // ui1
#define UH_BYTE_ORDER_CODE_NO_ENTRY_m13				0xFF
#define UH_SESSION_START_TIME_OFFSET_m13			40 // si8
#define UH_FILE_START_TIME_OFFSET_m13				48 // si8 - true to THIS file's data span (== segment start only for whole-segment files; NOT video - see UH_m13)
#define UH_SESSION_NAME_OFFSET_m13				56 // utf8[63]
#define UH_CHANNEL_NAME_OFFSET_m13				312 // utf8[63]
#define UH_SUPPLEMENTARY_PROTECTED_REGION_OFFSET_m13		568 // Anonymized Subject ID in MED 1.0 (moved to metadata section 1 in MED 1.1)
#define UH_SUPPLEMENTARY_PROTECTED_REGION_BYTES_m13		208 // 256 in MED 1.0: the final 48 bytes are now the anchor escrow field
#define UH_ANCHOR_ESCROW_FIELD_OFFSET_m13			776 // final 48 bytes of the MED 1.0 supplementary protected region (see ANCHOR_ESCROW_FIELD_BYTES_m13)
#define UH_SESSION_UID_OFFSET_m13				824 // ui8
#define UH_CHANNEL_UID_OFFSET_m13				832 // ui8
#define UH_SEGMENT_UID_OFFSET_m13				840 // ui8
#define UH_FILE_UID_OFFSET_m13					848 // ui8
#define UH_PROVENANCE_UID_OFFSET_m13				856 // ui8
#define UH_LEVEL_1_PASSWORD_VALIDATION_FIELD_OFFSET_m13		864 // ui1 - MED 1.0 (schema 0) only: the 1.1 header holds pw_l2 & the salt extension here
#define UH_LEVEL_2_PASSWORD_VALIDATION_FIELD_OFFSET_m13		880 // ui1 - MED 1.0 only
#define UH_LEVEL_3_PASSWORD_VALIDATION_FIELD_OFFSET_m13		896 // ui1 - MED 1.0 only
#define UH_VIDEO_DATA_FILE_NUMBER_OFFSET_m13 			912 // ui4, MED 1.1 & above
#define UH_LIVE_OFFSET_m13					916 // tern, MED 1.1 & above
#define UH_ORDERED_OFFSET_m13					917 // tern, MED 1.1 & above
// encryption bytes (918-923): each names exactly what it encrypts, same meaning in every file's UH
// the metadata UH is the authoritative map for sections & data (records self-report); negative == decrypted
#define UH_METADATA_SECTION_2_ENCRYPTION_OFFSET_m13		918 // si1
#define UH_METADATA_SECTION_3_ENCRYPTION_OFFSET_m13		919 // si1
#define UH_TIME_SERIES_DATA_ENCRYPTION_OFFSET_m13		920 // si1
#define UH_VIDEO_DATA_ENCRYPTION_OFFSET_m13			921 // si1
#define UH_ENCRYPTION_RESERVED_OFFSET_m13			922 // si1[2], reserved for future encryptable regions
								// records encryption is not in the UH: each RECORD carries its own flag, which is authoritative
								// (a UH copy could go stale & make G_decrypt_records_m13() skip decryption, handing back
								// ciphertext)
#define UH_CRYPTO_SCHEMA_OFFSET_m13				924 // ui1, taken from protected region (zeros in files written before this field == CRYPTO_SCHEMA_LEGACY_m13)
#define UH_KDF_SALT_EXTENSION_OFFSET_m13			904 // 8 bytes: KDF salt = session UID (8) then this (8) == 128 bits (NIST SP 800-132); schema 1 only
#define UH_LIB_MOD_TIME_OFFSET_m13				1016 // si8 uutc: library-dictated mod time at last write; match => "ordered" trusted
#define UH_CRC_ID_OFFSET_m13					925 // ui1 (MED 1.0's protected zeros: CRC-32C)
#define UH_CRC_ID_CRC32C_m13					((ui1) 0) // the MED standard CRC: CRC-32C (Castagnoli), reflected polynomial 0x82F63B78. ZERO BY
									// 1-254 reserved for registration; an unregistered value is VALID FORMAT; readers MUST implement CRC-32C
									// MED 1.0 header from 912: protected zeros 912-967, users' bytes 968-1023 (never read as 1.1 fields; update clears)

// defaults
#define UH_DATA_ENCRYPTION_DEFAULT_m13				NO_ENCRYPTION_m13 // si1, MED 1.1 & above
#define UH_METADATA_SECTION_2_ENCRYPTION_DEFAULT_m13		LEVEL_1_ENCRYPTION_m13 // si1, MED 1.1 & above
#define UH_METADATA_SECTION_3_ENCRYPTION_DEFAULT_m13		LEVEL_2_ENCRYPTION_m13 // si1, MED 1.1 & above

// Metadata: File Format Constants
#define METADATA_BYTES_m13			17920 // 17.5 KiB (section 1 holds the two grant blocks)
#define FPS_PROTOTYPE_BYTES_m13			METADATA_BYTES_m13
#define METADATA_FILE_BYTES_m13			(METADATA_BYTES_m13 + UH_BYTES_m13) // 18.5 KiB (18944; a MED 1.0 file: MED_10_METADATA_FILE_BYTES_m13)
#define METADATA_SECTION_1_OFFSET_m13		1024
#define METADATA_SECTION_1_BYTES_m13		4608 // 4.5 KiB (the anchor block, the content profile, the two grant blocks)
#define METADATA_SECTION_2_OFFSET_m13		5632
#define METADATA_SECTION_2_BYTES_m13		9216 // 9 KiB
#define METADATA_SECTION_3_OFFSET_m13		14848
#define METADATA_SECTION_3_BYTES_m13		4096 // 4 KiB

// Metadata: File Format Constants - Section 1 Fields
#define METADATA_LEVEL_1_PASSWORD_HINT_OFFSET_m13		1024 // utf8[63]
#define METADATA_LEVEL_1_PASSWORD_HINT_BYTES_m13		PASSWORD_HINT_BYTES_m13
#define METADATA_LEVEL_2_PASSWORD_HINT_OFFSET_m13		1280 // utf8[63]
#define METADATA_LEVEL_2_PASSWORD_HINT_BYTES_m13		PASSWORD_HINT_BYTES_m13
#define METADATA_ANONYMIZED_SUBJECT_ID_OFFSET_m13		1536 // MED 1.1 & above
#define METADATA_ANONYMIZED_SUBJECT_ID_BYTES_m13		256 // utf8[63]
// section 1 has no protected tail: 2880-3071 = anchor info, anchor SLOT, content profile (spec §6, §8); never encrypted
// the recovery anchor is in every metadata file, CSig-attested: recovery needs 3072 bytes of one metadata file
#define METADATA_ANCHOR_KEM_CIPHERTEXT_OFFSET_m13		1792 // ui1[1088] ML-KEM-768 (FIPS 203); zeros unless the anchor slot is HYBRID
#define METADATA_ANCHOR_KEM_CIPHERTEXT_BYTES_m13		1088 // == MLKEM_CIPHERTEXT_BYTES_m13 (compile-checked after the MLKEM section)
#define METADATA_ANCHOR_INFO_OFFSET_m13				2880 // MD_ANCHOR_INFO_m13 (8): holder's X25519 & ML-KEM key ids (ui2 each), 4 reserved
#define METADATA_ANCHOR_INFO_BYTES_m13				8
#define METADATA_ANCHOR_SLOT_OFFSET_m13				2888 // UH_KEYPAIR_SLOT_m13 (72): K_3 sealed to the anchor holder (flags ENABLED [| HYBRID])
#define METADATA_ANCHOR_BLOCK_OFFSET_m13			METADATA_ANCHOR_KEM_CIPHERTEXT_OFFSET_m13
#define METADATA_ANCHOR_BLOCK_BYTES_m13				(METADATA_ANCHOR_KEM_CIPHERTEXT_BYTES_m13 + METADATA_ANCHOR_INFO_BYTES_m13 + UH_KEYPAIR_SLOT_BYTES_m13) // 1168: ciphertext | info | slot, contiguous
#define METADATA_CONTENT_PROFILE_OFFSET_m13			2960 // observed content profile (spec §8): head 8 + ENTRIES x 8 = 112, to the end of section 1
#define METADATA_CONTENT_PROFILE_ENTRIES_m13			13 // the whole tail after the anchor slot; the Prof overflow record is the growth hook
#define METADATA_CONTENT_PROFILE_BYTES_m13			112 // MD_PROFILE_HEAD_m13 + METADATA_CONTENT_PROFILE_ENTRIES_m13 MD_PROFILE_ENTRY_m13s

// the observed content profile (spec section 8): discovered from the records, never declared
#define MD_PROFILE_TYPE_CODE_m13		(ui4) 0x464F5250	// "PROF" (little endian)
#define MD_PROFILE_VERSION_m13			((ui1) 1)
#define MD_PROF_CONSIST_UNKNOWN_m13		0	// zero fill, or overflow
#define MD_PROF_CONSIST_UNIFORM_m13		1	// every listed type at one level
#define MD_PROF_CONSIST_STRATIFIED_m13		2	// types differ, each internally single-valued
#define MD_PROF_CONSIST_VARIED_m13		3	// some type spans levels (an entry with min != max)
#define MD_PROF_CONSIST_INCONSISTENT_m13	4	// SESSION level only (never stored): segments disagree on a type's levels
#define MD_PROF_EXPOSURE_UNKNOWN_m13		0	// zero fill, overflow, or an unclassified type
#define MD_PROF_EXPOSURE_NONE_m13		1	// every identifying carrier at level 2 (or none present)
#define MD_PROF_EXPOSURE_REDUCED_m13		2	// at least one at level 1
#define MD_PROF_EXPOSURE_CLEAR_m13		3	// at least one at level 0 (unencrypted)
#define MD_PROF_CONSISTENCY_m13(verdicts)	((verdicts) & 3)
#define MD_PROF_EXPOSURE_m13(verdicts)		(((verdicts) >> 2) & 3)
#define MD_PROF_FL_FREE_TEXT_m13		((ui1) 1)	// a free-text type (Note, SyLg, EDFA, NlxP, Curs)
#define MD_PROF_FL_IDENTIFYING_m13		((ui1) 2)	// an identifying carrier: counted by the exposure verdict
#define MD_PROF_FL_UNCLASSIFIED_m13		((ui1) 4)	// a type this library does not classify: exposure UNKNOWN
#define MD_PROF_READ_ABSENT_m13			0	// G_content_profile_readable_m13(): no record of the type in the segment
#define MD_PROF_READ_ALL_m13			1	// every record of the type readable at the access level
#define MD_PROF_READ_NONE_m13			2	// NONE readable - they are present (a reader would otherwise conclude none exist)
#define MD_PROF_READ_PARTIAL_m13		3	// some readable, some not
#define MD_PROF_READ_UNKNOWN_m13		4	// no profile, or the type is beyond the listed tail (overflow)
// the hybrid grants' blocks: each grant's ML-KEM-768 ciphertext & id cell, in every metadata file (its slot is in the universal header)
#define METADATA_GRANT_1_BLOCK_OFFSET_m13			3072 // MD_GRANT_BLOCK_m13 (1096): grant 1's (UH grant_1)
#define METADATA_GRANT_2_BLOCK_OFFSET_m13			4168 // MD_GRANT_BLOCK_m13 (1096): grant 2's (UH grant_2)
#define METADATA_GRANT_BLOCK_BYTES_m13				(METADATA_ANCHOR_KEM_CIPHERTEXT_BYTES_m13 + METADATA_ANCHOR_INFO_BYTES_m13) // 1096: ciphertext | ids
#define METADATA_GRANT_RESERVED_OFFSET_m13			5264 // zero, to the end of section 1
#define METADATA_GRANT_RESERVED_BYTES_m13			368

// MED 1.0 metadata geometry: 1.0 files are READ-ONLY forever & keep the original layout; every
// MED_VER_1_0_m13 branch must use these offsets
#define MED_10_METADATA_SECTION_1_BYTES_m13			1024
#define MED_10_METADATA_SECTION_3_OFFSET_m13			12288
#define MED_10_METADATA_BYTES_m13				15360 // a MED 1.0 metadata file: 16 KiB on disk (readers map it into the 1.1 geometry)
#define MED_10_METADATA_FILE_BYTES_m13				(MED_10_METADATA_BYTES_m13 + UH_BYTES_m13)
#define MED_10_METADATA_SECTION_2_OFFSET_m13			2048
#define MED_10_METADATA_SECTION_2_BYTES_m13			10240
#define MED_10_TS_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13	9608 // 1.0 TS field region ends here (7560 section-relative bytes)
#define MED_10_VID_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13	9068 // 1.0 VID field region ends here (7020 section-relative bytes)

// Metadata: File Format Constants - Section 2 Channel Type Independent Fields
#define METADATA_SESSION_DESCRIPTION_OFFSET_m13			5632 // utf8[511]
#define METADATA_SESSION_DESCRIPTION_BYTES_m13			2048
#define METADATA_CHANNEL_DESCRIPTION_OFFSET_m13			7680 // utf8[255]
#define METADATA_CHANNEL_DESCRIPTION_BYTES_m13			1024
#define METADATA_SEGMENT_DESCRIPTION_OFFSET_m13			8704 // utf8[255]
#define METADATA_SEGMENT_DESCRIPTION_BYTES_m13			1024
#define METADATA_EQUIPMENT_DESCRIPTION_OFFSET_m13		9728 // utf8[510]
#define METADATA_EQUIPMENT_DESCRIPTION_BYTES_m13		2044
#define METADATA_ACQUISITION_CHANNEL_NUMBER_OFFSET_m13		11772 // si4
#define METADATA_ACQUISITION_CHANNEL_NUMBER_NO_ENTRY_m13	CHANNEL_NUMBER_NO_ENTRY_m13

// Metadata: File Format Constants - Time Series Section 2 Fields
#define TS_METADATA_REFERENCE_DESCRIPTION_OFFSET_m13			11776 // utf8[255]
#define TS_METADATA_REFERENCE_DESCRIPTION_BYTES_m13			1024
#define TS_METADATA_SAMPLING_FREQUENCY_OFFSET_m13			12800 // sf8
#define TS_METADATA_FREQUENCY_NO_ENTRY_m13				FREQUENCY_NO_ENTRY_m13
#define TS_METADATA_FREQUENCY_VARIABLE_m13				RATE_VARIABLE_m13
#define TS_METADATA_LOW_FREQUENCY_FILTER_SETTING_OFFSET_m13		12808 // sf8
#define TS_METADATA_HIGH_FREQUENCY_FILTER_SETTING_OFFSET_m13		12816 // sf8
#define TS_METADATA_NOTCH_FILTER_FREQUENCY_SETTING_OFFSET_m13		12824 // sf8
#define TS_METADATA_AC_LINE_FREQUENCY_OFFSET_m13			12832 // sf8
#define TS_METADATA_AMPLITUDE_UNITS_CONVERSION_FACTOR_OFFSET_m13	12840 // sf8
#define TS_METADATA_AMPLITUDE_UNITS_CONVERSION_FACTOR_NO_ENTRY_m13	0.0
#define TS_METADATA_AMPLITUDE_UNITS_DESCRIPTION_OFFSET_m13		12848 // utf8[31]
#define TS_METADATA_AMPLITUDE_UNITS_DESCRIPTION_BYTES_m13		128
#define TS_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_OFFSET_m13	12976 // sf8
#define TS_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_NO_ENTRY_m13	0.0
#define TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_OFFSET_m13		12984 // utf8[31]
#define TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13		128
#define TS_METADATA_SESSION_START_SAMPLE_NUMBER_OFFSET_m13		13112
#define TS_METADATA_SESSION_START_SAMPLE_NUMBER_NO_ENTRY_m13		INDEX_NO_ENTRY_m13
#define TS_METADATA_NUMBER_OF_SAMPLES_OFFSET_m13			13120 // si8
#define TS_METADATA_NUMBER_OF_SAMPLES_NO_ENTRY_m13			NUMBER_OF_SAMPLES_NO_ENTRY_m13
#define TS_METADATA_NUMBER_OF_BLOCKS_OFFSET_m13				13128 // si8
#define TS_METADATA_NUMBER_OF_BLOCKS_NO_ENTRY_m13			-1
#define TS_METADATA_MAXIMUM_BLOCK_BYTES_OFFSET_m13			13136 // si8
#define TS_METADATA_MAXIMUM_BLOCK_BYTES_NO_ENTRY_m13			-1
#define TS_METADATA_MAXIMUM_BLOCK_SAMPLES_OFFSET_m13			13144 // ui4
#define TS_METADATA_MAXIMUM_BLOCK_SAMPLES_NO_ENTRY_m13			0xFFFFFFFF
#define TS_METADATA_MAXIMUM_BLOCK_KEYSAMPLE_BYTES_OFFSET_m13		13148 // ui4
#define TS_METADATA_MAXIMUM_BLOCK_KEYSAMPLE_BYTES_NO_ENTRY_m13 		0xFFFFFFFF
#define TS_METADATA_MAXIMUM_BLOCK_DURATION_OFFSET_m13			13152 // sf8
#define TS_METADATA_MAXIMUM_BLOCK_DURATION_NO_ENTRY_m13			-1.0
#define TS_METADATA_NUMBER_OF_DISCONTINUITIES_OFFSET_m13		13160 // si8
#define TS_METADATA_NUMBER_OF_DISCONTINUITIES_NO_ENTRY_m13		-1
#define TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCKS_OFFSET_m13		13168 // si8
#define TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCKS_NO_ENTRY_m13		-1
#define TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCK_BYTES_OFFSET_m13		13176 // si8
#define TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCK_BYTES_NO_ENTRY_m13		-1
#define TS_METADATA_MAXIMUM_CONTIGUOUS_SAMPLES_OFFSET_m13		13184 // si8
#define TS_METADATA_MAXIMUM_CONTIGUOUS_SAMPLES_NO_ENTRY_m13		-1
// segment summary of the blocks' noise scores (CMP_NS_*_IDX_m13 order), weighted by samples: 0xFF = not computed;
// all 8 bytes 0 = absent (written before the summary existed - no real data scores 0 on all four)
#define TS_METADATA_NOISE_SCORE_BYTES_m13				4
#define TS_METADATA_NOISE_SCORE_MEANS_OFFSET_m13			13192 // ui1[4]
#define TS_METADATA_NOISE_SCORE_SDS_OFFSET_m13				13196 // ui1[4]
#define TS_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13		13200
#define TS_METADATA_SECTION_2_PROTECTED_REGION_BYTES_m13		816
#define TS_METADATA_SECTION_2_DISCRETIONARY_REGION_OFFSET_m13		14016
#define TS_METADATA_SECTION_2_DISCRETIONARY_REGION_BYTES_m13		832

// Metadata: File Format Constants - Video Section 2 Fields
#define VID_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_OFFSET_m13	11776  // sf8
#define VID_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_NO_ENTRY_m13	0.0
#define VID_METADATA_TIME_BASE_UNITS_DESCRIPTION_OFFSET_m13		11784  // utf8[31]
#define VID_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13		128
#define VID_METADATA_SESSION_START_FRAME_NUMBER_OFFSET_m13		11912
#define VID_METADATA_SESSION_START_FRAME_NUMBER_NO_ENTRY_m13		FRAME_NUMBER_NO_ENTRY_m13
#define VID_METADATA_NUMBER_OF_FRAMES_OFFSET_m13			11920  // si8
#define VID_METADATA_NUMBER_OF_FRAMES_NO_ENTRY_m13			NUMBER_OF_FRAMES_NO_ENTRY_m13
#define VID_METADATA_FRAME_RATE_OFFSET_m13				11928  // sf8
#define VID_METADATA_FRAME_RATE_NO_ENTRY_m13				FRAME_RATE_NO_ENTRY_m13
#define VID_METADATA_FRAME_RATE_VARIABLE_m13				FRAME_RATE_VARIABLE_m13
#define VID_METADATA_NUMBER_OF_CLIPS_OFFSET_m13				11936 // si8
#define VID_METADATA_NUMBER_OF_CLIPS_NO_ENTRY_m13			-1
#define VID_METADATA_MAXIMUM_CLIP_BYTES_OFFSET_m13			11944 // si8
#define VID_METADATA_MAXIMUM_CLIP_BYTES_NO_ENTRY_m13			-1
#define VID_METADATA_MAXIMUM_CLIP_FRAMES_OFFSET_m13			11952 // ui4
#define VID_METADATA_MAXIMUM_CLIP_FRAMES_NO_ENTRY_m13			0xFFFFFFFF
#define VID_METADATA_NUMBER_OF_VIDEO_FILES_OFFSET_m13			11956  // si4
#define VID_METADATA_NUMBER_OF_VIDEO_FILES_NO_ENTRY_m13			-1
#define VID_METADATA_MAXIMUM_CLIP_DURATION_OFFSET_m13			11960 // sf8
#define VID_METADATA_MAXIMUM_CLIP_DURATION_NO_ENTRY_m13			-1.0
#define VID_METADATA_NUMBER_OF_DISCONTINUITIES_OFFSET_m13		11968 // si8
#define VID_METADATA_NUMBER_OF_DISCONTINUITIES_NO_ENTRY_m13		-1
#define VID_METADATA_MAXIMUM_CONTIGUOUS_CLIPS_OFFSET_m13		11976 // si8
#define VID_METADATA_MAXIMUM_CONTIGUOUS_CLIPS_NO_ENTRY_m13		-1
#define VID_METADATA_MAXIMUM_CONTIGUOUS_CLIP_BYTES_OFFSET_m13		11984 // si8
#define VID_METADATA_MAXIMUM_CONTIGUOUS_CLIP_BYTES_NO_ENTRY_m13		-1
#define VID_METADATA_MAXIMUM_CONTIGUOUS_FRAMES_OFFSET_m13		11992 // si8
#define VID_METADATA_MAXIMUM_CONTIGUOUS_FRAMES_NO_ENTRY_m13		-1
#define VID_METADATA_HORIZONTAL_PIXELS_OFFSET_m13			12000  // ui4
#define VID_METADATA_HORIZONTAL_PIXELS_NO_ENTRY_m13			0
#define VID_METADATA_VERTICAL_PIXELS_OFFSET_m13				12004  // ui4
#define VID_METADATA_VERTICAL_PIXELS_NO_ENTRY_m13			0
#define VID_METADATA_VIDEO_FORMAT_OFFSET_m13				12008  // utf8[31] (human-readable container/codec tag; machine truth in codec_config)
#define VID_METADATA_VIDEO_FORMAT_BYTES_m13				128
#define VID_METADATA_DISPLAY_TRANSFORM_OFFSET_m13			12136  // ui1
#define VID_METADATA_DISPLAY_TRANSFORM_NO_ENTRY_m13			((ui1) 0)  // display as stored
// display transform values 1-8 are numerically identical to EXIF/TIFF Orientation (the complete, closed set of
// axis-aligned rectangle transforms); camera SEMANTICS (mounting, viewpoint) belong in equipment_description
#define VID_METADATA_DISPLAY_TRANSFORM_IDENTITY_m13			((ui1) 1)  // top / left
#define VID_METADATA_DISPLAY_TRANSFORM_MIRROR_H_m13			((ui1) 2)  // top / right (mirrored horizontal)
#define VID_METADATA_DISPLAY_TRANSFORM_ROT_180_m13			((ui1) 3)  // bottom / right (rotated 180)
#define VID_METADATA_DISPLAY_TRANSFORM_MIRROR_V_m13			((ui1) 4)  // bottom / left (mirrored vertical)
#define VID_METADATA_DISPLAY_TRANSFORM_MIRROR_H_ROT_270_m13		((ui1) 5)  // left / top (mirrored horizontal, rotated 270 CW)
#define VID_METADATA_DISPLAY_TRANSFORM_ROT_90_m13			((ui1) 6)  // right / top (rotated 90 CW)
#define VID_METADATA_DISPLAY_TRANSFORM_MIRROR_H_ROT_90_m13		((ui1) 7)  // right / bottom (mirrored horizontal, rotated 90 CW)
#define VID_METADATA_DISPLAY_TRANSFORM_ROT_270_m13			((ui1) 8)  // left / bottom (rotated 270 CW)
#define VID_METADATA_VIDEO_FLAGS_OFFSET_m13				12137  // ui1
#define VID_METADATA_VIDEO_FLAGS_NO_ENTRY_m13				((ui1) 0)
#define VID_METADATA_VIDEO_FLAGS_EMBEDDED_AUDIO_MASK_m13		((ui1) 1)  // container carries audio stream(s): unindexed, travel with video bytes
#define VID_METADATA_CODEC_CONFIG_BYTES_OFFSET_m13			12138  // ui2
#define VID_METADATA_CODEC_CONFIG_BYTES_NO_ENTRY_m13			((ui2) 0)
#define VID_METADATA_CODEC_CONFIG_OFFSET_m13				12140  // ui1[512]
#define VID_METADATA_CODEC_CONFIG_MAX_BYTES_m13				512  // if a codec's private data exceeds this, encoder MUST use in-band parameter sets & leave this empty
#define VID_METADATA_COLOR_RANGE_OFFSET_m13				12652  // ui1: the range the samples use (12653-12655: protected)
#define VID_METADATA_COLOR_RANGE_NO_ENTRY_m13				((ui1) 0)
#define VID_METADATA_COLOR_RANGE_LIMITED_m13				((ui1) 1)  // Y 16-235, chroma 16-240
#define VID_METADATA_COLOR_RANGE_FULL_m13				((ui1) 2)  // 0-255
#define VID_METADATA_COLOR_GAINS_OFFSET_m13				12656  // sf8[3]: the acquisition's display gains - red, green, blue - on the RGB the range gives
#define VID_METADATA_COLOR_GAINS_NO_ENTRY_m13				0.0
#define VID_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13		12680
#define VID_METADATA_SECTION_2_PROTECTED_REGION_BYTES_m13		1072
#define VID_METADATA_SECTION_2_DISCRETIONARY_REGION_OFFSET_m13		13752
#define VID_METADATA_SECTION_2_DISCRETIONARY_REGION_BYTES_m13		1096

// Metadata: File Format Constants - Section 3 Fields
#define METADATA_RECORDING_TIME_OFFSET_OFFSET_m13		14848 // si8
#define METADATA_RECORDING_TIME_OFFSET_NO_ENTRY_m13		GLOBALS_RECORDING_TIME_OFFSET_NO_ENTRY_m13
#define METADATA_DAYLIGHT_TIME_START_CODE_OFFSET_m13		14856 // DAYLIGHT_TIME_CHANGE_CODE_m13 (si1[8])
#define METADATA_DAYLIGHT_TIME_START_CODE_NO_ENTRY_m13		DTCC_VALUE_NO_ENTRY_m13
#define METADATA_DAYLIGHT_TIME_END_CODE_OFFSET_m13		14864 // DAYLIGHT_TIME_CHANGE_CODE_m13 (si1[8])
#define METADATA_DAYLIGHT_TIME_END_CODE_NO_ENTRY_m13		DTCC_VALUE_NO_ENTRY_m13
#define METADATA_STANDARD_TIMEZONE_ACRONYM_OFFSET_m13		14872 // ascii[7]
#define METADATA_STANDARD_TIMEZONE_ACRONYM_BYTES_m13		TIMEZONE_ACRONYM_BYTES_m13
#define METADATA_STANDARD_TIMEZONE_STRING_OFFSET_m13		14880 // ascii[63]
#define METADATA_STANDARD_TIMEZONE_STRING_BYTES_m13		TIMEZONE_STRING_BYTES_m13
#define METADATA_DAYLIGHT_TIMEZONE_ACRONYM_OFFSET_m13		14944 // ascii[7]
#define METADATA_DAYLIGHT_TIMEZONE_ACRONYM_BYTES_m13		TIMEZONE_ACRONYM_BYTES_m13
#define METADATA_DAYLIGHT_TIMEZONE_STRING_OFFSET_m13		14952 // ascii[63]
#define METADATA_DAYLIGHT_TIMEZONE_STRING_BYTES_m13		TIMEZONE_STRING_BYTES_m13
#define METADATA_SUBJECT_NAME_1_OFFSET_m13			15016 // utf8[31]
#define METADATA_SUBJECT_NAME_BYTES_m13				128
#define METADATA_SUBJECT_NAME_2_OFFSET_m13			15144 // utf8[31]
#define METADATA_SUBJECT_NAME_3_OFFSET_m13			15272 // utf8[31]
#define METADATA_SUBJECT_ID_OFFSET_m13				15400 // utf8[31]
#define METADATA_SUBJECT_ID_BYTES_m13				128
#define METADATA_RECORDING_COUNTRY_OFFSET_m13			15528 // utf8[63]
#define METADATA_RECORDING_TERRITORY_OFFSET_m13			15784 // utf8[63]
#define METADATA_RECORDING_LOCALITY_OFFSET_m13			16040 // utf8[63]
#define METADATA_RECORDING_INSTITUTION_OFFSET_m13		16296 // utf8[63]
#define METADATA_RECORDING_LOCATION_BYTES_m13			256
#define METADATA_GEOTAG_FORMAT_OFFSET_m13			16552 // ascii[31]
#define METADATA_GEOTAG_FORMAT_BYTES_m13			32
#define METADATA_GEOTAG_DATA_OFFSET_m13				16584 // ascii[1023]
#define METADATA_GEOTAG_DATA_BYTES_m13				1024
#define METADATA_STANDARD_UTC_OFFSET_OFFSET_m13			17608 // si4
#define METADATA_STANDARD_UTC_OFFSET_NO_ENTRY_m13		STANDARD_UTC_OFFSET_NO_ENTRY_m13
#define METADATA_SECTION_3_PROTECTED_REGION_OFFSET_m13		17612
#define METADATA_SECTION_3_PROTECTED_REGION_BYTES_m13		668
#define METADATA_SECTION_3_DISCRETIONARY_REGION_OFFSET_m13	18280
#define METADATA_SECTION_3_DISCRETIONARY_REGION_BYTES_m13	664

// Records: Header Format Constants
#define REC_HDR_BYTES_m13					24
#define REC_HDR_CRC_OFFSET_m13				0 // ui4
#define REC_HDR_CRC_NO_ENTRY_m13			CRC_NO_ENTRY_m13
#define REC_HDR_TOTAL_RECORD_BYTES_OFFSET_m13		4 // ui4
#define REC_HDR_TOTAL_RECORD_BYTES_NO_ENTRY_m13		0
#define REC_HDR_CRC_START_OFFSET_m13			REC_HDR_TOTAL_RECORD_BYTES_OFFSET_m13
#define REC_HDR_START_TIME_OFFSET_m13			8 // si8
#define REC_HDR_START_TIME_NO_ENTRY_m13			TIME_NO_ENTRY_m13 // si8
#define REC_HDR_TYPE_STR_OFFSET_m13			16	 // ascii[4]
#define REC_HDR_TYPE_CODE_OFFSET_m13			REC_HDR_TYPE_STR_OFFSET_m13  // ui4
#define REC_HDR_TYPE_CODE_NO_ENTRY_m13			0	 // ui4
#define REC_HDR_VERSION_MAJOR_OFFSET_m13		21	 // ui1
#define REC_HDR_VERSION_MAJOR_NO_ENTRY_m13		0xFF
#define REC_HDR_VERSION_MINOR_OFFSET_m13		22	 // ui1
#define REC_HDR_VERSION_MINOR_NO_ENTRY_m13		0xFF
#define REC_HDR_ENCRYPTION_LEVEL_OFFSET_m13		23	 // si1
#define REC_HDR_ENCRYPTION_LEVEL_UNKNOWN_m13		ENCRYPTION_LEVEL_UNKNOWN_m13

// record files occur in PAIRS: G_record_pair_m13() / G_record_pairs_m13() refuse an open that finds one alone
// a writer makes & removes a pair one file at a time, so a live reader may see one alone: rechecked first
#define REC_PAIR_RECHECKS_m13				5
#define REC_PAIR_RECHECK_NAP_m13			"50 ms"

// Record Index: Format Constants
#define REC_IDX_BYTES_m13				INDEX_BYTES_m13
#define REC_IDX_FILE_OFFSET_OFFSET_m13			0 // si8
#define REC_IDX_FILE_OFFSET_NO_ENTRY_m13		-1
#define REC_IDX_START_TIME_OFFSET_m13			8 // si8
#define REC_IDX_START_TIME_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define REC_IDX_TYPE_STR_OFFSET_m13			16 // ascii[4]
#define REC_IDX_TYPE_CODE_OFFSET_m13			REC_IDX_TYPE_STR_OFFSET_m13  // as ui4
#define REC_IDX_TYPE_CODE_NO_ENTRY_m13			0 // as ui4
#define REC_IDX_VERSION_MAJOR_OFFSET_m13		21 // ui1
#define REC_IDX_VERSION_MAJOR_NO_ENTRY_m13		0xFF
#define REC_IDX_VERSION_MINOR_OFFSET_m13		22 // ui1
#define REC_IDX_VERSION_MINOR_NO_ENTRY_m13		0xFF
#define REC_IDX_ENCRYPTION_LEVEL_OFFSET_m13		23 // si1
#define REC_IDX_ENCRYPTION_LEVEL_UNKNOWN_m13		ENCRYPTION_LEVEL_UNKNOWN_m13

// Time Series Index: Format Constants
#define TS_IDX_BYTES_m13				INDEX_BYTES_m13
#define TS_IDX_FILE_OFFSET_OFFSET_m13			0 // si8
#define TS_IDX_FILE_OFFSET_NO_ENTRY_m13			-1
#define TS_IDX_START_TIME_OFFSET_m13			 8 // si8
#define TS_IDX_START_TIME_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define TS_IDX_START_SAMPLE_NUMBER_OFFSET_m13		16 // si8
#define TS_IDX_START_SAMPLE_NUMBER_NO_ENTRY_m13		SAMPLE_NUMBER_NO_ENTRY_m13 // 0x8000000000000000: -1 is a plausible value in this format; this never is

// Video Index: Format Constants
#define VID_IDX_BYTES_m13				INDEX_BYTES_m13
#define VID_IDX_FILE_OFFSET_OFFSET_m13			0 // si8
#define VID_IDX_FILE_OFFSET_NO_ENTRY_m13		-1
#define VID_IDX_START_TIME_OFFSET_m13			8 // si8
#define VID_IDX_START_TIME_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define VID_IDX_START_FRAME_OFFSET_m13			16 // ui4
#define VID_IDX_START_FRAME_NO_ENTRY_m13		0xFFFFFFFF
#define VID_IDX_VIDEO_FILE_NUMBER_OFFSET_m13		20 // ui4
#define VID_IDX_VID_FILE_NUMBER_NO_ENTRY_m13		0

// Prior MED version offsets
#define MED_10_METADATA_SECTION_2_ENCRYPTION_LEVEL_OFFSET_m13		1536 // si1
#define MED_10_METADATA_SECTION_3_ENCRYPTION_LEVEL_OFFSET_m13		1537 // si1
#define MED_10_METADATA_TS_DATA_ENCRYPTION_LEVEL_OFFSET_m13		1538 // si1
#define MED_10_UH_ANONYMIZED_SUBJECT_ID_OFFSET_m13			568 // utf8[63]
#define MED_10_UH_ANONYMIZED_SUBJECT_ID_FIELD_BYTES_m13			256 // full MED 1.0 region (208 + 48 escrow): the updater must zero ALL of it

// Level Header (LH) Flags Definitions:

// level header flags
// READ == on open: open file & read universal header (applies to data files, index files are always read in full)
// on read: set FPS pointer to section specified by time slice (decrpyting if necessary)
// READ_FULL == on open: read full file (no memory mapping required, & closing)
// MMAP == allocate memory for full file, but only read on demand, (no re-reading occurs, but potentially memory expensive, good paired with VDS)
// ACTIVE == applies only to channels. Mark a CHANNEL as active to return data. Marking a channel as inactive does not free or close it.
// EPHEMERAL DATA == if GENERATE_EPHEMERAL_DATA_m13 is set, ephemeral data is created if it does not exist.
//	If UPDATE_EPHEMERAL_DATA is set, the data is updated whenever the channel or segment open set changes (opening of new elements, not the active status)
//	The UPDATE_EPHEMERAL_DATA bit is set by the lower levels and reset by the higher level once the data has been updated.
//	i.e read_channel_m13() checks the segment bits (e.g. read_segment_m13() opened a new segment) & if update required, it does the channel level update & clears the segment bit.
//	It then sets it's bit to trigger update at the session level. After updating, the session will clear the channel level bit.

// all levels
#define LH_NO_FLAGS_m13				((ui8) NO_FLAGS_m13)
#define LH_FLAGS_SET_m13			((ui8) 1 << 0) // flags have been set (distinguishes empty flags from flags not set)
#define LH_GENERATE_EPHEMERAL_DATA_m13		((ui8) 1 << 1) // implies all level involvement
#define LH_UPDATE_EPHEMERAL_DATA_m13		((ui8) 1 << 2) // signal to higher level from lower level (reset by higher level after update)
#define LH_NO_DATA_READ_m13			((ui8) 1 << 3) // nothing of this level's window could be read; set & cleared by every read
#define LH_NAN_SAMPLES_m13			((ui8) 1 << 4) // some of the window came back NAN_SI4_m13; set & cleared by every read

// session level
#define LH_SESS_OPEN_m13			((ui8) 1 << 8) // session has been opened
#define LH_EXCLUDE_TS_CHANS_m13			((ui8) 1 << 9) // useful when session directory passed, but don't want time series channels
#define LH_EXCLUDE_VID_CHANS_m13		((ui8) 1 << 10) // useful when session directory passed, but don't want video channels
#define LH_MAP_ALL_TS_CHANS_m13			((ui8) 1 << 11) // useful when time series channels may be added to open session
#define LH_MAP_ALL_VID_CHANS_m13		((ui8) 1 << 12) // useful when video channels may be added to open session

#define LH_READ_SLICE_SESS_RECS_m13		((ui8) 1 << 16) // read full record indices file (close file); open data, read universal header, leave open
#define LH_READ_FULL_SESS_RECS_m13		((ui8) 1 << 17) // read full recordindices & data files, close all files
#define LH_MMAP_SESS_RECS_m13			((ui8) 1 << 18) // allocate, but don't read full file

// segmented session records level
#define LH_SSR_OPEN_m13				((ui8) 1 << 24) // segmented session records has been opened
#define LH_READ_SLICE_SEG_SESS_RECS_m13		((ui8) 1 << 25) // read full indices file (close file); open data, read universal header, leave open
#define LH_READ_FULL_SEG_SESS_RECS_m13		((ui8) 1 << 26) // read full indices file & data files, close all files
#define LH_MMAP_SEG_SESS_RECS_m13		((ui8) 1 << 27) // allocate, but don't read full data file

// channel level
#define LH_CHAN_OPEN_m13			((ui8) 1 << 32) // channel has been opened
#define LH_CHAN_ACTIVE_m13			((ui8) 1 << 33) // include channel in current read set
#define LH_IDX_CHAN_INACTIVE_m13		((ui8) 1 << 34)
// bit 35 free (LH_MAP_ALL_SEGS retired: all segments are always mapped)
// (active channels only)
#define LH_READ_SLICE_CHAN_RECS_m13		((ui8) 1 << 40) // read full record indices file (close file); open record data, read universal header, leave open
#define LH_READ_FULL_CHAN_RECS_m13		((ui8) 1 << 41) // read full record indices & data files, close all files
#define LH_MMAP_CHAN_RECS_m13			((ui8) 1 << 42) // allocate, but don't read full file
// bit 43 free (LH_THREAD_SEG_READS_m13 retired: the scheduler decides fan-out per call,
// PROC_sched_share_m13())

// segment level
#define LH_SEG_OPEN_m13				((ui8) 1 << 48) // segment has been opened
#define LH_NO_CPS_PTR_RESET_m13			((ui8) 1 << 49) // caller will update pointers
#define LH_NO_CPS_CACHING_m13			((ui8) 1 << 50) // set cps_caching parameter to FALSE
// (active channels only)
#define LH_READ_SLICE_SEG_DATA_m13		((ui8) 1 << 56) // read full metadata & indices files, close files; open data, read universal header, leave open
#define LH_READ_FULL_SEG_DATA_m13		((ui8) 1 << 57) // read full metadata, indices, & data files, close all files
#define LH_MMAP_SEG_DATA_m13			((ui8) 1 << 58) // allocate, but don't read full file
#define LH_READ_SLICE_SEG_RECS_m13		((ui8) 1 << 59) // read full indices file (close file); open data, read universal header, leave open
#define LH_READ_FULL_SEG_RECS_m13		((ui8) 1 << 60) // read full indices file & data files, close all files
#define LH_MMAP_SEG_RECS_m13			((ui8) 1 << 61) // allocate, but don't read full file
#define LH_READ_SEG_METADATA_m13		((ui8) 1 << 62) // read segment metadata

// flag groups
#define LH_MAP_ALL_CHANNELS_m13 	 	( LH_MAP_ALL_TS_CHANS_m13 | LH_MAP_ALL_VID_CHANS_m13 )
#define LH_STATE_FLAGS_MASK_m13			( LH_FLAGS_SET_m13 | LH_SESS_OPEN_m13 | LH_SSR_OPEN_m13 | LH_CHAN_OPEN_m13 | LH_CHAN_ACTIVE_m13 | LH_SEG_OPEN_m13 | LH_NO_DATA_READ_m13 | LH_NAN_SAMPLES_m13 ) // a level's own STATE: G_propagate_flags_m13() never changes it

// reading masks (not to be used as flags: SLICE/FULL mutually exclusive)
#define LH_READ_SESS_RECS_MASK_m13 		( LH_READ_SLICE_SESS_RECS_m13 | LH_READ_FULL_SESS_RECS_m13 )
#define LH_READ_SEG_SESS_RECS_MASK_m13 		( LH_READ_SLICE_SEG_SESS_RECS_m13 | LH_READ_FULL_SEG_SESS_RECS_m13 )
#define LH_READ_CHAN_RECS_MASK_m13 		( LH_READ_SLICE_CHAN_RECS_m13 | LH_READ_FULL_CHAN_RECS_m13 )
#define LH_READ_SEG_RECS_MASK_m13		( LH_READ_SLICE_SEG_RECS_m13 | LH_READ_FULL_SEG_RECS_m13 )
#define LH_READ_SEG_DATA_MASK_m13		( LH_READ_SLICE_SEG_DATA_m13 | LH_READ_FULL_SEG_DATA_m13 )
#define LH_READ_RECS_MASK_m13			( LH_READ_SESS_RECS_MASK_m13 | LH_READ_SEG_SESS_RECS_MASK_m13 | LH_READ_CHAN_RECS_MASK_m13 | LH_READ_SEG_RECS_MASK_m13 )
#define LH_ALL_READ_FLAGS_MASK_m13		( LH_READ_RECS_MASK_m13 | LH_READ_SEG_DATA_MASK_m13 )
#define LH_READ_FULL_RECS_MASK_m13		( LH_READ_FULL_SESS_RECS_m13 | LH_READ_FULL_SEG_SESS_REC_m13 | LH_READ_FULL_CHAN_RECS_m13 | LH_READ_FULL_SEG_RECS_m13 )
#define LH_READ_FULL_FILES_MASK_m13		( LH_READ_FULL_RECORDS_MASK_m13 | LH_READ_FULL_SEGMENT_DATA_m13 )
#define LH_READ_METADATA_MASK_m13		( LH_READ_SEG_DATA_MASK_m13 | LH_READ_SEG_METADATA_m13 | LH_GENERATE_EPHEMERAL_DATA_m13 )
// memory map flags & masks
#define LH_MMAP_ALL_RECS_m13			( LH_MMAP_SESS_RECS_m13 | LH_MMAP_SEG_SESS_RECS_m13 | LH_MMAP_CHAN_RECS_m13 | LH_MMAP_SEG_RECS_m13 )
#define LH_MMAP_ALL_m13				( LH_MMAP_ALL_RECS_m13 | LH_MMAP_SEG_DATA_m13 )
#define LH_ALL_MMAP_FLAGS_MASK_m13		LH_MMAP_ALL_m13

// record reading groups
#define LH_READ_SLICE_ALL_RECS_m13		( LH_READ_SLICE_SESS_RECS_m13 | LH_READ_SLICE_SEG_SESS_RECS_m13 | LH_READ_SLICE_CHAN_RECS_m13 | LH_READ_SLICE_SEG_RECS_m13 )
#define LH_READ_FULL_ALL_RECS_m13		( LH_READ_FULL_SESS_RECS_m13 | LH_READ_FULL_SEG_SESS_RECS_m13 | LH_READ_FULL_CHAN_RECS_m13 | LH_READ_FULL_SEG_RECS_m13 )

// default
#define LH_DEFAULT_FLAGS_m13			( LH_READ_SLICE_SEG_DATA_m13 | LH_READ_SLICE_ALL_RECS_m13 )



//**********************************************************************************//
//************************  File Functions (FILE & FLOCK)  *************************//
//**********************************************************************************//

// FILE_m13 is an enhanced FILE pointer for use in medlib functions
// Note: functions requiring FILE pointers accept either, FILE_m13 * or FILE * wherever appropriate
// These arguments are declared as void pointers for use of either without casting or compiler warnings


// Defines
#define FILE_TAG_m13			((ui4) 0x87654321) // ui4 (decimal 2,271,560,481)

#define FILE_PERM_OTH_EXEC_m13		((ui2) 1 << 0) // == S_IXOTH
#define FILE_PERM_OTH_WRITE_m13		((ui2) 1 << 1) // == S_IWOTH
#define FILE_PERM_OTH_READ_m13		((ui2) 1 << 2) // == S_IROTH
#define FILE_PERM_GRP_EXEC_m13		((ui2) 1 << 3) // == S_IXGRP
#define FILE_PERM_GRP_WRITE_m13		((ui2) 1 << 4) // == S_IWGRP
#define FILE_PERM_GRP_READ_m13		((ui2) 1 << 5) // == S_IRGRP
#define FILE_PERM_USR_EXEC_m13		((ui2) 1 << 6) // == S_IXUSR
#define FILE_PERM_USR_WRITE_m13		((ui2) 1 << 7) // == S_IWUSR
#define FILE_PERM_USR_READ_m13		((ui2) 1 << 8) // == S_IRUSR
#define FILE_PERM_STICKY_m13		((ui2) 1 << 9) // == S_ISVTX (sticky bit)
#define FILE_PERM_SET_GRP_m13		((ui2) 1 << 10) // == S_ISGID (set group bit)
#define FILE_PERM_SET_USR_m13		((ui2) 1 << 11) // == S_ISUID (set user bit)
#define FILE_STAT_PERM_MASK_m13		((ui2) 0x01FF) // lower 9 bits of stat member st_mode (as ui2)
#define FILE_STAT_MODE_MASK_m13		((ui2) 0x0FFF) // lower 12 bits of stat member st_mode (as ui2)

// Convenience
#define FILE_PERM_NONE_m13		0
#define FILE_PERM_INVALID_m13		((ui2) 0xFFFF) // FILE_permissions_m13(): a string it does not understand (an open refuses it)
#define FILE_PERM_UG_R_m13		( FILE_PERM_USR_READ_m13 | FILE_PERM_GRP_READ_m13 )
#define FILE_PERM_UG_W_m13		( FILE_PERM_USR_WRITE_m13 | FILE_PERM_GRP_WRITE_m13 )
#define FILE_PERM_UG_X_m13		( FILE_PERM_USR_EXEC_m13 | FILE_PERM_GRP_EXEC_m13 )
#define FILE_PERM_UG_RW_m13		( FILE_PERM_UG_R_m13 | FILE_PERM_UG_W_m13 )
#define FILE_PERM_UG_RWX_m13		( FILE_PERM_UG_RW_m13 | FILE_PERM_UG_X_m13 )
#define FILE_PERM_UGO_R_m13		( FILE_PERM_UG_R_m13 | FILE_PERM_OTH_READ_m13 )
#define FILE_PERM_UGO_W_m13		( FILE_PERM_UG_W_m13 | FILE_PERM_OTH_WRITE_m13 )
#define FILE_PERM_UGO_X_m13		( FILE_PERM_UG_X_m13 | FILE_PERM_OTH_EXEC_m13 )
#define FILE_PERM_UGO_RW_m13		( FILE_PERM_UGO_R_m13 | FILE_PERM_UGO_W_m13 )
#define FILE_PERM_UGO_RWX_m13		( FILE_PERM_UGO_RW_m13 | FILE_PERM_UGO_X_m13 )
#if defined MACOS_m13 || defined LINUX_m13
	#define FILE_PERM_DEFAULT_m13		FILE_PERM_UG_RW_m13 // rw- rw- ---
#endif
#ifdef WINDOWS_m13
	#define FILE_PERM_DEFAULT_m13		FILE_PERM_UGO_RW_m13 // rw- rw- rw-
	#define WN_PERM_MODE_DEFAULT_m13	( (si4) (_S_IREAD | _S_IWRITE) ) // read & write for all (no "other" in Windows); does not replace FILE_PERM_DEFAULT_m13, but should match it
#endif

#define FILE_FLAGS_NONE_m13		((ui2) NO_FLAGS_m13)
#define FILE_FLAGS_SET_m13		((ui2) 1 << 0) // to distinguish set bits zero from flags not set
#define FILE_FLAGS_ALLOCED_m13		((ui2) 1 << 1) // file structure was allocated
#define FILE_FLAGS_LOCK_m13		((ui2) 1 << 2) // file is subject to locking
#define FILE_FLAGS_STD_STREAM_m13	((ui2) 1 << 3) // file is a standard stream (stdin, stdout, stderr converted to FILE_m13)
#define FILE_FLAGS_MED_m13		((ui2) 1 << 4) // file is a MED file
#define FILE_FLAGS_PARITY_m13		((ui2) 1 << 5) // file is a parity file
#define FILE_FLAGS_READ_m13		((ui2) 1 << 6) // file is open for reading
#define FILE_FLAGS_WRITE_m13		((ui2) 1 << 7) // file is open for writing
#define FILE_FLAGS_APPEND_m13		((ui2) 1 << 8) // file is open in append mode (all writes will append regardless of fp; "append" is treated as a modifier of "write" mode)
#define FILE_FLAGS_LEN_m13		((ui2) 1 << 9) // update len with each operation
#define FILE_FLAGS_POS_m13		((ui2) 1 << 10) // update pos with each operation
#define FILE_FLAGS_TIME_m13		((ui2) 1 << 11) // update access time with each operation (global sets flag here, but flag supersedes global in execution)
#define FILE_FLAGS_DIGEST_m13		((ui2) 1 << 12) // streaming canonical digest attached (DGST module; fwrite_m13() absorbs written bytes)
#define FILE_FLAGS_ACCUM_m13		((ui2) 1 << 13) // feeds a parity accumulator: fopen_accum_m13() sets, fclose_m13() clears
#define FILE_FLAGS_ACCUM_WRITE_m13	((ui2) 1 << 14) // this write enters parity: flag each byte EXACTLY ONCE before close, or no parity
#define FILE_FLAGS_SHARE_DELETE_m13	((ui2) 1 << 15) // WINDOWS: open shares DELETE (rename or remove while open); POSIX ignores it
#define FILE_FLAGS_DEFAULT_m13		( FILE_FLAGS_SET_m13 | FILE_FLAGS_LEN_m13 | FILE_FLAGS_POS_m13 )
#define FILE_FLAGS_MODE_MASK_m13	( FILE_FLAGS_READ_m13 | FILE_FLAGS_WRITE_m13 | FILE_FLAGS_APPEND_m13 )
#define FILE_FLAGS_OPEN_CALLER_MASK_m13	( FILE_FLAGS_SET_m13 | FILE_FLAGS_LOCK_m13 | FILE_FLAGS_MED_m13 | FILE_FLAGS_PARITY_m13 | FILE_FLAGS_LEN_m13 | FILE_FLAGS_POS_m13 | FILE_FLAGS_TIME_m13 | FILE_FLAGS_SHARE_DELETE_m13 ) // FILE_FLAGS a caller may pass to FILE_open_m13(); the rest belong to the open or an attach & are refused

#define FILE_FD_EPHEMERAL_m13		((si4) -2)
#define FILE_FD_CLOSED_m13		((si4) -1)
#define FILE_FD_STDIN_m13		((si4) 0)
#define FILE_FD_STDOUT_m13		((si4) 1)
#define FILE_FD_STDERR_m13		((si4) 2)

// FILESYSTEM CLASS: a FACT recorded in FILE_m13.fs_class at construction, NOT a policy; nothing acts on it
// values copied from <linux/magic.h> & verified on live mounts (CIFS, ext4, tmpfs; macOS smbfs / apfs)
// copied, not #included: headers vary & a missing constant would silently read as "not network"
#define FILE_FS_UNKNOWN_m13		((ui1) 0) // not probed, or the probe failed -> counted as network (FILE_FS_IS_NETWORK_m13())
#define FILE_FS_LOCAL_m13		((ui1) 1) // positively identified local
#define FILE_FS_SMB_m13			((ui1) 2) // CIFS / SMB1 / SMB2 / SMB3
#define FILE_FS_NFS_m13			((ui1) 3)
#define FILE_FS_FUSE_m13		((ui1) 4) // UNDECIDABLE by construction: a cloud bucket & a local disk report identically
#define FILE_FS_NETWORK_m13		((ui1) 5) // positively remote, neither SMB nor NFS (AFS/CEPH/CODA/NCP/9p/OCFS2)

// "is remote": everything not positively LOCAL (incl. UNKNOWN); local counted remote costs a
// sync per fflush_m13(),
// remote counted local loses a failed write-back silently
#define FILE_FS_IS_NETWORK_m13(c)	( (c) != FILE_FS_LOCAL_m13 )

#ifdef LINUX_m13
	// statfs() f_type (Linux has no locality bit: magic number only); remote:
	#define FS_MAGIC_NFS_m13		((ui4) 0x6969)
	#define FS_MAGIC_CIFS_m13		((ui4) 0xFF534D42) // SMB1 ("the first four bytes of SMB PDUs")
	#define FS_MAGIC_SMB2_m13		((ui4) 0xFE534D42) // SMB2 & SMB3   [MEASURED on the rig's share]
	#define FS_MAGIC_SMB_OLD_m13		((ui4) 0x517B)
	#define FS_MAGIC_AFS_m13		((ui4) 0x5346414F)
	#define FS_MAGIC_AFS_FS_m13		((ui4) 0x6B414653)
	#define FS_MAGIC_CODA_m13		((ui4) 0x73757245)
	#define FS_MAGIC_NCP_m13		((ui4) 0x564C)
	#define FS_MAGIC_CEPH_m13		((ui4) 0x00C36400)
	#define FS_MAGIC_V9FS_m13		((ui4) 0x01021997) // 9p
	#define FS_MAGIC_OCFS2_m13		((ui4) 0x7461636F)
	// undecidable:
	#define FS_MAGIC_FUSE_m13		((ui4) 0x65735546) // "fuseblk" shares this value
	// local (informational: naming them documents the intent & keeps the predicate from being
	// inverted):
	#define FS_MAGIC_EXT4_m13		((ui4) 0xEF53) // [MEASURED]  ext2/3/4 share it
	#define FS_MAGIC_XFS_m13		((ui4) 0x58465342)
	#define FS_MAGIC_BTRFS_m13		((ui4) 0x9123683E)
	#define FS_MAGIC_TMPFS_m13		((ui4) 0x01021994) // [MEASURED]
	#define FS_MAGIC_OVERLAYFS_m13		((ui4) 0x794C7630)
	#define FS_MAGIC_RAMFS_m13		((ui4) 0x858458F6)
	#define FS_MAGIC_F2FS_m13		((ui4) 0xF2F52010)
	#define FS_MAGIC_BCACHEFS_m13		((ui4) 0xCA451A4E)
	#define FS_MAGIC_SQUASHFS_m13		((ui4) 0x73717368)
	#define FS_MAGIC_ISOFS_m13		((ui4) 0x9660)
	#define FS_MAGIC_MSDOS_m13		((ui4) 0x4D44)
	#define FS_MAGIC_EXFAT_m13		((ui4) 0x2011BAB0)
	// not defined (unverified or absent from the header): ZFS (0x2FC12FC1 is folklore; local
	// anyway), GFS2 (cluster fs: would be NETWORK; add once verified)
#endif // LINUX_m13
#ifdef MACOS_m13
	// macOS: f_fstypename is a real string & MNT_LOCAL is authoritative, but f_fstypename is checked
	// first to split out FUSE
	// (macFUSE controls its own MNT_LOCAL & by default does not set it)
	#define FS_NAME_SMB_m13			"smbfs" // [MEASURED on the rig's share]
	#define FS_NAME_NFS_m13			"nfs"
	#define FS_NAME_AFP_m13			"afpfs"
	#define FS_NAME_WEBDAV_m13		"webdav"
	#define FS_NAME_FUSE_PREFIX_m13		"fuse" // macfuse / osxfuse / fuse-*
#endif // MACOS_m13
#ifdef WINDOWS_m13
	// no statfs: GetDriveType() + UNC detection, with DRIVE_REMOTE the whitelist hit.
	// NOT YET IMPLEMENTED - classification yields FILE_FS_UNKNOWN_m13 on Windows until it is.
#endif // WINDOWS_m13

// device -> filesystem class cache (globals_m13->tables->fs_class_cache, guarded by its mutex)
// a network statfs() costs ~13 ms & a roll opens ~1024 files; small fixed array by value; FULL stops caching
// a remount under a running process is NOT tracked

// thread local storage
#ifdef WINDOWS_m13
	#define thread_local_m13	__declspec(thread)
#else
	#define thread_local_m13	_Thread_local
#endif

// locking operations [si4 to match flock()]; FILE_m13 pointers only; read -> write upgrade allowed
// multiprocess locking (file_lock_multiprocess): os whole-file locks on a duplicated descriptor
// CAVEATS: upgrades briefly release the os lock; locks do NOT span machines over network file systems

// multiprocess (os level) lock states
#define FLOCK_OS_NONE_m13		((si1) 0)
#define FLOCK_OS_SHARED_m13		((si1) 1)
#define FLOCK_OS_EXCLUSIVE_m13		((si1) 2)
#define FLOCK_OPEN_m13			((si4) 1 << 0) // increment open count +/- create lock
#define FLOCK_CLOSE_m13			((si4) 1 << 1) // decrement open count +/- destroy lock
#define FLOCK_LOCK_m13			((si4) 1 << 2) // lock (with mode)
#define FLOCK_UNLOCK_m13		((si4) 1 << 3) // unlock (with mode)
#define FLOCK_READ_m13			((si4) 1 << 4) // read lock mode
#define FLOCK_WRITE_m13			((si4) 1 << 5) // write lock mode
#define FLOCK_NON_BLOCKING_m13		((si4) 1 << 6) // do not block for lock, return FLOCK_LOCKED_m13 immediately
#define FLOCK_TIMEOUT_m13		((si4) 1 << 7) // blocking (looped) or non-blocking (once) sleep time (as nap string) included as vararg

// Return values
#define FLOCK_SUCCESS_m13		((si4) 0) // locking operation succeeded
#define FLOCK_ERR_m13			((si4) -1) // locking operation generated error
#define FLOCK_LOCKED_m13		((si4) -2) // can't unlock due to ownership, or still locked in non-blocking mode

// Convenience
#define FLOCK_READ_LOCK_m13		( FLOCK_LOCK_m13 | FLOCK_READ_m13 )
#define FLOCK_WRITE_LOCK_m13		( FLOCK_LOCK_m13 | FLOCK_WRITE_m13 )
#define FLOCK_READ_LOCK_NB_m13		( FLOCK_LOCK_m13 | FLOCK_READ_m13 | FLOCK_NON_BLOCKING_m13 )
#define FLOCK_WRITE_LOCK_NB_m13		( FLOCK_LOCK_m13 | FLOCK_WRITE_m13 | FLOCK_NON_BLOCKING_m13 )
#define FLOCK_READ_UNLOCK_m13		( FLOCK_UNLOCK_m13 | FLOCK_READ_m13 )
#define FLOCK_WRITE_UNLOCK_m13		( FLOCK_UNLOCK_m13 | FLOCK_WRITE_m13 )

// global default locking modes
// NOTE: individual files can be locked by setting FLOCK_LOCK_m13 bit regardless global mode
#define FLOCK_MODE_NONE_m13		((si1) 0) // do not automatically lock any files (locking still possible)
#define FLOCK_MODE_MED_m13		((si1) 1) // automatically lock MED files
#define FLOCK_MODE_ALL_m13		((si1) 2) // automatically lock all files

// FILE_m13 standard streams
#define stdin_m13	((FILE_m13 *) stdin)
#define stdout_m13	((FILE_m13 *) stdout)
#define stderr_m13	((FILE_m13 *) stderr)

// Typedefs
typedef struct {
	ui4	tag; // == FILE_TAG_m13 (marker for FILE_m13 vs FILE)
	ui2	flags;
	ui2	perms; // system file permissions (lower 12 bits of "st_mode" element of stat structure)
	si1	path[PATH_BYTES_m13]; // not necessarily unique to physical file (links/aliases)
	union {
		ui8	fid; // unique to physical file
		struct {
			ui4	device_id;
			union {
				ui4	inode_id;
				ui4	path_crc; // failsafe (inode_id == 0)
			};
		};
	};
	FILE	*fp; // system FILE pointer
	struct FLOCK_ENTRY_m13	*lock; // cached lock list entry (set by flock_m13(); NULL until first locking operation, cleared on close)
	si4	fd; // system file descriptor (not necessarily unique to physical file (dup/dup2)
	ui1	fs_class; // FILE_FS_*_m13: filesystem class, a fact recorded at construction (not a policy)
	tern	parity_exists; // parity file covers it? UNKNOWN_m13 = not looked up; FALSE_m13 is -1: test explicitly
	tern	untracked; // TRUE_m13: writes do not maintain parity; set after open, cleared by open & close
	si1	pad_bytes[1]; // future use (bytes will be there anyway)
	ui4	parity_made; // the parity files this process had made when parity_exists was looked up
	si8	len; // current file length (-1 indicates not set)
	si8	pos; // file pointer position (relative to start)  (-1 indicates not set)
	si8	acc; // uutc of last file access (open, read, or write functions, if FILE_FLAGS_TIME_m13 bit set)
	struct DGST_STREAM_m13	*dgst; // streaming canonical digest state (DGST module; NULL unless FILE_FLAGS_DIGEST_m13 set)
	struct PRTY_ACCUM_m13	*accum; // parity accumulator fed: fopen_accum_m13() joins, fclose_m13() leaves; last out writes it
	si4			accum_member; // this file's index in accum->members (stable: the member array only grows)
	ui4			owner; // opening process: another (a fork's copy) is REFUSED & never closes or flushes it
	_Atomic si8		*bytes_accum; // BYTES accumulator this handle feeds (FILE_set_bytes_accum_m13()); NULL == none
	si8			bytes_extent; // the length the accumulator has been told of: the next change is measured from it
	struct FILE_CONFIRM_m13	*confirm; // confirmed writes: spans written & not yet confirmed (NULL: not applicable)
} FILE_m13;

// CONFIRMED WRITES: a network-volume file keeps each written span until an fsync confirms it
// the write engine confirms every WRT_OPTIONS_m13.confirm_secs (FILE_confirm_all_m13()); close confirms too
// cap: oldest unconfirmed byte older than file_confirm_cap_secs turns confirms OFF; UNKNOWN_m13 = network fs only
#define FILE_CONFIRM_REWRITE_TRIES_m13		3
typedef struct {
	si8	files;			// files confirmed on write now
	si8	bytes;			// the bytes they keep
	si8	confirms;		// fsyncs that confirmed kept spans
	si8	failures;		// fsyncs that failed: a write-back was lost
	si8	bytes_rewritten;	// kept bytes rewritten after a failure & confirmed
	si8	unrecovered;		// rewrites whose fsync failed again (the spans stay kept)
	tern	off;			// TRUE_m13: turned off at the cap
	si8	off_uutc;		// when
	si8	off_age_secs;		// the oldest unconfirmed byte's age then
	si1	off_path[PATH_BYTES_m13];	// in this file
} FILE_CONFIRM_STATUS_m13;
// Prototypes
void		FILE_confirm_all_m13(void);  // confirmed writes: every file keeping unconfirmed spans (the write engine's housekeeping threads)
tern		FILE_confirm_m13(void *fp);  // fsync & release kept spans (rewritten after a failed fsync); FALSE: unconfirmed
tern		FILE_confirm_status_m13(FILE_CONFIRM_STATUS_m13 *status);  // the process's confirmed writes so far
si8		FILE_confirm_test_fail_m13(si8 n);  // TEST ONLY: n>0 fails n-th confirm fsync; 0 disarms; <0 reads; returns fsyncs counted
FILE_m13 	*FILE_from_std_m13(FILE *std_fp, const si1 *path);
ui1		FILE_fs_class_m13(ui4 device_id, si4 fd, const si1 *path); // FILE_FS_*_m13 for the target; cached per device_id (pass fd <= FILE_FD_STDERR_m13 to probe by path)
ui8		FILE_id_m13(void *fp, const si1 *path);
FILE_m13	*FILE_init_m13(void *fp, ...); // varargs (fp == stream): path; a wrapped file takes MED / PARITY from path, len & pos from stream
tern		FILE_is_std_m13(void *fp);
tern		FILE_locking_m13(void *fp, tern heed); // turn locking on or off for a file (heed or ignore locks on fp)
FILE_m13	*FILE_open_m13(FILE_m13 *fp, const si1 *path, const si1 *mode, ui2 flags, ui2 permissions); // the engine of fopen_m13() & freopen_m13() - open files with those; fp NULL: allocate; else open IN PLACE; always a FILE_m13 ('f' not needed); permissions as fopen_m13()'s
ui2		FILE_permissions_m13(const si1 *string); // "640" / "0640" (octal) or "rw-r-----" -> permission bits; NULL or "": FILE_PERM_NONE_m13; else FILE_PERM_INVALID_m13
tern		FILE_same_m13(void *fp1, void *fp2);
tern		FILE_show_m13(FILE_m13 *fp);
FILE 		*FILE_std_m13(void *fp);
si8		FILE_sync_count_m13(void); // syncs to the medium issued by fflush_m13() since process start (telemetry)
FILE 		*FILE_to_std_m13(void *fp, si1 *path);
void		FILE_update_m13(void *fp);

// Prototypes (library internal)
tern	FILE_confirm_detach_m13(FILE_m13 *fp, tern confirm);
void	FILE_confirm_truncate_m13(FILE_m13 *fp, si8 len);

// Prototypes (library internal)
si8	FILE_confirm_span_bytes_m13(si8 len);



//**********************************************************************************//
//*******************************  Processes (PROC)  *******************************//
//**********************************************************************************//

// Thread Management Constants
#define PROC_JOBS_PER_CORE_DEFAULT_m13		0x7FFFFFFF // sentinel: the scheduler decides (PROC_sched_begin_m13())
							// a prior from usable cores for the jobs' class, probed on the first waves & held across calls
							// an explicit count fixes jobs per usable logical core; 0 == every job at once, on the pool (usable logical CPUs)
							// a job that waits for a LATER job of the same call may wait beyond them (no library caller does)
#define PROC_JOBS_PER_CORE_IO_BASE_m13		2 // I/O classes' (OPEN, APP) prior per usable logical core: the one measured I/O point (M3 Max: 2x over 1)
#define PROC_JOBS_PER_CORE_IO_CAP_m13		4 // ... & their ceiling - today's maximum: never more threads than before
#define PROC_JOBS_PER_CORE_READ_CAP_m13		2 // the decode classes' (READ, MATRIX) ceiling per usable logical core (blocked threads may raise to it)
// the scheduler's classes & constants
#define PROC_CLASS_APP_m13			((ui1) 0) // the calloc'd default: an application's jobs, PAR handles
#define PROC_CLASS_OPEN_m13			((ui1) 1) // G_open_session/channel_m13(): metadata I/O
#define PROC_CLASS_READ_m13			((ui1) 2) // G_read_session/channel_m13(): decode
#define PROC_CLASS_MATRIX_m13			((ui1) 3) // DM_get_matrix_m13(): decode + filter + resample
#define PROC_N_CLASSES_m13			((si4) 4)
#define PROC_SCHED_MIN_JOB_USECS_m13		((si8) 500) // a low phase whose MEDIAN job is shorter decides nothing: launch-bound, not decode-bound (0.1-s blocks)
#define PROC_SCHED_TIE_m13			((sf8) 0.95) // smaller level wins at this fraction of the larger's throughput (fewer threads is free)
#define PROC_SCHED_BUSY_DEADBAND_m13		((sf8) 0.90) // jobs under this fraction of CPU time are BLOCKED (I/O): more threads help
#define PROC_SCHED_HOLD_MAX_m13			((si4) 16) // calls a confirmed verdict is held before the next probe (1 after a move, doubling on each confirmation)
#define PROC_SCHED_MAX_STAMPED_m13		((si4) 4096) // stamped budget of one probing call (2 x (lo + hi) + 2 lo); beyond it the class runs unprobed at its prior
#define PROC_SCHED_WARM_LEVEL_m13		((si4) -1) // sched_level of a probe's WARM-UP job: stamped, never counted
#define PROC_SCHED_WARM_USECS_m13		((si8) 3000) // probe warm-up lasts at least this long & one wave (lo launches), at most two
							// reason: a cooled core's DVFS ramp after idle (M3 Max: one wave after a 4-s idle misread x_lo /
							// x_hi in 12 of 16 trials; two waves 1 of 16); paid by PROBING calls only
#define PROC_SCHED_DRAIN_MAX_USECS_m13		((si8) 2000000) // a drain (a phase's last jobs finishing) longer than this AND 10 x the phase's median job aborts the probe
#define PROC_SCHED_DRAIN_BLIND_USECS_m13	((si8) 30000000) // ... or longer than this with NO job of the phase finished to size it by (all slow - a cold share - or stuck)
#define PROC_DEFAULT_PRIORITY_m13 		0x7FFFFFFF
#define PROC_MIN_PRIORITY_m13			0x7FFFFFFE
#define PROC_LOW_PRIORITY_m13			0x7FFFFFFD
#define PROC_MEDIUM_PRIORITY_m13		0x7FFFFFFC
#define PROC_HIGH_PRIORITY_m13			0x7FFFFFFB
#define PROC_MAX_PRIORITY_m13			0x7FFFFFFA // tiers are TRUTHFUL: MAX & MIN are the platform extremes, the middle spreads evenly
							// platforms agree on the ORDER & endpoints, not the ratios (macOS timeshare: HIGH already
							// starves MEDIUM); whether a tier is excessive is the APPLICATION's choice
#define PROC_UNDEFINED_PRIORITY_m13		0x7FFFFFF9
#define PROC_IDLE_PRIORITY_m13			0x7FFFFFF8 // platform IDLE / BACKGROUND class: runs only on idle cores, never preempts a normal thread
							// Linux SCHED_IDLE, macOS QOS_CLASS_BACKGROUND, Windows THREAD_PRIORITY_IDLE: bulk work never costing a pinned worker
							// PRIORITY ROLES & POLICY: library threads name a ROLE & the process POLICY maps roles to tiers; set once at startup
							// CEILING: rc "Priority Ceiling" only lowers; a raise the host cannot give (Linux: CAP_SYS_NICE) is CLAMPED & said once
#define PROC_ROLE_READ_m13			0 // work a caller is waiting on: opening & reading segments & channels, data matrix channels
#define PROC_ROLE_ENCODE_m13			1 // work that must keep pace with acquisition: the writer's encode pool
#define PROC_ROLE_HOUSEKEEPING_m13		2 // the writer's file management (pre-open, close, settle)
#define PROC_ROLE_BACKGROUND_m13		3 // work for when nothing else wants the cores ("available when not otherwise occupied"): parity
#define PROC_N_ROLES_m13			4

// PROC_set_priority_policy_m13() presets: { read, encode, housekeeping, background }
#define PROC_POLICY_NORMAL_m13			1 // nothing above normal (READ starts at HIGH, the host's highest tier)
#define PROC_POLICY_THROUGHPUT_m13		2 // reads & encoding raised (an acquisition program's)
#define PROC_POLICY_POLITE_m13			3 // everything below normal: the OS & foreground applications always win
#define PROC_POLICY_NORMAL_TIERS_m13		{ PROC_MEDIUM_PRIORITY_m13, PROC_MEDIUM_PRIORITY_m13, PROC_MEDIUM_PRIORITY_m13, PROC_IDLE_PRIORITY_m13 }
#define PROC_POLICY_THROUGHPUT_TIERS_m13	{ PROC_HIGH_PRIORITY_m13, PROC_HIGH_PRIORITY_m13, PROC_MEDIUM_PRIORITY_m13, PROC_IDLE_PRIORITY_m13 }
#define PROC_POLICY_POLITE_TIERS_m13		{ PROC_LOW_PRIORITY_m13, PROC_LOW_PRIORITY_m13, PROC_LOW_PRIORITY_m13, PROC_IDLE_PRIORITY_m13 }

// rc "Priority Ceiling" values (globals_m13->miscellaneous.priority_ceiling)
#define PROC_CEILING_AS_REQUESTED_m13		((si1) 0) // THE DEFAULT: an application's priority requests stand, as far as the host permits
#define PROC_CEILING_NORMAL_m13			((si1) 1) // nothing above normal: no process raise, & raised tiers run at MEDIUM
#define PROC_CEILING_POLITE_m13			((si1) 2) // NORMAL, & the library's own work below normal (its roles & distributed jobs at most LOW)

// PROC_THREAD_INFO_m13 status values
#define PROC_THREAD_WAITING_m13			((ui4) 0)
#define PROC_THREAD_RUNNING_m13			((ui4) 1 << 0)
#define PROC_THREAD_SUCCEEDED_m13		((ui4) 1 << 1)
#define PROC_THREAD_FAILED_m13			((ui4) 1 << 2)
#define PROC_THREAD_SKIPPED_m13			((ui4) 1 << 3)
#define PROC_THREAD_LAUNCHED_m13			((ui4) 1 << 4) // stored by the launcher right before the thread is created: WAITING == never launched
#define PROC_THREAD_FINISHED_m13		( PROC_THREAD_SUCCEEDED_m13 | PROC_THREAD_FAILED_m13 | PROC_THREAD_SKIPPED_m13 )
// where a job runs, for PROC_job_init_m13() entry & leave: one contract for every way a job runs
#define PROC_JOB_THREAD_m13			((si4) 1) // own new thread (PROC_job_launch_m13()); G_thread_exit_m13() after
#define PROC_JOB_INLINE_m13			((si4) 2) // caller's thread (job->unthreaded); its thread state stays the caller's
#define PROC_JOB_WORKER_m13			((si4) 3) // pooled worker reused across jobs; priority & name are the worker's
// a job's CORE CLASS, a key of the pool's worker sets: CPU-type mask (Linux, Windows) or QoS (macOS)
// a class the host does not have distinctly (uniform CPU) is ANY
#define PROC_CORE_ANY_m13			((ui1) 0) // the calloc'd default: wherever the OS puts it
#define PROC_CORE_PERFORMANCE_m13		((ui1) 1) // performance ('P') cores preferred
#define PROC_CORE_EFFICIENCY_m13		((ui1) 2) // efficiency ('E') cores preferred
#define PROC_CORE_REQUIRED_m13			((ui1) 0x80) // OR'd in: that class's workers only (else soft)
// worker pool: persistent workers PULL the jobs of non-probing distributions (globals_m13->pool)
#define PROC_POOL_CAPACITY_PER_CPU_m13		PROC_JOBS_PER_CORE_IO_CAP_m13 // slots per set: 4 x usable CPUs; soft (a set's first worker is always made)
#define PROC_POOL_MAX_SETS_m13			((si4) 8) // max distinct worker keys per process; further keys use the launch loop
#define PROC_POOL_MAX_WAIT_RECS_m13		((si4) 8) // records one PROC_jobs_wait_m13() registers on; more are polled
#define PROC_POOL_STOP_BACKSTOP_USECS_m13	((si8) 5000000) // busy-worker wait in G_free_globals_m13(), then pool ABANDONED (left allocated)
#define PROC_POOL_WAIT_BACKSTOP_USECS_m13	((si8) 100000) // a waiter re-checks its record at least this often: a lost signal costs 100 ms, never a hang
#define PROC_REAP_BACKSTOP_USECS_m13		((si8) 1000000) // a wait stops waiting out a detached job's thread after this long: once its job is published its exit takes
							// microseconds, so a thread still listed after a second has listed itself again (a job that keeps its thread) - the wait must not hang on it
#define PROC_POOL_TEST_NO_HELP_m13		((ui4) 1) // test aid (globals_m13->pool->test_flags): a nested waiter never helps
#define PROC_POOL_TEST_NO_GROW_m13		((ui4) 2) // test aid: no worker is made for a set that has one
#define PROC_POOL_TEST_TIMING_m13		((ui4) 16) // measurement aid: each step of a pooled job timed (ns) into pool counters
// planted test controls (OLD_LINK, FREE_AT_DONE, EXIT_V1, NO_GRANT) exist only when compiled with
// -DPROC_POOL_TEST_HOOKS_m13, so no product code can reach them; the other aids stay runtime
#ifdef PROC_POOL_TEST_HOOKS_m13
	#define PROC_POOL_TEST_OLD_LINK_m13		((ui4) 4) // test aid: worker entry's PARENT rewritten per job to the submitter (the old cycle)
	#define PROC_POOL_TEST_FREE_AT_DONE_m13		((ui4) 8) // test aid: record freed at done == total; AddressSanitizer must fire
	#define PROC_POOL_TEST_EXIT_V1_m13		((ui4) 32) // test aid: old exit handler: job published at once, nested work unsettled
	#define PROC_POOL_TEST_NO_GRANT_m13		((ui4) 64) // test aid: SCHED_IDLE submitter treated as on a host without the nice grant
	#define PROC_POOL_TEST_NO_FORK_CHECK_m13	((ui4) 128) // test aid: PROC_fork_check_m13() skipped; child takes library state as found
	#define PROC_POOL_TEST_RESET_NAP_m13		((ui4) 256) // test aid: a child's reset naps 200 ms holding the setup marker (a window for a grandchild)
	#define PROC_POOL_TEST_BLIND_MARKER_m13	((ui4) 512) // test aid: setup marker without its process, no wipe after (grandchild case)
	void	PROC_pool_test_join_counts_m13(si8 *made, si8 *joined); // test aid: last pool stop's workers made & joined (equal = all joined)
	si4	PROC_pool_test_fork_mode_m13(void); // test aid: fork detection in force: 0 none, 1 wipe page (Linux), 2 stored pid
	ui8	PROC_pool_test_fork_state_m13(void); // test aid: identity page's state word, read raw
	void	*PROC_pool_test_at_shard_m13(si4 i); // test aid: allocation map shard i's mutex (pthread_mutex_t_m13; NULL: none)
	si4	PROC_pool_test_at_shard_of_m13(void *address); // test aid: allocation map shard of address (-1: no map)
	#define PROC_TEST_FAULT_ALLOC_m13		0	// test aid: allocation failure (E_ALLOC_m13 stored, as a real one)
	#define PROC_TEST_FAULT_WRITE_m13		1	// test aid: an FPS write - FPS_write_m13()
	#define PROC_TEST_FAULT_REALLOC_m13	2	// test aid: a reallocation - realloc_m13() (E_ALLOC_m13 stored, the block kept, as a real failure)
	#define PROC_TEST_FAULT_PIPE_m13		3	// test aid: system_pipe_m13()'s pipes (POSIX) - as pipe() out of descriptors: the file-redirection fallback
	#define PROC_TEST_FAULT_KINDS_m13		4
	void	PROC_test_fault_arm_m13(si4 kind, si8 nth, tern any_thread); // test aid: nth call fails once, this thread or any; nth 0 disarms
	si8	PROC_test_fault_left_m13(si4 kind); // test aid: the calls left before it fails (0: it fired, or none armed)
	tern	PROC_test_fault_m13(si4 kind); // test aid: the hooks' check - TRUE: this call fails
#endif
#define PROC_POOL_WORKER_NAME_m13		"PROC_worker" // every worker's OS name (11 characters: Linux keeps 15); its thread-list entry carries the job's name
#define PROC_POOL_FREE_m13			((si4) 0) // a worker slot: unused (or joined)
#define PROC_POOL_CREATING_m13			((si4) 1) // reserved under the pool mutex, its thread being created outside it
#define PROC_POOL_LIVE_m13			((si4) 2)
#define PROC_POOL_EXITED_m13			((si4) 3) // left its loop (stop): to be joined
#define PROC_POOL_DEAD_m13			((si4) 4) // ended inside a job (pthread_exit / exit_m13 under MATLAB): to be joined
#define PROC_POOL_GONE_m13			((si4) 5) // left an ABANDONED pool untouched when its job returned: to be joined
#define PROC_GLOBS_ORPHAN_ID_m13		((pid_t_m13) -1) // a pg a pooled job minted & left alive is re-keyed to this: no thread's id (0 is the empty-slot key)

#define THREAD_NAME_BYTES_m13		64


typedef ui8	pid_t_m13; // ui8, deviates from POSIX: macOS thread ids are 64-bit; process & thread ids

typedef void 	(*sig_handler_t_m13)(si4); // signal handler function pointer

#if defined MACOS_m13 || defined LINUX_m13
	#ifdef MACOS_m13
	typedef	struct {
		si4	cpu_array[64]; // selected cpu numbers (from zero); cast cpu_array to thread_policy_t
		ui4	cpu_count; // number of cpus in cpu_array; cast to mach_msg_type_number_t
	}				cpu_set_t_m13; // max 64 logical cores (in this implementation, no actual limit)
	#endif // MACOS_m13
	#ifdef LINUX_m13
	typedef	cpu_set_t		cpu_set_t_m13; // opaque type (unclear if there is a logical core count limit)
	#endif // LINUX_m13

// pthreads
	typedef	pthread_t		pthread_t_m13; // opaque type (appears to be large structure: 4-8 KB)
	typedef pthread_attr_t		pthread_attr_t_m13;
	typedef void *			pthread_rval_m13;
	typedef pthread_rval_m13 	(*pthread_fn_m13)(void *);
	typedef	pthread_mutex_t		pthread_mutex_t_m13;
	typedef	pthread_mutexattr_t	pthread_mutexattr_t_m13;
	#define PTHREAD_MUTEX_INITIALIZER_m13	PTHREAD_MUTEX_INITIALIZER  // static mutexes: macOS's initializer is not all-zero
	typedef	pthread_cond_t		pthread_cond_t_m13;  // always pthread_cond_init_m13(): a static init is on the wrong clock (Linux)

// semaphores: straight POSIX mirror (see SEMAPHORES note above sem_close_m13())
	#ifdef LINUX_m13
	typedef sem_t			sem_t_m13;
	#define SEM_FAILED_m13		SEM_FAILED
	#endif
	#ifdef MACOS_m13
	typedef struct {  // macOS's sem_t is unused: semaphores are sem_open() system objects
		sem_t	*sys;
	} sem_t_m13;
	#define SEM_FAILED_m13		((sem_t_m13 *) NULL)
	#endif
#endif // MACOS_m13 || LINUX_m13

#ifdef WINDOWS_m13
	typedef	ui8			cpu_set_t_m13; // max 64 logical cores (defined as DWORD_PTR in Windows, but not used as a pointer; used as ui8)

// pthreads
	typedef	HANDLE			pthread_t_m13; // == void * (opaque type)
	typedef void *			pthread_attr_t_m13;
	typedef ui4 			pthread_rval_m13;
	typedef pthread_rval_m13 	(*pthread_fn_m13)(void *);
	typedef	SRWLOCK			pthread_mutex_t_m13; // user-mode lock, no syscall on uncontended paths (a kernel Mutex object costs a syscall per op)
	#define PTHREAD_MUTEX_INITIALIZER_m13	SRWLOCK_INIT  // (== all-zero)
	typedef	CONDITION_VARIABLE	pthread_cond_t_m13;  // waits on the SRWLOCK that is the library's mutex (SleepConditionVariableSRW)
						// zero-initialized == SRWLOCK_INIT == valid unlocked lock (statically initialized & calloc'd mutexes work without init, as with PTHREAD_MUTEX_INITIALIZER)
						// not recursive (matches POSIX default mutexes); no abandoned-lock rescue (POSIX has none either); must be released by the acquiring thread
	typedef	SECURITY_ATTRIBUTES	pthread_mutexattr_t_m13; // accepted for interface parity; ignored (SRWLOCKs take no attributes)

// semaphores: straight POSIX mirror; the Win32 semaphore object
	typedef	HANDLE			sem_t_m13;
	#define SEM_FAILED_m13		((sem_t_m13 *) NULL)
#endif // WINDOWS_m13

// inverse semaphores (isems)

// function as semaphores that block when count > 0
// function interfaces resemble, but are not the same as sempahore function interfaces
// (implemented with mutex because atomic alone can't guarantee no change between accesses in isem functions)
// (implemented with atomic because mutex alone can't guarantee global value updated between thread accesses)
// blocked calls wait on the isem's condition, broadcast by every change that can release them (& warn each second)

// isems also have optional ownership
// if an isem is owned by another thread, accesses that would increase the count will block
// (or fail in try functions) until ownership is released or transferred to the calling thread

// example usage: flock reader count => write request blocks in isem until reader count == 0

// special OWNER VALUES for isem_init_m13()'s owner & isem_chown_m13()'s tid (values, not actions)
#define ISEM_SELF_m13		((pid_t_m13) 0xFFFFFFFFFFFFFFFF) // the calling thread
#define ISEM_NO_OWNER_m13	((pid_t_m13) 0) // unowned: releases ownership when passed to isem_chown_m13()
#define ISEM_NAME_BYTES_m13	30 // short ascii names (size chosen for alignment with subsequent two terns)
#define ISEM_WARN_USECS_m13	((si8) 1000000) // a blocked call warns after each second of waiting

typedef struct {
	_Atomic ui4		count;
	ui4			period; // longest wait of the try functions, in nanoseconds (max ~4.3 secs); 0: no wait
	_Atomic pid_t_m13	owner; // thread id of owning thread; zero indicates no ownership
	pthread_mutex_t_m13	mutex;
	pthread_cond_t_m13	cond; // broadcast on every change that can release a waiter
	si1 			name[ISEM_NAME_BYTES_m13];
	_Atomic tern		initialized;
	tern			free_on_destroy;
} isem_t_m13;

#define FS_CLASS_CACHE_ENTRIES_m13	((si4) 16)

typedef struct {
	ui4	device_id; // zero == EMPTY SLOT (a file with no st_dev / st_rdev cannot be keyed anyway)
	ui1	fs_class; // FILE_FS_*_m13
	si1	pad_bytes[3];
} FS_CLASS_ENTRY_m13;

typedef struct {
	isem_t_m13		isem; // readers inc/dec, writer owns & drains; NOT tables->mutex (init deadlock)
	FS_CLASS_ENTRY_m13	entries[FS_CLASS_CACHE_ENTRIES_m13];
	si4			n_entries; // == FS_CLASS_CACHE_ENTRIES_m13 means full: probe, do not cache
	si4			pad_bytes;
} FS_CLASS_CACHE_m13;

// Process Structures

typedef struct {
	const si1		*name; // typically the name of the job function (if heap allocated, caller responsible for freeing)
	pthread_fn_m13		function; // pointer to the function to be threaded [ prototype: pthread_rval_m13 function(void *) ]
	void			*function_arg; // pointer to data function() expects as input
	const si1		*affinity_str; // if not empty, a cpu set is created (written to cpu_set_p if non-NULL); not macOS
	cpu_set_t_m13		*cpu_set_p; // if not NULL & affinity_str is empty, it will be used (not used in MacOS)
	si4			priority; // if not set, system default priority will be used
	_Atomic ui4		status; // set by library from fn return (0 ok); job must NOT store a finish status
	_Atomic pid_t_m13	_id; // thread id [ set by PROC_job_init_m13() ]
	pid_t_m13		_pid; // parent thread id [ set by PROC_launch_job_m13() ]
	_Atomic ui8		_serial; // its thread-list entry [set by PROC_job_launch_m13()]; waits join through it
	void			*inherited_pg; // launcher's proc globs (fallback when an ancestor has exited); set by library
	ui4			thread_base_behavior; // behavior pushed as the new thread's BASE stack entry by PROC_job_init_m13().
				// set by the CALLER (see PROC_job_launch_m13()); 0 == unset: global default behavior
	tern			unthreaded; // TRUE_m13 to run in the CALLER's thread; anything else (including the calloc'd
				// UNKNOWN_m13) runs as a thread (negative sense: zero is the norm, as with skip)
				// NOT the tri-state "threaded" PARAMETER of PROC_jobs_distribute_m13() (the lever to disable threading)
	tern			detached; // if TRUE_m13, thread exits when finished, not joinable
	tern			skip; // if TRUE_m13, don't run this job (e.g. because data missing)
	tern			own_task; // TRUE_m13: thread is its own task; else it joins the launcher's task (norm)
				// declare it for a thread that outlives its launch work; PAR jobs always do
	ui8			task_id; // set by library at launch: the launcher's task, named until this thread leaves
	// scheduler: caller sets sched_class (0 == APP); distributor sets stamped, sched_level/nest, launch_usecs;
	// PROC_job_init_m13() fills stamps before the finish status; job fn may report work_units (0 == unknown)
	si8			launch_usecs; // the launch (monotonic), stamped by the distributor
	si8			wall_usecs; // launch to end (>= 1): time in the system - a thread's wait for its first run counts
	si8			run_usecs; // the thread's own span, start to end (>= 1): the stall check's denominator & the small-job gate
	si8			cpu_usecs; // the thread's own CPU time (0 == unknown: Windows)
	si8			rq_wait_usecs; // runnable-waiting-for-CPU time (-1: unknown, not Linux); includes nested jobs'
	si8			work_units;
	si4			sched_level; // the concurrency target in force when this job was launched (the probe's level id)
	si4			sched_outer; // launching distribution's actual concurrency (target, or job count if smaller)
	si4			sched_nest; // nesting + 1: a nested distribution's target is a share of the outer, no probe
	ui1			sched_class; // PROC_CLASS_*_m13
	ui1			core_class; // PROC_CORE_*_m13 (| PROC_CORE_REQUIRED_m13): the pool's worker set (0 == ANY)
				    // a pooled job runs on a reused thread: it must RETURN (not thread_return_m13());
				    // a changed thread mask, signal mask or QoS leaks to the next job
	void			*launcher_dist; // set at launch: pool record that launched this thread (its ancestry continues there)
	ui8			launcher_serial; // set at launch: launcher's thread-list SERIAL; new entry's parent is (_pid, this)
	tern			stamped;
	tern			sched_rq; // set at launch: job reads its run-queue wait (probe job, or nested under one)
	tern			distributed; // set by PROC_job_init_m13(): ran nested distributions; cpu_usecs include theirs
} PROC_JOB_m13;

// scheduler: a class's VERDICT, process memory (GLOBAL_MISC_m13.sched[])
typedef struct {
	_Atomic si4	owner; // a probing distribution holds it; concurrent distributions of the class run at c_run without measuring
	si4		n0; // the prior the verdict was formed under (a changed mask or quota => start over)
	si4		c_best; // the level the comparison chose (0 == none yet)
	_Atomic si4	c_run; // level to run at: c_best, or above it if the stall check found blocked threads
	si4		hold; // calls left before the next probe
	si4		hold_len; // the next hold: 1 after a move, doubling to PROC_SCHED_HOLD_MAX_m13 on each confirmation
	si4		n_calls, n_probes, n_moves, n_aborts;
	sf8		last_x_lo, last_x_hi, last_busy, last_cont; // the last probe's measurements (diagnostics: MED_SCHED_LOG)
	sf8		last_med_run; // median job run (us) at the last probe's small-job gate (cost of one job)
			     // the cache-hit time W_hit every pool estimate leans on, unmeasured until now (MED_SCHED_LOG "med_run")
} PROC_SCHED_m13;

// one distribution's scheduler state, on the distributor's stack
typedef struct {
	PROC_SCHED_m13	*s; // class's verdict (NULL == fixed concurrency / nested / class already probing)
	ui1		sched_class;
	tern		owner; // this call probes & may move the verdict
	tern		probing; // still measuring
	tern		polite;
	si4		phase; // phase: 0 low level's two waves + drain, 1 high level's, 2 decided (or aborted)
	si4		lo, hi, current; // the two levels compared & the one the class ran at (the comparison's "no move")
	si4		n0, cap, target, usable_logical, nest, total_jobs; // target 0 == draining: nothing is launched until the phase's jobs are in
	si4		n_warm; // warm-up launches (sched_level PROC_SCHED_WARM_LEVEL_m13): >= lo, <= 2 lo
	tern		warming, warm_capped, warm_aborted; // warm-up in progress; stopped at 2 lo (time cap); probe aborted in warm-up
	si8		t_warm0; // first warm-up launch
	si4		n_lo, n_hi, n_stamp; // launches at low & high level; stamped budget 2 x (lo + hi) + 2 lo
	si8		t_lo_start, t_hi_start, t_drain; // each phase's first launch; when the current drain began (0 == not draining)
	si8		rq_proc0, rq_proc1; // process run-queue wait at low phase's first launch & end (-1: unknown; macOS)
	tern		rq_charge; // a nested distribution inside a probe's job: its jobs read their run-queue wait, charged to that job
	sf8		*stats; // 3 x n_stamp sf8: the fold's scratch (spans, busies, conts)
	si8		t_begin;
} PROC_SCHED_RUN_m13;

// THE WORKER POOL - globals_m13->pool
typedef struct {	// WHO may run a distribution: what a FRESH job thread of the submitter would run at today
	si4		prio;		// Linux: NICE (tier's, clamped to host grant); macOS & Windows: the tier
	si4		policy;		// Linux: submitter's policy; macOS & Windows 0 (default QoS)
	ui1		core;		// PROC_CORE_ANY / _PERFORMANCE / _EFFICIENCY_m13 (the REQUIRED bit is the record's)
	cpu_set_t_m13	mask;		// Linux & Windows: submitter's mask narrowed to core class's CPUs; 0 on macOS
	cpu_set_t_m13	base_mask;	// mask before narrowing: a soft-class record is shared only within it
	si4		rt_prio;	// Linux: the submitter's sched_priority (SCHED_FIFO / SCHED_RR; 0 otherwise); else 0
	ui1		from_idle;	// Linux: for a SCHED_IDLE submitter; workers switch to SCHED_OTHER at the tier
} PROC_POOL_KEY_m13;

typedef struct {	// ONE worker thread
	pthread_t_m13			thread;		// the join handle, kept by its creator (never the thread list's duplicate)
	pid_t_m13			tid;		// published by the worker: its list entry, the error handover
	pid_t_m13			creator;	// thread that made it: its list entry's PARENT for life, never rewritten
	si4				state;		// PROC_POOL_* state (pool mutex); a slot is reused only after its thread is joined
	struct PROC_POOL_SET_m13	*set;		// the key it was made under: it never changes tier, policy, mask or class
	struct PROC_POOL_m13		*pool;		// its pool (on the heap: an abandoned worker's pool outlives the globals)
	ui8				creator_serial;	// its creator's thread-list serial: its entry's parent is (creator, this)
	_Atomic si4			in_fn;		// 1 while inside a job's function - the stop waits for a worker OUT of one, lets go of one IN one
	tern				entry_listed;	// its list entry exists (a job's thread_return_m13() removes it: listed again at the next job)
	void				*entry_dist;	// what its entry's FACTS say now: the record whose job it runs (NULL between records) ...
	void				*entry_pg;	// ... that job's inherited pg ...
	si1				entry_name[THREAD_NAME_BYTES_m13];	// ... & the job's name (the OS name stays PROC_POOL_WORKER_NAME_m13)
} PROC_POOL_WORKER_m13;

typedef struct PROC_POOL_SET_m13 {	// the workers of ONE key
	PROC_POOL_KEY_m13	key;
	tern			in_use;
	pthread_cond_t_m13	cond;		// its parked workers wait here (untimed: zero CPU)
	si4			capacity;	// worker slots: PROC_POOL_CAPACITY_PER_CPU_m13 x the key's usable logical CPUs
	si4			n_workers;	// CREATING + LIVE (+ reserved, not yet slotted)
	si4			creating;	// reserved, not yet counted out by creator: a withdraw & the stop wait for 0
	si4			n_parked;	// in pthread_cond_wait_m13(&cond)
	si4			n_promised;	// parked & already signalled, not yet awake: two submits never count one idle worker twice
	si4			demand;		// the sum of its live records' want: the set grows toward min(capacity, demand)
	PROC_POOL_WORKER_m13	*workers;	// capacity slots, calloc'd at the set's first use
} PROC_POOL_SET_m13;

typedef struct PROC_DIST_m13 {	// one pooled distribute call; calloc'd by submitter, freed by its last party
	struct PROC_POOL_m13	*pool;
	PROC_JOB_m13		*jobs;		// the caller's array: [jobs, jobs + n_jobs) is the waiter's key
	si4			n_jobs, total;	// the array's length; its non-skipped jobs (jp's count)
	PROC_JOB_m13		**jp;		// the non-skipped jobs in order (allocated with the record)
	PROC_POOL_SET_m13	*set;		// the workers that run it
	// its ANCESTRY: captured at submit, never changed
	pid_t_m13		submitter;	// every job's _pid & the error isem's handover target
	ui8			task_id;	// submitter's task, pinned once for the record (released at completion)
	struct PROC_DIST_m13	*parent;	// submitter's own record if it is a pool worker (NULL: not); a party held
	ui8			submitter_serial;	// the submitter's thread-list serial (0: unlisted) - its tid alone may name another thread later
	ui8			serial;		// this record's creation serial (the thread list's counter)
	ui8			pool_id;	// the pool instance it belongs to - a record of another instance is ignored by PROC_pool_leave_m13()
	tern			task_held;	// the record's task pin not yet released
	void			*inherited_pg;	// resolved ONCE in the submitter's context (the launcher did it per launch)
	tern			sentinel;	// the scheduler decided: PROC_sched_end_m13() at completion
	tern			soft;		// class preferred, not required: an idle other-class same-tier worker may claim
	PROC_SCHED_RUN_m13	run;		// the call's scheduler state, by value: read-only after submit (no probe in step 2)
	si4			limit;		// the claim limit: the call's concurrency
	_Atomic si4		next;		// the cursor into jp (load-tested before the fetch_add: never runs away on an exhausted record)
	si1			pad_next[60];	// (each counter on its own cache line where malloc's alignment allows: the claimers hammer them)
	_Atomic si4		running;	// slots held: jobs in flight <= running <= limit at every job start
	si1			pad_running[60];
	_Atomic si4		done;		// jobs whose thread has finished the leave: done == total is the record's completion
	si1			pad_done[60];
	si4			want;		// its share of the set's demand (the limit; one less when a worker submits it - its own slot helps)
	si4			parties;	// submitter + completion + each waiter + each child record & list entry naming it
	tern			complete;
	pthread_cond_t_m13	done_cond;	// waiters sleep here until complete
	struct PROC_DIST_m13	*next_rec;	// the registry (pool->recs: tail-linked, the workers' scan is FIFO)
} PROC_DIST_m13;

typedef struct {	// one step of a thread-ancestry walk (PROC_thread_ancestry_*_m13())
	pid_t_m13		_id;		// this step's thread
	void			*dist;		// PROC_DIST_m13 *: pool record whose job ran here; NULL: ordinary thread
	void			*pg;		// pg this step inherited (NULL: none); validated against the live pg list
	tern			own_pg;		// TRUE_m13: a pg keyed to _id is this step's; FALSE: worker moved on
	si4			depth;		// 0 at the first step
	ui8			serial;		// list-entry serial this step's thread must carry (0: unknown)
	ui8			child_serial;	// the serial of the step this one was reached from (unknown serial: the entry must be OLDER than it)
	si1			name[THREAD_NAME_BYTES_m13];	// the thread's name at this step ("" when unlisted; a worker since moved on: PROC_POOL_WORKER_NAME_m13)
	void			*entry;		// (internal: THREAD_ENTRY_m13 *) its list entry (NULL: unlisted) - valid only until the walk ends
	void			*list;		// (internal: THREAD_LIST_m13 *) the list whose lock the walk holds (NULL: none held)
} PROC_ANCESTRY_m13;

typedef struct {	// one job a worker runs INLINE as a helper (its thread-local help stack - the exit handler counts them)
	PROC_DIST_m13		*d;
	PROC_JOB_m13		*job;
} PROC_POOL_HELP_m13;

typedef struct PROC_POOL_m13 {	// calloc'd at init (NULL: no memory, launch loop); freed by PROC_pool_stop_m13()
	ui8			id;		// this pool INSTANCE (renewed by a fork reset): stamped in its records
	pthread_mutex_t_m13	mutex;		// THE pool lock: sets, workers, parking, the registry, every record's lifetime
	pthread_cond_t_m13	alive_cond;	// worker left, went LIVE, or create resolved: stop & withdraw wait here
	PROC_POOL_SET_m13	sets[PROC_POOL_MAX_SETS_m13];
	PROC_DIST_m13		*recs, *recs_tail;	// the registry of live records
	_Atomic si4		n_recs;		// a lock-free hint: 0 => PROC_jobs_wait_m13() goes straight to the status poll
	si4			n_alive;	// worker threads created & not yet out of their loop
	tern			made;		// mutex & alive_cond initialized
	tern			off;		// MED_POOL_OFF at init (tests may set it): every distribution takes the launch loop
	_Atomic tern		stop;		// (atomic: the carry & the claim read it without the mutex)
	_Atomic si4		idle_exit_failed;	// a worker could not leave SCHED_IDLE: idle submitters' keys stay idle from then
	_Atomic tern		abandoned;	// teardown let busy workers go: they leave without the library; never freed
	_Atomic si4		said_create_failed;	// (concurrent submits fail at once)
	si4			test_capacity;	// test aid: a set-capacity override (0 in every product)
	_Atomic ui4		test_flags;	// PROC_POOL_TEST_*_m13 (0 in products; atomic: a test sets, workers read)
	// counters - the tests' & the step timing's (atomic adds; the library never reads them)
	_Atomic si8		n_records;	// records made
	_Atomic si8		n_helped;	// jobs run inline by their submitting worker
	_Atomic si8		n_registered;	// records PROC_jobs_wait_m13() registered on
	_Atomic si8		n_made, n_joined;	// worker threads made & joined (equal: every worker joined)
	_Atomic si8		t_enter, t_fn, t_leave, t_exit, t_count, n_timed;	// PROC_POOL_TEST_TIMING_m13: ns per step of a pooled job, summed (n_timed jobs)
} PROC_POOL_m13;

// Prototypes
// Note: medlib versions of standard pthread functions are prototyped with other standard function versions
tern			PROC_adjust_open_file_limit_m13(si4 new_limit, tern verbose_flag);
si4			PROC_ceiling_priority_m13(si4 priority);  // tier under the rc "Priority Ceiling"; raw values pass; only ever lowers
tern			PROC_change_affinity_m13(pthread_t_m13 *thread_p, pthread_attr_t_m13 *attributes, cpu_set_t_m13 *cpu_set_p);
sf8			PROC_cpu_time_m13(void); // process cpu time (user + system, all threads), in seconds
tern			PROC_default_threading_m13(void *lh); // lh is an LH_m13 *
#define PROC_ENCODE_SET_BYTES_m13	((si4) 4096) // worst-case encode-set string (alternating singles on very-many-core parts)
tern			PROC_encode_cpu_set_m13(const si1 *reserved_str, si1 *encode_str, si4 *n_workers);  // encode set = logicals whose PHYSICAL core hosts no reserved logical (topology-derived; hybrid-safe)
cpu_set_t_m13		*PROC_generate_cpu_set_m13(const si1 *affinity_str, cpu_set_t_m13 *cpu_set_p);  // "2-3" logical; "p1"/"p0-3" PHYSICAL cores; "p1.0" ONE sibling
tern			PROC_expand_cpu_spec_m13(const si1 *spec, si1 *logical_list, si4 list_bytes);  // any spec -> "2,3": for /proc/irq & log lines
si4			PROC_rank_physical_cores_m13(si4 *ranked, si4 max_cores);  // physical cores, P class before E, for role placement
si4			PROC_highest_available_priority_m13(void);  // highest tier this host allows (Linux: CAP_SYS_NICE / RLIMIT_NICE); not the rc ceiling
pid_t_m13		PROC_id_for_thread_m13(pthread_t_m13 *thread_p);
extern thread_local_m13 si4	PROC_sched_nest_m13, PROC_sched_outer_m13; // (internal) this thread's nesting & enclosing target; set by PROC_job_init_m13()
extern thread_local_m13 si8	PROC_sched_child_cpu_m13; // (internal) CPU of nested jobs, summed by the waits, charged to the job's stamp
extern thread_local_m13 si4	PROC_sched_child_calls_m13; // (internal) nested distributions this job made (-> PROC_JOB_m13 distributed)
extern thread_local_m13 si8	PROC_sched_child_rq_m13; // (internal) run-queue wait of nested jobs, summed by waits, charged to the stamp
extern thread_local_m13 tern	PROC_sched_rq_m13; // (internal) this job reads its run-queue wait (a probe's job); so do nested ones
tern			PROC_jobs_distribute_m13(PROC_JOB_m13 *jobs, si4 n_jobs, si4 reserved_cores, si4 jobs_per_core, tern thread_jobs, tern wait_jobs);
pthread_rval_m13	PROC_job_init_m13(void *arg);
tern			PROC_job_launch_m13(PROC_JOB_m13 *job);
tern			PROC_jobs_launch_loop_m13(PROC_JOB_m13 *jobs, si4 n_jobs, PROC_SCHED_RUN_m13 *run, PROC_JOB_m13 **jp, si4 n_jp, si4 concurrent_jobs, si4 total_jobs); // (internal) launch loop: TRUE all done, FALSE a job failed, UNKNOWN some run
tern			PROC_jobs_wait_m13(PROC_JOB_m13 *jobs, si4 n_jobs);
#ifdef LINUX_m13
si4			PROC_nice_floor_m13(si4 current_nice);  // lowest nice settable from current_nice (-20 w/ CAP_SYS_NICE; 20 - RLIMIT_NICE)
#endif
tern			PROC_idle_class_m13(void);  // TRUE_m13 once a caller ran IDLE class without the grant to leave it
void			PROC_pool_stop_m13(void);  // stop & JOIN pool threads; a worker busy after 5 s: pool abandoned & said
tern			PROC_priority_clamped_m13(void);  // TRUE_m13 once a requested raise was clamped to what the host can deliver
si8			PROC_process_rq_wait_usecs_m13(void); // process cumulative run-queue wait (macOS; -1 elsewhere); no function-stack push
si4			PROC_role_priority_m13(si4 role);  // tier for this PROC_ROLE_*_m13's jobs: the policy's, under the rc ceiling
void			PROC_sched_abort_m13(PROC_SCHED_RUN_m13 *run, si4 *target); // (internal) ends a probe without a verdict; call continues at the held verdict
si4			PROC_sched_begin_m13(PROC_SCHED_RUN_m13 *run, ui1 sched_class, si4 usable_logical, si4 usable_physical, si4 total_jobs); // initial concurrency target (prior / held verdict) & whether it probes
void			PROC_sched_end_m13(PROC_SCHED_RUN_m13 *run); // releases class verdict & probe scratch (logs under MED_SCHED_LOG)
void			PROC_sched_fold_m13(PROC_SCHED_RUN_m13 *run, PROC_JOB_m13 **jobs, si4 n_jobs, si4 *target); // each probe poll: stamped jobs so far -> phases -> decision -> *target
void			PROC_sched_launch_failed_m13(PROC_SCHED_RUN_m13 *run, PROC_JOB_m13 *job, si4 *target); // a launch failed: job unstamped, an active probe aborted
void			PROC_sched_launching_m13(PROC_SCHED_RUN_m13 *run, PROC_JOB_m13 *job); // before a launch: job's level, nesting, stamp flag; last launch starts drain
sf8			PROC_sched_median_m13(sf8 *v, si4 n); // (internal) median of a few values (sorts them)
si4			PROC_sched_prior_m13(ui1 sched_class, si4 usable_logical, si4 usable_physical, si4 *cap); // a class's prior concurrency on these cores (& its cap)
si4			PROC_sched_share_m13(ui1 sched_class); // nested distribution's share of the machine (1 == run inline)
tern			PROC_set_priority_policy_m13(si4 policy);  // PROC_POLICY_*_m13 preset, at startup; FALSE_m13: unknown preset
tern			PROC_set_process_priority_m13(si4 priority);  // tier for the process, under rc ceiling; TRUE as asked, UNKNOWN_m13 lowered, FALSE_m13 error
tern			PROC_set_role_priority_m13(si4 role, si4 priority);  // one role's tier; FALSE_m13 (error set): unknown role, or not a tier
tern			PROC_show_thread_affinity_m13(pthread_t_m13 *thread_p);
void			PROC_show_thread_list_m13(void);
tern			PROC_thread_ancestry_first_m13(PROC_ANCESTRY_m13 *a, pid_t_m13 _id); // start a thread-ancestry walk (_id 0: caller); thread list lock held until _end
tern			PROC_thread_ancestry_next_m13(PROC_ANCESTRY_m13 *a); // next step: FALSE_m13 when ended (always ends: acyclic)
void			PROC_thread_ancestry_end_m13(PROC_ANCESTRY_m13 *a); // releases the walk's lock (call on every path)
si8			PROC_thread_cpu_usecs_m13(void); // calling thread's CPU time (0 == unknown on Windows); no function-stack push
si8			PROC_thread_rq_wait_usecs_m13(void); // calling thread's cumulative run-queue wait (Linux; -1 elsewhere)
pthread_t_m13		*PROC_thread_for_id_m13(pid_t_m13 _id);
pthread_t_m13		*PROC_thread_for_serial_m13(ui8 serial);  // a launched job's thread handle (PROC_JOB_m13._serial), from its launch until it is joined; NULL: none
void			PROC_thread_list_add_m13(pid_t_m13 _id, pid_t_m13 _pid, pthread_t_m13 *thread_p, const si1 *name);
void			PROC_thread_list_remove_m13(pid_t_m13 _id);
pid_t_m13		PROC_thread_id_for_name_m13(const si1 *name);  // FIRST live thread registered under this name (0 == none)
const si1		*PROC_thread_name_m13(pid_t_m13 _id);
pid_t_m13		PROC_thread_parent_id_m13(pid_t_m13 _id);
void		*PROC_thread_inherited_pg_m13(pid_t_m13 _id);  // pg recorded on the thread's entry at launch (NULL == none)
void		PROC_thread_list_set_pg_m13(pid_t_m13 _id, void *pg);  // record it (launch trampoline; apps registering GTK/pthread threads by hand)
tern		PROC_thread_list_update_m13(pid_t_m13 _id, void *pg, const si1 *name, void *cur_dist);  // rewrite a listed thread's pg, name, pool record; FALSE_m13: not listed
void			PROC_usable_cores_m13(si4 *logical, si4 *physical); // usable cores now: Linux re-reads the mask per call; others use init values

// Prototypes (library internal)
void PROC_fork_reset_m13(void);
void PROC_fork_thread_m13(void);
void		PROC_job_reap_m13(PROC_JOB_m13 *job);
si4		PROC_join_thread_m13(pthread_t_m13 thread, void **value_ptr);
PROC_DIST_m13	*PROC_pool_current_m13(void);  // G_thread_job_exit_m13() hands the error isem through it
void PROC_raise_open_file_limit_m13(void);
tern		PROC_thread_join_begin_m13(ui8 *serial, pthread_t_m13 *thread_p);
void		PROC_thread_join_end_m13(ui8 serial);

typedef struct { // multiple thread access
	_Atomic pid_t_m13	_id; // thread id (0: not running)
	_Atomic pid_t_m13	_pid; // parent thread id
	pthread_t_m13 		thread; // pthread_t_m13
	si1			name[THREAD_NAME_BYTES_m13];
	void			*inherited_pg; // proc globs inherited at launch (PROC_JOB_m13.inherited_pg); NULL == none
	// worker pool fields: IDENTITY fields set once, FACT fields change per job
	void			*dist; // IDENTITY: pool record whose job LAUNCHED this thread; the ancestry walk's link past a reused worker
	void			*pool_set; // IDENTITY: a pool worker's set (tier, policy, mask / QoS, core class); NULL for other threads
	void			*cur_dist; // FACT: pool record whose job a worker runs now (NULL between); compared by the ancestry walk, never followed
	ui8			serial; // IDENTITY: creation serial, strictly increasing over the process (shared with pool records)
	ui8			pserial; // IDENTITY: parent's serial at creation; 0 == unknown (parent then must be older)
	ui1			state; // PROC_ENTRY_*_m13
	tern			joinable; // launched joinable (PROC_job_launch_m13()): ENDED from its exit until it is joined
} THREAD_ENTRY_m13;

typedef struct { // multiple thread access
	pthread_mutex_t_m13		mutex;
	_Atomic(THREAD_ENTRY_m13 *)	entries; // no secondary indirection
	_Atomic si8			size; // total allocated entries
	_Atomic si4			top_idx; // last non-empty entry in list
} THREAD_LIST_m13;


// Prototypes (library internal)
#if defined(LINUX_m13)
si4	PROC_nice_clamp_m13(si4 nice_val, si4 cur_nice, const si1 *name);
si4	PROC_nice_for_tier_m13(si4 priority, tern *idle_class);
#endif
si4	PROC_pool_carry_m13(PROC_DIST_m13 *d);
si4	PROC_pool_claim_m13(PROC_DIST_m13 *d);
void	PROC_pool_complete_m13(PROC_DIST_m13 *d);
void	PROC_pool_done_m13(PROC_DIST_m13 *d);
#if (!defined WINDOWS_m13)
void	PROC_pool_exit_cleanup_m13(void *arg);
#endif
si4	PROC_pool_find_m13(PROC_POOL_m13 *pool, PROC_JOB_m13 *jobs, si4 n_jobs, PROC_DIST_m13 **regs, si4 max_regs);
void	PROC_pool_fork_reset_m13(PROC_POOL_m13 *pool);
void	PROC_pool_gone_m13(PROC_POOL_WORKER_m13 *w);
void	PROC_pool_grow_m13(PROC_POOL_m13 *pool, PROC_POOL_SET_m13 *set, si4 k);
void	PROC_pool_help_m13(PROC_DIST_m13 *d);
PROC_DIST_m13	*PROC_pool_hold_m13(void);
tern	PROC_pool_key_m13(PROC_POOL_m13 *pool, si4 priority, ui1 core_class, PROC_POOL_KEY_m13 *key);
void	PROC_pool_leave_m13(PROC_DIST_m13 *d);
void	PROC_pool_lock_m13(PROC_POOL_m13 *pool);
si8	PROC_pool_ns_m13(void);
void	PROC_pool_offer_m13(PROC_DIST_m13 *d);
PROC_DIST_m13	*PROC_pool_record_m13(PROC_JOB_m13 *jobs, si4 n_jobs, si4 total_jobs, si4 priority, ui1 core_class);
#if defined(PROC_POOL_TEST_HOOKS_m13)
void	PROC_pool_relink_m13(pid_t_m13 _id, pid_t_m13 _pid);
#endif
tern	PROC_pool_run_m13(PROC_POOL_WORKER_m13 *w, PROC_DIST_m13 *d, PROC_JOB_m13 *job);
PROC_DIST_m13	*PROC_pool_scan_m13(PROC_POOL_m13 *pool, PROC_POOL_SET_m13 *set, si4 *i);
PROC_POOL_SET_m13	*PROC_pool_set_m13(PROC_POOL_m13 *pool, PROC_POOL_KEY_m13 *key);
tern	PROC_pool_spawn_m13(PROC_POOL_m13 *pool, PROC_POOL_SET_m13 *set, PROC_POOL_WORKER_m13 *w);
tern	PROC_pool_submit_m13(PROC_DIST_m13 *d);
pthread_rval_m13	PROC_pool_worker_m13(void *arg);
void	PROC_sched_fork_thread_m13(void);
void	PROC_thread_ancestry_fill_m13(PROC_ANCESTRY_m13 *a);
#if defined(MACOS_m13)
void	PROC_thread_attr_tier_m13(pthread_attr_t_m13 *attributes, si4 priority);
#endif
THREAD_ENTRY_m13	*PROC_thread_entry_for_serial_m13(THREAD_LIST_m13 *list, ui8 serial);
void	PROC_thread_entry_free_m13(THREAD_LIST_m13 *list, THREAD_ENTRY_m13 *entry, tern close_handle);
tern	PROC_thread_list_claim_m13(ui8 serial);
void	PROC_thread_list_launched_m13(ui8 serial, pthread_t_m13 *thread_p);
tern	PROC_thread_list_reserve_m13(PROC_JOB_m13 *job);
tern	PROC_thread_list_set_identity_m13(pid_t_m13 _id, void *dist, void *pool_set, ui8 pserial);
tern	PROC_thread_listed_m13(ui8 serial);
void	PROC_thread_set_os_name_m13(const si1 *name);
#if defined(WINDOWS_m13)
si4	PROC_win_thread_level_m13(si4 priority);
#endif


//**********************************************************************************//
//***************************  Parallel (PAR) Functions  ***************************//
//**********************************************************************************//

// PAR: run library functions in threads; PAR_INFO_m13 is the handle (launch, poll/wait, collect result)
// target returns a pointer (NULL = failure); signature: p ptr, i int (cast si8), d sf8, | variadic
// sf8 args only in the shapes of PAR_call_m13(); job errors land in the handle, not G_error_code_m13()

// Constants
#define PAR_MAX_ARGS_m13		16 // maximum total arguments
#define PAR_MAX_FIXED_ARGS_m13		8 // maximum fixed arguments of a variadic target
#define PAR_MAX_TAIL_ARGS_m13		8 // maximum variadic (post '|') arguments
#define PAR_SIG_BYTES_m13		( PAR_MAX_ARGS_m13 + 2 ) // signature characters, '|', terminal zero
#define PAR_AFFINITY_BYTES_m13		16
#define PAR_MSG_BYTES_m13		( (PATH_BYTES_m13 << 1) + 128 ) // == E_MAX_MSG_LEN_m13 (defined below)
#define PAR_DEFAULTS_m13		"defaults"

// Status Macros (status values defined with PROC constants)
#define PAR_RUNNING_m13(par_info)	( ((par_info)->job.status & (PROC_THREAD_RUNNING_m13 | PROC_THREAD_LAUNCHED_m13)) ? TRUE_m13 : FALSE_m13 )  // LAUNCHED: created, not yet RUNNING
#define PAR_FINISHED_m13(par_info)	( ((par_info)->job.status & PROC_THREAD_FINISHED_m13) ? TRUE_m13 : FALSE_m13 )
#define PAR_SUCCEEDED_m13(par_info)	( ((par_info)->job.status == PROC_THREAD_SUCCEEDED_m13) ? TRUE_m13 : FALSE_m13 )
#define PAR_FAILED_m13(par_info)	( ((par_info)->job.status == PROC_THREAD_FAILED_m13) ? TRUE_m13 : FALSE_m13 )

// Structures
typedef union {
	void	*p; // pointer arguments ('p')
	si8	i; // integer arguments ('i')
	sf8	d; // sf8 arguments ('d')
} PAR_ARG_m13;

typedef struct {
	PROC_JOB_m13	job; // thread control (function, priority, affinity, threading, status)
	void		*fn; // target function [ must return a pointer; NULL return interpreted as failure ]
	void		*r_val; // target function return value [ valid when PAR_SUCCEEDED_m13() ]
	const si1	*error_function; // function that set error (static string; error info captured at job finish)
	PAR_ARG_m13	args[PAR_MAX_ARGS_m13]; // captured target function arguments (unused cells zero)
	si4		n_args; // total captured arguments
	si4		n_fixed; // arguments before '|' (== n_args if target not variadic)
	si4		error_code; // E_MED_CODES_m13 value at job finish (E_NONE_m13 if no error)
	si4		error_line; // line that set error
	si1		error_message[PAR_MSG_BYTES_m13]; // may originate in a descendant thread (causal error)
	si1		label[THREAD_NAME_BYTES_m13]; // thread name & job description
	si1		affinity[PAR_AFFINITY_BYTES_m13]; // cpu affinity string (empty => any cpu)
	si1		sig[PAR_SIG_BYTES_m13]; // argument signature string
	tern		variadic; // sig contains '|'
	tern		freeable; // TRUE => structure is the library's to free (allocated by PAR code) => PAR_free_m13() frees it
	ui8		owner; // launching process: another process cannot wait for it (G_foreign_m13())
} PAR_INFO_m13;

// Prototypes
void			*PAR_call_m13(PAR_INFO_m13 *par_info); // executes captured call in calling thread
tern			PAR_distribute_m13(PAR_INFO_m13 **par_infos, si4 n_infos, si4 reserved_cores, si4 jobs_per_core, tern thread_jobs, tern wait_jobs); // launch prepped handles throttled to cores (args as in PROC_jobs_distribute_m13())
tern			PAR_free_m13(PAR_INFO_m13 **par_info_ptr);
PAR_INFO_m13		*PAR_init_m13(PAR_INFO_m13 *par_info, const si1 *label, ...); // varargs(label != PAR_DEFAULTS_m13 or NULL): si4 priority, const si1 *affinity, si4 threaded
PAR_INFO_m13		*PAR_launch_m13(PAR_INFO_m13 *par_info, void *fn, const si1 *sig, ...); // varargs: target function arguments, per sig
PAR_INFO_m13		*PAR_prep_m13(PAR_INFO_m13 *par_info, void *fn, const si1 *sig, ...); // varargs: target function arguments, per sig (capture without launching)
PAR_INFO_m13		*PAR_prep_exec_m13(PAR_INFO_m13 *par_info, void *fn, const si1 *sig, va_list v_args);
tern			PAR_show_info_m13(PAR_INFO_m13 *par_info);
tern			PAR_start_m13(PAR_INFO_m13 *par_info); // launch a prepped handle
pthread_rval_m13	PAR_thread_m13(void *arg);
tern			PAR_wait_m13(PAR_INFO_m13 *par_info, const si1 *interval);
tern			PAR_wait_all_m13(PAR_INFO_m13 **par_infos, si4 n_infos, const si1 *interval);



//**********************************************************************************//
//***************************  Parity (PRTY) Functions  ****************************//
//**********************************************************************************//

// NOTE: names beginning with "parity" are RESERVED - they identify parity files & directories (PRTY_is_parity_m13())
// writers should reject them for sessions, channels, & segments at name creation time (G_valid_name_m13())

// Flags
#define PRTY_GLB_SESS_REC_DATA_m13	((ui4) 1 << 0)
#define PRTY_GLB_SESS_REC_IDX_m13	((ui4) 1 << 1)
#define PRTY_SEG_SESS_REC_DATA_m13	((ui4) 1 << 2)
#define PRTY_SEG_SESS_REC_IDX_m13	((ui4) 1 << 3)
#define PRTY_TS_CHAN_REC_DATA_m13	((ui4) 1 << 4)
#define PRTY_TS_CHAN_REC_IDX_m13	((ui4) 1 << 5)
#define PRTY_TS_SEG_REC_DATA_m13	((ui4) 1 << 6)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_TS_SEG_REC_IDX_m13		((ui4) 1 << 7)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_TS_SEG_DAT_DATA_m13	((ui4) 1 << 8)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_TS_SEG_DAT_IDX_m13		((ui4) 1 << 9)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_TS_SEG_META_m13		((ui4) 1 << 10)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_VID_CHAN_REC_DATA_m13	((ui4) 1 << 11)
#define PRTY_VID_CHAN_REC_IDX_m13	((ui4) 1 << 12)
#define PRTY_VID_SEG_REC_DATA_m13	((ui4) 1 << 13)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_VID_SEG_REC_IDX_m13	((ui4) 1 << 14)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_VID_SEG_DAT_DATA_m13	((ui4) 1 << 15)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_VID_SEG_DAT_IDX_m13	((ui4) 1 << 16)  // requires segment number (or PRTY_ALL_SEGS_m13)
#define PRTY_VID_SEG_META_m13		((ui4) 1 << 17)  // requires segment number (or PRTY_ALL_SEGS_m13)

#define PRTY_GLB_SESS_RECS_m13		( PRTY_GLB_SESS_REC_DATA_m13 | PRTY_GLB_SESS_REC_IDX_m13 )
#define PRTY_SSR_m13			( PRTY_SEG_SESS_REC_DATA_m13 | PRTY_SEG_SESS_REC_IDX_m13 )
#define PRTY_TS_CHAN_RECS_m13		( PRTY_TS_CHAN_REC_DATA_m13 | PRTY_TS_CHAN_REC_IDX_m13 )
#define PRTY_VID_CHAN_RECS_m13		( PRTY_VID_CHAN_REC_DATA_m13 | PRTY_VID_CHAN_REC_IDX_m13 )
#define PRTY_TS_SEG_RECS_m13		( PRTY_TS_SEG_REC_DATA_m13 | PRTY_TS_SEG_REC_IDX_m13 )
#define PRTY_VID_SEG_RECS_m13		( PRTY_VID_SEG_REC_DATA_m13 | PRTY_VID_SEG_REC_IDX_m13 )
#define PRTY_TS_SEG_DATA_m13		( PRTY_TS_SEG_DAT_DATA_m13 | PRTY_TS_SEG_DAT_IDX_m13 )
#define PRTY_VID_SEG_DATA_m13		( PRTY_VID_SEG_DAT_DATA_m13 | PRTY_VID_SEG_DAT_IDX_m13 )

#define PRTY_SESS_RECS_m13		( PRTY_GLB_SESS_RECS_m13 | PRTY_SSR_m13 )
#define PRTY_CHAN_RECS_m13		( PRTY_TS_CHAN_RECS_m13 | PRTY_VID_CHAN_RECS_m13 )
#define PRTY_SEG_RECS_m13		( PRTY_TS_SEG_RECS_m13 | PRTY_VID_SEG_RECS_m13 )
#define PRTY_SEG_DATA_m13		( PRTY_TS_SEG_DATA_m13 | PRTY_VID_SEG_DATA_m13 )

#define PRTY_TS_CHAN_m13		PRTY_TS_CHAN_RECS_m13
#define PRTY_TS_SEG_m13			( PRTY_TS_SEG_RECS_m13 | PRTY_TS_SEG_DATA_m13 | PRTY_TS_SEG_META_m13 )
#define PRTY_VID_CHAN_m13		PRTY_VID_CHAN_RECS_m13
#define PRTY_VID_SEG_m13		( PRTY_VID_SEG_RECS_m13 | PRTY_VID_SEG_DATA_m13 | PRTY_VID_SEG_META_m13 )

#define PRTY_SESS_m13			( PRTY_SESS_RECS_m13 | PRTY_SSR_m13 )
#define PRTY_CHAN_m13			( PRTY_TS_CHAN_m13 | PRTY_VID_CHAN_m13 )
#define PRTY_SEG_m13			( PRTY_TS_SEG_m13 | PRTY_VID_SEG_m13 )

#define PRTY_ALL_TS_m13			( PRTY_SESS_m13 | PRTY_TS_CHAN_m13 | PRTY_TS_SEG_m13 )
#define PRTY_ALL_VID_m13		( PRTY_SESS_m13 | PRTY_VID_CHAN_m13 | PRTY_VID_SEG_m13 )
#define PRTY_ALL_FILES_m13		( PRTY_ALL_TS_m13 | PRTY_ALL_VID_m13 )
#define PRTY_ALL_SEGS_m13		((si4) -1) // pass as "segment_number" argument to PRTY_write_m13()

// Masks
#define PRTY_TS_MASK_m13		( PRTY_TS_CHAN_m13 | PRTY_TS_SEG_m13 )
#define PRTY_VID_MASK_m13		( PRTY_VID_CHAN_m13 | PRTY_VID_SEG_m13 )

// Parity file array fixed positions
#define PRTY_FILE_CHECK_IDX_m13		0 		  // file to check in first slot
#define PRTY_FILE_DAMAGED_IDX_m13	PRTY_FILE_CHECK_IDX_m13  // damaged file in first slot

// Miscellaneous
#define PCRC_BLOCK_BYTES_DEFAULT_m13	4096 // used in PCRC_DATA_m13 (must be multiple of 4)
#define PCRC_TAG_m13		((ui8) 0x0123456789ABCDEF) // used in PCRC_DATA_m13 (note this is same as CMP_BLOCK_START_UID_m13 - mistake but benign in practice)
// manifest tag: high 56 bits identify the structure, low 8 its GENERATION (checked before trusting any field)
// unknown generation => FAIL CLOSED; bump generation on layout change, version_major on meaning change
#define PRTY_MANIFEST_TAG_BASE_m13	((ui8) 0xFEDCBA9876543200) // high 56 bits (distinct from PCRC_TAG_m13)
#define PRTY_MANIFEST_TAG_GEN_MASK_m13	((ui8) 0xFF)
#define PRTY_MANIFEST_TAG_GEN_m13	((ui8) 1) // current structure generation: PRTY_MEMBER_m13 records
#define PRTY_MANIFEST_TAG_m13		(PRTY_MANIFEST_TAG_BASE_m13 | PRTY_MANIFEST_TAG_GEN_m13)
#define PRTY_MANIFEST_VER_MAJOR_m13	((ui1) 1)
#define PRTY_MANIFEST_VER_MINOR_m13	((ui1) 0)
// version enforced where the manifest is read: unknown generation or newer major => never interpreted,
// parity not repaired from or updated (rebuild it); newer minor accepted; parity has its OWN version
// a stale parity's SCOPE (PRTY_MANIFEST_m13.scope)
#define PRTY_SCOPE_NONE_m13		((ui1) 0) // not stale
#define PRTY_SCOPE_HEADERS_m13		((ui1) 1) // members' UH parity bytes invalid; recovery: recompute from current headers
#define PRTY_SCOPE_FILE_m13		((ui1) 2) // member content changed without parity; recovery: rebuild the parity file
// what PRTY_state_m13() found (the fixed manifest structure only)
#define PRTY_MANIFEST_ERROR_m13		((si4) -1) // the file could not be opened or read, or its pcrc trailer is corrupt
#define PRTY_MANIFEST_ABSENT_m13	((si4) 0) // no pcrc data, or pcrc data with no manifest (legacy)
#define PRTY_MANIFEST_PRESENT_m13	((si4) 1) // a manifest this library reads: the state is the stored one
#define PRTY_MANIFEST_UNPARSABLE_m13	((si4) 2) // a manifest this library must not interpret (newer structure generation or major version)
// which state a (re)written manifest stores (PCRC_write_as_m13(), parity files only)
#define PRTY_WRITE_STATE_BUILD_m13	((si4) 1) // a FULL build from the members: fresh
#define PRTY_WRITE_STATE_GIVEN_m13	((si4) 2) // partial regeneration: state the caller read BEFORE overwriting the old manifest
#define PRTY_WRITE_STATE_DISK_m13	((si4) 3) // manifest on disk decides; none => stale, whole file (never taken for a build)


// Structures
typedef struct {
	si1		path[PATH_BYTES_m13];
	si8		len;
	FILE_m13	*fp;
	tern		finished; // data incorporated into parity
} PRTY_FILE_m13;

// PRTY_PROGRESS_m13: the parity builder's shared progress, one per process (PRTY_progress_m13() snapshots it),
// written only by the thread inside PRTY_write_m13() / PRTY_verify_m13(); group_* = current parity group
typedef struct {
	volatile tern	active;		// a build / verify is in progress
	volatile tern	verify;		// TRUE: PRTY_verify_m13(), FALSE: PRTY_write_m13()
	volatile si4	seg_num;	// the current group's segment (0 == session / channel level)
	volatile si8	group_bytes;	// the current group's member bytes (sum of member lengths, pcrc trailers excluded)
	volatile si8	group_done;	// member bytes read so far in the current group
	volatile si8	groups_done;	// groups completed since the build began
	volatile si8	total_done;	// member bytes read since the build began (every group)
	volatile si8	start_time;	// uutc when the build began
	volatile si8	end_time;	// uutc of last build's end (0 == none); with start_time gives the read rate
	si1		label[64];	// the current group ("segment 3 time series data")
} PRTY_PROGRESS_m13;

// PRTY_BLOCK_m13 kinds: what a damaged extent is & where its CRC lives (repair verifies by CRC)
#define PRTY_UNIT_RAW_m13	((ui1) 0) // extent with no CRC known: restored, not verifiable
#define PRTY_UNIT_UH_m13	((ui1) 1) // universal header: CRC at its first 4 bytes covers the rest of the header
#define PRTY_UNIT_BODY_m13	((ui1) 2) // whole body: CRC at universal header offset 4 (body_CRC) covers [UH_BYTES, len)
#define PRTY_UNIT_REC_m13	((ui1) 3) // record: CRC at its first 4 bytes covers the rest of the record
#define PRTY_UNIT_BLOCK_m13	((ui1) 4) // time series block: CRC at its first 4 bytes covers the rest of the block
#define PRTY_UNIT_PCRC_m13	((ui1) 5) // pcrc block: CRC in the file's pcrc trailer (outside the parity) - crc_value holds it

typedef struct {
	si8		length;
	si8		offset;
	si8		crc_offset; // offset of the unit's 4 CRC bytes; -1: not in parity-covered bytes (PCRC / RAW)
	ui4		crc_value; // PCRC: the trailer entry for this block (crc4 - typedef follows this section)
	ui1		kind; // PRTY_UNIT_*_m13
	ui4		(*crc_update)(const ui1 *, si8, ui4); // the CRC the unit is checked with (version keyed, crc4 signature); NULL == RAW
} PRTY_BLOCK_m13; // bad block location returned from PRTY_find_damage_m13() / PCRC_find_damage_m13()

typedef struct {
	ui1		*parity;
	ui1		*data;
	si8		mem_block_bytes;
	si1		path[PATH_BYTES_m13]; // path to parity file
	PRTY_FILE_m13	*files;
	si4		n_files;
	si4		n_bad_blocks;
	PRTY_BLOCK_m13	*bad_blocks;
	// verify mode (PRTY_verify_m13): compare computed parity to the parity file on disk (catches drift)
	// NOTE: PRTY_m13 is stack-allocated & not zeroed by users: every caller must set any field added here
	tern		verify;
	si8		mismatch_bytes;		// verify mode: differing bytes (0 == parity is correct)
	si8		first_mismatch_offset;	// verify mode: offset of the first differing byte, -1 if none
	tern		members_stamped;	// members passed the manifest stamp check; FALSE == legacy parity (mod-time gate)
} PRTY_m13;

typedef struct {
	ui8		tag; // marker to confirm identity of this structure
	ui8		session_UID; // present in all parity files (same names - in case misplaced)
	ui8		segment_UID; // UID_NO_ENTRY_m13 (zero) in parity data that is session level (same names - in case misplaced)
	ui4		n_blocks; // number of data blocks (& crcs) preceding this structure
	ui4		block_bytes; // data bytes per block (except probably the last), multiple of 4 bytes (defaults to PCRC_BLOCK_BYTES_DEFAULT_m13)
} PCRC_DATA_m13;  // used to add CRCs to files that don't have many (e.g. index files), or any (e.g. video data files)

// PARITY MANIFEST: carries a parity file's identity (no universal header); not part of pcrc, only inside its region
// layout: [ PRTY_MEMBER_m13 * n_members, ascending file_UID ] [ PRTY_MANIFEST_m13 ]; end-anchored, covered by pcrc
// session_UID & segment_UID live in PCRC_DATA_m13 (a valid manifest certifies them); legacy pcrc data has no manifest
typedef struct {
	tern	fresh; // TRUE fresh, FALSE stale, 0 not marked: test == TRUE_m13 (FALSE_m13 is truthy)
	ui1	scope; // PRTY_SCOPE_*_m13: what a stale parity is stale IN (selects recovery); 0 unless stale
	ui1	version_major; // PRTY_MANIFEST_VER_MAJOR_m13
	ui1	version_minor; // PRTY_MANIFEST_VER_MINOR_m13
	ui4	n_members; // number of PRTY_MEMBER_m13 records preceding this structure
	ui8	channel_UID; // channel UID if common to all member files (e.g. video data parity), otherwise UID_NO_ENTRY_m13
	ui8	tag; // PRTY_MANIFEST_TAG_m13 (identity + structure generation; located backward from start of pcrc crcs)
} PRTY_MANIFEST_m13; // 24 bytes

// member file's identity & content stamp as of the parity build (staleness is undetectable at repair time)
// lib_mod_time & CRCs come from the member's UH; does NOT catch rot under an unchanged UH (pcrc covers that)
typedef struct {
	ui8	file_UID; // member file UID (records sorted ascending on this)
	si8	lib_mod_time; // member's UH lib_mod_time when the parity was built (0 == member unstamped)
	ui4	header_CRC; // member's UH header_CRC when the parity was built
	ui4	body_CRC; // member's UH body_CRC when the parity was built (CRC_NO_ENTRY_m13 == not recorded)
} PRTY_MEMBER_m13; // 24 bytes

// in-memory aggregate of a parity file's identity, NOT an on-disk layout (UIDs from PCRC_DATA_m13)
// returned by PRTY_manifest_m13() & PRTY_set_manifest_m13()
typedef struct {
	ui8	session_UID; // from PCRC_DATA_m13
	ui8	channel_UID; // from PRTY_MANIFEST_m13
	ui8	segment_UID; // from PCRC_DATA_m13
	ui1	version_major; // from PRTY_MANIFEST_m13
	ui1	version_minor;
	tern	fresh; // from manifest; UNKNOWN_m13 when derived by PRTY_set_manifest_m13()
	ui1	scope; // from PRTY_MANIFEST_m13: PRTY_SCOPE_*_m13
	ui4	n_members;
	PRTY_MEMBER_m13	members[]; // ascending by file_UID (flexible array member)
} PRTY_IDENT_m13;

// PARITY ACCUMULATORS: parity xor built in memory while members are written once, in order; DEEP USERS ONLY
// contract: every member byte flagged EXACTLY ONCE (FILE_FLAGS_ACCUM_WRITE_m13) before close; else it writes NOTHING,
// & a read-back build makes the parity (never a different answer; PRTY_verify_m13() never consults it)
typedef struct {
	ui1		uh_bytes[UH_BYTES_m13]; // FIRST (8-aligned, read as a UH_m13): the member's FINAL universal header
	si1		path[PATH_BYTES_m13]; // member identity (the file's full path)
	si8		len; // bytes written as the accumulator saw them (a pcrc trailer never enters)
	si8		*ranges; // flagged [start, end) pairs, ascending, merged; close needs exactly [0, len)
	si4		n_ranges, alloc_ranges;
	si4		n_handles, alloc_handles; // open handles attached to this member ...
	FILE_m13	**handles; // before an append is placed the OTHER handles are flushed (stdio buffers)
	tern		header_set; // the final universal header below was handed over (PRTY_accum_set_header_m13())
} PRTY_ACCUM_MEMBER_m13;

typedef struct PRTY_ACCUM_m13 {
	pthread_mutex_t_m13		mutex; // guards every field below
	si1				path[PATH_BYTES_m13]; // the parity file this accumulator writes (full path)
	ui1				*base; // the running xor of the members' flagged bytes, [0, len); zero from len to alloc
	si8				len; // parity length == the longest member's length
	si8				alloc; // bytes allocated (zero-filled): doubling to 256 MiB, then 64 MiB steps; no cap
	PRTY_ACCUM_MEMBER_m13		*members;
	si4				n_members, alloc_members;
	si4				n_open; // references: member handles + creator; the last to go writes the parity
	tern				failed; // cannot vouch: nothing is written (the error is set); a read-back build makes the parity
	si8				bytes_in; // flagged member bytes accumulated (telemetry)
	si8				n_unflagged_writes, unflagged_bytes; // the stubs & provisional bodies (telemetry)
	si8				n_replacements; // PRTY_accum_replace_m13() calls (telemetry)
	si8				created_uutc;
	// memory warning (no cap; warn above threshold): appended, so earlier fields keep their place
	si8				warn_bytes; // warning threshold on alloc (PRTY_ACCUM_WARN_BYTES_DEFAULT_m13 at create)
	tern				warn_report; // TRUE: warning reported & counted (video accumulators); others latch silently
	tern				warned; // THE LATCH: alloc has exceeded warn_bytes (once per accumulator; never cleared)
	tern				invalidated; // failed by PRTY_accum_invalidate_m13() (an expected event): not written, & no error set
} PRTY_ACCUM_m13;
// no cap: an allocation failure fails the accumulator (parity rebuilt from the files), never the write
// doubles from 64 KiB to DOUBLING_MAX, then PRTY_ACCUM_GROW_STEP_m13 steps (overshoot < 64 MiB)
#define PRTY_ACCUM_GROW_DOUBLING_MAX_m13	((si8) 1 << 28)	// 256 MiB: doubling up to here ...
#define PRTY_ACCUM_GROW_STEP_m13		((si8) 1 << 26)	// ... then 64 MiB steps
#define PRTY_ACCUM_WARN_BYTES_DEFAULT_m13	((si8) 1 << 30)	// 1 GiB of ALLOCATED accumulator memory (owner question 5: 2^30, not 10^9, on allocated bytes)
#define PRTY_ACCUM_RANGE_STEP_m13		((si4) 4)	// a member's flagged ranges grow by this many
// Parity File Structure:
// 1) parity data
// 2) pcrc extension (member file UIDs + PRTY_MANIFEST_m13) // identity of parity data (parity files have no universal headers); absent in legacy files
// 3) crc of parity data (& extension) in blocks // used to confirm that parity data is not itself damaged, & if so, to localize the damage, so that it can hopefully still be used & then rebuilt
// 4) PCRC_DATA_m13 structure

// PCRC: general appended-block-CRC facility (localizes damage): parity, video & optional index files
si8	PCRC_block_bytes_m13(FILE_m13 *fp, const si1 *file_path);
tern	PCRC_find_damage_m13(const si1 *file_path, PRTY_BLOCK_m13 **bad_blocks, si4 *n_bad_blocks, ui4 *n_blocks); // WHICH blocks fail; any argument may be NULL
si8	PCRC_offset_m13(FILE_m13 *fp, const si1 *file_path, PCRC_DATA_m13 *pcrc); // end of covered bytes; FALSE_m13 on failure or a CORRUPT trailer (E_PRTY_m13)
tern	PCRC_region_valid_m13(FILE_m13 *fp, si8 pcrc_offset, PCRC_DATA_m13 *pcrc, si8 offset, si8 length); // do the pcrc blocks spanning [offset, offset + length) pass? (UNKNOWN: no pcrc data / read error)
tern	PCRC_show_m13(const si1 *file_path);
tern	PCRC_update_m13(void *ptr, si8 n_bytes, si8 offset, void *fp, ...);  // vararg(fp == FILE *): const si1 *path)
tern	PCRC_validate_m13(const si1 *file_path); // verdict only; stops at the first bad block
tern	PCRC_write_crcs_m13(const si1 *file_path, si8 covered, ui4 block_bytes, const ui4 *crcs, ui4 n_blocks); // trailer from caller's block crcs (video); not for parity; failure cuts back
tern	PCRC_write_m13(const si1 *file_path, ui4 block_bytes); // tag first (torn write stays findable); failure cuts back; video: valid footer

// PRTY Prototypes: parity proper = xor of a group of member files + the manifest of its members
// parity accumulators: see PRTY_ACCUM_m13 - DEEP USERS ONLY
tern		PRTY_accum_class_path_m13(const si1 *sess_path, ui4 class_flag, si4 seg_num, si1 *par_path);  // parity file a PRTY_* class produces; FALSE == class not covered (video: read-back)
si4		PRTY_accum_count_m13(si8 *bytes);  // accumulators in existence & their buffer bytes (telemetry; bytes may be NULL)
PRTY_ACCUM_m13	*PRTY_accum_create_m13(const si1 *parity_path);  // the accumulator for one parity file; the creator holds a reference until PRTY_accum_release_m13()
void		PRTY_accum_detach_m13(FILE_m13 *fp);  // fclose_m13(): the last reference to go writes the parity
void		PRTY_accum_fail_m13(FILE_m13 *fp, const si1 *why);  // this handle's accumulator can no longer vouch: parity not written (error set)
void		PRTY_accum_invalidate_m13(PRTY_ACCUM_m13 *acc, const si1 *why);  // the same, by the creator (a member rewritten behind the accumulator's back: the post-close record sort)
tern		PRTY_accum_release_m13(PRTY_ACCUM_m13 *acc);  // creator's reference; TRUE released (written if last), FALSE last & write failed
tern		PRTY_accum_replace_m13(FILE_m13 *fp, si8 offset, const ui1 *old_bytes, const ui1 *new_bytes, si8 n_bytes);  // rewrite of flagged bytes whose old values the writer holds (old out, new in)
tern		PRTY_accum_set_header_m13(FILE_m13 *fp, const void *uh);  // final UH for the manifest (FPS_write_m13() does this; a raw writer must)
void		PRTY_accum_set_warn_m13(PRTY_ACCUM_m13 *acc, si8 warn_bytes, tern report);  // warning threshold (<= 0: default) & whether it reports; set before first write
si8		PRTY_accum_test_warn_bytes_m13(si8 n);  // TEST ONLY, single-threaded: n > 0 sets all thresholds, 0 disarms, < 0 reads
si8		PRTY_accum_warnings_m13(void);  // reported accumulator memory warnings since process start (apps poll this)
tern		PRTY_accum_withdraw_m13(PRTY_ACCUM_m13 *acc, const si1 *path);  // by the creator before it REMOVES a closed member: out of the parity & forgotten
tern	PRTY_build_m13(PRTY_m13 *parity_ps); // writes .tmp, renames when whole (failed group keeps old); checks video pcrc
si4	PRTY_file_compare_m13(const void *a, const void *b);
si1	**PRTY_file_list_m13(const si1 *MED_path, si4 *n_files);
tern	PRTY_find_damage_m13(const si1 *file_path, PRTY_BLOCK_m13 **bad_blocks, si4 *n_bad_blocks, ui4 *n_blocks); // WHERE a MED file is damaged; any argument may be NULL
ui4	PRTY_flag_for_path_m13(const si1 *path);
tern	PRTY_is_parity_m13(const si1 *path, tern MED_file);
PRTY_IDENT_m13	*PRTY_manifest_m13(FILE_m13 *fp, const si1 *file_path, si8 *ext_offset);
tern	PRTY_mark_m13(const si1 *parity_path, tern fresh, ui1 scope); // sole state writer outside a build; enforces stale / fresh rules
si1	**PRTY_member_paths_m13(const si1 *parity_path, si4 *n_members); // existing member files of a parity file (free_m13() the list; NULL, 0 if none)
tern	PRTY_recover_segment_header_fields_m13(const si1 *MED_file, ui8 *segment_uid, si4 *segment_number);
si4	PRTY_recover_headers_m13(const si1 *session_path); // recovers header-range-stale groups; returns groups made fresh (-1: error)
tern	PRTY_repair_file_m13(PRTY_m13 *parity_ps);
tern	PRTY_restore_m13(const si1 *MED_path);
tern	PRTY_restore_replace_m13(const si1 *MED_path, ui1 mode); // like PRTY_restore_m13() with originals' disposition (REPLACE_*_m13 mode)
PRTY_IDENT_m13	*PRTY_set_manifest_m13(PCRC_DATA_m13 *pcrc, const si1 *MED_path);
si8	PRTY_lookups_m13(void); // parity lookups made by the write hooks in this process
si8	PRTY_stale_writes_m13(void); // member writes without their parity following, since start (apps poll this)
si4	PRTY_state_m13(FILE_m13 *fp, const si1 *file_path, tern *fresh, ui1 *scope); // parity state from the fixed manifest; fp open for reading, or NULL & path
tern	PRTY_truncate_m13(void *fp, si8 new_len, ...);  // vararg(fp == FILE *): const si1 *path  [called by ftruncate_m13() before the file shortens]
// PARITY TRANSACTION: begin (reads old bytes) -> write -> commit, or abort on a failed write (parity untouched)
// extending & pcrc geometry come from the PRE-write length: captured in BEGIN, never recomputed
typedef struct {
	tern		active; // FALSE_m13 == nothing to do (no parity file, zero bytes, parity file itself)
	tern		extending; // write runs past member's pre-write data end (pcrc trailer rebuilt)
	tern		extending_parity; // write runs past the PARITY's data end: manifest & pcrc trailer regenerated
	tern		was_open; // data file was already open (do not close it)
	tern		is_std; // fp was a std FILE * (selects the PCRC_update_m13() vararg form)
	const si1	*path; // member path (borrowed: the caller's vararg or the FILE_m13's own, both outlive the write)
	ui4		data_pcrc_blocks; // member's pcrc block count as of BEGIN (zero == member has no pcrc data)
	ui4		data_pcrc_block_bytes; // ... & its block size (to rebuild the trailer when the write extends the member)
	ui4		par_pcrc_block_bytes; // the parity's pcrc block size, as of BEGIN
	si8		par_data_end; // the parity's pre-write data end (manifest start)
	tern		par_fresh; // parity's STATE as of BEGIN (an extending write overwrites the manifest first)
	ui1		par_scope; // ... & its scope
	FILE_m13	*fp; // member file IF BEGIN opened it (NULL when the caller's was already open)
	ui1		*old_data; // calloc'd 2 x n_bytes; par_data points into it (single allocation, single free)
	ui1		*par_data;
	si8		n_bytes;
	si8		offset;
	si1		par_path[PATH_BYTES_m13];
	FILE_m13	*pfp; // parity file, held open across the caller's write
	FILE_m13	*lock_fp; // the parity's write lock, held from its state read to its fresh mark
	tern		marked; // this transaction marked a fresh parity stale: its end marks it fresh again if the update landed
	const si1	*left_alone; // why parity is not updated; member still written (warning, not error)
} PRTY_XN_m13;

tern	PRTY_update_begin_m13(si8 n_bytes, si8 offset, void *fp, PRTY_XN_m13 *xn, ...);  // vararg(fp == FILE *): const si1 *path
tern	PRTY_update_commit_m13(void *ptr, void *fp, PRTY_XN_m13 *xn);  // XOR & write; consumes xn either way
void	PRTY_update_abort_m13(PRTY_XN_m13 *xn);  // discard: parity & pcrcs untouched

// XOR-on-write accumulators: the fwrite_m13() / ftruncate_m13() hooks & the build's stand-in
typedef struct PRTY_ACCUM_XN_m13	PRTY_ACCUM_XN_m13;

#define PRTY_ACCUM_MIN_ALLOC_m13	((si8) 1 << 16)  // first buffer 64 KiB, then doubling (see PRTY_accum_grow_m13())
#define PRTY_ACCUM_MEMBER_STEP_m13	((si4) 64)
#define PRTY_ACCUM_HANDLE_STEP_m13	((si4) 4)

struct PRTY_ACCUM_XN_m13 {  // one write's transaction (fwrite_m13(): phase 1 before the write, phase 2 after it)
	tern	active;
	tern	counted;  // FILE_FLAGS_ACCUM_WRITE_m13 at phase 1: the bytes enter the parity
	si8	offset;  // where the write lands (an append handle: the member's accounted length)
	si8	n_bytes;  // requested
};

// Prototypes (library internal)
tern	PCRC_write_as_m13(const si1 *file_path, ui4 block_bytes, const si1 *ident_path, si4 state_mode, tern given_fresh, ui1 given_scope);
tern	PRTY_accum_attach_m13(PRTY_ACCUM_m13 *acc, FILE_m13 *fp);
void	PRTY_accum_post_write_m13(FILE_m13 *fp, const ui1 *new_bytes, si8 landed, PRTY_ACCUM_XN_m13 *axn);
void	PRTY_accum_pre_write_m13(FILE_m13 *fp, si8 offset, si8 n_bytes, PRTY_ACCUM_XN_m13 *axn);
tern	PRTY_accum_truncate_m13(FILE_m13 *fp, si8 new_len);
void PRTY_accum_xor_m13(ui1 *dst, const ui1 *src, si8 n);  // (declared in the PARITY section: the rename's plan)
void PRTY_bracket_end_m13(FILE_m13 *lock_fp, const si1 *par_path, tern made_good);  // (declared again in the PARITY section) FILE_open_m13()'s truncating open
void	PRTY_bracket_end_m13(FILE_m13 *lock_fp, const si1 *par_path, tern made_good);
void PRTY_fork_reset_m13(void);
tern	PRTY_handle_exists_m13(FILE_m13 *fp);
void PRTY_mark_member_stale_m13(const si1 *member_path, const si1 *why);  // (declared again in the PARITY section)
void	PRTY_mark_member_stale_m13(const si1 *member_path, const si1 *why);
tern PRTY_parity_path_m13(const si1 *path, si1 *par_path);  // declared again in the PARITY section; rename helpers use it
tern	PRTY_parity_path_m13(const si1 *path, si1 *par_path);
tern PRTY_quiet_begin_m13(void);  // (declared again in the PARITY section)
tern	PRTY_quiet_begin_m13(void);
void PRTY_quiet_end_m13(tern was_clear);  // (declared again in the PARITY section)
void	PRTY_quiet_end_m13(tern was_clear);
void PRTY_stale_write_m13(const si1 *member_path, const si1 *par_path, const si1 *why);  // (declared again in the PARITY section)
void	PRTY_stale_write_m13(const si1 *member_path, const si1 *par_path, const si1 *why);
si4	PRTY_state_rank_m13(tern fresh, ui1 scope);  // (PRTY section: how stale a state is - used by the manifest writer here)
tern PRTY_truncate_core_m13(void *fp, si8 new_len, const si1 *path, si1 *par_path, FILE_m13 **lock_fp);  // (declared again in the PARITY section)
tern	PRTY_truncate_core_m13(void *fp, si8 new_len, const si1 *path, si1 *par_path, FILE_m13 **lock_fp);
void	PRTY_update_release_m13(PRTY_XN_m13 *xn, tern made_good);

// Prototypes (library internal)
tern	PCRC_close_rollback_m13(FILE_m13 *fp, const si1 *file_path, tern r_val, si8 write_from);
tern	PCRC_write_trailer_m13(FILE_m13 *fp, const si1 *file_path, si8 crc_offset, si8 old_flen, si8 write_from, const ui4 *crcs, ui4 n_blocks, ui4 max_block_bytes, PCRC_DATA_m13 *pcrc);
tern	PRTY_accum_class_path_static_m13(const si1 *sess_path, ui4 class_flag, si4 seg_num, si1 *par_path);
tern	PRTY_accum_finish_m13(PRTY_ACCUM_m13 *acc);
void	PRTY_accum_flush_others_m13(PRTY_ACCUM_MEMBER_m13 *m, FILE_m13 *fp);
void	PRTY_accum_free_m13(PRTY_ACCUM_m13 *acc);
tern	PRTY_accum_grow_m13(PRTY_ACCUM_m13 *acc, si8 need);
tern	PRTY_accum_handle_add_m13(PRTY_ACCUM_MEMBER_m13 *m, FILE_m13 *fp);
void	PRTY_accum_handle_remove_m13(PRTY_ACCUM_MEMBER_m13 *m, FILE_m13 *fp);
tern	PRTY_accum_range_add_m13(PRTY_ACCUM_MEMBER_m13 *m, si8 start, si8 end);
si8	PRTY_accum_range_bytes_m13(PRTY_ACCUM_MEMBER_m13 *m);
tern	PRTY_accum_range_whole_m13(PRTY_ACCUM_MEMBER_m13 *m);
tern	PRTY_accum_range_within_m13(PRTY_ACCUM_MEMBER_m13 *m, si8 start, si8 end);
tern	PRTY_accum_seal_m13(PRTY_ACCUM_m13 *acc, FILE_m13 *pfp);
tern	PRTY_bracket_begin_m13(const si1 *par_path, FILE_m13 **lock_fp);
tern	PRTY_compare_files_m13(const si1 *member_path, const si1 *parity_path, PRTY_m13 *parity_ps);
si8	PRTY_group_max_other_len_m13(const si1 *member_path, const si1 *par_path);
tern	PRTY_name_swap_m13(const si1 *path, const si1 *name, const si1 *new_name, si1 *new_path);
void	PRTY_progress_message_m13(si4 seg_num, const si1 *fmt, ...);
void	PRTY_report_mismatch_m13(PRTY_m13 *parity_ps, si8 entry_mismatch_bytes);
si4	PRTY_restore_absent_m13(const si1 *dir, si4 *n_tried);
tern	PRTY_write_or_verify_m13(const si1 *session_path, ui4 flags, si4 segment_number, tern verify);


//**********************************************************************************//
//***********************  Channel Specification (CS) Files  ***********************//
//**********************************************************************************//
// --------------------------- CHANNEL SPECIFICATION (CS) FILES ---------------------------
// A CS file selects which acquisition channels to record or convert, & carries their per-channel
// processing options. Tab-separated, one header row, CS_FILE_FIELDS_m13 columns per data row.
// Tabs, NOT commas: name & description are free text & may legitimately contain commas.
// ⭐ THERE IS NO FORMAT VERSION, deliberately. Columns are matched by NAME, so structural change -
// adding, removing or reordering a column - needs no version at all. A RENAME is covered by the
// alias slot below. And a change of MEANING is expressed by giving the column a NEW NAME
// ("Line Noise Alert Amplitude 2"): an old reader then does not recognise it, skips it, and leaves
// the field at its default - safe. A global version could only have made the old reader refuse the
// WHOLE file. The change belongs on the thing that changed, not on a global counter.
#define CS_FILE_FIELDS_m13		14  // "VDS Scale by Baseline" retired: no value, measured
#define CS_MAX_COLS_m13			64  // header cells tolerated; unknown ones are skipped by name
// A CS row NAMES A MED CHANNEL, so its string limits ARE the MED limits: derive them, never restate
#define CS_NAME_BYTES_m13		NAME_BYTES_m13				// 256, utf8[63]
#define CS_DESC_BYTES_m13		METADATA_CHANNEL_DESCRIPTION_BYTES_m13	// 1024, utf8[255]
// longest channel name that still makes a file name: "<name>_sNNNN.tisd" must fit 255 bytes -> 244
// a recorder refuses a longer one up front; an editor refuses to save it
#define CS_MAX_NAME_LEN_m13		((CS_NAME_BYTES_m13 - 1) - (2 + FILE_NUMBERING_DIGITS_m13 + TYPE_BYTES_m13))

// CS algorithm vocabulary: ONE table for the reader, writer & editor menu (a new codec is one row)
// constant == 0: unrecognised token (no separate flag); label & tip live in the row on purpose
#define CS_ALG_BYTES_m13	32	// token storage; longest known token is "PANS (SPEED)"

typedef enum {
	CS_ALG_PRED_m13,
	CS_ALG_RED_m13,
	CS_ALG_VDS_m13,
	CS_ALG_MBE_m13,
	CS_ALG_PANS_m13,
	CS_ALG_PANS_SPEED_m13,
	CS_ALG_COUNT_m13
} CS_ALG_ID_m13;

typedef struct {
	CS_ALG_ID_m13	id;	// carried IN the row, never inferred from position (a subset table would disagree)
	const si1	*name;	// the FILE TOKEN (CS & rc files): "PANS (SIZE)"
	const si1	*label;	// the menu text an editor shows: "PANS (size)"
	const si1	*tip;	// one line of tooltip prose
	ui4		constant;	// CMP_*_COMPRESSION_m13; 0 would mean "not recognised" (never in this table)
	tern		dflt;	// offer it even when no channel in the file uses it
	ui8		directive;	// the codec a writer uses for it (WRT_OPTIONS_m13.codec: CPS_DF_*_ALGORITHM_m13, with PANS a profile)
} CS_ALG_m13;

// The table & its length. Rows are in menu order for the ones that are offered by default.
const CS_ALG_m13	*CS_alg_table_m13(si4 *n_algs);
// look-ups return NULL on no match: an unknown name is a token to PRESERVE, not an error
const CS_ALG_m13	*CS_alg_by_name_m13(const si1 *name);
const CS_ALG_m13	*CS_alg_by_constant_m13(ui4 constant);

typedef struct {
	si4	acquisition_channel_number;	// as it appears in the file: 1-based, NOT an index
	si4	group_number;		// for consumers that group rows (CS_Edit); the reader does not set it
	si1	name[CS_NAME_BYTES_m13];
	sf8	decimation_frequency;
	si4	block_samples;
	sf8	block_duration;
	ui4	algorithm;		// a CMP_*_COMPRESSION_m13 constant, or 0 (see algorithm_name)
	si1	algorithm_name[CS_ALG_BYTES_m13];	// the file's token when this build does NOT recognise it,
				// empty otherwise. algorithm == 0 with empty name: UNSPECIFIED (use the rc value);
				// algorithm == 0 with a name: UNRECOGNISED codec - the writer copies the token back, never downgrades it
	sf8	VDS_threshold;		// > 0.0 a threshold, 0.0 LOSSLESS, -1.0 unspecified (the rc decides)
	sf8	VDS_LFP_filter_cutoff;	// > 0.0 cutoff (Hz); <= 0.0 unspecified (codec default 600 Hz, not "no filter")
	tern	antialias_filter;
	tern	line_noise_filter;
	tern	line_noise_alerts;
	sf8	line_noise_alert_amplitude_threshold;	// percent of denoised signal amplitude (1-100)
	sf8	line_noise_alert_duration_threshold;	// seconds
	si1	description[CS_DESC_BYTES_m13];
} CS_ENTRY_m13;

// CS field identity: the ENUM is the code's contract, the NAME strings the file's contract
// new column: before CS_FLD_COUNT_m13 + a row in CS_field_table_m13[]; changed meaning = new NAME
typedef enum {
	CS_FLD_CHAN_NUM_m13,
	CS_FLD_CHAN_NAME_m13,
	CS_FLD_CHAN_DESC_m13,
	CS_FLD_DEC_FREQ_m13,
	CS_FLD_BLOCK_SAMPS_m13,
	CS_FLD_BLOCK_DUR_m13,
	CS_FLD_ALGORITHM_m13,
	CS_FLD_VDS_THRESH_m13,
	CS_FLD_VDS_LFP_m13,
	CS_FLD_ANTIALIAS_m13,
	CS_FLD_LNF_m13,
	CS_FLD_LN_ALERTS_m13,
	CS_FLD_LN_AMP_m13,
	CS_FLD_LN_DUR_m13,
	CS_FLD_COUNT_m13
} CS_FIELD_ID_m13;

// field value types
#define CS_TYPE_SI4_m13		((ui1) 1)
#define CS_TYPE_SF8_m13		((ui1) 2)
#define CS_TYPE_TERN_m13	((ui1) 3)
#define CS_TYPE_STR_m13		((ui1) 4)
#define CS_TYPE_ALG_m13		((ui1) 5)  // token <-> CMP_*_COMPRESSION_m13 constant

typedef struct {
	const si1	*name;		// EXACT header cell text
	const si1	*alias;		// a FORMER name for this column, or NULL. Names are the invariant, so a
				// RENAME is the one structural change names cannot absorb by themselves:
				// without this the old column is simply unrecognised & silently dropped.
	ui1		type;
	si4		offset;		// into CS_ENTRY_m13
	si4		bytes;		// CS_TYPE_STR_m13 only
	sf8		min, max;	// bounds; equal means unbounded
	sf8		dflt;		// value that means "unspecified" (written as "RC VALUE")
	sf8		since;		// CS file version that first carried this column
} CS_FIELD_m13;


// Descriptor for one field. Returns NULL for an out-of-range id.
const CS_FIELD_m13	*CS_field_m13(CS_FIELD_ID_m13 id);
// Header cell text for one field (NULL if out of range) - the file's contract, in one place.
const si1		*CS_field_name_m13(CS_FIELD_ID_m13 id);
// clamps bounded fields to table min/max (CS_read_m13() per row); TRUE_m13 if any changed
void			CS_entry_init_m13(CS_ENTRY_m13 *e);  // all fields unspecified: zeros, except VDS threshold -1.0 (0.0 is LOSSLESS)
tern			CS_entry_validate_m13(CS_ENTRY_m13 *e);

// map & reverse_map are allocated & built ONLY if BOTH are non-NULL. n_available_channels <= 0 means
// no upper bound & no range rejection (an editor just reading rows) & REQUIRES NULL maps.
// Returns channels read, 0 if none, or -1 if the file is unreadable. There is no version to reject:
// an unknown COLUMN is skipped by name, so a newer file reads on an older build.
si4	CS_read_m13(const si1 *cs_file_name, si4 n_available_channels, si4 **map, si4 **reverse_map, CS_ENTRY_m13 **cs_entries);

// writes the current format: columns in CS_field_table_m13[] order; unknown columns are not written back
// returns entries written, -1 on failure; writes "<file>.tmp" then renames: a failed write keeps the old file
// literal rename (no shell); directory / read-only refused; symlink followed; keeps permission bits only
si4	CS_write_m13(const si1 *cs_file_name, CS_ENTRY_m13 *cs_entries, si4 n_entries);
tern	PRTY_update_m13(void *ptr, si8 n_bytes, si8 offset, void *fp, ...);  // vararg(fp == FILE *): const si1 *path
tern	PRTY_update_manifest_m13(void *ptr, si8 n_bytes, si8 offset, void *fp, ...);  // vararg (fp == FILE *): path; called by fwrite_m13() on a member's UH write
tern	PRTY_validate_m13(const si1 *file_path); // verdict: is this MED file's own content intact?
tern	PRTY_verify_m13(const si1 *sess_path, ui4 flags, si4 segment_number);  // parity ON DISK == xor of its members?
tern	PRTY_vid_parity_path_m13(const si1 *sess_path, const si1 *chan_name, si4 seg_num, si1 *par_path);  // camera video parity path; FALSE (no error): empty path or name, seg_num < 1
tern	PRTY_write_m13(const si1 *sess_path, ui4 flags, si4 segment_number);  // (re)build parity from scratch
void	PRTY_progress_m13(PRTY_PROGRESS_m13 *progress);  // snapshot of the running build's progress (active FALSE == none running); see PRTY_PROGRESS_m13

// Prototypes (library internal)
CS_FIELD_ID_m13	CS_field_by_name_m13(const si1 *name);
void	CS_fprintf_m13(FILE_m13 *fp, tern *ok, const si1 *fmt, ...);
void	CS_normalize_entry_m13(CS_ENTRY_m13 *e);
void	CS_parse_field_m13(CS_ENTRY_m13 *e, CS_FIELD_ID_m13 id, si1 *tok);
si1	*CS_trim_m13(si1 *s);



//**********************************************************************************//
//*********************  Runtime Configuration (RC) Functions  *********************//
//**********************************************************************************//

// Constants
#define RC_NO_ENTRY_m13		-2
#define RC_ERR_m13 		-1
#define RC_NO_OPTION_m13	0
#define RC_STRING_TYPE_m13 	1
#define RC_FLOAT_TYPE_m13 	2
#define RC_INTEGER_TYPE_m13 	3
#define RC_TERNARY_TYPE_m13 	4
#define RC_UNKNOWN_TYPE_m13 	5
#define RC_FLOAT_ARRAY_TYPE_m13		6	// "float array": sf8 values (RC_read_array_m13())
#define RC_INTEGER_ARRAY_TYPE_m13	7	// "integer array": si8 values
#define RC_ARRAY_MAX_DIMS_m13		8
#define RC_ARRAY_MAX_VALUES_m13		((si8) 1 << 32)	// a SIZES product beyond this is taken as damage
// RC_write_array_m13() storage
#define RC_ARRAY_TEXT_m13		0	// decimal values in the rc (exact: %.17g)
#define RC_ARRAY_HEX_m13		1	// each value's bits in hex in the rc ("0x" + 16 digits)
#define RC_ARRAY_FILE_m13		2	// the values in a binary file beside the rc (raw, little-endian, row-major) + its CRC
#define RC_ARRAY_AUTO_m13		3	// TEXT up to RC_ARRAY_AUTO_TEXT_VALUES_m13 values, FILE above
#define RC_ARRAY_AUTO_TEXT_VALUES_m13	1000

#define RC_STRING_CHARS_m13	255  // maximum characters in an rc string value, EXCLUDING the terminal NUL
#define RC_STRING_BYTES_m13	(RC_STRING_CHARS_m13 + 1)  // 256: the buffer size every rc string caller must supply
#define MEDLIBRC_REPLACE_TRIES_m13	20  // Windows: the rc's replace, retried while a reader holds the file
#define MEDLIBRC_REPLACE_WAIT_MS_m13	5
#define RC_NOTES_BYTES_m13	2048  // a field's NOTES joined with '\n' for a PROMPT (Level 3 consent ~1.1 KB)
#define RC_HINT_HAS_PASSWORD_REASON_m13	"the rc's hint for this password contains the password, which Enforce Recommended Protection does not allow - change the hint (or the password), or set Enforce Recommended Protection to NO in the rc"  // used as RC_PROMPT_FIELD_m13.prompt_reason
#define RC_HINT_FIELD_TAG_m13	"%% HINT FIELD:"  // PASSWORD field's link to its hint field (line after FIELD); explicit

// a scanf() field width must be literal text (stringifying "256 - 1" fails): RC_STRING_CHARS_m13 is primitive,
// RC_STRING_BYTES_m13 derives from it; these two formats are the only places the width is spelled
#define RC_STRINGIFY_HELPER_m13(x)	#x
#define RC_STRINGIFY_m13(x)		RC_STRINGIFY_HELPER_m13(x)
#define RC_LINE_FMT_m13			"%" RC_STRINGIFY_m13(RC_STRING_CHARS_m13) "[^\r\n]"   // read to end of line
#define RC_OPTION_FMT_m13		"%" RC_STRINGIFY_m13(RC_STRING_CHARS_m13) "[^,\r\n]"  // read one comma-delimited option

// RC field-table target types (see the RC field table & writer in medlib_m13.c)
#define RC_TGT_TERN_m13		1  // target is a tern in the globals
#define RC_TGT_SI4_m13		2  // target is an si4
#define RC_TGT_SI8_m13		3  // target is an si8; "shift" scales the file value (e.g. GB -> bytes)
#define RC_TGT_VERSION_m13	4  // validated, not stored
#define RC_TGT_CHATTINESS_m13	5  // maps to default_behavior.code suppression bits
#define RC_TGT_CRC_MODE_m13	6  // maps to a CRC mode bit pair
#define RC_TGT_FILE_LOCK_m13	7  // maps to a file lock mode
#define RC_TGT_PRIORITY_CEILING_m13	8  // maps to miscellaneous.priority_ceiling

typedef struct {
	const si1	*name;
	const si1	*notes;		// newline separated; each line is emitted as its own "%% NOTES:" line
	const si1	*type_str;	// as it appears in the file
	const si1	*options_key;	// "OPTIONS ONLY" (closed set) or "OPTIONS" (free value)
	const si1	*options;
	const si1	*dflt;
	si4		rc_type;	// type passed to the RC parser
	si4		target_type;	// RC_TGT_*
	void		*target;	// NULL for the mapped & validated kinds
	si4		shift;		// RC_TGT_SI8_m13: file value << shift == stored value
} RC_FIELD_m13;

// the PARSED rc field a PROMPT asks about; pointers valid for the call only (copy what you keep)
typedef struct {
	const si1	*name;		// the FIELD
	const si1	*notes;		// its NOTES lines joined with '\n' (bounded to RC_NOTES_BYTES_m13); "" when it has none
	si4		type;		// RC_STRING_TYPE_m13 .. RC_TERNARY_TYPE_m13 (a "password" TYPE is a STRING: see is_password)
	const si1	*options;	// comma-separated; "" when none
	tern		options_only;	// OPTIONS ONLY: options are the only legal values; FALSE: suggestions, free text OK
	const si1	*default_value;	// its DEFAULT (may be "PROMPT": then there is no default to take)
	tern		is_password;	// password: TYPE "password" or name ending "Password"; never show or echo
	si4		password_level;	// 1..3 from "Level N Password"; 0 = unknown
	// a PASSWORD field naming its hint field is asked with it if the hint is PROMPT; the app writes it
	// into hint (zeroed); a hint containing its password is dropped (hints are stored unencrypted)
	// hint_name is "" when there is no such prompt
	const si1	*hint_name;
	const si1	*hint_notes;	// its NOTES ("" when none)
	const si1	*hint_value;	// pre-fill: the hint field's value, else its DEFAULT (unless NO ENTRY / PROMPT)
	si1		*hint;		// the app's answer (NULL when hint_name is "")
	// password the rc already holds, offered as prefill when its hint is PROMPT; "" otherwise
	const si1	*password_value;
	// why a prompt opened for an answered field (hint contains its password under Enforce Recommended Protection)
	// "" when the field simply said PROMPT; a GUI shows it above the entries, the terminal prints it
	const si1	*prompt_reason;
} RC_PROMPT_FIELD_m13;

// app's answer to an rc "PROMPT" (GUI dialog, see RC_set_prompt_m13()); value: ZEROED RC_STRING_BYTES_m13 buffer
// TRUE_m13 entry; FALSE_m13 none (DEFAULT taken); UNKNOWN_m13 REFUSED: reader returns RC_ERR_m13 whatever the DEFAULT
// (a cancelled PASSWORD must never record in the clear); called on the reading thread, it must BLOCK until answered
typedef tern	(*RC_PROMPT_m13)(const RC_PROMPT_FIELD_m13 *field, si1 *value, void *context);

// an rc array field's values: one allocation (free_m13() it), the values after this structure
typedef struct {
	si4	type;				// RC_FLOAT_ARRAY_TYPE_m13 (sf8 values) or RC_INTEGER_ARRAY_TYPE_m13 (si8 values)
	si4	n_dims;
	si8	sizes[RC_ARRAY_MAX_DIMS_m13];	// row-major: the last varies fastest, as C's x[sizes[0]][sizes[1]]...
	si8	n_values;			// the product of the sizes
	void	*values;			// n_values 8-byte values
} RC_ARRAY_m13;


// Prototypes
tern	RC_prompt_m13(const RC_PROMPT_FIELD_m13 *field, si1 *value); // TRUE entry; FALSE no entry (take DEFAULT); UNKNOWN refused (reader: RC_ERR_m13)
RC_ARRAY_m13	*RC_read_array_m13(const si1 *field_name, si1 **buffer, tern update_buffer_ptr, const si1 *rc_dir); // array field (TYPE "float array" / "integer array"); NULL on error
si4	RC_read_field_m13(const si1 *field_name, si1 **buffer, tern update_buffer_ptr, si1 *field_value_str, sf8 *float_val, si8 *int_val, tern *TERN_val);
si4	RC_read_field_2_m13(const si1 *field_name, si1 **buffer, tern update_buffer_ptr, void *val, si4 val_type, ...); // vararg (val_type == RC_UNKNOWN_TYPE_m13): si4 *returned_val_type
void	RC_set_prompt_m13(RC_PROMPT_m13 prompt, void *context); // app's PROMPT handler per PROCESS (after G_init_medlib_m13()); NULL: terminal
tern	RC_write_array_m13(void *fp, const si1 *field_name, const RC_ARRAY_m13 *arr, si4 storage, const si1 *rc_path); // an array field to an open rc file; FILE storage writes its values beside rc_path

// Prototypes (library internal)
void RC_apply_field_m13(RC_FIELD_m13 *f, si1 *str_val, si8 int_val, tern tern_val);
RC_FIELD_m13 *RC_field_table_m13(si4 *n_fields);
void RC_pending_hint_clear_m13(void);  // G_thread_job_exit_m13() drops a hint a job left pending
void RC_render_field_m13(RC_FIELD_m13 *f, si1 *out, si4 out_bytes);
tern RC_value_is_default_m13(const si1 *buffer, const si1 *field_name);

// Prototypes (library internal)
si1	*RC_array_subfield_m13(const si1 *tag, si1 *c, si1 *end);
void	RC_field_notes_m13(const si1 *start, const si1 *end, si1 *notes, si4 notes_bytes);
void	RC_paired_hint_m13(const si1 *from, const si1 *notes_end, si1 *hint_name, si1 *hint_notes, si4 notes_bytes, si1 *hint_value, const si1 **hint_field, tern *hint_is_prompt);
si4	RC_password_field_level_m13(const si1 *field_name, tern *is_password);
tern	RC_value_is_option_m13(const si1 *value, const si1 *options);


//**********************************************************************************//
//**************************  Networking (NET) Functions  **************************//
//**********************************************************************************//

// Constants
#define NET_MAC_ADDRESS_BYTES_m13		6
#define NET_MAC_ADDRESS_STR_BYTES_m13		(NET_MAC_ADDRESS_BYTES_m13 * 3) // 6 hex bytes plus colons & terminal zero
#define NET_IPV4_ADDRESS_BYTES_m13		4
#define NET_IPV4_ADDRESS_STR_BYTES_m13		(NET_IPV4_ADDRESS_BYTES_m13 * 4) // 4 dec bytes plus periods & terminal zero (16); retained for legacy string buffers

// Family-agnostic address (MED 1.1 library 13): holds IPv4 or IPv6.
// *** On-disk stable: no platform-variable types (no sockaddr_storage), no OS AF_* values. ***
// "family" is a MED library code (NET_ADDR_FAM_IPV4/6_m13), NOT the OS AF_INET/AF_INET6 value (which differs by OS).
// Runtime code maps family <-> AF_* in local variables only (NET_af_from_family_m13 / NET_family_from_af_m13).
#define NET_ADDR_FAM_NONE_m13			((ui1) 0)  // not set
#define NET_ADDR_FAM_IPV4_m13			((ui1) 4)
#define NET_ADDR_FAM_IPV6_m13			((ui1) 6)
#define NET_ADDR_PREFIX_NO_ENTRY_m13		((ui1) 0xFF)
#define NET_ADDR_BYTES_m13			16	// holds IPv4 (in bytes[0..3]) or a full IPv6 address, network byte order
#define NET_ADDR_STR_BYTES_m13			46	// == INET6_ADDRSTRLEN; byte-aligned: holds any v4/v6 literal + terminal zero

// Network outcomes: what the network said, NOT errors. A NET_ function that meets one returns its failure value & sets no error (under
// exit on fail an error would end the program); the outcome is the calling thread's to read, like errno: NET_result_m13() - valid after a
// NET_ function's failure value (NET_RESULT_NONE_m13 then means an error was set: a caller mistake or local trouble).
#define NET_RESULT_NONE_m13			0	// no outcome: success, or an error was set
#define NET_RESULT_NAME_NOT_FOUND_m13		1	// the name does not resolve
#define NET_RESULT_NAME_SERVICE_FAILED_m13	2	// the name service is down or failed (try again later)
#define NET_RESULT_NO_ADDRESS_m13		3	// the name or interface has no address (of the kind asked for)
#define NET_RESULT_NO_ROUTE_m13			4	// no default route: no default interface
#define NET_RESULT_NO_INTERFACE_m13		5	// no interface by that name
#define NET_RESULT_ADDRESS_NOT_LOCAL_m13	6	// the address is on no interface of this machine
#define NET_RESULT_UNREACHABLE_m13		7	// the service was not reached (refused, timed out, reset, closed)
#define NET_RESULT_BAD_REPLY_m13		8	// the service's reply was not understood (not an address)

// interface kind (NET_PARAMS_m13 interface_kind): library-coded bits, the same on every OS (never the OS's own flag values)
#define NET_IFACE_KIND_LOOPBACK_m13		((ui4) 1 << 0)
#define NET_IFACE_KIND_BROADCAST_m13		((ui4) 1 << 1)	// broadcast-capable
#define NET_IFACE_KIND_POINT_TO_POINT_m13	((ui4) 1 << 2)	// a point-to-point link (tunnels, PPP)
#define NET_IFACE_KIND_ETHERNET_m13		((ui4) 1 << 3)	// Ethernet framing (macOS & Linux present Wi-Fi so too)
#define NET_IFACE_KIND_WIRELESS_m13		((ui4) 1 << 4)	// Wi-Fi
#define NET_IFACE_KIND_VIRTUAL_m13		((ui4) 1 << 5)	// no physical device of its own: bridge, bond, VLAN, tunnel, virtual adapter
#define NET_LINK_SPEED_UNKNOWN_m13		((si8) -1)	// NET_PARAMS_m13 link_speed_mbps: the driver reports none (or the link is down)


// Structures
typedef struct {			// 64 bytes, 8-byte aligned, zero padding; self-aligned for direct disk<->memory transfer
	union {				// off 0:  network byte order; the ui8 pair forces 8-alignment, so placing it first eliminates all padding
		ui1	bytes[NET_ADDR_BYTES_m13];
		struct {	// aligned 8-byte copy/compare
			ui8	hi;
			ui8	lo;
		};
	} addr;
	ui1	family;			// off 16: NET_ADDR_FAM_* (library code, not AF_*)
	ui1	prefix_len;		// off 17: CIDR prefix length (bits), v4 & v6; NET_ADDR_PREFIX_NO_ENTRY_m13 = none
	si1	string[NET_ADDR_STR_BYTES_m13];	// off 18..64: presentation form (inet_ntop); dotted-quad for v4, colon-hex for v6
} NET_ADDR_m13;

typedef struct {			// 664 bytes, 8-byte aligned; fields after the first 512 bytes were appended (the earlier offsets unchanged)
	union {				// off 0
		ui1	MAC_address_bytes[8]; // network byte order
		ui8	MAC_address_num; // network byte order
	};
	NET_ADDR_m13	LAN_address;	// off 8: interface (LAN) address; LAN_address.prefix_len carries the subnet prefix
	NET_ADDR_m13	WAN_address;	// off 72: public (WAN) address as seen from the internet
	si4		MTU;		// off 136: maximum transmission unit
	si1		interface_name[64];	// off 140
	si1		host_name[256];	// off 204: max 253 ascii characters
	si1		MAC_address_string[NET_MAC_ADDRESS_STR_BYTES_m13]; // off 460: upper case hex with colons (18 bytes)
	si1		link_speed[16];	// off 478: as text ("2.5 Gbps", "109.6 Mbps", "unknown")
	si1		duplex[16];	// off 494
	tern		active; // off 510: interface status (administratively up)
	tern		plugged_in;	// off 511: carrier (the link is up)
	si8		refreshed_uutc;	// off 512: when these facts were read (uutc); 0: not yet
	si8		link_speed_mbps;	// off 520: the link speed in Mb/s (rounded); NET_LINK_SPEED_UNKNOWN_m13: the driver reports none
	si4		interface_index;	// off 528: the OS's interface index (if_nametoindex(); Windows IfIndex); 0: none
	ui4		interface_kind;	// off 532: NET_IFACE_KIND_*_m13 bits
	NET_ADDR_m13	LAN_v6_address;	// first global IPv6 address, stable over temporary (Linux: first); family NONE: none
	NET_ADDR_m13	gateway_address;	// default route's next hop, LAN address's family first (v6 link-local with scope); NONE: none
} NET_PARAMS_m13;  // (off 664: end)

// Prototypes
ui4		NET_addr_scope_id_m13(const NET_ADDR_m13 *addr); // a scoped v6 address's interface index ("fe80::1%en0" -> en0's); 0: none
tern		NET_addr_set_m13(NET_ADDR_m13 *addr, const si1 *addr_str); // parse a v4 or v6 literal (a v6 one may carry "%scope") into family/bytes/string; FALSE if not a valid literal
si4		NET_af_from_family_m13(ui1 family); // NET_ADDR_FAM_* -> AF_INET / AF_INET6 (AF_UNSPEC if NONE)
ui1		NET_family_from_af_m13(si4 af); // AF_INET / AF_INET6 -> NET_ADDR_FAM_*
tern		NET_check_internet_connection_m13(void);
tern		NET_domain_to_ip_m13(const si1 *domain_name, si1 *ip);
ui1		NET_v4_prefix_from_mask_m13(const ui1 *mask_bytes); // dotted-quad mask bytes -> CIDR prefix length
tern		NET_v4_mask_str_from_prefix_m13(si1 *mask_str, ui1 prefix_len); // CIDR prefix length -> "255.255.255.0" (v4 only)
NET_PARAMS_m13	*NET_get_active_m13(si1 *iface, NET_PARAMS_m13 *np);
tern		NET_get_adapter_m13(NET_PARAMS_m13 *np, tern copy_global);
tern		NET_get_config_m13(NET_PARAMS_m13 *np, tern copy_global);
NET_PARAMS_m13	*NET_get_default_interface_m13(NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_duplex_m13(si1 *iface, NET_PARAMS_m13 *np);
tern		NET_get_ethtool_m13(NET_PARAMS_m13 *np, tern copy_global);
NET_PARAMS_m13	*NET_get_host_name_m13(NET_PARAMS_m13 *np);
void		*NET_get_in_addr_m13(struct sockaddr *sa);
NET_PARAMS_m13	*NET_get_lan_ipv4_address_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_link_speed_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_mac_address_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_mtu_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_parameters_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_plugged_in_m13(si1 *iface, NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_get_wan_ipv4_address_m13(NET_PARAMS_m13 *np);
si1		*NET_iface_name_for_addr_m13(si1 *iface_name, const si1 *iface_addr);
tern		NET_init_tables_m13(void); // set global NET_PARAMS for default internet interface
tern		NET_reset_parameters_m13(NET_PARAMS_m13 *np);
tern		NET_resolve_arguments_m13(si1 *iface, NET_PARAMS_m13 **params_ptr, tern *free_params);
si4		NET_result_m13(void); // the calling thread's last network outcome (NET_RESULT_*_m13)
const si1	*NET_result_string_m13(si4 result); // a network outcome in words
tern		NET_show_parameters_m13(NET_PARAMS_m13 *np);
NET_PARAMS_m13	*NET_snapshot_m13(NET_PARAMS_m13 *np); // the process-wide parameters copied under the tables lock (the guarded way to read them)
tern		NET_trim_address_m13(si1 *addr_str);

// Prototypes (library internal)
si4	NET_gai_result_m13(si4 gai_err);

// Prototypes (library internal)
#if defined(WINDOWS_m13)
PIP_ADAPTER_ADDRESSES	NET_adapters_m13(ULONG flags, DWORD *ret_val);
#endif
tern	NET_copy_global_m13(NET_PARAMS_m13 *np);
tern	NET_default_route_m13(si1 *iface_name, NET_ADDR_m13 *lan);
#if defined(LINUX_m13)
tern	NET_ethtool_ioctl_m13(const si1 *iface, si8 *mbps, si1 *duplex_str);
#endif
tern	NET_fill_m13(NET_PARAMS_m13 *np);
#if (defined MACOS_m13 || defined LINUX_m13)
void	NET_gateway_m13(NET_PARAMS_m13 *np);
#endif
void	NET_global_restart_m13(const si1 *iface_name, const NET_ADDR_m13 *lan);
si8	NET_http_get_m13(const si1 *host, const si1 *path, si1 *response, si8 response_bytes, si4 timeout_ms);
#if defined(MACOS_m13)
ui8	NET_if_baudrate_m13(si4 if_index);
#endif
#if (defined MACOS_m13 || defined LINUX_m13)
tern	NET_ifaddrs_fill_m13(NET_PARAMS_m13 *np);
#endif
void	NET_link_speed_set_m13(NET_PARAMS_m13 *np, ui8 bits_per_s);
#if defined(MACOS_m13)
tern	NET_media_duplex_m13(const si1 *iface, si1 *duplex_str, tern *plugged_in, ui4 *kind);
#endif
#if (defined MACOS_m13 || defined LINUX_m13)
si4	NET_mtu_ioctl_m13(const si1 *iface);
#endif
void	NET_publish_m13(const NET_PARAMS_m13 *fresh);
#if defined(WINDOWS_m13)
void	NET_utf8_from_wide_m13(si1 *out, si4 out_bytes, const wchar_t *in);
#endif



//**********************************************************************************//
//**********************************  MED Errors  **********************************//
//**********************************************************************************//

// THE ERROR MODEL: an error is SET ONCE where caused (G_set_error_m13()), never overwritten; behavior decides next:
// RETURN_ON_FAIL_m13 (default) returns it up to its owner (code that began the task); exit on fail exits in place;
// IGNORE_ERROR_m13 sets nothing, the CALLER decides. Each task has its own error; exit backstop prints a root leftover

// Behaviors Codes
#define RETURN_ON_FAIL_m13		((ui4) 1 << 0) // set error & return; if not set, exit on error
#define IGNORE_ERROR_m13		((ui4) 1 << 1) // don't set error & return (even if RETURN_ON_FAIL_m13 is not set)
#define SUPPRESS_ERROR_OUTPUT_m13	((ui4) 1 << 2)
#define SUPPRESS_WARNING_OUTPUT_m13	((ui4) 1 << 3)
#define SUPPRESS_MESSAGE_OUTPUT_m13	((ui4) 1 << 4)
#define RETRY_ONCE_m13			((ui4) 1 << 5) // some calls, particularly connecting to external servers, have a low benign failure rate

// Behavior constants (can't overlap with codes)
#define CURRENT_BEHAVIOR_STACK_m13	((ui4) 1 << 30)
#define CURRENT_BEHAVIOR_m13		((ui4) 1 << 31)

#define DEFAULT_BEHAVIOR_m13		RETURN_ON_FAIL_m13 // (code) return on fail, observe system errors, do not retry, show all output
#define E_BEHAVIOR_m13			((ui4) 0) // (code) exit on fail, observe system errors, do not retry, show all output
#define E_UNKNOWN_LINE_m13		((si4) -1) // used in signal errors which have no line numbers

// convenience
#define SUPPRESS_OUTPUT_m13		( SUPPRESS_ERROR_OUTPUT_m13 | SUPPRESS_WARNING_OUTPUT_m13 | SUPPRESS_MESSAGE_OUTPUT_m13 )
#define RETURN_QUIETLY_m13		( IGNORE_ERROR_m13 | RETURN_ON_FAIL_m13 | SUPPRESS_OUTPUT_m13 )  // generally used with handleable or acceptable errors

// error codes
#define E_NUM_CODES_m13		21
typedef enum {
	E_NONE_m13,		// 0, no error
	E_GEN_m13,		// 1, general / unspecified error
	E_SIG_m13,		// 2, system signal
	E_ALLOC_m13,		// 3, allocation error
	E_FGEN_m13,		// 4, general file error
	E_FEXIST_m13,		// 5, file exists error
	E_FOPEN_m13,		// 6, file open error
	E_FREAD_m13,		// 7, file read error
	E_FWRITE_m13,		// 8, file write error
	E_FLOCK_m13,		// 9, file lock error
	E_FMED_m13,		// 10, not med file error
	E_FACC_m13,		// 11, file access / password error
	E_CRYP_m13,		// 12, cryptographic error
	E_META_m13,		// 13, metadata error
	E_REC_m13,		// 14, records error
	E_NET_m13,		// 15, network error
	E_CMP_m13,		// 16, compression / computational error
	E_PROC_m13,		// 17, process control error
	E_FILT_m13,		// 18, filter error
	E_DB_m13,		// 19, database error
	E_PRTY_m13		// 20, parity error
} E_MED_CODES_m13;

// error string table
#define	E_MAX_MSG_LEN_m13		((PATH_BYTES_m13 << 1) + 128)  // enough for two paths plus some text
#define	E_TBL_TAG_LEN_m13		8 // Note: tag strings do not conatins the "E_" of the enums, this is added in the printf()
#define	E_TBL_MSG_LEN_m13		56
#define E_STR_TABLE_ENTRIES_m13		E_NUM_CODES_m13
#define E_STR_TABLE_m13 { \
	{ "NONE", "no errors" }, \
	{ "GEN", "general error" }, \
	{ "SIG", "system signal" }, \
	{ "ALLOC", "memory allocation error" }, \
	{ "FGEN", "general file error" }, \
	{ "FEXIST", "file or directory not found" }, \
	{ "FOPEN", "file open error" }, \
	{ "FREAD", "file read error" }, \
	{ "FWRITE", "file write error" }, \
	{ "FLOCK", "file lock error" }, \
	{ "FMED", "not MED file or directory" }, \
	{ "FACC", "access denied" }, \
	{ "CRYPT", "cryptographic error" }, \
	{ "META", "metadata error / not found" }, \
	{ "REC", "record error" }, \
	{ "NET", "network error" }, \
	{ "CMP", "compression / computation error" }, \
	{ "PROC", "process error" }, \
	{ "FILT", "filter error" }, \
	{ "DB", "database error" }, \
	{ "PRTY", "parity error" } \
}

typedef struct {
	const si1	tag[E_TBL_TAG_LEN_m13];
	const si1	msg[E_TBL_MSG_LEN_m13];
} E_STRING_m13;

#define E_CHAIN_THREADS_m13	16 // thread-ancestry snapshot depth (matches FT_SNAP_STACKS_m13)

// every task's error but the root's lives in a cell of the process's task table (see THE ERROR MODEL)
#define E_TASK_ROOT_ID_m13		((ui8) 0) // the root task: the process (its error is globals_m13->error)
#define E_TASK_INDEX_BITS_m13		16 // a task ID = (generation << 16) | cell index - generations never repeat in a process
#define E_TASK_INDEX_MASK_m13		((ui8) 0xFFFF)
#define E_TASK_CHUNK_CELLS_m13		64 // cells per chunk: chunks are allocated as tasks begin & never moved or freed while the library is up
#define E_TASK_MAX_CHUNKS_m13		1024 // => 65535 tasks at once (open, or ended & still named by a thread); cell 0 is the root's place

typedef struct {
	pid_t_m13	_id;
	si1		name[THREAD_NAME_BYTES_m13];
} E_CHAIN_ENTRY_m13;

typedef struct {
	_Atomic si4		code;
	si4			signal;
	si4			line;
	const si1		*function;
	si1			message[E_MAX_MSG_LEN_m13];
	si1			thread_name[THREAD_NAME_BYTES_m13];
	_Atomic pid_t_m13	thread_id;
	si4			n_chain_threads; // thread-ancestry snapshot (causal thread first), captured at error set:
	E_CHAIN_ENTRY_m13	thread_chain[E_CHAIN_THREADS_m13]; // carries everything describing its origin, so thread-list entries need not outlive their threads
	pthread_mutex_t_m13	mutex; // prevent access while being modified (does not duplicate role of isem)
	isem_t_m13		isem; // inverse semaphore
} ERROR_m13;

typedef struct {  // a task's error, HANDED OUT (G_task_end_m13(), G_error_report_m13()): the caller's copy, shared with nobody
	si4		code; // E_NONE_m13: no error
	si4		signal;
	si4		line;
	const si1	*function;
	pid_t_m13	thread_id; // the thread that set it
	si1		thread_name[THREAD_NAME_BYTES_m13];
	si1		message[E_MAX_MSG_LEN_m13];
} E_REPORT_m13;

typedef struct {  // a task's cell (library-internal)
	ERROR_m13		error; // the task's causal error. Its isem is never used: the exit gate is the process's (globals_m13->error.isem)
	_Atomic ui8		id; // the task the cell holds now; 0 while free
	_Atomic si4		refs; // what still names the task: owner until G_task_end_m13(), launched threads, nested tasks; cell reused at 0
	_Atomic tern		open; // TRUE_m13 from begin to end. A thread whose task has ended works in its nearest OPEN enclosing task
	pid_t_m13		owner_id; // the thread that began it, & alone may end it
	ui8			parent_id; // the task that was current when it began (named by this one until this cell is reused)
	si4			behavior_top; // the owner's behavior stack top after the begin's push (the end pops back below it)
	ui4			next_free; // free-list link (a cell index; 0 == none)
	void			*ft_snapshot; // FT_DEBUG_m13 builds: this task's FT_SNAPSHOT_m13, allocated on first error, kept for later tasks in the cell
} E_TASK_m13;

typedef struct {  // the process's task table (library-internal; in globals)
	pthread_mutex_t_m13	mutex; // allocation & the free list (a cell's error has its own mutex)
	E_TASK_m13		*chunks[E_TASK_MAX_CHUNKS_m13];
	_Atomic si4		n_chunks; // published after each chunk pointer: G_task_cell_m13() reads without the mutex
	ui4			free_head; // a cell index; 0 == empty
} E_TASK_TABLE_m13;

typedef struct {  // one thread's place in the tasks (library-internal): a heap block (the TSD value), never the thread_local itself
	ui8		current_id; // the innermost task this thread works in
	ui8		joined_id; // task it was launched into; E_TASK_ROOT_ID_m13 for a thread the library did not launch
	pid_t_m13	_id;
} E_TASK_THREAD_m13;

#define G_task_begin_m13(behavior)	G_task_begin_exec_m13(__FUNCTION__, __LINE__, behavior) // call with "G_task_begin_m13(ui4 behavior)" prototype
#define G_task_end_m13(report)		G_task_end_exec_m13(__FUNCTION__, __LINE__, report) // call with "si4 G_task_end_m13(E_REPORT_m13 *report)" prototype

#define G_set_error_m13(code, message, ...)	G_set_error_exec_m13(__FUNCTION__, __LINE__, code, message, ##__VA_ARGS__) // vararg(code == E_SIG_m13): si4 sig_num (followed by optional formatting string values)

// debugging printf(); same text in MATLAB builds (stderr via the mex output gate, no colours)
#define eprintf_m13(fmt, ...)		do { fprintf_m13(stderr, "%s%s%s(%d)%s " fmt "\n", TC_RED_m13, __FUNCTION__, TC_BLUE_m13, __LINE__, TC_RESET_m13, ##__VA_ARGS__); fflush(stderr); } while(0)

// one job's passage through PROC_job_enter_m13() / _run_m13() / _leave_m13(): wrapper locals across job->function()
typedef struct {
	si4			mode;		// PROC_JOB_THREAD_m13 / PROC_JOB_INLINE_m13
	si4			nest_in;	// job->sched_nest as the job started (a THREAD consumes the field: the run-queue test reads this copy)
	si4			nest_save, outer_save, calls_save;  // the thread's scheduler thread-locals around the function (THREAD)
	si8			child_save, child_rq_save;
	tern			stamped;	// job->stamped as the job started: the leave closes the stamps the entry opened
	tern			want_rq;	// the run-queue wait is read (the probe's jobs: nest_in <= 1; their nested jobs: sched_rq)
	tern			rq_save;	// PROC_sched_rq_m13 around the function (THREAD)
	si8			t0, cpu0, rq0;	// the stamps' baselines
	E_TASK_m13		*own_cell;	// an INLINE job's own task, opened in the caller's thread (NULL: none)
	E_TASK_THREAD_m13	*own_tt;
	pthread_rval_m13	r_val;		// job->function()'s return: the finish status is published from it
	PROC_JOB_m13		*job;		// WORKER mode: the job & its record, for the POSIX cleanup handler
	void			*dist;		// (PROC_DIST_m13 *)
	ui8			token;		// process the job entered in: a job that forked leaves in the child, whose task cell is the parent's
} PROC_JOB_CTX_m13;

// Prototypes (library internal)
void	PROC_job_enter_m13(PROC_JOB_m13 *job, PROC_JOB_CTX_m13 *ctx, si4 mode);
void	PROC_job_leave_m13(PROC_JOB_m13 *job, PROC_JOB_CTX_m13 *ctx);
void	PROC_job_run_m13(PROC_JOB_m13 *job, PROC_JOB_CTX_m13 *ctx);



//**********************************************************************************//
//**********************************  MED Macros  **********************************//
//**********************************************************************************//

#define METADATA_CODE_m13(x)			( (((x) == TS_METADATA_TYPE_CODE_m13) || ((x) == VID_METADATA_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define INDICES_CODE_m13(x)			( (((x) == TS_INDS_TYPE_CODE_m13) || ((x) == VID_INDS_TYPE_CODE_m13) || ((x) == REC_INDS_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define DATA_CODE_m13(x)			( (((x) == TS_DATA_TYPE_CODE_m13) || ((x) == VID_DATA_TYPE_CODE_m13) || ((x) == REC_DATA_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define RECORD_CODE_m13(x)			( (((x) == REC_INDS_TYPE_CODE_m13) || ((x) == REC_DATA_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define CHANNEL_CODE_m13(x)			( (((x) == TS_CHAN_TYPE_CODE_m13) || ((x) == VID_CHAN_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define SEGMENT_CODE_m13(x)			( (((x) == TS_SEG_TYPE_CODE_m13) || ((x) == VID_SEG_TYPE_CODE_m13)) ? TRUE_m13 : FALSE_m13 )
#define PLURAL_m13(x) 				( ((x) == 1) ? "" : "s" )
#define ABS_m13(x)				( ((x) >= 0) ? (x) : -(x) )  // do not increment/decrement in call to ABS (as x occurs thrice)
#define HEX_STR_BYTES_m13(x, y) 		( ((x) << 1) + (((x) - 1) * (y)) + 1 ) // x numerical bytes with y-byte seperators plus terminal zero
#define BIN_STR_BYTES_m13(x, y) 		( ((x) << 3) + (((x) - 1) * (y)) + 1 )  // x numerical bytes with y-byte seperators plus terminal zero
#define REMOVE_DISCONT_m13(x)			( ((x) >= 0) ? (x) : -(x) )  // do not increment/decrement in call to REMOVE_DISCONTINUITY (as x occurs thrice)
#define APPLY_DISCONT_m13(x)			( ((x) <= 0) ? (x) : -(x) )  // do not increment/decrement in call to APPLY_DISCONTINUITY (as x occurs thrice)
#define MAX_OPEN_FILES_m13(n_chans, n_segs)	( (5 * n_chans * n_segs) + (2 * n_segs) + (2 * n_chans) + 5 ) // Note: final +5 == 2 for session level records plus 3 for standard streams (stdin, stdout, & stderr)
// "S" versions are for structures (not pointers)
#define MED_VER_1_0_m13(x)			( ((x)->MED_version_major == 1 && (x)->MED_version_minor == 0) ? TRUE_m13 : FALSE_m13 )
#define MED_VER_1_0_S_m13(x)			( ((x).MED_version_major == 1 && (x).MED_version_minor == 0) ? TRUE_m13 : FALSE_m13 )
#define SLICE_IDX_COUNT_m13(x)			( ((x)->end_idx - (x)->start_idx) + 1 )
#define SLICE_IDX_COUNT_S_m13(x)		( ((x).end_idx - (x).start_idx) + 1 )
#define SLICE_SEG_COUNT_m13(x)			( ((x)->end_seg_num - (x)->start_seg_num) + 1 )
#define SLICE_SEG_COUNT_S_m13(x)		( ((x).end_seg_num - (x).start_seg_num) + 1 )
#define SLICE_DUR_m13(x)			( ((x)->end_time - (x)->start_time) + 1 ) // time in usecs
#define SLICE_DUR_S_m13(x)			( ((x).end_time - (x).start_time) + 1 ) // time in usecs



//**********************************************************************************//
//********************************  Hardware (HW)  *********************************//
//**********************************************************************************//

// Structures
typedef struct {
	si8	integer_multiplications_per_sec; // test mimics RED/PRED in operand length, other tests may yield somewhat different results
	si8	integer_divisions_per_sec; // test mimics RED/PRED in operand length, other tests may yield somewhat different results
	sf8	nsecs_per_integer_multiplication; // test mimics RED/PRED in operand length, other tests may yield somewhat different results
	sf8	nsecs_per_integer_division; // test mimics RED/PRED in operand length, other tests may yield somewhat different results
} HW_PERFORMANCE_SPECS_m13;

#define HW_MAX_LOGICAL_CORES_m13	((si4) 256) // sizes the per-logical topology maps below

typedef struct {
	ui1				endianness;
	si4				physical_cores;
	si4				logical_cores; // written once at G_init_medlib_m13() (main thread, before any worker threads exist) => plain reads are safe
	si4				performance_cores; // heterogeneous CPUs (e.g. Apple silicon): high performance ("P") cores; == physical_cores in uniform CPUs
	si4				efficiency_cores; // heterogeneous CPUs: low power ("E") cores; == 0 in uniform CPUs
	si4				usable_logical_cores; // logical CPUs this process may run on (affinity mask, cgroup quota, active CPUs); <= logical_cores
	si4				usable_physical_cores; // physical cores with at least one usable logical CPU
	sf8				cpu_quota_cores; // cgroup CPU quota in cores (Linux cpu.max / cfs_quota); 0 == none
	si1				core_types[HW_MAX_LOGICAL_CORES_m13 + 1]; // per logical cpu: 'P' or 'E' (all 'P' on uniform parts), zero-terminated; empty == unknown
	si4				physical_core_ids[HW_MAX_LOGICAL_CORES_m13]; // dense physical-core index per logical cpu (SMT siblings share one); -1 == unknown; used by PROC_encode_cpu_set_m13()
	tern				hyperthreading;
	tern				AES_accel; // hardware AES instructions present (x86 AES-NI / ARMv8 AES); UNKNOWN_m13 until detected
	tern				SHA256_accel; // hardware SHA-256 instructions present (x86 SHA extensions / ARMv8 SHA-2); UNKNOWN_m13 until detected
	sf8				minimum_speed;
	sf8				maximum_speed;
	sf8				current_speed;
	si8				current_speed_uutc;
	HW_PERFORMANCE_SPECS_m13	performance_specs;
	ui8				system_memory_size; // system physical RAM (in bytes)
	ui4				system_page_size; // memory page (in bytes)
	ui4				map_granularity; // mapping placement granularity: page size on Unix, dwAllocationGranularity on Windows; not system_page_size
	ui8				heap_base_address;
	ui8				heap_max_address;
	si1				cpu_manufacturer[64];
	si1				cpu_model[64];
	si1				machine_serial[56]; // platform identity string, for display only (not the machine code's source)
	ui8				machine_code; // HW_machine_id_m13(HW_MACHINE_CODE_LABEL_m13); 0 == none; written once at G_init_medlib_m13(), before worker threads
} HW_PARAMS_m13;

// Prototypes
ui4	HW_get_block_size_m13(const si1 *volume_path);
tern	HW_get_core_info_m13(void);
void	HW_get_usable_cores_m13(void); // usable_logical/physical_cores & cpu_quota_cores (HW_get_core_info_m13() ends with it)
tern	HW_read_cpu_quota_m13(const si1 *dir, tern v2, sf8 *quota, sf8 *period); // (internal) one cgroup directory's CPU quota files; TRUE_m13 == quota file opened
tern	HW_get_crypto_accel_m13(void); // AES_accel & SHA256_accel (encryption/hash routines read these to select hardware vs table paths)
tern	HW_get_endianness_m13(void);
tern	HW_get_info_m13(void); // fill whole HW_PARAMS_m13 structure

// live CPU monitor: kernel-direct per-core loads & temperatures (Linux /proc/stat + hwmon; macOS Mach; Windows not yet)
// no forked utilities (a fork+exec perturbs the cores measured); one monitor per consumer
typedef struct {
	si4	n_logical; // loads[] length (logical cores)
	si4	n_physical; // temps[] length (physical cores)
	sf8	*loads; // [n_logical] busy fraction [0,1] since the previous read
	sf8	load; // machine mean busy fraction
	sf8	*temps; // [n_physical] degrees Celsius; NAN == no sensor
	sf8	temp; // package temperature (or mean of core temps); NAN == unavailable
	sf8	temp_max; // TjMax: chip's critical temperature, degrees C; NAN == unknown; express thermal policy as a fraction of it
	// internals
	ui8	*prev_busy;
	ui8	*prev_total;
	void	*temp_paths; // platform temperature source state
} HW_CPU_MONITOR_m13;

HW_CPU_MONITOR_m13	*HW_cpu_monitor_open_m13(void);
tern	HW_cpu_monitor_read_m13(HW_CPU_MONITOR_m13 *mon);
void	HW_cpu_monitor_close_m13(HW_CPU_MONITOR_m13 **mon);
tern	HW_memory_usage_m13(sf8 *system_used_fraction, ui8 *process_rss_bytes); // stateless; either arg may be NULL; system fraction uses MemAvailable semantics, process figure is RSS
tern	HW_get_machine_code_m13(void);
tern	HW_get_machine_serial_m13(void);
tern	HW_get_performance_specs_m13(tern get_current);
si1	*HW_get_performance_specs_file_m13(si1 *file);
tern	HW_get_performance_specs_from_file_m13(void);
tern	HW_get_memory_info_m13(void);
tern	HW_init_tables_m13(void);
tern	HW_show_info_m13(void);

// Machine Identity: ONE per computer, read fork-free & unprivileged; raw ids: Linux permanent MAC of fixed PCIe ports,
// macOS platform UUID, Windows SMBIOS UUID. A purpose asks for ids under its own LABEL (HMAC-SHA-256, 8 bytes BE).
// HW_machine_ids_m13(): hardware ids (any-of-N matching); HW_machine_id_m13(): ONE id (Linux: OS-install id fallback)
#define HW_MACHINE_RAW_ID_BYTES_m13	16			// the largest raw identity (the platform UUID); a MAC uses 6
#define HW_MACHINE_ID_FILE_m13		"/etc/machine-id"	// Linux: HW_machine_id_m13()'s fallback (32 hex characters) - never a hardware id
#define HW_MACHINE_IDS_ALL_m13		64			// a max_ids above any real port count: matching kept ids against ALL of a computer's
#define HW_MACHINE_CODE_LABEL_m13	"medlib machine code"	// the machine code's label (HW_PARAMS_m13.machine_code)

typedef struct {
	ui1	bytes[HW_MACHINE_RAW_ID_BYTES_m13];
	si4	n_bytes;
} HW_MACHINE_RAW_ID_m13;

ui8	HW_machine_id_derive_m13(const si1 *label, const ui1 *raw, si4 raw_bytes); // the labelled id of one raw identity (above); 0 == no label or no identity
ui8	HW_machine_id_m13(const si1 *label); // ONE labelled id: smallest of HW_machine_ids_m13()'s; Linux with no fixed port: OS-install id; 0 == none
si4	HW_machine_ids_m13(const si1 *label, ui8 *ids, si4 max_ids); // the HARDWARE ids for a purpose: sorted ascending, each once, the max_ids smallest; the count (0 == no hardware identity)
si4	HW_machine_raw_ids_m13(HW_MACHINE_RAW_ID_m13 *raw_ids, si4 max_raw_ids); // the raw HARDWARE identities, in the order found, each once, the first max_raw_ids; the count

// Prototypes (library internal)
tern	HW_get_current_core_speed_m13();

// Prototypes (library internal)
si4	HW_machine_walk_m13(const si1 *label, ui8 *ids, si4 max_ids, HW_MACHINE_RAW_ID_m13 *raw_ids, si4 max_raw_ids);
si4	HW_machine_walk_add_m13(const ui1 *raw, si4 raw_bytes, const si1 *label, ui8 *ids, si4 max_ids, HW_MACHINE_RAW_ID_m13 *raw_ids, si4 max_raw_ids, si4 n);
#if defined(LINUX_m13)
void	HW_read_cpufreq_m13(si4 n_cpus, sf8 *min_speed, sf8 *max_speed, sf8 *current_speed);
#endif
#if defined(WINDOWS_m13)
tern	HW_smbios_uuid_m13(ui1 *uuid);
#endif



//**********************************************************************************//
//*********************************  General MED  **********************************//
//**********************************************************************************//

// Daylight Change code
typedef union {
	struct {
		si1	code_type; // (DST end / DST Not Observed / DST start) == (-1 / 0 / +1)
		si1	day_of_week; // (No Entry / [Sunday : Saturday]) == (-1 / [0 : 6])
		si1	relative_weekday_of_month; // (No Entry / [First : Fourth] / Last) == (0 / [1 : 4] / 5), as POSIX TZ Mm.w.d (MED 1.0: 6 = last)
		si1	day_of_month; // (No Entry / [1 : 31]) == (0 / [1 : 31])
		si1	month; // (No Entry / [January : December]) == (-1 / [0 : 11])
		si1	hours_of_day; // [-128 : +127] hours relative to 0:00 (midnight)
		si1	reference_time; // (Local / UTC) == (0 / +1)
		si1	shift_minutes; // [-120 : +120] minutes
	};
	si8 value; // 0 indicates DST is not observed, -1 indicates no entry
} DAYLIGHT_TIME_CHANGE_CODE_m13;

typedef struct {
	si1	country[METADATA_RECORDING_LOCATION_BYTES_m13];
	si1	country_acronym_2_letter[3]; // two-letter acronym; (ISO 3166 ALPHA-2)
	si1	country_acronym_3_letter[4]; // three-letter acronym (ISO-3166 ALPHA-3)
	si1	territory[METADATA_RECORDING_LOCATION_BYTES_m13];
	si1	territory_acronym[TIMEZONE_STRING_BYTES_m13];
	si1	standard_timezone[TIMEZONE_STRING_BYTES_m13];
	si1	standard_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13];
	si4	standard_UTC_offset; // seconds
	si1	daylight_timezone[TIMEZONE_STRING_BYTES_m13];
	si1	daylight_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13];
	si8	daylight_time_start_code; // DAYLIGHT_TIME_CHANGE_CODE_m13 - cast to use other fields
	si8	daylight_time_end_code; // DAYLIGHT_TIME_CHANGE_CODE_m13 - cast to use other fields
	si8	daylight_codes_start_date; // onset of rules encoded in daylight codes (in uutc). DTCC_START_DATE_NO_ENTRY (-1) indicates it is the only historical rule for this timezone in the table.
	tern	observe_DST; // machine's daylight observance (G_local_timezone_m13()); G_set_time_constants_m13() rejects a contradicting row
} TIMEZONE_INFO_m13;

typedef struct {
	si1	table_name[METADATA_RECORDING_LOCATION_BYTES_m13];
	si1	alias[METADATA_RECORDING_LOCATION_BYTES_m13];
} TIMEZONE_ALIAS_m13;

typedef struct {
	tern	conditioned;
	si4	n_segs; // == (si4) UNKNOWN_m13 if segment range is unknown, otherwise == number of segments in slice
	si8 	start_time;
	si8 	end_time;
	union { // session-relative (global indexing)
		si8	start_samp_num;
		si8	start_frame_num;
		si8	start_idx; // generic
	};
	union { // session-relative (global indexing)
		si8	end_samp_num;
		si8	end_frame_num;
		si8	end_idx; // generic
	};
	si4 	start_seg_num;
	si4 	end_seg_num;
} SLICE_m13;

typedef struct {
	si8 	start_time;
	si8 	end_time;
	union { // session-relative (global indexing)
		si8	start_samp_num;
		si8	start_frame_num;
		si8	start_idx; // generic
	};
	union { // session-relative (global indexing)
		si8	end_samp_num;
		si8	end_frame_num;
		si8	end_idx; // generic
	};
	si4 	start_seg_num;
	si4 	end_seg_num;
} CONTIGUON_m13;

typedef struct { // times in uutc
	si8	creation;
	si8	access;
	si8	modification;
} FILE_TIMES_m13;

typedef struct { // fields from ipinfo.io
	TIMEZONE_INFO_m13	timezone_info;
	si1			WAN_IPv4_address[IPV4_ADDRESS_BYTES_m13 * 4];
	si1			locality[LOCALITY_BYTES_m13];
	si1			postal_code[POSTAL_CODE_BYTES_m13];
	si1			timezone_description[METADATA_RECORDING_LOCATION_BYTES_m13];
	si1			organization[ORGANIZATION_BYTES_m13];  // ipinfo "org": ASN + operator (empty for private/bogon addresses)
	sf8			latitude;
	sf8			longitude;
} LOCATION_INFO_m13;

typedef struct {
	ui4			source_type; // type code of source channel, or NO_TYPE_CODE_m13 (session level)
	ui8			chan_UID; // VIDEO ONLY: cameras at the same frame rate drop frames independently, so (type, rate) cannot key a video entry
				// time series: UID_NO_ENTRY_m13, N channels at one rate share an entry; key is asymmetric by design
	union {
		sf4		sampling_frequency;
		sf4		frame_rate;
		sf4		rate;
	};
	union {
		si8		n_session_samples;
		si8		n_session_frames;
	};
	struct Sgmt_REC_m13	*Sgmt_recs; // defined below == record header + REC_Sgmt_v11_m13 body (session number of segments in length)
} Sgmt_RECS_ENTRY_m13;

typedef struct { // multiple thread access
	pthread_mutex_t_m13			mutex;
	_Atomic(Sgmt_RECS_ENTRY_m13 *)		entries;
	_Atomic si4				size; // total allocated Sgmt_RECORD_ENTRYs
	_Atomic si4				top_idx; // last non-empty Sgmt_RECORD_ENTRY in list
} Sgmt_RECS_LIST_m13;

typedef struct {
	ui8			UID;
	si1			path[PATH_BYTES_m13]; // path including file system session directory name
	si1			fs_name[NAME_BYTES_m13]; // name from file system
	si1			uh_name[NAME_BYTES_m13]; // name from universal_header (if differs from file system, otherwise empty)
	si8			start_time;
	si8			end_time;
	si4			n_segments; // segments in the session; ALL always mapped (per-channel segs arrays full-length & stable)
	Sgmt_RECS_LIST_m13	*Sgmt_recs_list; // one entry per unique (channel type, rate) - plus channel UID for VIDEO, whose frame indices are per-camera
	si1			index_channel_name[NAME_BYTES_m13]; // contains user specified value if needed, open_session_m13() matches to session channel
	struct CHAN_m13		*index_channel;
	sf8			time_base_factor; // its channels' & videos' time base (metadata section 2): stored time x factor = time in the described units
	si1			time_base_units[TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13];
	tern			time_base_other; // TRUE_m13: not uUTC - its times are not dates or clock times (STR_time_m13() gives them in their units)
	tern			globals_set; // UNKNOWN_m13 = session directory globals NOT established; TRUE_m13 = established for the UID above
				// set by G_session_directory_m13(), cleared by G_proc_globs_clear_session_m13(); tested by FPS_read_m13()
				// (UID test asks a different question: established for ANOTHER session, e.g. a writer's pg has a path but no UID)
} CURRENT_SESSION_m13; // PROC_GLOBS_m13 element

typedef struct {
	sf8			minimum_sampling_frequency;
	sf8			maximum_sampling_frequency;
	sf8			minimum_frame_rate;
	sf8			maximum_frame_rate;
	tern 			sampling_frequencies_vary;
	tern 			frame_rates_vary;
	sf8			index_channel_rate; // index channel's sampling frequency (time series) or frame rate (video), from its STORED segment metadata; RATE_NO_ENTRY_m13 if unresolved
	ui4			index_channel_type; // index channel's type_code (TS_CHAN_TYPE_CODE_m13 / VID_CHAN_TYPE_CODE_m13); 0 if unresolved
	struct CHAN_m13		*minimum_sampling_frequency_channel;
	struct CHAN_m13		*maximum_sampling_frequency_channel;
	struct CHAN_m13		*minimum_frame_rate_channel;
	struct CHAN_m13		*maximum_frame_rate_channel;
} ACTIVE_CHANNELS_m13; // PROC_GLOBS_m13 element

typedef struct {
	// 3-state lifecycle of process-global time constants (from metadata section 3): UNKNOWN_m13 = not yet attempted;
	// FALSE_m13 = attempted, CANNOT be set (e.g. L1 password only): times obfuscated, no retry; TRUE_m13 = set & valid
	_Atomic tern	set;		// atomic so lock-free readers see UNKNOWN or a final value, never a torn write
	_Atomic tern	populating;	// election claim: readers CAS FALSE->TRUE to become the populating thread; losers wait for set != UNKNOWN
	tern 	observe_DST;
	si8	recording_time_offset;
	si4	standard_UTC_offset;
	si1	standard_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13];
	si1	standard_timezone_string[TIMEZONE_STRING_BYTES_m13];
	si1	daylight_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13];
	si1	daylight_timezone_string[TIMEZONE_STRING_BYTES_m13];
	DAYLIGHT_TIME_CHANGE_CODE_m13	daylight_start_code; // si1[8] / si8
	DAYLIGHT_TIME_CHANGE_CODE_m13	daylight_end_code; // si1[8] / si8
	// resolved recording location (from the timezone-table row), seeds metadata section 3; an app's rc value overrides
	si1	country[METADATA_RECORDING_LOCATION_BYTES_m13];
	si1	territory[METADATA_RECORDING_LOCATION_BYTES_m13];
} TIME_CONSTANTS_m13; // PROC_GLOBS_m13 element

typedef struct {
	_Atomic ui4	mmap_block_bytes; // read size for memory mapped files; atomic: lazily cached by concurrent segment-read threads
	// med_rand_w / med_rand_z (seedable PRNG state) are thread-local in medlib_m13.c: one reproducible stream per thread
	_Atomic tern	threading; // TRUE_m13 == thread processing where appropriate (atomic b/c other threads may access)
	tern 		memory_mapping; // set ONCE at G_proc_globs_init_m13(), then read-only: no atomic needed
} PROC_GLOB_MISC_m13; // PROC_GLOBS_m13 element

// All MED File Structures begin with a level header structure
typedef struct LH_m13 { // multiple thread access
	union {
		ui4 		type_code;
		struct {
			si1 	type_string[TYPE_BYTES_m13];
			tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
			tern	names_differ; // file system & universal header name mismatch
		};
	};
	si1					*path; // NULL in proc_globs
	si1					*name; // NULL in proc_globs
	_Atomic(struct LH_m13 *)		parent; // NULL in proc_globs
	_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
	ui8					flags;
	_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
} LH_m13;

// non-standard structure
// required compiler option (gcc, clang): -fms-extensions
// suppress warnings: -Wno-microsoft-anon-tag
#ifdef __cplusplus
typedef struct PROC_GLOBS_m13 { // multiple thread access
	union {
		LH_m13 	header; // in case just want the level header
		struct { // this struct replaces anonymous LH_m13 in C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
					tern	names_differ;
				};
			};
			si1					*path; // NULL in proc_globs
			si1					*name; // NULL in proc_globs
			_Atomic(LH_m13 *)			parent; // NULL in proc_globs
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
 // Password
	PASSWORD_DATA_m13	password_data;
	// establish-once election for password_data, guarding lazy-init in FPS_read_m13() when reads enter from many threads
	// MUST live outside PASSWORD_DATA_m13: G_process_password_data_m13() memsets that whole struct
	_Atomic tern		password_established;	// UNKNOWN = not yet established; FALSE = no decrypt access; TRUE = access; losers wait for != UNKNOWN
	_Atomic tern		password_electing;	// election claim: CAS FALSE->TRUE picks the single populating thread

 // Current Session
	CURRENT_SESSION_m13	current_session;
 // Active Channels
	ACTIVE_CHANNELS_m13	active_channels;
 // Time Constants
	TIME_CONSTANTS_m13	time_constants;
 // Miscellaneous
	PROC_GLOB_MISC_m13	miscellaneous;
	pid_t_m13		_id; // thread or process id (used if LH_m13 unknown [NULL])
	LH_m13			*child; // hierarchy level immediately below these process globals
	_Atomic si4		ref_count; // (atomic: modified by concurrent threads outside list mutex)
	ui8			owner; // process that made it (PROC_process_token_m13()): use by another (a fork's copy) is REFUSED
} PROC_GLOBS_m13;
#else // __cplusplus
typedef struct PROC_GLOBS_m13 {
	union {
		LH_m13	header; // in case just want the level header (parent NULL in PROC_GLOBS_m13)
		LH_m13; // anonymous LH_m13
	};
 // Password
	PASSWORD_DATA_m13	password_data;
	// establish-once election for password_data, guarding lazy-init in FPS_read_m13() when reads enter from many threads
	// MUST live outside PASSWORD_DATA_m13: G_process_password_data_m13() memsets that whole struct
	_Atomic tern		password_established;	// UNKNOWN = not yet established; FALSE = no decrypt access; TRUE = access; losers wait for != UNKNOWN
	_Atomic tern		password_electing;	// election claim: CAS FALSE->TRUE picks the single populating thread

 // Current Session
	CURRENT_SESSION_m13	current_session;
 // Active Channels
	ACTIVE_CHANNELS_m13	active_channels;
 // Time Constants
	TIME_CONSTANTS_m13	time_constants;
 // Miscellaneous
	PROC_GLOB_MISC_m13	miscellaneous;
	pid_t_m13		_id; // thread id (used if LH_m13 unknown [NULL])
	LH_m13			*child; // hierarchy level immediately below these process globals
	_Atomic si4		ref_count; // structures & threads linked to these process globals (atomic: modified outside the list mutex)
	ui8			owner; // process that made it (PROC_process_token_m13()): use by another (a fork's copy) is REFUSED
} PROC_GLOBS_m13;
#endif // standard c

// LH_m13 placement lets a pointer be cast by its type_code: if (lh->type_code == LH_SESS_m13) sess = (SESS_m13 *) lh;

typedef struct {
	pthread_mutex_t_m13			mutex;
	const TIMEZONE_INFO_m13			*timezone_table;
	const TIMEZONE_ALIAS_m13		*country_aliases_table;
	const TIMEZONE_ALIAS_m13		*country_acronym_aliases_table;
	const ui4				**CRC_tables;  // the current (1.1, Castagnoli) polynomial - eager (G_init: CRC of machine code)
	const ui4				**CRC_tables_1_0;  // MED 1.0 (IEEE) read-only leg - LAZY: built on the first 1.0-file validation; most processes never build it
	const ui1				*AES_sbox_table;
	const ui1				*AES_rsbox_table;
	const ui1				*AES_rcon_table;
	const ui4				*SHA_h0_table;
	const ui4				*SHA_k_table;
	const sf8				*CMP_normal_CDF_table;
	const CMP_VDS_THRESHOLD_MAP_ENTRY_m13	*CMP_VDS_threshold_map;
	const sf8				*CMP_log_table;  // COMPUTED entropy-estimator LUT (log2(n)); heap, freed like CRC_tables
	const ui4				*CMP_PANS_tables;  // COMPUTED PANS parametric & cost tables (CMP_PANS_TABLES_m13); freed like CMP_log_table
	NET_PARAMS_m13				NET_params; // parameters for default internet interface
	HW_PARAMS_m13				HW_params;
	FS_CLASS_CACHE_m13			fs_class_cache; // device_id -> FILE_FS_*_m13 (probed lazily; guarded by this struct's mutex)
	const E_STRING_m13			*E_strings_table;
} GLOBAL_TABLES_m13;

typedef struct {
	const si1	*function; // function in which behavior was set
	si4		line; // line at which behavior was set
	ui4		code; // behavior code
} BEHAVIOR_m13;

typedef struct { // single thread access
	pid_t_m13		_id; // thread id
	BEHAVIOR_m13		*behaviors; // current behavior at top of stack (last entry)
	si4			size; // total allocated behaviors
	si4			top_idx; // top of behavior stack
} BEHAVIOR_STACK_m13;

// behavior stacks are thread-local (freed at thread exit by a TSD destructor): present in every thread always


// Exec Function Defines
#define G_add_behavior_m13(code)		G_add_behavior_exec_m13(__FUNCTION__, __LINE__, code) // call with "G_add_behavior_m13(ui4 behavior)" prototype
#define G_pop_behavior_m13()			G_pop_behavior_exec_m13(__FUNCTION__, __LINE__) // call with "G_pop_behavior_m13(ui4 behavior)" prototype
#define G_push_behavior_m13(code)		G_push_behavior_exec_m13(__FUNCTION__, __LINE__, code) // call with "G_push_behavior_m13(ui4 behavior)" prototype
#define G_remove_behavior_m13(code)		G_remove_behavior_exec_m13(__FUNCTION__, __LINE__, code) // call with "G_remove_behavior_m13(ui4 behavior)" prototype
#define G_behavior_stack_reset_m13(code)	G_behavior_stack_reset_exec_m13(__FUNCTION__, __LINE__, code) // call with "G_behavior_stack_reset_m13(ui4 behavior)" prototype
#define G_push_function_m13() 			G_push_function_exec_m13(__FUNCTION__, __LINE__) // call with "G_push_function_m13(void)" prototype
#define G_pop_function_m13()			G_pop_function_exec_m13(__FUNCTION__, __LINE__) // call with "G_pop_function_m13(void)" prototype


typedef struct {
	const si1	*name;
	si4		entry_line;
	si4		return_line;
} FUNCTION_ENTRY_m13;

typedef struct { // single thread access
	pid_t_m13		_id; // thread id
	FUNCTION_ENTRY_m13	*functions;
	si4			size; // total allocated functions
	si4			top_idx; // top of function stack
	// error display state lives in the error snapshot (FT_SNAPSHOT_m13); live stacks are never frozen by errors
} FUNCTION_STACK_m13;

typedef struct { // multiple thread access
	pthread_mutex_t_m13		mutex;
	_Atomic(FUNCTION_STACK_m13 **)	stack_ptrs; // secondary indirection to function stacks
	_Atomic si4			size; // total allocated function_stacks
	_Atomic si4			top_idx; // last non-empty function_stack in list
} FUNCTION_STACK_LIST_m13;

#ifdef FT_DEBUG_m13
// error function stack snapshot: G_set_error_exec_m13() copies the causal thread's & ancestors' stacks for display;
// pops record the error's propagation into the snapshot; live stacks are never modified
#define FT_SNAP_STACKS_m13	16 // maximum thread chain depth
#define FT_SNAP_FRAMES_m13	256 // maximum frames per stack

typedef struct {
	pid_t_m13		_id; // thread id at snapshot
	si4			n_frames;
	si4			unwind_idx; // error propagation recording position (top frame first); -1 == fully unwound
	FUNCTION_ENTRY_m13	frames[FT_SNAP_FRAMES_m13];
} FT_SNAP_STACK_m13;

typedef struct {
	_Atomic tern		active;
	si4			n_stacks;
	FT_SNAP_STACK_m13	stacks[FT_SNAP_STACKS_m13]; // causal thread first, ancestors follow
} FT_SNAPSHOT_m13;
#endif  // FT_DEBUG_m13

typedef struct { // multiple thread access
	pthread_mutex_t_m13		mutex;
	_Atomic(PROC_GLOBS_m13 **)	proc_globs_ptrs; // secondary indirection to process globals
	_Atomic si4			size; // total allocated proc_globs
	_Atomic si4			top_idx; // last non-empty function_stack in list
} PROC_GLOBS_LIST_m13;

typedef struct FLOCK_ENTRY_m13 { // multiple thread access (tagged: forward referenced by FILE_m13)
	_Atomic ui8		file_id; // from FILE_id_m13()
	isem_t_m13		read_cnt; // ownership or number of processes currently reading file
	_Atomic ui4		open_cnt; // number of processes that have file open
	_Atomic ui4		write_depth; // reentrant write lock depth (auto-locking writes inside explicit write-locked spans); owning thread only
	pthread_mutex_t_m13	os_mutex; // serializes os lock state transitions (multiprocess locking)
	si4			os_fd; // dedicated descriptor holding the os lock (duplicated => user closes cannot drop it); -1 == none
	_Atomic si1		os_lock_state; // this process's os lock: FLOCK_OS_NONE/SHARED/EXCLUSIVE_m13
	ui1			pad_bytes[3]; // future use (bytes will be there anyway)
} FLOCK_ENTRY_m13;

typedef struct { // multiple thread access
	pthread_mutex_t_m13		mutex;
	_Atomic(FLOCK_ENTRY_m13	**)	lock_ptrs; // secondary indirection to FLOCK_ENTRY_m13 *
	_Atomic si4			size; // total allocated locks
	_Atomic si4			top_idx; // last non-empty lock in list
} FLOCK_LIST_m13;

#define FLOCK_HELD_SLOTS_m13	16

typedef struct { // single thread access (thread-local read-lock bookkeeping)
	FLOCK_ENTRY_m13	*entry; // NULL == empty slot
	ui8		file_id; // validates entry (slot is stale if entry was reused for another file)
	si4		count; // read locks held on entry by this thread
} FLOCK_HELD_READS_m13;

typedef struct { // multiple thread access
	_Atomic(void *)		address;
	_Atomic ui8		requested_bytes;
	_Atomic ui8		actual_bytes; // actual bytes allocated => may be more than were requested
	const si1		*alloc_function;
	const si1		*free_function;
	si4			alloc_line;
	si4			free_line;
	pid_t_m13		alloc_thread_id;
	si1			alloc_thread_name[THREAD_NAME_BYTES_m13];
	pid_t_m13		free_thread_id;
	si1			free_thread_name[THREAD_NAME_BYTES_m13];
	_Atomic tern		quarantined; // block is HELD by the quarantine: this entry must not be recycled while set
} AT_ENTRY_m13;

typedef struct { // multiple thread access
	pthread_mutex_t_m13		mutex;
	_Atomic(AT_ENTRY_m13 *)		entries; // no secondary indirection
	_Atomic si8			size; // total allocated entries
	_Atomic si4			top_idx; // last non-empty entry in list
} AT_LIST_m13; // global

// THREAD_ENTRY_m13 states: a launched job's entry ends when its thread is joined (joinable) or exits (detached)
#define PROC_ENTRY_FREE_m13		((ui1) 0)
#define PROC_ENTRY_RESERVED_m13		((ui1) 1) // launched, not yet started (no OS id)
#define PROC_ENTRY_LIVE_m13		((ui1) 2)
#define PROC_ENTRY_ENDED_m13		((ui1) 3) // a joinable thread that has exited: its handle kept until it is joined
#define PROC_ENTRY_JOINING_m13		((ui1) 4) // being joined (one joiner)























typedef struct {
	si1		path[PATH_BYTES_m13];
	si1		name[NAME_BYTES_m13];
	ui1		version_major;
	ui1		version_minor;
	FILE_TIMES_m13	file_times;
} APP_INFO_m13;

typedef struct {
	pthread_mutex_t_m13	mutex;
	_Atomic ui1		value;
} TEST_BYTE_m13; // global byte to check pointer for readability (global ensures volatility, mutex prevents concurrent usage)

// cloud service registration (G_cloud_service_m13(); used by cp_m13()/mv_m13()/rm_m13() on cloud paths)
// "cloud://bucket/path" is service-agnostic (resolves to the registered service); "gs://" & "s3://" must match it
#define CLOUD_SERVICE_NONE_m13		((si4) 0) // no cloud service registered (cloud paths error)
#define CLOUD_SERVICE_GCS_m13		((si4) 1) // Google Cloud Storage (gsutil; "gs://" paths)
#define CLOUD_SERVICE_AWS_m13		((si4) 2) // Amazon S3 (aws cli; "s3://" paths)
#define CLOUD_SERVICE_AGNOSTIC_m13	((si4) -1) // a "cloud://" path: whatever service is registered

typedef struct {
	si1				cwd[PATH_BYTES_m13]; // current working directory (getcwd_m13() refreshes it on every call)
	si1				temp_dir[PATH_BYTES_m13]; // system temp directory (periodically auto-cleared)
	si1				temp_file[PATH_BYTES_m13]; // full path to temp file; not thread safe: use tempnam_m13() or tempfile_m13() when threaded
	ui4				file_creation_umask;
	pid_t_m13			main_id;  // process thread id (not necessarily same as process id)
	pthread_mutex_t_m13		update_mutex;
	tern				threading; // global default, used to set process globals default
	tern				memory_mapping; // global default, used to set process globals default
	si1				file_lock_mode; // enable global file locking
	tern				file_lock_multiprocess; // extend locks across concurrent library instances (os level locks; see Files section)
	const si1			*file_lock_timeout; // blocking timeout (as string)  [nap_m13() form]
	ui4				CRC_mode;
	tern				access_times; // record times of each structure & file access
	tern				write_sorted_records; // if records unsorted, re-write after sorting
	tern				write_corrected_headers; // files closed without header update may have n_entries == 0: TRUE_m13 writes the corrected header
	tern				update_file_system_names; // session/channel renamed in the file system: open renames lower files & directories; FALSE_m13: opens change nothing
	tern				update_header_names; // file system name differs from universal header: update headers (needs update_file_system_names TRUE_m13)
	tern				update_MED_version; // if file MED version is not current, update affected files
	si1				update_L3_password[MAX_PASSWORD_STRING_BYTES_m13]; // L3 password for the schema 0->1 re-key of an ENCRYPTED session on version update; empty: unencrypted only
	tern				file_confirm; // confirmed writes: UNKNOWN_m13 network file systems, TRUE_m13 every file, FALSE_m13 none
	si4				file_confirm_cap_secs; // ... turned off when a file's oldest unconfirmed byte is older than this
	tern				video_pcrc; // NO LONGER CONSULTED: video pcrc is unconditional (no other per-block integrity); kept so old rc files load
	tern				write_CSigs; // write CSig (attestation) records at custody events (close, conversion, transfer, archive, repair, rekey; see DGST module & REC_write_CSig_m13())
	si8				CSig_reread_max_bytes; // dirty/unusable digest stream fallback policy: files at or below this size are re-read (DGST_file_m13()), larger files skip with a warning
	tern				session_key_cache; // cache derived session keys in the OS key store (skips the KDF); a supplied password validates a hit by fingerprint
	si4				session_key_cache_timeout; // cached session key lifetime, seconds (hard-capped at GLOBALS_SESSION_KEY_CACHE_TIMEOUT_MAX_m13 == 2 h)
	si1				priority_ceiling; // rc "Priority Ceiling": PROC_CEILING_*_m13
	si4				role_priority[PROC_N_ROLES_m13]; // the process's PRIORITY POLICY: a tier per PROC_ROLE_*_m13; NORMAL at init, READ at HIGH
	_Atomic tern			priority_clamped; // a requested raise was clamped to what this host can deliver (Linux: no CAP_SYS_NICE / RLIMIT_NICE)
	_Atomic tern			idle_class; // a caller ran in the IDLE scheduling class without the grant to leave it (said once)
	_Atomic tern			no_ipv6_said; // TR_listen_m13(): this host has no IPv6 stack (listening on IPv4 only) - said once
	PROC_SCHED_m13			sched[PROC_N_CLASSES_m13]; // the scheduler's per-class verdicts
	ui1				new_password_required_classes; // OPT-IN creation-time composition rule (bitmask of PW_CLASS_*_m13); 0 == none; reads never consult it
	ui1				new_password_min_classes; // OPT-IN: at least N of the 4 categories present (0 == off); AND-ed with new_password_required_classes
	si4				cloud_service; // CLOUD_SERVICE_*_m13: set once via G_cloud_service_m13() (rc "Cloud Service Provider")
	si1				cloud_utilities_directory[PATH_BYTES_m13]; // where the service's tools live (gsutil / aws); empty + cloud path => error, never a PATH lookup
	RC_PROMPT_m13			rc_prompt; // the app's prompt for an rc "PROMPT" value (RC_set_prompt_m13()); NULL == the terminal
	void				*rc_prompt_context; // passed back to rc_prompt
	tern				enforce_recommended_protection; // recommended protections are MINIMUMS: anything but FALSE_m13 enforces
							// a password hint containing one of the session's passwords is REFUSED (G_generate_password_data_m13());
							// FALSE_m13: kept with a warning (demo files carry such hints). Set from rc "Enforce Recommended Protection" via
							// G_set_enforce_recommended_protection_m13(); WRT_create_session_m13() sets it from its kdf_enforce_recommended
	TEST_BYTE_m13			test_byte;
	_Atomic tern			suspend_stacks;
	tern				exit_backstop; // at exit, print an error nobody cleared (PROC_exit_backstop_m13()); a host owning its errors per call sets FALSE_m13
	tern				reraise_signals; // rc "Re-raise Fatal Signals": the signal trap ends the process by the signal (its own exit status & a core); else a quiet exit (E_SIG_m13)
} GLOBAL_MISC_m13;

// THE PROCESS the library's state belongs to: a forked child is as if from scratch & REFUSES what another opened.
// Linux: a MADV_WIPEONFORK page is zeroed in every child; elsewhere (macOS, Linux < 4.14) the stored pid is compared,
// getpid() (a recycled pid can match). PROC_fork_check_m13() reads it before every library lock & use of thread-locals
#define PROC_FORK_SETUP_BIT_m13		((ui8) 1 << 63) // in PROC_PROCESS_m13.state: the pid in the low bits is resetting (a grandchild forked meanwhile resets for itself)
#define G_FOREIGN_SESSION_m13		((si4) 0) // G_foreign_m13()'s kinds - what another process made, each refused with its own remedy:
#define G_FOREIGN_WRITER_m13		((si4) 1) // a write session (WRT_create_session_m13())
#define G_FOREIGN_VID_SERVER_m13	((si4) 2) // a video server (VID_server_start_m13())
#define G_FOREIGN_VID_READER_m13	((si4) 3) // a video reader (VID_reader_open_m13())
#define G_FOREIGN_VID_MUX_m13		((si4) 4) // a video muxer (VID_mux_open_m13(), VID_mux_open_fps_m13())
#define G_FOREIGN_JOB_m13		((si4) 5) // a launched job (PAR_launch_m13())
#define G_FOREIGN_SESSION_MESSAGE_m13	"this session was opened in another process; open it in this one (e.g. in the Pool's initializer)"
#define G_FOREIGN_WRITER_MESSAGE_m13	"this writer was created in another process; a forked process cannot write through it (its writer threads are that process's) - create a session of its own, at another path, in this one"
#define G_FOREIGN_VID_SERVER_MESSAGE_m13	"this video server was started in another process (its threads & sockets are that process's); start one in this process"
#define G_FOREIGN_VID_READER_MESSAGE_m13	"this video reader was opened in another process (it shares that process's file offset); open the file again in this one"
#define G_FOREIGN_VID_MUX_MESSAGE_m13	"this video muxer was opened in another process (it shares that process's file); a forked process cannot write through it"
#define G_FOREIGN_JOB_MESSAGE_m13	"this job was launched in another process (its thread is that process's); it cannot be waited for in this one"
typedef struct {
	_Atomic ui8	state;	// 0: not set up in this process (fresh, or wiped by a fork); a pid: set up; a pid | PROC_FORK_SETUP_BIT_m13: that process is resetting
	_Atomic ui8	token;	// this process's IDENTITY, recorded by what it opens; another token's object is FOREIGN (G_foreign_m13())
} PROC_PROCESS_m13;

typedef struct CMP_BUFFER_DEPOT_m13 CMP_BUFFER_DEPOT_m13;  // forward decl (full def in the CMP section); GLOBALS holds only a pointer
typedef struct TR_ONE_SHOT_CACHE_m13 TR_ONE_SHOT_CACHE_m13;  // forward decl (full def in the TR section); GLOBALS holds only a pointer

typedef struct {
	pthread_mutex_t_m13		mutex;
// Application Info
	APP_INFO_m13			*app_info;
// Tables
	GLOBAL_TABLES_m13		*tables;
// Behavior Stacks (thread local)
// Function Stacks (thread local)
	FUNCTION_STACK_LIST_m13		*function_stack_list;
// Process Globals (thread local)
	PROC_GLOBS_LIST_m13		*proc_globs_list;
// File Locking (global)
	FLOCK_LIST_m13			*file_lock_list;
// Allocation Tracking (global)
	THREAD_LIST_m13			*thread_list;
// the worker pool (on the heap: an abandoned pool outlives the globals)
	PROC_POOL_m13			*pool;
// Allocation Tracking (global)
	AT_LIST_m13			*AT_list;
// CMP Buffer Depot (global checkout/return pool of locked, page-aligned scratch bundles)
	CMP_BUFFER_DEPOT_m13		*CMP_buffer_depot;
// TR one-shot nonces seen (global: a replay is refused whichever connection it arrives on)
	TR_ONE_SHOT_CACHE_m13		*TR_one_shot_cache;
// Record Filters (global default)
	si4 				*record_filters; // signed, "NULL terminated" array version of MED record type codes to include or exclude when reading records.
						  // The terminal entry is NO_TYPE_CODE_m13 (== zero). NULL or no filter codes includes all records (== no filters).
						  // filter modes: match positive: include
						  //		 match negative: exclude
						  //		 no match:
						  //			all filters positive: exclude
						  //			else: include
						  // Note: as type codes are composed of ascii bytes values (< 0x80), it is always possible to make them negative without promotion.
// Behavior
	BEHAVIOR_m13			default_behavior;
// Error
	ERROR_m13			error; // the ROOT task's causal error (the process's) - & its isem is the exit gate
	E_TASK_TABLE_m13		tasks; // every task's error but the root's
// Miscellaneous
	GLOBAL_MISC_m13			miscellaneous;
} GLOBALS_m13;

// SCHEMA 1 SLOT STRUCTURES: natural alignment, no packing (every slot position is even, asserted below)
typedef struct {
	si1	tag[4];				// CRYPTO_CTL_TAG_m13 "CRYP"
	ui1	version;			// CRYPTO_CTL_VERSION_m13
	ui1	mode;				// CRYPTO_MODE_*
	ui1	n_slots;			// enabled slots in the header (information: a reader walks the positions)
	ui1	flags;				// reserved: zero
} UH_CRYPTO_CTL_m13;

typedef struct {
	ui1	wrap_nonce[UH_SLOT_WRAP_NONCE_BYTES_m13];	// fresh CSPRNG on EVERY write, folded into the KEK (§3.2)
	si1	level;					// the level this slot yields
	ui1	key_source;				// KEY_SRC_*: the CLASS of credential, never a device or an algorithm
	ui1	flags;					// UH_SLOT_ENABLED_m13
	ui2	exponent_or_key_id;			// kdf_exponent (a password slot), key_id (a keypair slot) or the level above (a chain slot)
} UH_SLOT_HDR_m13;

typedef struct {
	UH_SLOT_HDR_m13	hdr;
	ui1		wrap[CRYPTO_K_BYTES_m13];		// AES-256-CTR(KEK, K_L)
} UH_PW_SLOT_m13;

typedef struct {
	UH_SLOT_HDR_m13	hdr;
	ui1		wrap[CRYPTO_K_BYTES_m13 + 64];	// AES-256-CTR(KEK, K_L || pw_L): the fold (the 64 is the password cap, PASSWORD_BYTES_m13)
} UH_CHAIN_P_SLOT_m13;

typedef struct {
	UH_SLOT_HDR_m13	hdr;
	ui1		wrap[CRYPTO_K_BYTES_m13];		// AES-256-CTR(KEK, K_L)
} UH_CHAIN_K_SLOT_m13;

typedef struct {
	UH_SLOT_HDR_m13	hdr;
	ui1		ephemeral_public_key[32];		// the sealed box's ephemeral X25519 public key (its nonce too)
	ui1		wrap[CRYPTO_K_BYTES_m13];		// K_L wrapped under the KEK the box secret yields (see XEC_seal_secret_m13())
} UH_KEYPAIR_SLOT_m13;
typedef struct {	// 8 bytes, metadata section 1 @2880 (spec §8.1 anchor_info): which of the anchor holder's keys sealed this session's anchor slot
	ui2		x25519_key_ID;			// the X25519 public key's id: G_anchor_key_ID_m13()
	ui2		kem_key_ID;			// the ML-KEM public key's id (0 unless the slot is HYBRID): G_anchor_kem_key_ID_m13()
	ui1		reserved[4];			// zero
} MD_ANCHOR_INFO_m13;
typedef struct {	// 1096 bytes, metadata section 1 @3072 & @4168: a hybrid grant's ML-KEM-768 ciphertext & the grantee's key ids (zero when no grant)
	ui1			kem_ciphertext[1088];	// FIPS 203 ML-KEM-768 ciphertext to the grantee's encapsulation key (== MLKEM_CIPHERTEXT_BYTES_m13)
	MD_ANCHOR_INFO_m13	ids;			// the grantee's X25519 & ML-KEM key ids (the slot's ui2 is the X25519 id)
} MD_GRANT_BLOCK_m13;
typedef struct {	// 8 bytes, metadata section 1 @2960: the observed content profile's head
	union {
		ui4		type_code;		// MD_PROFILE_TYPE_CODE_m13 ("PROF")
		struct {
			si1	type_string[TYPE_BYTES_m13];
			ui1	version;		// MD_PROFILE_VERSION_m13
			ui1	n_entries;		// the TRUE count of record types: > METADATA_CONTENT_PROFILE_ENTRIES_m13, the lowest-risk tail was dropped
			ui1	verdicts;		// consistency (bits 0-1) | exposure (bits 2-3); bits 4-7 zero
		};
	};
} MD_PROFILE_HEAD_m13;
typedef struct {	// 8 bytes each, in descending risk order: one record type of the segment
	union {
		ui4		type_code;		// REC_Note_TYPE_CODE_m13 &c.
		struct {
			si1	type_string[TYPE_BYTES_m13];	// "Note": printable straight from the section
			si1	min_level;		// +1 ENCODED: 0 == unknown, 1 == unencrypted (LEVEL_0)
			si1	max_level;		// +1 ENCODED
			ui1	flags;			// MD_PROF_FL_*
		};
	};
} MD_PROFILE_ENTRY_m13;

// Universal Header Structure
typedef struct {
 // start robust mode region
	ui4		header_CRC; // CRC of the universal header after this field
	ui4		body_CRC; // CRC of the entire file after the universal header
	union { // "segment_end_time" used in code when that is it's meaning, for clarity
			si8	file_end_time;
			si8	segment_end_time;
	};
	// file_start_time / file_end_time are TRUE TO THE FILE: whole segment for time series & record files,
	// own span for sub-segment files (video data files, .vidx/.vmet): never read segment bounds from a video UH
	si8		n_entries;
	ui4		maximum_entry_size;
 // end robust mode region
	si4		segment_number;
	union {
		ui4		type_code;
		struct {
			si1	type_string[TYPE_BYTES_m13];
			ui1	MED_version_major;
			ui1	MED_version_minor;
			ui1	byte_order_code;
		};
	};
	si8		session_start_time;
	union { // "segment_start_time" used in code when that is it's meaning, for clarity
			si8	file_start_time;
			si8	segment_start_time;
	};
	si1		session_name[NAME_BYTES_m13]; // utf8[63], base name only, no extension
	si1		channel_name[NAME_BYTES_m13]; // utf8[63], base name only, no extension
	// CRYPTO RUN A, 568-823: slot table control header & slots; mode-P & mode-K names are anonymous, schema-0 view is
	// behind schema0_a (old names don't compile: spec §11). Live member: MED_version -> crypto_schema -> crypto_ctl.mode
	union {
		struct {  // mode P
			UH_CRYPTO_CTL_m13	crypto_ctl;
			UH_CHAIN_P_SLOT_m13	chain_l2;	// K_2 || pw_2 under the next present level above (K_3)
			UH_CHAIN_P_SLOT_m13	chain_l1;	// K_1 || pw_1 under the next present level above
			UH_PW_SLOT_m13		pw_l1;		// K_1 under the level-1 password
		};
		struct {  // mode K (the control header is the mode-P one: same bytes)
			ui1			crypto_ctl_k_[UH_CRYPTO_CTL_BYTES_m13];
			UH_CHAIN_K_SLOT_m13	kchain_l2;	// K_2 under K_3
			UH_CHAIN_K_SLOT_m13	kchain_l1;	// K_1 under K_2
			UH_KEYPAIR_SLOT_m13	grant_1;
			UH_KEYPAIR_SLOT_m13	grant_2;
			ui1			crypto_a_reserved[24];	// 800-823: zero
		};
		struct {  // schema 0 (MED 1.0 & early 1.1 writers): read-only, upgraded in place
			ui1	supplementary_protected_region[UH_SUPPLEMENTARY_PROTECTED_REGION_BYTES_m13]; // the MED 1.0 anonymized subject ID (moved to metadata section 1 in 1.1)
			ui1	anchor_escrow_field[ANCHOR_ESCROW_FIELD_BYTES_m13]; // the draft's anchor box (final 48 bytes of the 1.0 region): retired
		} schema0_a;
	};
	ui8		session_UID; // session UID of originating data set
	ui8		channel_UID; // channel UID of originating data set
	ui8		segment_UID; // segment UID of originating data set
	ui8		file_UID; // unique to current file
	ui8		provenance_UID; // file UID of originating file
	// 864-911: the level-2 password slot (run B) & the KDF salt extension; MED 1.0's three validation fields behind schema0_b
	union {
		struct {
			UH_PW_SLOT_m13	pw_l2;			// K_2 under the level-2 password (mode P)
			ui1		kdf_salt_extension[CRYPTO_KDF_SALT_EXTENSION_BYTES_m13]; // KDF salt = session UID then this (128 bits total); random per session
		};
		struct {
			ui1	level_1_password_validation_field[PASSWORD_VALIDATION_FIELD_BYTES_m13];
			ui1	level_2_password_validation_field[PASSWORD_VALIDATION_FIELD_BYTES_m13];
			ui1	level_3_password_validation_field[PASSWORD_VALIDATION_FIELD_BYTES_m13];
		} schema0_b;
	};
	ui4		video_data_file_number; // MED 1.1 and above
	tern		live; // file currently being generated, MED 1.1 and above
	tern		ordered; // MED 1.1 and above
	si1		metadata_section_2_encryption;		// metadata section 2 (see the encryption-byte block in the offset defines)
	si1		metadata_section_3_encryption;		// metadata section 3
	si1		time_series_data_encryption;		// time series data
	si1		video_data_encryption;			// video data
	si1		encryption_reserved[2];			// reserved for future encryptable regions
	ui1		crypto_schema; // password validation & key derivation schema (zero in a MED 1.0 header == CRYPTO_SCHEMA_LEGACY_m13, read-only)
	ui1		CRC_ID; // which CRC family this file's checksums use: 0 == CRC-32C, the MED standard (see UH_CRC_ID_CRC32C_m13)
	UH_PW_SLOT_m13	pw_l3;			// 926: K_3 under the level-3 password (mode P; run C)
	ui1		verifier[UH_VERIFIER_BYTES_m13]; // 966: HMAC(K_1, "MED validate")[0:16] - one per session; zero when no credential is enrolled
	ui1		reserved[UH_RESERVED_BYTES_m13]; // 982-1015: zero
	si8		lib_mod_time; // uutc: fs modification time at the library's last write; LAST field (8-aligned at 1016) so kdf_exponent[] can grow
} UH_m13;

// universal header layout (compile-time; see LAYOUT_*_m13 note)
LAYOUT_SIZE_m13(UH_m13, UH_BYTES_m13);
LAYOUT_FIELD_m13(UH_m13, header_CRC, UH_HEADER_CRC_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, body_CRC, UH_BODY_CRC_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, file_end_time, UH_FILE_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, n_entries, UH_NUMBER_OF_ENTRIES_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, maximum_entry_size, UH_MAXIMUM_ENTRY_SIZE_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, segment_number, UH_SEGMENT_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, type_string, UH_TYPE_STR_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, type_code, UH_TYPE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, MED_version_major, UH_MED_VERSION_MAJOR_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, MED_version_minor, UH_MED_VERSION_MINOR_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, byte_order_code, UH_BYTE_ORDER_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, session_start_time, UH_SESSION_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, file_start_time, UH_FILE_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, session_name, UH_SESSION_NAME_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, channel_name, UH_CHANNEL_NAME_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, schema0_a.supplementary_protected_region, UH_SUPPLEMENTARY_PROTECTED_REGION_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, schema0_a.anchor_escrow_field, UH_ANCHOR_ESCROW_FIELD_OFFSET_m13);
// schema 1: the slot table - sizes first (sizeof == the byte count: no padding), then every position of both modes
LAYOUT_SIZE_m13(UH_CRYPTO_CTL_m13, UH_CRYPTO_CTL_BYTES_m13);
LAYOUT_SIZE_m13(UH_SLOT_HDR_m13, UH_SLOT_HDR_BYTES_m13);
LAYOUT_SIZE_m13(UH_PW_SLOT_m13, UH_PW_SLOT_BYTES_m13);
LAYOUT_SIZE_m13(UH_CHAIN_P_SLOT_m13, UH_CHAIN_P_SLOT_BYTES_m13);
LAYOUT_SIZE_m13(UH_CHAIN_K_SLOT_m13, UH_CHAIN_K_SLOT_BYTES_m13);
LAYOUT_SIZE_m13(UH_KEYPAIR_SLOT_m13, UH_KEYPAIR_SLOT_BYTES_m13);
LAYOUT_ASSERT_m13(_Alignof(UH_SLOT_HDR_m13) == 2 && _Alignof(UH_PW_SLOT_m13) == 2 && _Alignof(UH_CHAIN_P_SLOT_m13) == 2 && _Alignof(UH_CHAIN_K_SLOT_m13) == 2 && _Alignof(UH_KEYPAIR_SLOT_m13) == 2 && _Alignof(MD_ANCHOR_INFO_m13) == 2 && _Alignof(UH_CRYPTO_CTL_m13) == 1, "slot structs: natural 2-byte alignment (their ui2 fields)");
LAYOUT_ASSERT_m13(UH_CHAIN_L2_SLOT_OFFSET_m13 % 2 == 0 && UH_CHAIN_L1_SLOT_OFFSET_m13 % 2 == 0 && UH_PW_L1_SLOT_OFFSET_m13 % 2 == 0 && UH_PW_L2_SLOT_OFFSET_m13 % 2 == 0 && UH_PW_L3_SLOT_OFFSET_m13 % 2 == 0 &&
		  UH_KCHAIN_L2_SLOT_OFFSET_m13 % 2 == 0 && UH_KCHAIN_L1_SLOT_OFFSET_m13 % 2 == 0 && UH_GRANT_1_SLOT_OFFSET_m13 % 2 == 0 && UH_GRANT_2_SLOT_OFFSET_m13 % 2 == 0 && UH_VERIFIER_OFFSET_m13 % 2 == 0, "every universal header slot offset is even");
LAYOUT_FIELD_m13(UH_m13, crypto_ctl, UH_CRYPTO_CTL_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, chain_l2, UH_CHAIN_L2_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, chain_l1, UH_CHAIN_L1_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, pw_l1, UH_PW_L1_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, kchain_l2, UH_KCHAIN_L2_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, kchain_l1, UH_KCHAIN_L1_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, grant_1, UH_GRANT_1_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, grant_2, UH_GRANT_2_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, crypto_a_reserved, 800);
LAYOUT_FIELD_m13(UH_m13, session_UID, UH_SESSION_UID_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, channel_UID, UH_CHANNEL_UID_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, segment_UID, UH_SEGMENT_UID_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, file_UID, UH_FILE_UID_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, provenance_UID, UH_PROVENANCE_UID_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, schema0_b.level_1_password_validation_field, UH_LEVEL_1_PASSWORD_VALIDATION_FIELD_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, schema0_b.level_2_password_validation_field, UH_LEVEL_2_PASSWORD_VALIDATION_FIELD_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, schema0_b.level_3_password_validation_field, UH_LEVEL_3_PASSWORD_VALIDATION_FIELD_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, pw_l2, UH_PW_L2_SLOT_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, kdf_salt_extension, UH_KDF_SALT_EXTENSION_OFFSET_m13);
LAYOUT_ASSERT_m13(CRYPTO_KDF_SALT_EXTENSION_BYTES_m13 == UID_BYTES_m13, "kdf_salt_extension is generated by G_generate_UID_m13() (reserved alignment-recovery patterns excluded) & must stay one UID wide");
LAYOUT_ASSERT_m13(UH_PW_L2_SLOT_OFFSET_m13 + UH_PW_SLOT_BYTES_m13 == UH_KDF_SALT_EXTENSION_OFFSET_m13 && UH_KDF_SALT_EXTENSION_OFFSET_m13 + CRYPTO_KDF_SALT_EXTENSION_BYTES_m13 == UH_VIDEO_DATA_FILE_NUMBER_OFFSET_m13, "pw_l2 | salt | the fixed fields: no hole");
LAYOUT_FIELD_m13(UH_m13, video_data_file_number, UH_VIDEO_DATA_FILE_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, live, UH_LIVE_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, ordered, UH_ORDERED_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, metadata_section_2_encryption, UH_METADATA_SECTION_2_ENCRYPTION_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, metadata_section_3_encryption, UH_METADATA_SECTION_3_ENCRYPTION_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, time_series_data_encryption, UH_TIME_SERIES_DATA_ENCRYPTION_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, video_data_encryption, UH_VIDEO_DATA_ENCRYPTION_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, encryption_reserved, UH_ENCRYPTION_RESERVED_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, crypto_schema, UH_CRYPTO_SCHEMA_OFFSET_m13);
LAYOUT_FIELD_m13(UH_m13, CRC_ID, UH_CRC_ID_OFFSET_m13);
LAYOUT_ASSERT_m13(UH_CRC_ID_OFFSET_m13 < 968, "every field a reader takes from any header lies in MED 1.0's protected zeros (912-967)");
LAYOUT_FIELD_m13(UH_m13, pw_l3, UH_PW_L3_SLOT_OFFSET_m13);
LAYOUT_ASSERT_m13(UH_CRC_ID_OFFSET_m13 + 1 == UH_PW_L3_SLOT_OFFSET_m13, "run C follows CRC_ID: no hole");
LAYOUT_FIELD_m13(UH_m13, verifier, UH_VERIFIER_OFFSET_m13);
LAYOUT_ASSERT_m13(UH_PW_L3_SLOT_OFFSET_m13 + UH_PW_SLOT_BYTES_m13 == UH_VERIFIER_OFFSET_m13, "the verifier follows pw_l3: no hole");
LAYOUT_FIELD_m13(UH_m13, reserved, UH_RESERVED_OFFSET_m13);
LAYOUT_ASSERT_m13(UH_VERIFIER_OFFSET_m13 + UH_VERIFIER_BYTES_m13 == UH_RESERVED_OFFSET_m13 && UH_RESERVED_OFFSET_m13 + UH_RESERVED_BYTES_m13 == UH_LIB_MOD_TIME_OFFSET_m13, "the reserve between the verifier & lib_mod_time: no hole");
LAYOUT_ASSERT_m13(UH_CRYPTO_RUN_B_OFFSET_m13 == UH_PW_L2_SLOT_OFFSET_m13 && UH_CRYPTO_RUN_B_BYTES_m13 == UH_PW_SLOT_BYTES_m13 && UH_CRYPTO_RUN_C_OFFSET_m13 == UH_PW_L3_SLOT_OFFSET_m13 && UH_CRYPTO_RUN_C_BYTES_m13 == UH_PW_SLOT_BYTES_m13 &&
		  UH_CRYPTO_RUN_D_OFFSET_m13 == UH_VERIFIER_OFFSET_m13 && UH_CRYPTO_RUN_D_OFFSET_m13 + UH_CRYPTO_RUN_D_BYTES_m13 == UH_LIB_MOD_TIME_OFFSET_m13, "the runs: B = pw_l2, C = pw_l3, D = the verifier & the reserve");
LAYOUT_FIELD_m13(UH_m13, lib_mod_time, UH_LIB_MOD_TIME_OFFSET_m13);
// slot header's two-byte little-endian field, read & written without an aligned access

// Metadata Structures
typedef struct {
	si1	level_1_password_hint[PASSWORD_HINT_BYTES_m13];
	si1	level_2_password_hint[PASSWORD_HINT_BYTES_m13];
	si1	anonymized_subject_ID[METADATA_ANONYMIZED_SUBJECT_ID_BYTES_m13]; // utf8[63], MED 1.1 & above (moved from universal header)
	ui1			anchor_kem_ciphertext[METADATA_ANCHOR_KEM_CIPHERTEXT_BYTES_m13]; // 1792: FIPS 203 ML-KEM-768 ciphertext (zeros unless HYBRID); in EVERY metadata file: any subset is anchor-recoverable
	MD_ANCHOR_INFO_m13	anchor_info;	// 2880: the anchor holder's public key ids (which keys sealed this session)
	UH_KEYPAIR_SLOT_m13	anchor;		// 2888: THE RECOVERY ANCHOR (spec §6) - K_3 sealed to the anchor holder; all-zero when none was armed
	union {
		ui1		content_profile[METADATA_CONTENT_PROFILE_BYTES_m13]; // 2960: the observed content profile (spec section 8)
		struct {
			MD_PROFILE_HEAD_m13	profile_head;
			MD_PROFILE_ENTRY_m13	profile_entry[METADATA_CONTENT_PROFILE_ENTRIES_m13];
		};
	};
	MD_GRANT_BLOCK_m13	grant[2];	// 3072, 4168: the hybrid grants' ciphertexts (grant[0] = UH grant_1, grant[1] = UH grant_2)
	ui1			grant_reserved[METADATA_GRANT_RESERVED_BYTES_m13]; // 5264: zero
} METADATA_SECTION_1_m13;

typedef struct {
 // channel type independent fields
	si1	session_description[METADATA_SESSION_DESCRIPTION_BYTES_m13]; // utf8[511]
	si1	channel_description[METADATA_CHANNEL_DESCRIPTION_BYTES_m13]; // utf8[255]
	si1	segment_description[METADATA_SEGMENT_DESCRIPTION_BYTES_m13]; // utf8[255]
	si1	equipment_description[METADATA_EQUIPMENT_DESCRIPTION_BYTES_m13]; // utf8[510]
	si4	acquisition_channel_number;
 // channel type specific fields
	si1	reference_description[TS_METADATA_REFERENCE_DESCRIPTION_BYTES_m13]; // utf8[255]
	sf8	sampling_frequency;
	sf8	low_frequency_filter_setting;
	sf8	high_frequency_filter_setting;
	sf8	line_filter_frequency_setting;	// line filtering applied OUTSIDE the library (any mechanism); library-applied: CMP_BF_LINE_NOISE_FILTERED_m13
	sf8	power_line_frequency;		// mains fundamental in the recording environment (harmonics implied; renamed from AC_line_frequency)
	sf8	amplitude_units_conversion_factor;
	si1	amplitude_units_description[TS_METADATA_AMPLITUDE_UNITS_DESCRIPTION_BYTES_m13]; // utf8[31]
	sf8	time_base_units_conversion_factor;
	si1	time_base_units_description[TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13]; // utf8[31]
	si8	session_start_sample_number; // session, not segment relative
	si8	number_of_samples;
	si8	number_of_blocks;
	si8	maximum_block_bytes;
	ui4	maximum_block_samples;
	ui4	maximum_block_keysample_bytes;
	sf8	maximum_block_duration;
	si8	number_of_discontinuities;
	si8	maximum_contiguous_blocks;
	si8	maximum_contiguous_block_bytes;
	si8	maximum_contiguous_samples;
	ui1	noise_score_means[TS_METADATA_NOISE_SCORE_BYTES_m13];	// segment summary (see the offsets' note)
	ui1	noise_score_sds[TS_METADATA_NOISE_SCORE_BYTES_m13];
	ui1	protected_region[TS_METADATA_SECTION_2_PROTECTED_REGION_BYTES_m13];
	ui1	discretionary_region[TS_METADATA_SECTION_2_DISCRETIONARY_REGION_BYTES_m13];
} TS_METADATA_SECTION_2_m13;

typedef struct {
 // type-independent fields
	si1	session_description[METADATA_SESSION_DESCRIPTION_BYTES_m13];	  // utf8[511]
	si1	channel_description[METADATA_CHANNEL_DESCRIPTION_BYTES_m13];	  // utf8[511]
	si1	segment_description[METADATA_SEGMENT_DESCRIPTION_BYTES_m13];	  // utf8[511]
	si1	equipment_description[METADATA_EQUIPMENT_DESCRIPTION_BYTES_m13];  // utf8[510]
	si4	acquisition_channel_number;
 // type-specific fields
	sf8	time_base_units_conversion_factor;
	si1	time_base_units_description[VID_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13]; // utf8[31]
	si8	session_start_frame_number; // session, not segment relative
	si8	number_of_frames;
	sf8	frame_rate;
	si8	number_of_clips;
	si8	maximum_clip_bytes;
	ui4	maximum_clip_frames;
	si4	number_of_video_files;
	sf8	maximum_clip_duration;
	si8	number_of_discontinuities;
	si8	maximum_contiguous_clips;
	si8	maximum_contiguous_clip_bytes;
	si8	maximum_contiguous_frames;
	ui4	horizontal_pixels;
	ui4	vertical_pixels;
	si1	video_format[VID_METADATA_VIDEO_FORMAT_BYTES_m13];   // utf8[31] (human-readable container/codec tag; machine truth in codec_config)
	ui1	display_transform; // VID_METADATA_DISPLAY_TRANSFORM_* (EXIF Orientation semantics; 0 == no entry, display as stored)
	ui1	video_flags;  // VID_METADATA_VIDEO_FLAGS_*
	ui2	codec_config_bytes;  // used bytes of codec_config (0 == no entry)
	ui1	codec_config[VID_METADATA_CODEC_CONFIG_MAX_BYTES_m13];  // container codec private data ("extradata"), verbatim; constant within a segment
	ui1	color_range;  // VID_METADATA_COLOR_RANGE_* (0 == no entry)
	ui1	color_protected[3];
	sf8	color_gains[3];  // red, green, blue display gains (0.0 == no entry)
	ui1	protected_region[VID_METADATA_SECTION_2_PROTECTED_REGION_BYTES_m13];
	ui1	discretionary_region[VID_METADATA_SECTION_2_DISCRETIONARY_REGION_BYTES_m13];
} VID_METADATA_SECTION_2_m13;

// All metadata section substructures are the same sizes
typedef union {
	ui1				section_2[METADATA_SECTION_2_BYTES_m13];
	TS_METADATA_SECTION_2_m13	time_series_section_2;
	VID_METADATA_SECTION_2_m13	video_section_2;
} METADATA_SECTION_2_m13;

typedef struct {
	si8	recording_time_offset;
	DAYLIGHT_TIME_CHANGE_CODE_m13	daylight_time_start_code; // si1[8] / si8
	DAYLIGHT_TIME_CHANGE_CODE_m13	daylight_time_end_code; // si1[8] / si8
	si1	standard_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13]; // ascii[8]
	si1	standard_timezone_string[TIMEZONE_STRING_BYTES_m13]; // ascii[31]
	si1	daylight_timezone_acronym[TIMEZONE_ACRONYM_BYTES_m13]; // ascii[8]
	si1	daylight_timezone_string[TIMEZONE_STRING_BYTES_m13]; // ascii[31]
	si1	subject_name_1[METADATA_SUBJECT_NAME_BYTES_m13]; // utf8[31]
	si1	subject_name_2[METADATA_SUBJECT_NAME_BYTES_m13]; // utf8[31]
	si1	subject_name_3[METADATA_SUBJECT_NAME_BYTES_m13]; // utf8[31]
	si1	subject_ID[METADATA_SUBJECT_ID_BYTES_m13]; // utf8[31]
	si1	recording_country[METADATA_RECORDING_LOCATION_BYTES_m13]; // utf8[63]
	si1	recording_territory[METADATA_RECORDING_LOCATION_BYTES_m13]; // utf8[63]
	si1	recording_locality[METADATA_RECORDING_LOCATION_BYTES_m13]; // utf8[63]
	si1	recording_institution[METADATA_RECORDING_LOCATION_BYTES_m13]; // utf8[63]
	si1	geotag_format[METADATA_GEOTAG_FORMAT_BYTES_m13]; // ascii[31]
	si1	geotag_data[METADATA_GEOTAG_DATA_BYTES_m13]; // ascii[1023]
	si4	standard_UTC_offset;
	ui1	protected_region[METADATA_SECTION_3_PROTECTED_REGION_BYTES_m13];
	ui1	discretionary_region[METADATA_SECTION_3_DISCRETIONARY_REGION_BYTES_m13];
} METADATA_SECTION_3_m13;

// metadata section layouts (compile-time; see LAYOUT_*_m13 note)
// (the offset defines are FILE-level: subtract the section's own file offset for the in-struct position)
LAYOUT_SIZE_m13(METADATA_SECTION_1_m13, METADATA_SECTION_1_BYTES_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, anchor_kem_ciphertext, METADATA_ANCHOR_KEM_CIPHERTEXT_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, anchor_info, METADATA_ANCHOR_INFO_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, anchor, METADATA_ANCHOR_SLOT_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, content_profile, METADATA_CONTENT_PROFILE_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_SIZE_m13(MD_ANCHOR_INFO_m13, METADATA_ANCHOR_INFO_BYTES_m13);
LAYOUT_ASSERT_m13(METADATA_CONTENT_PROFILE_OFFSET_m13 + METADATA_CONTENT_PROFILE_BYTES_m13 == METADATA_GRANT_1_BLOCK_OFFSET_m13, "the grant blocks follow the content profile: no hole");
LAYOUT_ASSERT_m13(METADATA_GRANT_RESERVED_OFFSET_m13 + METADATA_GRANT_RESERVED_BYTES_m13 == METADATA_SECTION_1_OFFSET_m13 + METADATA_SECTION_1_BYTES_m13, "the grant reserve ends section 1: no hole");
LAYOUT_SIZE_m13(MD_GRANT_BLOCK_m13, METADATA_GRANT_BLOCK_BYTES_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, grant, METADATA_GRANT_1_BLOCK_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_ASSERT_m13(METADATA_GRANT_1_BLOCK_OFFSET_m13 + METADATA_GRANT_BLOCK_BYTES_m13 == METADATA_GRANT_2_BLOCK_OFFSET_m13 && METADATA_GRANT_2_BLOCK_OFFSET_m13 + METADATA_GRANT_BLOCK_BYTES_m13 == METADATA_GRANT_RESERVED_OFFSET_m13, "grant blocks contiguous");
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, grant_reserved, METADATA_GRANT_RESERVED_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_ASSERT_m13(MED_10_METADATA_SECTION_3_OFFSET_m13 + METADATA_SECTION_3_BYTES_m13 == MED_10_METADATA_FILE_BYTES_m13, "a MED 1.0 file's section 3 ends it");
LAYOUT_ASSERT_m13(METADATA_CONTENT_PROFILE_BYTES_m13 == 8 + METADATA_CONTENT_PROFILE_ENTRIES_m13 * 8, "profile = an 8-byte head + 8-byte entries");
LAYOUT_SIZE_m13(MD_PROFILE_HEAD_m13, 8);
LAYOUT_SIZE_m13(MD_PROFILE_ENTRY_m13, 8);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, profile_head, METADATA_CONTENT_PROFILE_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, profile_entry, METADATA_CONTENT_PROFILE_OFFSET_m13 + 8 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_SIZE_m13(TS_METADATA_SECTION_2_m13, METADATA_SECTION_2_BYTES_m13);
LAYOUT_SIZE_m13(VID_METADATA_SECTION_2_m13, METADATA_SECTION_2_BYTES_m13);
LAYOUT_SIZE_m13(METADATA_SECTION_2_m13, METADATA_SECTION_2_BYTES_m13);
LAYOUT_SIZE_m13(METADATA_SECTION_3_m13, METADATA_SECTION_3_BYTES_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, level_1_password_hint, METADATA_LEVEL_1_PASSWORD_HINT_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, level_2_password_hint, METADATA_LEVEL_2_PASSWORD_HINT_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_1_m13, anonymized_subject_ID, METADATA_ANONYMIZED_SUBJECT_ID_OFFSET_m13 - METADATA_SECTION_1_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, session_description, METADATA_SESSION_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, channel_description, METADATA_CHANNEL_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, segment_description, METADATA_SEGMENT_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, equipment_description, METADATA_EQUIPMENT_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, acquisition_channel_number, METADATA_ACQUISITION_CHANNEL_NUMBER_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, reference_description, TS_METADATA_REFERENCE_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, sampling_frequency, TS_METADATA_SAMPLING_FREQUENCY_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, session_start_sample_number, TS_METADATA_SESSION_START_SAMPLE_NUMBER_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, number_of_samples, TS_METADATA_NUMBER_OF_SAMPLES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_block_samples, TS_METADATA_MAXIMUM_BLOCK_SAMPLES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, protected_region, TS_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, discretionary_region, TS_METADATA_SECTION_2_DISCRETIONARY_REGION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
// every section-2 field constant is compile-time-verified (an unpinned constant is a silent documentation lie)
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, low_frequency_filter_setting, TS_METADATA_LOW_FREQUENCY_FILTER_SETTING_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, high_frequency_filter_setting, TS_METADATA_HIGH_FREQUENCY_FILTER_SETTING_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, line_filter_frequency_setting, TS_METADATA_NOTCH_FILTER_FREQUENCY_SETTING_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, power_line_frequency, TS_METADATA_AC_LINE_FREQUENCY_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, amplitude_units_conversion_factor, TS_METADATA_AMPLITUDE_UNITS_CONVERSION_FACTOR_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, amplitude_units_description, TS_METADATA_AMPLITUDE_UNITS_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, time_base_units_conversion_factor, TS_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, time_base_units_description, TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, number_of_blocks, TS_METADATA_NUMBER_OF_BLOCKS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_block_bytes, TS_METADATA_MAXIMUM_BLOCK_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_block_keysample_bytes, TS_METADATA_MAXIMUM_BLOCK_KEYSAMPLE_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_block_duration, TS_METADATA_MAXIMUM_BLOCK_DURATION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, number_of_discontinuities, TS_METADATA_NUMBER_OF_DISCONTINUITIES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_contiguous_blocks, TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCKS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_contiguous_block_bytes, TS_METADATA_MAXIMUM_CONTIGUOUS_BLOCK_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, maximum_contiguous_samples, TS_METADATA_MAXIMUM_CONTIGUOUS_SAMPLES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, noise_score_means, TS_METADATA_NOISE_SCORE_MEANS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(TS_METADATA_SECTION_2_m13, noise_score_sds, TS_METADATA_NOISE_SCORE_SDS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, time_base_units_conversion_factor, VID_METADATA_TIME_BASE_UNITS_CONVERSION_FACTOR_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, session_start_frame_number, VID_METADATA_SESSION_START_FRAME_NUMBER_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, number_of_frames, VID_METADATA_NUMBER_OF_FRAMES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, frame_rate, VID_METADATA_FRAME_RATE_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, number_of_clips, VID_METADATA_NUMBER_OF_CLIPS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_clip_bytes, VID_METADATA_MAXIMUM_CLIP_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_clip_frames, VID_METADATA_MAXIMUM_CLIP_FRAMES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, number_of_video_files, VID_METADATA_NUMBER_OF_VIDEO_FILES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_clip_duration, VID_METADATA_MAXIMUM_CLIP_DURATION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, number_of_discontinuities, VID_METADATA_NUMBER_OF_DISCONTINUITIES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_contiguous_clips, VID_METADATA_MAXIMUM_CONTIGUOUS_CLIPS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_contiguous_frames, VID_METADATA_MAXIMUM_CONTIGUOUS_FRAMES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, horizontal_pixels, VID_METADATA_HORIZONTAL_PIXELS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, vertical_pixels, VID_METADATA_VERTICAL_PIXELS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, video_format, VID_METADATA_VIDEO_FORMAT_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, display_transform, VID_METADATA_DISPLAY_TRANSFORM_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, video_flags, VID_METADATA_VIDEO_FLAGS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, codec_config_bytes, VID_METADATA_CODEC_CONFIG_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, codec_config, VID_METADATA_CODEC_CONFIG_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, color_range, VID_METADATA_COLOR_RANGE_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, color_gains, VID_METADATA_COLOR_GAINS_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, protected_region, VID_METADATA_SECTION_2_PROTECTED_REGION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, discretionary_region, VID_METADATA_SECTION_2_DISCRETIONARY_REGION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, time_base_units_description, VID_METADATA_TIME_BASE_UNITS_DESCRIPTION_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(VID_METADATA_SECTION_2_m13, maximum_contiguous_clip_bytes, VID_METADATA_MAXIMUM_CONTIGUOUS_CLIP_BYTES_OFFSET_m13 - METADATA_SECTION_2_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_3_m13, recording_time_offset, METADATA_RECORDING_TIME_OFFSET_OFFSET_m13 - METADATA_SECTION_3_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_3_m13, subject_name_1, METADATA_SUBJECT_NAME_1_OFFSET_m13 - METADATA_SECTION_3_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_3_m13, protected_region, METADATA_SECTION_3_PROTECTED_REGION_OFFSET_m13 - METADATA_SECTION_3_OFFSET_m13);
LAYOUT_FIELD_m13(METADATA_SECTION_3_m13, discretionary_region, METADATA_SECTION_3_DISCRETIONARY_REGION_OFFSET_m13 - METADATA_SECTION_3_OFFSET_m13);

#ifdef __cplusplus // c++ does not accept anonymous structures
typedef struct {
	METADATA_SECTION_1_m13		section_1;
	union {
		ui1				section_2[METADATA_SECTION_2_BYTES_m13];
		TS_METADATA_SECTION_2_m13	time_series_section_2;
		VID_METADATA_SECTION_2_m13	video_section_2;
	};
	METADATA_SECTION_3_m13		section_3;
} METADATA_m13;
#else // __cplusplus
typedef struct {
	METADATA_SECTION_1_m13		section_1;
	METADATA_SECTION_2_m13;
	METADATA_SECTION_3_m13		section_3;
} METADATA_m13;
#endif // standard C

// Record Structures
typedef struct REC_HDR_m13 { // struct name for medrec_m13.h interdependency
	ui4		record_CRC;
	ui4		total_record_bytes; // header + body bytes
	si8		start_time;
	union {
		ui4		type_code;
		struct {
			si1	type_string[TYPE_BYTES_m13];
			ui1	version_major;
			ui1	version_minor; // minor version == 0
			si1	encryption_level;
		};
	};
} REC_HDR_m13;

// record header layout (compile-time; see LAYOUT_*_m13 note)
LAYOUT_SIZE_m13(REC_HDR_m13, REC_HDR_BYTES_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, record_CRC, REC_HDR_CRC_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, total_record_bytes, REC_HDR_TOTAL_RECORD_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, start_time, REC_HDR_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, type_string, REC_HDR_TYPE_STR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, type_code, REC_HDR_TYPE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, version_major, REC_HDR_VERSION_MAJOR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, version_minor, REC_HDR_VERSION_MINOR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HDR_m13, encryption_level, REC_HDR_ENCRYPTION_LEVEL_OFFSET_m13);

typedef struct {
	si8		file_offset; // never negative: the record indices are not used to indicate discontinuities
	si8		start_time;
	union {
		ui4		type_code;
		struct {
			si1	type_string[TYPE_BYTES_m13];
			ui1	version_major;
			ui1	version_minor;
			si1	encryption_level;
		};
	};
} REC_IDX_m13;

// Time Series Indices Structures
typedef struct {
	si8	file_offset; // negative values indicate discontinuity
	si8	start_time;
	si8	start_samp_num;
} TS_IDX_m13;

// Video Indices Structures
typedef struct {
	si8 	file_offset; // negative values indicate discontinuity
	si8	start_time;
	ui4	start_frame_num;
	ui4	vid_file_num;
} VID_IDX_m13;

typedef struct {
	si8	file_offset; // negative values indicate discontinuity (in time series & video indices)
	si8	start_time;
	ui1	pad[8];
} GEN_IDX_m13;

// All index structures are the same size, and have the same first two fields (hence GEN_IDX_m13)
typedef struct {
	union {
		REC_IDX_m13	record_index;
		TS_IDX_m13	time_series_index;
		VID_IDX_m13	video_index;
		GEN_IDX_m13	generic_index;
	};
} INDEX_m13;

// index family layout (compile-time; see LAYOUT_*_m13 note)
LAYOUT_SIZE_m13(REC_IDX_m13, INDEX_BYTES_m13);
LAYOUT_SIZE_m13(TS_IDX_m13, INDEX_BYTES_m13);
LAYOUT_SIZE_m13(VID_IDX_m13, INDEX_BYTES_m13);
LAYOUT_SIZE_m13(GEN_IDX_m13, INDEX_BYTES_m13);
LAYOUT_SIZE_m13(INDEX_m13, INDEX_BYTES_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, file_offset, REC_IDX_FILE_OFFSET_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, start_time, REC_IDX_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, type_string, REC_IDX_TYPE_STR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, type_code, REC_IDX_TYPE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, version_major, REC_IDX_VERSION_MAJOR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, version_minor, REC_IDX_VERSION_MINOR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_IDX_m13, encryption_level, REC_IDX_ENCRYPTION_LEVEL_OFFSET_m13);
LAYOUT_FIELD_m13(TS_IDX_m13, file_offset, TS_IDX_FILE_OFFSET_OFFSET_m13);
LAYOUT_FIELD_m13(TS_IDX_m13, start_time, TS_IDX_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(TS_IDX_m13, start_samp_num, TS_IDX_START_SAMPLE_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(VID_IDX_m13, file_offset, VID_IDX_FILE_OFFSET_OFFSET_m13);
LAYOUT_FIELD_m13(VID_IDX_m13, start_time, VID_IDX_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(VID_IDX_m13, start_frame_num, VID_IDX_START_FRAME_OFFSET_m13);
LAYOUT_FIELD_m13(VID_IDX_m13, vid_file_num, VID_IDX_VIDEO_FILE_NUMBER_OFFSET_m13);

// THE CONTENT PROFILE'S CLASSIFICATION (spec section 8): a record type's risk rank (lower first) & flags; unlisted:
// (rank 0, exposure UNKNOWN); rank -1: not profiled (integrity & governance records). Classify a new record type here.
#define G_PROF_FT_ID_m13	(MD_PROF_FL_FREE_TEXT_m13 | MD_PROF_FL_IDENTIFYING_m13)

typedef struct {
	ui4	type_code;
	si4	rank;
	si1	min, max;	// raw levels
	ui1	flags;
} G_PROFILE_ACC_m13;

#define G_PROFILE_MAX_TYPES_m13		256
#define G_PROFILE_READ_ATTEMPTS_m13	3

// THE WALKER: every MED file of a session through the primitive in two passes: CHECK (all readable, MED 1.1 header,
// this session's; nothing written) then COMMIT. Returns files rewritten, -1 if refused. mode: CRYPTO_WALK_*_m13
#define CRYPTO_WALK_CHECK_m13	0
#define CRYPTO_WALK_COMMIT_m13	1

#define NM_IS_DIGIT_m13(c)	((c) >= '0' && (c) <= '9')
#define NM_IS_ALPHA_m13(c)	(((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))
#define NM_LOWER_m13(c)		(((c) >= 'A' && (c) <= 'Z') ? (si1) ((c) + ('a' - 'A')) : (c))
#define NM_MAX_RUNS_m13		64

#define NM_YEAR_m13(v)		((v) >= 1900 && (v) <= 2099)
#define NM_MONTH_m13(v)		((v) >= 1 && (v) <= 12)
#define NM_DAY_m13(v)		((v) >= 1 && (v) <= 31)
#define NM_MD_m13(a, b)		((NM_MONTH_m13(a) && NM_DAY_m13(b)) || (NM_MONTH_m13(b) && NM_DAY_m13(a)))

// Prototypes (library internal)
FLOCK_HELD_READS_m13 *FLOCK_held_slot_m13(FLOCK_ENTRY_m13 *lock, tern claim);
si4 FLOCK_os_lock_m13(FLOCK_ENTRY_m13 *lock, si1 new_state, tern blocking, si4 file_fd);
tern	PCRC_footer_valid_m13(UH_m13 *uh, const si1 *path);



//**********************************************************************************//
//*************************  File Processing Struct (FPS)  *************************//
//**********************************************************************************//

// Constants
#define FPS_ITEMS_NO_ENTRY_m13			((si8) 0) // passed as n_items
#define FPS_BYTES_NO_ENTRY_m13			((si8) 0) // passed as n_bytes
#define FPS_AUTOBYTES_m13			((si8) 0) // passed as n_bytes (use level header flags to determine FPS_UH_ONLY_m13 or FPS_FULL_FILE_m13) => just makes intention clearer than zero
#define FPS_NO_ALLOC_m13			((si8) -1) // used as n_bytes in FPS_open_m13() & FPS_init_m13() only
#define FPS_FULL_FILE_m13			((si8) 0x7FFFFFFFFFFFFFF9) // passed as offset or n_bytes (value positive so not treated as discontinuity if offset)
#define FPS_UH_ONLY_m13				((si8) 0x7FFFFFFFFFFFFFFA) // passed as offset or n_bytes (value positive so not treated as discontinuity if offset)
#define FPS_UH_OFFSET_m13			((si8) 0x7FFFFFFFFFFFFFFB) // passed as offset (value positive so not treated as discontinuity)
#define FPS_APPEND_m13				((si8) 0x7FFFFFFFFFFFFFFC) // passed as offset (value positive so not treated as discontinuity)
#define FPS_REL_START_m13			((si8) 0x7FFFFFFFFFFFFFFD) // passed as offset with rel_bytes vararg (value positive so not treated as discontinuity)
#define FPS_REL_CURR_m13			((si8) 0x7FFFFFFFFFFFFFFE) // passed as offset with rel_bytes vararg (value positive so not treated as discontinuity)
#define FPS_REL_END_m13				((si8) 0x7FFFFFFFFFFFFFFF) // passed as offset with rel_bytes vararg (value positive so not treated as discontinuity)
#define FPS_REL_OFFSET_m13(x)			( ((x) >= FPS_REL_START_m13) ? TRUE_m13 : FALSE_m13 )

#define FPS_FILE_LENGTH_UNKNOWN_m13		-1
#define FPS_PROTOTYPE_TYPE_CODE_m13		TS_METADATA_TYPE_CODE_m13 // any metadata type would do
#define FPS_FD_CLOSED_m13			FILE_FD_CLOSED_m13
#define FPS_FD_NO_ENTRY_m13			FILE_FD_NO_ENTRY_m13
#define FPS_FD_EPHEMERAL_m13			FILE_FD_EPHEMERAL_m13

// Directives Flags
// Open Mode Flags: "append" implies "write";
#define FPS_DF_NO_FLAGS_m13			((ui8) NO_FLAGS_m13)
#define FPS_DF_READ_MODE_m13			((ui8) 1 << 0)
#define FPS_DF_WRITE_MODE_m13			((ui8) 1 << 1)
#define FPS_DF_APPEND_MODE_m13			(((ui8) 1 << 2) | FPS_DF_WRITE_MODE_m13)
#define FPS_DF_CREATE_MODE_m13			((ui8) 1 << 3)
#define FPS_DF_TRUNCATE_MODE_m13		((ui8) 1 << 4)
// End Open Mode Flags
#define FPS_DF_CLOSE_AFTER_OP_m13		((ui8) 1 << 5) // close after operation (read / write)
#define FPS_DF_FLUSH_AFTER_WRITE_m13		((ui8) 1 << 6)
#define FPS_DF_UPDATE_UH_m13			((ui8) 1 << 7) // update universal header with write
#define FPS_DF_LEAVE_DECRYPTED_m13		((ui8) 1 << 8) // if data would be encrypted before write, leave data in memory unencrypted
#define FPS_DF_FREE_CPS_m13			((ui8) 1 << 9)
#define FPS_DF_MMAP_m13				((ui8) 1 << 10)
#define FPS_DF_ACCUM_WRITE_m13			((ui8) 1 << 11) // writes enter the FPS's parity accumulator; clear around a body that will be rewritten
#define FPS_DF_VID_PLACEHOLDER_m13		((ui8) 1 << 12) // VIDEO DATA bytes REWRITTEN once before close: not encrypted, not accumulated, not in body_CRC; must lie in the head
#define FPS_DF_DIGEST_m13			((ui8) 1 << 13) // streaming digest collected by FPS_close_m13() into params.dgst_out; video containers refused
#define FPS_DF_SHARE_DELETE_m13			((ui8) 1 << 15) // file opened with FILE_FLAGS_SHARE_DELETE_m13 (lazy open, reopen); backend 2's live video file
#define FPS_DF_VID_DIGEST_m13			((ui8) 1 << 14) // the SHA-256 of a live video file is fed as it is written (the writer sets it when the file will be attested: VID_mux_open_fps_m13() reads it)

// Open Mode Flag Groups
#define FPS_NO_OPEN_MODE_m13			((ui8) 0)
#define FPS_R_OPEN_MODE_m13			FPS_DF_READ_MODE_m13
#define FPS_RP_OPEN_MODE_m13			( FPS_DF_READ_MODE_m13 | FPS_DF_WRITE_MODE_m13 )
#define FPS_W_OPEN_MODE_m13			( FPS_DF_WRITE_MODE_m13 | FPS_DF_CREATE_MODE_m13 | FPS_DF_TRUNCATE_MODE_m13 ) // open for writing, truncate if exists, create if does not
#define FPS_WP_OPEN_MODE_m13			( FPS_DF_WRITE_MODE_m13 | FPS_DF_READ_MODE_m13 | FPS_DF_CREATE_MODE_m13 | FPS_DF_TRUNCATE_MODE_m13) // open for reading & random writing, truncate if exists, create if does not
#define FPS_WN_OPEN_MODE_m13			( FPS_DF_WRITE_MODE_m13  | FPS_DF_CREATE_MODE_m13 )// open for random writing, create if does not exist
#define FPS_WNP_OPEN_MODE_m13			( FPS_DF_WRITE_MODE_m13 | FPS_DF_READ_MODE_m13  | FPS_DF_CREATE_MODE_m13 ) // open for reading & random writing, create if does not exist
#define FPS_A_OPEN_MODE_m13			( FPS_DF_APPEND_MODE_m13  | FPS_DF_CREATE_MODE_m13 ) // open for appending, create if does not exist
#define FPS_AP_OPEN_MODE_m13			( FPS_DF_APPEND_MODE_m13 | FPS_DF_READ_MODE_m13 | FPS_DF_CREATE_MODE_m13 ) // open for reading & appending, create if does not exist
#define FPS_AC_OPEN_MODE_m13			( FPS_DF_APPEND_MODE_m13 | FPS_DF_CREATE_MODE_m13 | FPS_DF_TRUNCATE_MODE_m13) // open for appending, truncate if exists, create if does not
#define FPS_ACP_OPEN_MODE_m13			( FPS_DF_APPEND_MODE_m13 | FPS_DF_READ_MODE_m13 | FPS_DF_CREATE_MODE_m13 | FPS_DF_TRUNCATE_MODE_m13 ) // open for reading & appending, truncate if exists, create if does not

#define FPS_OPEN_MODE_MASK_m13			( FPS_DF_READ_MODE_m13 | FPS_DF_WRITE_MODE_m13 | FPS_DF_APPEND_MODE_m13 | FPS_DF_CREATE_MODE_m13 | FPS_DF_TRUNCATE_MODE_m13 ) // CREATE is in the mask: every write mode carries it, else FPS_open_m13() refused w / wn / a

// Open Mode Strings
// ("c" is for "clobber"; "n" is for "no clobber")
// ("clobber" == "truncate" => can't use 't' because Windows uses it for "text")
#define FPS_R_OPEN_STR_m13			"r" // open for reading, fail if does not exist
#define FPS_RP_OPEN_STR_m13			"r+" // open for reading & random writing, fail if does not exist
#define FPS_W_OPEN_STR_m13			"w" // open for random writing, truncate if exists, create if does not
#define FPS_WP_OPEN_STR_m13			"w+" // open for reading & random writing, truncate if exists, create if does not
#define FPS_WN_OPEN_STR_m13			"wn" // open for random writing, create if does not exist  [truncate removed]
#define FPS_WNP_OPEN_STR_m13			"wn+" // open for reading & random writing, create if does not exist  [truncate removed]
#define FPS_A_OPEN_STR_m13			"a" // open for appending, create if does not exist
#define FPS_AP_OPEN_STR_m13			"a+" // open for reading & appending, create if does not exist
#define FPS_AC_OPEN_STR_m13			"ac" // open for appending, truncate if exists, create if does not  [truncate added]
#define FPS_ACP_OPEN_STR_m13			"ac+" // open for reading & appending, truncate if exists, create if does not  [truncate added]

#define FPS_READ_OPEN_STR_DEFAULT_m13		FPS_R_OPEN_STR_m13
#define FPS_WRITE_OPEN_STR_DEFAULT_m13		FPS_WN_OPEN_STR_m13
#define FPS_OPEN_STR_DEFAULT_m13		FPS_WNP_OPEN_STR_m13 // most flexible

// Directive Defaults
#define FPS_DIRECS_CLOSE_AFTER_OPERATION_DEFAULT_m13		FALSE_m13
#define FPS_DIRECS_FLUSH_AFTER_WRITE_DEFAULT_m13		TRUE_m13
#define FPS_DIRECS_UPDATE_UH_DEFAULT_m13			FALSE_m13
#define FPS_DIRECS_LEAVE_DECRYPTED_DEFAULT_m13			FALSE_m13
#define FPS_DIRECS_FREE_CMP_PROCESSING_STRUCT_DEFAULT_m13	TRUE_m13
#define FPS_DIRECS_MEMORY_MAP_DEFAULT_m13		 	FALSE_m13
#define FPS_DIRECS_ACCUM_WRITE_DEFAULT_m13			TRUE_m13  // a write counts unless the writer says it will be rewritten (a stub, a provisional body)
#define FPS_DIRECS_READ_OPEN_MODE_DEFAULT_m13			FPS_R_OPEN_MODE_m13
#define FPS_DIRECS_READ_OPEN_STRING_DEFAULT_m13			FPS_R_OPEN_STR_m13
#define FPS_DIRECS_WRITE_OPEN_MODE_DEFAULT_m13			FPS_WN_OPEN_MODE_m13
#define FPS_DIRECS_WRITE_OPEN_STRING_DEFAULT_m13		FPS_WN_OPEN_STR_m13
#define FPS_DIRECS_OPEN_MODE_DEFAULT_m13			FPS_DIRECS_READ_OPEN_MODE_DEFAULT_m13  // default to read open (safest)


// Structures
typedef struct {
	ui8	flags;
} FPS_DIRECS_m13; // implemented as structure for future directives that may not work well as flags

// Parameters contain "mechanics" of FPS (mostly used internally by library functions)
typedef struct {
	si1			mode_str[6]; // open mode string (Windows systems: 'b' added by fopen_m13(), but not included in this string)
	tern			header_read; // universal header has been read in
	tern			full_file_read; // full file has been read in
	tern			recs_ordered; // record files only, runtime: order established for this open (see G_read_records_m13()); NOT_SET until then
	tern			rec_appended; // record INDEX files, runtime: TRUE once appended, so last_rec_time is valid (TIME_NO_ENTRY_m13 is a legal time)
	si8			last_rec_time; // start_time of the last record appended this open; lets REC_write_m13() maintain uh->ordered
	si8			raw_data_bytes; // bytes in raw data array
	ui1			*raw_data; // universal header followed by data (in standard read - just region requested, in full file & mem map - matches media)
	struct CPS_m13		*cps; // CMP processing struct, for time series data FPSs
	FILE_m13		*fp; // FILE_m13 pointer; initialized to point to "local_f" below, but can be re-pointed
	FILE_m13		local_f; // FPS functions use "fp", not "local_f", so the FPS can point to a different FILE_m13
 // memory mapping
	ui8			*mmap_block_bitmap; // each bit represents block_bytes bytes; NULL if not memory mapping
	ui4			mmap_block_bytes; // read size for memory mapped files (may differ per volume or file)
	ui4			mmap_n_blocks; // file system block in file == number of bits in bitmap
	ui4			mmap_blocks_read; // when this == mmap_n_blocks, mmap directive flag is unset & full_file_read parameter is set to TRUE_m13
	struct PRTY_ACCUM_m13	*accum; // parity accumulator this file joins on FPS_write_m13() open; NULL == standard path; not copied by FPS_clone_m13()
	_Atomic si8		*bytes_accum;  // BYTES accumulator this FPS's files feed (FILE_set_bytes_accum_m13()); NULL == none; copied by a clone
	tern			closing; // FPS_close_m13() is settling the universal header: its write is the file's TRUE close (see FPS_write_m13())
	struct DGST_RESULT_m13	*dgst_out; // where FPS_close_m13() puts the streaming digest (FPS_DF_DIGEST_m13); NULL: freed uncollected (counted)
	tern			dgst_state; // last close: TRUE_m13 streamed into *dgst_out; UNKNOWN_m13 no/unusable stream (re-read); FALSE_m13 error
	ui1			pad[3]; // future use (compiler would pad regardless)
	// LIVE VIDEO DATA (live muxer backend 2, VID_mux_open_fps_m13()): both zero elsewhere = not a live video file
	si8			vid_footer_offset; // 0: not live; -1: LIVE, no footer yet (universal header writes REFUSED); > 0: footer offset (FPS_header_offset_m13())
	si8			data_file_offset; // slice read: file offset of data_ptrs[0] (FPS_set_pointers_m13()); records' XTS tweaks need it
	si8			full_file_bytes; // file length when read whole (a live file is re-read once it differs); 0: not read whole
	struct VID_LIVE_CRC_m13	*vid_crc; // NULL: none; else live CRC state (owned by the muxer) fed by each landed video write: no read-back for body_CRC & pcrc
} FPS_PARAMS_m13;

#ifdef __cplusplus
typedef struct {
	union {
		LH_m13			header; // in case just want the level header (type == GENERIC_TYPE_CODE_m13 => use universal header to get specific type)
		struct { // this struct replaces anonymous LH_m13 for C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
						tern	names_differ; // file system & universal header name mismatch
				};
			};
			si1					*path; // NULL in proc_globs
			si1					*name; // NULL in proc_globs
			_Atomic(LH_m13 *)			parent; // NULL in proc_globs
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
	si1				local_name[MAX_NAME_BYTES_m13]; // full path from root including extension
	UH_m13				*uh; // universal header - points to base of raw_data array (even in video data files)
	FPS_DIRECS_m13	 		direcs;
	FPS_PARAMS_m13	 		params;
	union {			  	// the MED file types (set to point to current data (read or write)
		METADATA_m13		*metadata;
		REC_IDX_m13		*rec_inds;
		ui1			*rec_data;
		TS_IDX_m13		*ts_inds;
		ui1			*ts_data; // compressed data (not modified), CPS block header is modifiable pointer within this array
		VID_IDX_m13		*vid_inds;
		void			*vid_data;
		ui1			*data_ptrs; // generic name for all of the above (dissociable from raw data array / universal header, if needed)
	};
	si8				n_items; // items in most recent read/write, not necessarily the whole file
} FPS_m13;
#else // __cplusplus
typedef struct {
	union {
		LH_m13			header; // in case just want the level header (type == GENERIC_TYPE_CODE_m13 => use universal header to get specific type)
		LH_m13; 		// anonymous LH_m13
	};
	si1				local_name[MAX_NAME_BYTES_m13]; // base name of level (pointed to by level_header name)
	UH_m13				*uh; // universal header - points to base of raw_data array (even in video data files)
	FPS_DIRECS_m13	 		direcs;
	FPS_PARAMS_m13	 		params;
	union {				// the MED file types (set to point to current data (read or write)
		METADATA_m13		*metadata;
		REC_IDX_m13		*rec_inds;
		ui1			*rec_data;
		TS_IDX_m13		*ts_inds;
		ui1			*ts_data; // compressed data (not modified), CPS block header is modifiable pointer within this array
		VID_IDX_m13		*vid_inds;
		ui1			*vid_data;
		ui1			*data_ptrs; // generic name for all of the above (dissociable from raw data array / universal header, if needed)
	};
	si8				n_items; // items in most recent read/write, not necessarily the whole file
} FPS_m13;
#endif // standard C

// Prototypes
si8		FPS_bytes_for_items_m13(FPS_m13 *fps, si8 *n_items, si8 offset);
FPS_m13		*FPS_clone_m13(FPS_m13 *proto_fps, const si1 *path, si8 n_bytes, si8 copy_bytes, void *parent);
tern		FPS_close_m13(FPS_m13 *fps);
si4		FPS_compare_times_m13(const void *a, const void *b);
si8		FPS_flen_m13(FPS_m13 *fps, const si1 *path);
tern		FPS_free_m13(void *ptr);
si8		FPS_header_offset_m13(FPS_m13 *fps, const si1 *path);  // live video FPS: params.vid_footer_offset (> 0), or FALSE while it has none (-1)
FPS_m13		*FPS_init_m13(FPS_m13 *fps, const si1 *path, const si1 *mode_str, si8 n_bytes, void *parent);
FPS_DIRECS_m13  *FPS_init_direcs_m13(FPS_DIRECS_m13 *direcs);
FPS_PARAMS_m13  *FPS_init_params_m13(FPS_PARAMS_m13 *params);
tern		FPS_is_open_m13(FPS_m13 *fps);
si8		FPS_items_for_bytes_m13(FPS_m13 *fps, si8 *n_bytes);
tern		FPS_mmap_m13(FPS_m13 *fps, tern set);
si8		FPS_mmap_read_m13(FPS_m13 *fps, si8 n_bytes);
FPS_m13		*FPS_open_m13(const si1 *path, const si1 *mode_str, si8 n_bytes, void *parent, ...); // vararg(mode_str empty): ui8 fd_flags
FPS_m13 	*FPS_read_m13(FPS_m13 *fps, si8 offset, si8 n_bytes, si8 n_items, ...); // varargs(fps invalid): const si1 *path, const si1 *mode, const si1 *password, void *parent, ui8 lh_flags
											// varargs(offset == FPS_REL_START/CURR/END): si8 rel_bytes
tern		FPS_realloc_m13(FPS_m13 *fps, si8 n_bytes);
tern		FPS_reopen_m13(FPS_m13 *fps, const si1 *mode, ...); // vararg(mode_str empty): ui8 fd_flags
si8		FPS_resolve_offset_m13(FPS_m13 *fps, si8 offset, ...);  // varargs(offset == FPS_REL_START/CURR/END): si8 rel_bytes
si8		FPS_seek_m13(FPS_m13 *fps, si8 offset, ...); // varargs(offset == FPS_REL_START/CURR/END): si8 rel_bytes
si8		FPS_set_direcs_from_lh_flags_m13(FPS_m13 *fps, ui8 lh_flags);
ui8		FPS_set_open_flags_m13(FPS_m13 *fps, const si1 *mode_str);
si1		*FPS_set_open_string_m13(FPS_m13 *fps, ui8 flags);
tern		FPS_set_pointers_m13(FPS_m13 *fps, si8 offset);
tern		FPS_show_m13(FPS_m13 *fps);
tern		FPS_show_direcs_m13(FPS_m13 *fps);
tern		FPS_show_params_m13(FPS_m13 *fps);
tern		FPS_sort_m13(FPS_m13 **fps_array, si4 n_fps);
tern		FPS_update_maximum_entry_size_m13(FPS_m13 *fps, si8 n_bytes, si8 n_items, si8 offset);
tern		FPS_write_m13(FPS_m13 *fps, si8 offset, si8 n_bytes, si8 n_items, ...); // varargs(offset == FPS_REL_START/CURR/END): si8 rel_bytes
tern		FPS_write_replace_m13(FPS_m13 *fps, si8 n_bytes, si8 n_items, ui1 mode, si1 *kept_path); // a full-file write by way of the file's working copy, then FILE_replace_commit_m13()

// live CPU monitor: kernel-direct sources (Linux /proc/stat & hwmon; macOS Mach ticks), no forked utilities
// loads = busy fractions (incl. kernel/softirq) as deltas between reads on one monitor; first read spans since boot
#ifdef LINUX_m13
typedef struct {  // hwmon temperature source paths (resolved once at open)
	si1	package_path[256]; // "Package id 0" (coretemp) or Tdie/Tctl (k10temp); empty if none
	si1	(*core_paths)[256]; // [n_physical]; empty entries where no sensor
} HW_TEMP_PATHS_m13;
#endif

// Prototypes (library internal)
si8 FPS_live_changed_m13(FPS_m13 *fps);

// Prototypes (library internal)
tern	FPS_mmap_alloc_m13(FPS_m13 *fps);
FPS_m13	*FPS_open_into_m13(FPS_m13 *fps, const si1 *path, const si1 *mode_str, si8 n_bytes, void *parent, ui8 fd_flags);
void	FPS_update_xor_flag_m13(FILE_m13 *fp, tern on);



//**********************************************************************************//
//********************************  MED Structures  ********************************//
//**********************************************************************************//

typedef union {
	si1	str[8];
	ui4	code;
} STR_CODE_m13;

#ifdef __cplusplus
typedef struct {
	union {
		REC_HDR_m13	header; // in case just want the record header
		struct { // this replaces anonymous REC_HDR_m13 for C++
			ui4		record_CRC;
			ui4		total_record_bytes; // header + body bytes
			union { // anonymous union
				si8	time;
				si8	end_time;
			};
			union { // anonymous union
				ui4		type_code;
				struct {
					si1	type_string[TYPE_BYTES_m13];
					ui1	version_major;
					ui1	version_minor;
					si1	encryption_level;
				};
			};
		};
	};
	union {
		REC_Sgmt_v11_m13	body; // in case just want the record body
		struct { // this replaces anonymous REC_Sgmt_v11_m13 for C++
			si8		end_time;
			union {
				si8	start_sample_number;
				si8	start_frame_number;
			};
			union {
				si8	end_sample_number;
				si8	end_frame_number;
			};
			si4		segment_number;
			union {
				sf4	samp_freq;
				sf4	frame_rate;
			};
		};
	};
} Sgmt_REC_m13;
#else // __cplusplus
typedef struct {
	union {
		REC_HDR_m13	header; // in case just want the record header
		REC_HDR_m13; // anonymous REC_HDR_m13
	};
	union {
		REC_Sgmt_v11_m13	body; // in case just want the record body
		REC_Sgmt_v11_m13; // anonymous REC_Sgmt_v11_m13
	};
} Sgmt_REC_m13;
#endif // standard C
// Sgmt_REC_m13 is built so record headers & bodies read directly into it (excluding the segment description)

#ifdef __cplusplus
typedef struct {
	union {
		LH_m13		header; // in case just want the level header
		struct { // this struct replaces anonymous LH_m13 for C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
					tern	names_differ;
				};
			};
			si1					*path; // NULL in proc_globs
			si1					*name; // NULL in proc_globs
			_Atomic(LH_m13 *)			parent; // NULL in proc_globs
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
	FPS_m13			*metadata_fps; // also used as prototype
	union {
		FPS_m13		*ts_data_fps;
		FPS_m13		*vid_data_fps;
	};
	union {
		FPS_m13		*ts_inds_fps;
		FPS_m13		*vid_inds_fps;
	};
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	si1			local_path[PATH_BYTES_m13]; // full path to segment directory (including segment directory itself)
	si1			fs_name[SEG_NAME_BYTES_m13]; // stored here, no segment_name field in universal header
	si1			uh_name[SEG_NAME_BYTES_m13]; // stored here, no segment_name field in universal header
	SLICE_m13		slice;
} SEG_m13;
#else // __cplusplus
typedef struct {
	union {
		LH_m13		header; // in case just want the level header
		LH_m13; // anonymous LH_m13
	};
	FPS_m13			*metadata_fps; // also used as prototype
	union {
		FPS_m13		*ts_data_fps;
		FPS_m13		*vid_data_fps;
	};
	union {
		FPS_m13		*ts_inds_fps;
		FPS_m13		*vid_inds_fps;
	};
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	si1			local_path[PATH_BYTES_m13]; // full path to segment directory (including segment directory itself)
	si1			fs_name[SEG_NAME_BYTES_m13]; // stored here, no segment_name field in universal header
	si1			uh_name[SEG_NAME_BYTES_m13]; // stored here, no segment_name field in universal header
	SLICE_m13		slice;
} SEG_m13;
#endif // standard C

#ifdef __cplusplus
typedef struct CHAN_m13 {
	union {
		LH_m13		header; // in case just want the level header
		struct { // this struct replaces anonymous LH_m13 for C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
					tern	names_differ;
				};
			};
			si1					*path; //  points to local_path
			si1					*name; // points to local_fs_name or local_uh_name
			_Atomic(LH_m13 *)			parent;
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs;
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
	FPS_m13			*metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	SEG_m13			**segs;
	Sgmt_REC_m13		*Sgmt_recs;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	si1			local_path[PATH_BYTES_m13]; // full path to channel directory (including channel directory itself)
	si1			fs_name[NAME_BYTES_m13]; // name from file system
	si1			uh_name[NAME_BYTES_m13]; // name from universal header (if differs from file system name)
	SLICE_m13		slice;
} CHAN_m13;
#else // __cplusplus
typedef struct CHAN_m13 {
	union {
		LH_m13		header; // in case just want the level header
		LH_m13; // anonymous LH_m13
	};
	FPS_m13			*metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	SEG_m13			**segs;
	Sgmt_REC_m13		*Sgmt_recs;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	si1			local_path[PATH_BYTES_m13]; // full path to channel directory (including channel directory itself)
	si1			fs_name[NAME_BYTES_m13]; // name from file system
	si1			uh_name[NAME_BYTES_m13]; // name from universal header (if differs from file system name, otherwise empty)
	SLICE_m13		slice;
} CHAN_m13;
#endif // standard C

#ifdef __cplusplus
typedef struct {
	union {
		LH_m13	header; // in case just want the level header
		struct { // this struct replaces anonymous LH_m13 in C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
					tern	names_differ;
				};
			};
			si1					*path; // NULL in proc_globs
			si1					*name; // NULL in proc_globs
			_Atomic(LH_m13 *)			parent; // NULL in proc_globs
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
	FPS_m13		**rec_data_fps;
	FPS_m13		**rec_inds_fps;
	Sgmt_REC_m13	*Sgmt_recs;
	si1		local_path[PATH_BYTES_m13]; // full path to segmented session records directory (including directory itself)
	SLICE_m13	slice;
} SSR_m13;
#else // __cplusplus
typedef struct {
	union {
		LH_m13	header; // in case just want the level header
		LH_m13; // anonymous LH_m13
	};
	FPS_m13		**rec_data_fps;
	FPS_m13		**rec_inds_fps;
	Sgmt_REC_m13	*Sgmt_recs;
	si1		local_path[PATH_BYTES_m13]; // full path to channel directory (including channel directory itself)
	si1		fs_name[NAME_BYTES_m13]; // name from file system
	si1		uh_name[NAME_BYTES_m13]; // name from universal header (if differs from file system name)
	SLICE_m13	slice;
} SSR_m13;
#endif // standard C

#ifdef __cplusplus
typedef struct {
	union {
		LH_m13		header; // in case just want the level header
		struct { // this struct replaces anonymous LH_m13 in C++
			union {
				ui4 		type_code;
				struct {
					si1 	type_string[TYPE_BYTES_m13];
					tern	freeable; // TRUE => library frees this struct (not its members); 0 fails safe (leaks)
					tern	names_differ;
				};
			};
			si1					*path; // NULL in proc_globs
			si1					*name; // NULL in proc_globs
			_Atomic(LH_m13 *)			parent; // NULL in proc_globs
			_Atomic(struct PROC_GLOBS_m13 *)	proc_globs; // self in proc_globs
			ui8					flags;
			_Atomic si8				access_time; // uutc of last use of this structure by the calling program (updated by open, read, & write functions)
		};
	};
	FPS_m13			*ts_metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	FPS_m13			*vid_metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	si4			n_ts_chans;
	CHAN_m13		**ts_chans;
	si4			n_vid_chans;
	CHAN_m13		**vid_chans;
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	SSR_m13			*ssr;
	Sgmt_REC_m13		*Sgmt_recs;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	SLICE_m13		slice;
} SESS_m13;
#else // __cplusplus
typedef struct {
	union {
		LH_m13		header; // in case just want the level header
		LH_m13; // anonymous LH_m13
	};
	FPS_m13			*ts_metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	FPS_m13			*vid_metadata_fps; // used as prototype or ephemeral file, does not correspond to stored data
	si4			n_ts_chans;
	CHAN_m13		**ts_chans;
	si4			n_vid_chans;
	CHAN_m13		**vid_chans;
	FPS_m13			*rec_data_fps;
	FPS_m13			*rec_inds_fps;
	SSR_m13			*ssr;
	Sgmt_REC_m13		*Sgmt_recs;
	si8			n_contigua;
	CONTIGUON_m13		*contigua;
	SLICE_m13		slice;
} SESS_m13;
#endif // standard C

// Miscellaneous structures that depend on above
typedef struct {
	si1			MED_dir[PATH_BYTES_m13];
	ui8			flags;
	LH_m13			*MED_struct; // SESS_m13, SSR_m13, CHAN_m13, or SEG_m13 pointer (used to pass & return)
	LH_m13			*parent; // SESS_m13 or CHAN_m13 pointer
	SLICE_m13		*slice;
	const si1		*password;
} READ_MED_THREAD_INFO_m13;

typedef struct {
	CHAN_m13	*chan;
	si4		acq_num;
} ACQ_NUM_SORT_m13;

// schema 0 -> 1 re-key context (G_update_MED_version_m13() -> G_update_MED_type_m13()): uh = schema-1 password data;
// legacy_pwd / schema1_pwd swapped into pg->password_data around decrypt / re-encrypt; NULL context => no re-key
typedef struct {
	UH_m13			*uh;
	PASSWORD_DATA_m13	legacy_pwd;
	PASSWORD_DATA_m13	schema1_pwd;
} REKEY_CTX_m13;

// MED 1.0 -> 1.1 update walk: G_update_MED_version_m13() lists the tree three times (G_update_MED_walk_m13()):
// SURVEY reads universal headers only; CHECK converts 1.0 files IN MEMORY, writes nothing (one
// refusal leaves the session as found); COMMIT converts & replaces
#define UPDATE_WALK_SURVEY_m13		((si4) 0)
#define UPDATE_WALK_CHECK_m13		((si4) 1)
#define UPDATE_WALK_COMMIT_m13		((si4) 2)
typedef struct {
	si8	n_MED_10, n_MED_11; // SURVEY: MED files at each version
	si8	n_refused; // CHECK: files that cannot be converted (or whose version cannot be read); COMMIT: files whose replacement failed
	tern	have_seed, have_schema_1; // SURVEY: the two headers below were found
	ui1	seed_uh[UH_BYTES_m13]; // a MED 1.0 universal header carrying the session's schema-0 password data (recovers the passwords)
	ui1	schema_1_uh[UH_BYTES_m13]; // a MED 1.1 header with schema-1 password data from an interrupted update: REUSED (else a second master)
} UPDATE_WALK_m13;



//**********************************************************************************//
//**************************  GENERAL (G) MED Functions  ***************************//
//**********************************************************************************//

// file replacement (G_replace_*_m13()): rewritten as "<path>.repair_new" & renamed over; a crash leaves old or new
#define FILE_REPLACE_ASK_m13			((ui1) 0)	// (PRTY_restore_m13()) the original kept, unless an operator at a terminal says to remove it
#define FILE_REPLACE_KEEP_ORIGINAL_m13	((ui1) 1)	// the original kept beside it, as its first free "<path>.damaged_original[_<n>]"
#define FILE_REPLACE_IN_PLACE_m13		((ui1) 2)	// no copy kept
#define FILE_REPLACE_DISPOSITION_MASK_m13	((ui1) 3)
#define FILE_REPLACE_HOLD_m13		((ui1) 4)	// | original held as "<path>.repair_old" until FILE_replace_settle_m13() (replacement checked in place first)
#define FILE_REPLACE_ONCE_m13		((ui1) 8)	// | one original kept per file per process (repair_MED: the file as found, not its update's intermediate)
#define FILE_REPLACE_FROM_PARITY_m13	((ui1) 16)	// | replacement is what a fresh parity says (parity restore): its parity is not marked stale (others mark it first)
#define FILE_REPLACE_NEW_SUFFIX_m13		"repair_new"
#define FILE_REPLACE_OLD_SUFFIX_m13		"repair_old"
#define FILE_REPLACE_KEPT_SUFFIX_m13		"damaged_original"

// Prototypes
CHAN_m13		*G_active_channel_m13(SESS_m13 *sess, si1 channel_type);
void			G_add_behavior_exec_m13(const si1 *function, const si4 line, ui4 code);
ui4 			G_add_level_extension_m13(si1 *directory_name);
typedef struct HSIG_PUBLIC_KEY_m13	HSIG_PUBLIC_KEY_m13; // (defined with the HSIG functions)
tern			HSIG_add_trusted_signing_key_m13(const ui1 *ed25519_public_key, const ui1 *mldsa_public_key, si8 valid_from, si8 valid_until); // a public key the VERIFIER trusts (check_MED -keys): Ed25519 + ML-DSA-65, or mldsa NULL: Ed25519 only; µUTC times
tern			G_all_zeros_m13(ui1 *bytes, si4 field_length);
CHAN_m13		*G_alloc_channel_m13(CHAN_m13 *chan, FPS_m13 *proto_fps, const si1 *path, LH_m13 *parent, si4 n_segs, tern chan_recs, tern seg_recs);
SEG_m13			*G_alloc_segment_m13(SEG_m13 *seg, FPS_m13 *proto_fps, const si1 *path, LH_m13 *parent, si4 seg_num, tern seg_recs);
SESS_m13		*G_alloc_session_m13(FPS_m13 *proto_fps, const si1 *path, si4 n_ts_chans, si4 n_vid_chans, si4 n_segs, si1 **ts_chan_names, si1 **vid_chan_names, tern sess_recs, tern seg_sess_recs, tern chan_recs, tern seg_recs);
void			G_append_error_m13(const si1 *fmt, ...) FMT_ATTR_m13(1, 2); // text added to the calling thread's task's error message (code & origin unchanged); nothing if no error set
void 			G_apply_recording_time_offset_m13(si8 *time, si8 recording_time_offset);
si1 			*G_base_name_m13(void *level_header, const si1 *path, si1 *base_name);
BEHAVIOR_STACK_m13	*G_behavior_stack_m13(void);
void			G_behavior_stack_reset_exec_m13(const si1 *function, si4 line, ui4 code);
si1			*G_behavior_string_m13(ui4 behavior_code, si1 *behavior_string);
si8			G_build_contigua_m13(void *level_header);
Sgmt_REC_m13		*G_build_Sgmt_records_m13(void *level_header, si4 search_mode, ui4 *source_type);
tern 			G_calculate_indices_CRCs_m13(FPS_m13 *fps);
tern			G_calculate_metadata_CRC_m13(FPS_m13 *fps);
tern			G_calculate_record_data_CRCs_m13(FPS_m13 *fps);
tern			G_calculate_time_series_data_CRCs_m13(FPS_m13 *fps);
tern			G_calculate_video_data_CRCs_m13(FPS_m13 *fps, si8 offset, si8 n_bytes); // folds uh->body_CRC over container bytes (offset 0 starts); extents explicit; params.vid_crc: live CRCs
si1			*G_capture_printf_end_m13(void);  // this thread's printf_m13() text stops being kept & is returned (caller free_m13()s)
tern			G_capture_printf_start_m13(void);  // this thread's printf_m13() text is kept, not printed (FALSE: already kept)
CHAN_m13		*G_change_index_chan_m13(SESS_m13 *sess, CHAN_m13 *chan, const si1 *chan_name, si1 chan_type);
ui4			G_channel_type_from_path_m13(const si1 *path);
tern			G_check_char_type_m13(void);
tern			G_check_file_list_m13(si1 **file_list, si4 n_files);
tern			G_check_file_system_m13(const si1 *file_system_path, si4 is_cloud, ...); // varargs (is_cloud == TRUE_m13): const si1 *cloud_directory, const si1 *cloud_service_name, const si1 *cloud_utilities_directory
tern			G_cloud_service_m13(const si1 *service, const si1 *utilities_directory); // one-time per-process cloud service & tools directory registration; NULL clears
tern 			G_check_password_m13(const si1 *password);
tern 			G_check_new_password_m13(const si1 *password, ui1 level, tern lib_generated); // creation-time policy (level-aware min length [L3 human = 12], weak warning, opt-in class rule); lib_generated exempt
tern			G_password_char_ok_m13(si4 c); // shared "acceptable password byte" predicate (rejects C0 controls & DEL; allows UTF-8): entry AND creation
si1			*G_password_requirements_m13(si1 *string); // display sentence of the CURRENT new-password policy; NULL => allocate (caller frees)
ui1			G_password_classes_m13(const si1 *password); // bitmask of PW_CLASS_*_m13 present in the password (GUI can mirror the composition rule)
si4			G_estimate_password_bits_m13(const si1 *password); // conservative entropy estimate in bits (dictionary/keyboard-walk/date/repeat aware); creation-time only
ui1			G_clamp_kdf_exponent_m13(si4 exponent, tern lib_generated_password); // enforces the non-overridable floors & ceiling; the single point of policy
ui1			G_suggest_kdf_exponent_m13(const si1 *password, tern lib_generated_password); // constant-attack-cost suggestion: clamp(target - haircut(estimate))
sf8			G_kdf_open_time_estimate_m13(ui1 exponent, sf8 *slow_machine_secs); // seconds per password per session open ON THIS MACHINE (calibrated, not tabulated)
tern			G_password_info_m13(const si1 *path, const si1 *password, PASSWORD_INFO_m13 *info); // read one header (+ §1 hints); password NULL = info only (no KDF); else validate & set info->access_level. No open, no side effects, no record scan.
void			G_clear_error_m13(void);
tern			G_clear_terminal_m13(void);
si4			G_compare_acq_nums_m13(const void *a, const void *b);
si4 			G_compare_record_index_times_m13(const void *a, const void *b);
tern			G_credential_enrolled_m13(const UH_m13 *uh, si1 level); // TRUE_m13: a credential exists for the level; UNKNOWN_m13: level not 1-3
ui1			G_kdf_exponent_m13(const UH_m13 *uh, si1 level); // KDF exponent in the level's password slot (schema 1); 0: no slot / schema 0
ui1			G_anchor_type_m13(const METADATA_SECTION_1_m13 *md1); // ANCHOR_TYPE_NONE_m13 / _X25519_m13 / _X25519_MLKEM_m13, derived from section 1's anchor slot
ui2			G_anchor_key_ID_m13(const METADATA_SECTION_1_m13 *md1); // X25519 anchor key id in section 1's anchor_info (0: no anchor)
ui2			G_anchor_kem_key_ID_m13(const METADATA_SECTION_1_m13 *md1); // the ML-KEM anchor key id (0 unless HYBRID)
tern			G_condition_password_m13(const si1 *password, si1 *password_bytes, ui1 crypto_schema); // schema >= 1: raw UTF-8 bytes, REJECT if > 16 bytes; legacy: terminal-byte reduction (read-only compatibility)
tern			G_condition_slice_m13(void *level_header, SLICE_m13 *slice);
tern			G_condition_timezone_info_m13(TIMEZONE_INFO_m13 *tz_info);
tern			G_correct_universal_header_m13(FPS_m13 *fps);
ui4			G_current_behavior_m13(void); // returns behavior code
BEHAVIOR_m13		*G_current_behavior_entry_m13(void); // returns pointer to BEHAVIOR_m13 struct (useful for debugging)
si8			G_current_uutc_m13(void);
si8			G_monotonic_usecs_m13(void); // microseconds on a clock that never steps (intervals & deadlines only, not time of day)
si4			G_days_in_month_m13(si4 month, si4 year);
tern			AES_crypt_m13(UH_m13 *uh, PASSWORD_DATA_m13 *pwd, si1 level, ui1 *data, si8 len, tern encrypt, const ui1 *tweak); // a data unit in place: XTS (crypto control version 2) with tweak; legacy / MED 1.0: AES ECB; version 1: refused
tern			AES_crypt_unit_m13(UH_m13 *uh, PASSWORD_DATA_m13 *pwd, si1 level, ui1 *data, si8 len, tern encrypt, ui1 domain, ui8 uid, ui8 index); // AES_crypt_m13() with the tweak (domain, uid, index)
si8			FPS_file_offset_m13(FPS_m13 *fps, const void *p); // the file offset of a byte the FPS holds in memory; -1: not known (error set)
tern 			G_decrypt_metadata_m13(FPS_m13 *fps);
tern			G_encryption_decrypted_state_m13(si1 level);  // TRUE only for the decrypted transients (-LEVEL_1/-LEVEL_2); ENCRYPTION_LEVEL_UNKNOWN_m13 (-128) is not one
tern			G_validate_encryption_map_m13(UH_m13 *uh, ui4 type_code);  // a negative level for THIS file's own region is an in-memory transient: on disk, mid-decryption write, untrustworthy
tern			G_validate_metadata_m13(FPS_m13 *fps);  // crude, format-constrained sanity of metadata section 2, before its numbers reach an allocator or a divisor
tern 			G_decrypt_records_m13(FPS_m13 *fps, ...); // varargs (fps == NULL): REC_HDR_m13 *rh, si8 n_records (used to decrypt Sgmt_records arrays)
tern 			G_decrypt_time_series_m13(FPS_m13 *fps);
tern 			G_decrypt_video_m13(FPS_m13 *fps);
void			G_delete_behavior_stack_m13(void);
void			G_delete_function_stack_m13(void);
#ifdef FT_DEBUG_m13
void			G_release_function_stack_m13(FUNCTION_STACK_m13 *stack);
#endif
si4			G_DST_offset_m13(si8 uutc);
tern			G_encrypt_metadata_m13(FPS_m13 *fps);
tern			G_encrypt_records_m13(FPS_m13 *fps, si8 file_offset); // file_offset: where data_ptrs[0] is written (each record's XTS tweak)
tern 			G_encrypt_time_series_m13(FPS_m13 *fps);
tern 			G_encrypt_video_m13(FPS_m13 *fps, si8 offset, si8 n_bytes); // AES-256-CTR over container bytes (nonce = uh->file_UID, position = container offset); extents explicit
tern 			G_encrypt_video_file_m13(const si1 *path, si8 n_bytes, ui8 file_UID, si1 enc_level, PASSWORD_DATA_m13 *pwd); // in-place file-level twin; FALSE io failure leaves PARTLY ciphertext: don't stamp a level
tern			G_enter_password_m13(si1 *password, const si1 *prompt, tern confirm_no_entry, sf8 timeout_secs, tern create_password); // interactive TTY entry; accepts UTF-8 (up to PASSWORD_BYTES bytes, whole characters); create_password confirms
#define G_enter_ascii_password_m13	G_enter_password_m13  // compat alias: entry is no longer ASCII-only (accepts UTF-8)
si4			G_error_code_m13(void);
void 			G_error_message_m13(const si1 *fmt, ...) FMT_ATTR_m13(1, 2);
si4			G_error_report_m13(E_REPORT_m13 *report); // the calling thread's task's error, copied (stays set); returns its code
si1 			G_exists_m13(const si1 *path);
si8			G_file_length_m13(void *fp, const si1 *path);  // fp: FILE_m13 * or FILE * (as the rest of the f*_m13 family)
si1			**G_file_list_m13(si1 **file_list, si4 *n_files, const si1 *enclosing_directory, const si1 *name, const si1 *extension, ui4 flags);
FILE_TIMES_m13		*G_file_times_m13(FILE_m13 *fp, const si1 *path, FILE_TIMES_m13 *ft, tern set_time);
tern			G_fill_empty_password_bytes_m13(si1 *password_bytes);
CONTIGUON_m13		*G_find_discontinuities_m13(void *level_header, si8 *n_contigua);
si8			G_find_index_m13(SEG_m13 *seg, si8 target, ui4 mode);
si1			*G_find_metadata_file_m13(const si1 *path, si1 *md_path);
si8			G_find_record_index_m13(FPS_m13 *rec_inds_fps, si8 target_time, ui4 mode, si8 low_idx);
si1			*G_find_timezone_acronym_m13(si1 *timezone_acronym, si4 standard_UTC_offset, si4 DST_offset);
si4			G_first_open_segment_m13(void *level_header);  // first open (non-NULL) segment on the passed CHANNEL (else reference channel); FALSE_m13 if none
si8			G_flen_m13(FILE_m13 *fp, const si1 *path);
tern			G_foreign_lh_m13(void *level_header, tern quiet, const si1 *function); // G_foreign_m13() for a session, channel, segment or file: its pg's (or file's) owner
tern			G_foreign_m13(ui8 owner, si4 kind, tern quiet, const si1 *function); // TRUE_m13: object of ANOTHER process (refused with its kind's remedy unless quiet)
//si8 			G_frame_number_for_uutc_m13(void *level_header, si8 target_uutc, ui4 mode, ...); // varargs (level_header == NULL): si8 ref_frame_number, si8 ref_uutc, sf8 frame_rate
tern			G_free_channel_m13(void *ptr);
void			G_free_global_tables_m13(void);
void			G_free_globals_m13(tern cleanup_for_exit);
tern			G_free_segment_m13(void *ptr);
tern			G_free_session_m13(void *ptr);
tern			G_free_ssr_m13(void *ptr);
tern			G_full_path_m13(const si1 *path, si1 *full_path);
FUNCTION_STACK_m13	*G_function_stack_m13(pid_t_m13 _id);
si1			**G_generate_numbered_names_m13(si1 **names, const si1 *prefix, si4 n_names);
tern			G_enforce_recommended_protection_m13(void);  // TRUE_m13 unless an app or the write engine set the global to FALSE_m13
tern			G_generate_password_data_m13(FPS_m13 *fps, const si1 *L1_pw, const si1 *L2_pw, const si1 *L3_pw, const si1 *L1_pw_hint, const si1 *L2_pw_hint, ui1 lib_generated_mask, tern check_policy, const ui1 *kdf_exponents); // writes the schema-1 SLOT TABLE into fps->uh & fills password data; a hint holding a password: refused if enforcing
tern			G_generate_password_m13(si1 *password, si4 n_chars, ui1 *suggested_kdf_exponent); // machine password: keyboard-ASCII, CSPRNG; n_chars<=0 => PASSWORD_BYTES; returns a LOW KDF exponent
si8			G_generate_recording_time_offset_m13(void *level_header, si8 recording_start_time_uutc); // level resolves the pg whose constants are set; NULL => current thread
si1			*G_generate_segment_name_m13(si1 *segment_name, FPS_m13 *fps);
ui8			G_generate_UID_m13(ui8 *uid);
si8			G_get_timeless_records_m13(void *level_header, ...);  // varargs(level->type_code == SSR_TYPE_CODE_m13): si4 seg_num; a level's timeless records alone, their count
tern			G_UID_reserved_m13(ui8 v); // TRUE_m13: a reserved bit pattern no random 8-byte field in a file may carry
void		*AT_guarded_table_alloc_m13(ui8 bytes);  // page-aligned, PROT_NONE guard pages either side; for computed read-forever tables
tern		AT_guarded_table_seal_m13(void *table, ui8 bytes);  // PROT_READ after filling: wild writes fault at the store
tern		AT_guarded_table_free_m13(void *table, ui8 bytes);  // restores RW & frees; (ptr, bytes) must match the alloc
si8			G_header_offset_m13(FILE_m13 *fp, const si1 *path);
tern			G_include_record_m13(ui4 type_code, si4 *record_filters);
si8			G_index_for_time_m13(void *level_header, si8 target_time, ui4 mode, ...);  // varargs(lh == NULL): si8 ref_index, si8 ref_time, sf8 rate
tern			G_init_global_tables_m13(tern init_all_tables);
tern			G_init_globals_m13(tern init_all_tables, const si1 *app_path, ...); // varargs(app_path): ui4 version_major, ui4 version_minor
tern			G_init_medlib_m13(tern init_all_tables, const si1 *app_path, ...); // varargs(app_path): ui4 version_major, ui4 version_minor;
tern			G_init_metadata_m13(FPS_m13 *fps, tern init_for_update);
tern			G_init_metadata_struct_m13(METADATA_m13 *md, ui4 type_code, tern init_for_update, PROC_GLOBS_m13 *pg); // bare-struct initializer (sections 2 & 3; section 1 untouched); NULL pg => current thread
SLICE_m13		*G_init_slice_m13(SLICE_m13 *slice);
tern			G_init_timezone_tables_m13(void);
tern			G_init_universal_header_m13(FPS_m13 *fps, ui4 type_code, tern generate_file_UID, tern originating_file);
tern			G_is_level_header_m13(void *ptr);
tern			G_is_video_data_m13(const si1 *path);
ui4			G_level_m13(const si1 *full_file_name, ui4 *input_type_code);
tern			G_local_timezone_m13(TIMEZONE_INFO_m13 *timezone_info); // from the machine's OWN timezone configuration (no network, no shell); FALSE: undetermined
tern			G_location_info_m13(LOCATION_INFO_m13 *loc_info, const si1 *ip_str, const si1 *ipinfo_token, tern set_timezone_globals, tern prompt);
tern			G_MED_file_m13(ui4 type_code);
ui4			G_MED_path_components_m13(const si1 *path, si1 *MED_dir, si1* MED_name); // passed path must exist (accepts a file within a MED directory)
ui4			G_MED_path_parse_m13(const si1 *path, si1 *MED_dir, si1 *MED_name); // as G_MED_path_components_m13(), but path need not exist (use when allocating a new MED tree)
ui4			G_MED_type_code_from_string_m13(const si1 *string);
const si1		*G_MED_type_string_from_code_m13(ui4 code);
tern			G_merge_metadata_m13(FPS_m13 *md_fps_1, FPS_m13 *md_fps_2, FPS_m13 *merged_md_fps);
tern			G_merge_universal_headers_m13(FPS_m13 *fps_1, FPS_m13 *fps_2, FPS_m13 *merged_fps);
void 			G_message_m13(const si1 *fmt, ...);
void			G_set_message_hook_m13(void (*hook)(const si1 *message));  // mirror G_message_m13() lines to an application screen; NULL disarms
#ifdef MATLAB_m13
tern			PROC_mex_interp_thread_m13(void);  // TRUE iff current thread is MATLAB's interpreter thread (the only thread mex API calls are legal on)
#endif
CHAN_m13		*G_open_channel_m13(CHAN_m13 *chan, SLICE_m13 *slice, const si1 *chan_path, void *parent, ui8 flags, const si1 *password);
pthread_rval_m13	G_open_channel_thread_m13(void *ptr);
tern			G_open_records_m13(void *level_header, ...);  // varagrgs(level == ssr): si4 seg_num
SSR_m13			*G_open_seg_sess_recs_m13(SESS_m13 *sess);
SEG_m13			*G_open_segment_m13(SEG_m13 *seg, SLICE_m13 *slice, const si1 *seg_path, void *parent, ui8 flags, const si1 *password);
pthread_rval_m13	G_open_segment_thread_m13(void *ptr);
tern			G_time_base_normalize_m13(sf8 *factor, si1 *units); // uUTC stated explicitly (factor 1 or none, in microseconds, as MED 1.0 wrote it): the no entry pair; TRUE uUTC
tern			G_content_profile_m13(const si1 *md_path, si4 segment_number, si8 start_time, si8 end_time, ui1 *profile); // a segment's observed content profile, from the record indices every reader of it sees, in [start_time, end_time]
ui1			G_content_profile_verdicts_m13(const MD_PROFILE_ENTRY_m13 *entries, si4 n_true); // the verdicts that follow from a profile's entries (n_true: the head's count)
si4			G_content_profile_readable_m13(const METADATA_SECTION_1_m13 *md1, ui4 type_code, si1 access_level); // MD_PROF_READ_*: a record type of a segment against an access level
tern			G_session_content_profile_m13(void *level_header, si4 *consistency, si4 *exposure); // open segments folded: UNKNOWN if any is, else the max; INCONSISTENT when segments disagree on a type's levels
si1			*G_time_base_string_m13(sf8 factor, const si1 *units, si1 *str, size_t bytes); // a time base said: "uUTC (no entry)" or "stored time x <factor> = <units>"
SESS_m13		*G_open_session_m13(SESS_m13 *sess, SLICE_m13 *slice, void *file_list, si4 list_len, ui8 flags, const si1 *password, const si1 *index_channel_name);
si8			G_pad_m13(ui1 *buffer, si8 content_len, ui4 alignment);
// applications needing the process-wide tables (HW_params, NET_params, ...) declare "extern GLOBALS_m13 *globals_m13;"
// read globals_m13->tables-> directly (external linkage in non-MATLAB builds; MATLAB_m13 sees the statics)
tern			G_path_parts_m13(const si1 *file_name, si1 *path, si1 *name, si1 *extension);
tern			G_plausible_oUTC_m13(si8 t, si8 near_otc); // t can be an oUTC time: not relative (negative) & within G_OUTC_PLAUSIBLE_USECS_m13 of near_otc (TIME_NO_ENTRY_m13: not checked)
void			G_pop_behavior_exec_m13(const si1 *function, const si4 line);
void			G_pop_function_exec_m13(const si1 *function, const si4 line);
PROC_GLOBS_m13		*G_proc_globs_m13(void *level_header); // level_header NULL: resolve by thread id / ancestry (first found); pass a level header to be exact
void			G_proc_globs_delete_m13(void *level_header);
tern			G_clear_time_constants_m13(PROC_GLOBS_m13 *pg); // OPT-IN: also discard the time constant VALUES (a close clears only the election); not synchronized
tern			G_proc_globs_clear_session_m13(PROC_GLOBS_m13 *pg); // release a CLOSING session's state from a pg that OUTLIVES it (the base process
									// call as the LAST act of session teardown: sess->path aliases current_session.path, so readers must have run already
PROC_GLOBS_m13		*G_proc_globs_find_m13(void *level_header); // as G_proc_globs_m13(), but no creation & no linkage (returns NULL if not found)
tern			G_proc_globs_init_m13(PROC_GLOBS_m13 *pg);
PROC_GLOBS_m13		*G_proc_globs_new_m13(void *level_header);
typedef tern		(*G_GRANT_UNSEAL_FN_m13)(const ui1 *ephemeral_public_key, const ui1 *kem_ciphertext, ui2 key_id, ui1 *secret); // external unseal of a grant slot: returns the 32-byte box secret; FALSE_m13: not this key
tern			G_arm_grant_key_m13(const ui1 *private_key); // OPEN BY GRANT: arm a grantee's hybrid PRIVATE key for THIS THREAD's next mode-K open (one-shot); NULL clears
tern			G_set_grant_unseal_callback_m13(G_GRANT_UNSEAL_FN_m13 callback); // external unseal for grant opens (process-wide; NULL disarms): offered each enabled grant slot
si4			G_key_path_count_m13(const UH_m13 *uh, tern anchor_present); // independent key paths a header offers (grants or password slots, +1 for an anchor); a revoke never takes it to zero
tern			G_uh_write_mode_K_m13(UH_m13 *uh, METADATA_SECTION_1_m13 *md1, ui1 (*K)[CRYPTO_K_BYTES_m13], const tern *K_valid, const ui1 *grantee_public_key, ui2 key_id, si1 grant_level); // mode-K table written whole from keys a credential reached (spec §12.2); PARTIAL grant: no slot above (§12.4)
tern			G_uh_add_grant_m13(UH_m13 *uh, METADATA_SECTION_1_m13 *md1, ui1 (*K)[CRYPTO_K_BYTES_m13], const tern *K_valid, const ui1 *grantee_public_key, ui2 key_id, si1 level); // a second grant into a free slot of a mode-K header; refused above the table's top or when both slots are in use
tern			G_uh_revoke_grant_m13(UH_m13 *uh, ui2 key_id, tern anchor_present); // clear & zero that grant; REFUSED for the last key path (use G_uh_destroy_m13()); caller evicts cache & re-attests
tern			G_uh_destroy_m13(UH_m13 *uh); // removes every key path ON PURPOSE: this copy becomes permanently unreadable (decommissioned)
si8			G_convert_to_mode_K_m13(const si1 *sess_path, const si1 *password, const ui1 *grantee_public_key, ui2 key_id, si1 grant_level, const ui1 *verify_private_key, si4 anchor_policy); // P -> K, spec §12.2: top password opens; VERIFY opens by grant alone; all files rewritten; -1: refused
si8			G_convert_to_mode_K_by_anchor_m13(const si1 *sess_path, const ui1 *anchor_private_key, const ui1 *kem_secret_key, const ui1 *grantee_public_key, ui2 key_id, si1 grant_level, const ui1 *verify_private_key, si4 anchor_policy); // as above, the ANCHOR HOLDER converting: K_3 from section 1's anchor slot
tern			G_verify_mode_K_session_m13(const si1 *sess_path, si1 grant_level); // spec §12.5: mode K with a grant, NO password slot in the header, no hint byte in any metadata file
si8			G_add_grant_m13(const si1 *sess_path, const ui1 *grant_private_key, const ui1 *grantee_public_key, ui2 key_id, si1 level, const ui1 *verify_private_key); // mode K: a second grant; new path VERIFIED before anything is written; files rewritten & re-attested; cache evicted
si8			G_revoke_grant_m13(const si1 *sess_path, const ui1 *grant_private_key, ui2 key_id); // mode K: clear & zero that grant in every file; NEVER the last key path (use G_uh_destroy_m13()); cache evicted
si8			G_rotate_grant_m13(const si1 *sess_path, const ui1 *grant_private_key, ui2 old_key_id, const ui1 *new_public_key, ui2 new_key_id, const ui1 *verify_private_key); // mode K: delete & recreate: old grant out, new one in, new path verified first, one rewrite
si8			G_change_password_m13(const si1 *sess_path, const si1 *credential_password, si1 level, const si1 *new_password, const si1 *new_hint); // mode P: CHANGE or ENROL the level's password (needs the level above when a fold carries it); hint replaced or CLEARED
si8			G_revert_to_mode_P_m13(const si1 *src_session, const si1 *dst_session, const ui1 *grant_private_key, const si1 *new_L1, const si1 *new_L2, const si1 *new_L3); // spec §12.3 REVERSION: mode-K session -> NEW mode-P tree (dst must not exist), new passwords, K_3 fresh; -1: refused
tern			G_anchor_key_m13(const ui1 *anchor_private_key, const ui1 *kem_secret_key, const METADATA_SECTION_1_m13 *md1, const UH_m13 *uh, ui1 *K_3_out); // anchor holder's K_3, unsealed from section 1 & CONFIRMED by walk & verifier; arm with G_arm_session_key_m13()
tern			G_arm_session_key_m13(const ui1 *master); // OPEN BY KEY: arm a 32-byte schema-1 K for THIS THREAD's next no-password open (one-shot, scrubbed at next gate entry)
tern			G_derive_master_m13(const si1 *password, si4 level, UH_m13 *universal_header, ui1 *master_out); // OPEN BY KEY export: derive & VALIDATE the 16-byte master for level 1 or 2 (password + a universal header)
tern			G_process_key_data_m13(FPS_m13 *fps, const ui1 *master); // OPEN BY KEY, SINGLE-THREADED (before concurrent readers): populate password data from a 16-byte master
tern			G_process_password_data_m13(FPS_m13 *fps, const si1 *unspecified_pw);
ui8			PROC_process_token_m13(void); // this process's identity (what its objects record; see G_foreign_m13())
tern			G_propagate_flags_m13(void *level_header, ui8 new_flags);
void			G_push_behavior_exec_m13(const si1 *function, const si4 line, ui4 code);
void			G_push_function_exec_m13(const si1 *function, const si4 line);
tern			G_rates_vary_m13(SESS_m13 *sess);
CHAN_m13		*G_read_channel_m13(CHAN_m13 *chan, SLICE_m13 *slice, ...); // varargs(chan == NULL): const si1 *chan_path, void *parent, ui8 lh_flags, const si1 *password, const si1 *index_channel_name
pthread_rval_m13	G_read_channel_thread_m13(void *ptr);
si4			CS_read_file_m13(const si1 *cs_file_name, si4 n_available_channels, si4 **map, si4 **reverse_map, si1 ***names, sf8 **decimation_frequencies, ui4 **block_samples, si1 ***descriptions);
LH_m13			*G_read_data_m13(void *level_header, SLICE_m13 *slice, ...); // varargs(lh == NULL): const si1 *file_list, si4 list_len, ui8 lh_flags, const si1 *password, const si1 *index_channel_name
tern			RC_read_medlibrc_m13(const si1 *path, tern sequential); // path NULL == user file (~/.medlibrc); else an app's own RC, never written; sequential TRUE: emitted order
si8			G_read_records_m13(void *level_header, SLICE_m13 *slice, ...); // varargs(level->type_code == LH_SSR_m13): si4 seg_num
SEG_m13			*G_read_segment_m13(SEG_m13 *seg, SLICE_m13 *slice, ...); // varargs(seg == NULL): const si1 *seg_path, void *parent, ui8 lh_flags, const si1 *password
pthread_rval_m13	G_read_segment_thread_m13(void *ptr);
SESS_m13		*G_read_session_m13(SESS_m13 *sess, SLICE_m13 *slice, ...); // varargs(sess == NULL): void *file_list, si4 list_len, ui8 lh_flags, const si1 *password, const si1 *index_channel_name
si8			G_read_time_series_data_m13(SEG_m13 *seg, SLICE_m13 *slice);
UH_m13			*G_read_universal_header_m13(const si1 *path, UH_m13 *uh);
tern			G_recover_passwords_m13(const si1 *L3_password, UH_m13* universal_header, si1 *L1_out, si1 *L2_out); // level-3 password walks the FOLD down: pw_1 & pw_2 as STRINGS (schema 1); both outs NULL: print
si1			*G_recover_password_string_m13(si1 *password_string, ui1 target_level, const si1 *higher_level_pw, UH_m13 *universal_header); // TYPED password string of target_level (1 or 2) via the fold from a higher level's password; NULL on refusal
tern			G_recover_passwords_by_anchor_m13(const ui1 *anchor_private_key, const ui1 *kem_secret_key, const METADATA_SECTION_1_m13 *md1, const UH_m13 *uh, si1 *L1_out, si1 *L2_out); // ANCHOR HOLDER's side (spec §6.1): unseal K_3 from section 1's anchor slot, walk the fold
tern			G_random_bytes_m13(ui1 *buffer, si4 n_bytes); // SYSTEM ENTROPY (CSPRNG); random 8 bytes that land IN A FILE go through G_generate_UID_m13()
void			G_remove_behavior_exec_m13(const si1 *function, const si4 line, ui4 code);
void			G_remove_recording_time_offset_m13(si8 *time, si8 recording_time_offset);
tern			FILE_replace_commit_m13(const si1 *path, ui1 mode, si1 *kept_path); // working copy put in place of path with the original's permission bits; original set aside, copy renamed over
void			FILE_replace_discard_m13(const si1 *path); // the working copy removed (path untouched)
FILE_m13		*FILE_replace_open_m13(const si1 *path, tern copy); // path's working copy, opened for update (copy TRUE: path's bytes; else empty) - plain: no MED hooks
si4			FILE_replace_recover_m13(const si1 *dir); // an interrupted run's replacements below dir undone (originals back, copies removed); returns the number undone
tern			FILE_replace_settle_m13(const si1 *path, ui1 mode, tern keep_new, si1 *kept_path); // a held replacement: keep_new TRUE: original kept or removed (mode); FALSE: original back in place
tern			G_reset_metadata_for_update_m13(FPS_m13 *fps);
tern			G_reset_universal_header_for_reuse_m13(FPS_m13 *fps); // per-file lifecycle state only (UIDs, times, CRCs, n_entries); identity, session, crypto preserved: segment-slot reuse
si4			G_search_mode_m13(SLICE_m13 *slice);
si4			G_search_Sgmt_records_m13(Sgmt_REC_m13 *Sgmt_records, si4 n_segs, SLICE_m13 *slice, ui4 search_mode);
void			G_secure_erase_m13(void *buffer, ui8 n_bytes); // volatile zeroing of key material (plain memset before return/free is legally elided by optimizers)
si4			G_segment_for_index_m13(void *level_header, si8 target_index);
si4			G_segment_for_path_m13(const si1 *path);
si4			G_segment_for_time_m13(void *level_header, si8 target_time);
si8			G_live_frontier_idx_m13(SEG_m13 *seg);  // newest PROVEN sample/frame number, segment-relative; INDEX_NO_ENTRY when no index state open
si8			G_live_frontier_time_m13(SEG_m13 *seg);  // newest PROVEN time (settled: exact end; live: newest anchor's start_time - 1); TIME_NO_ENTRY when no index state open
si8			G_live_frontier_sess_time_m13(SESS_m13 *sess);  // session frontier = MINIMUM of the active channels' frontiers (live blocks are staggered); TIME_NO_ENTRY if none
si4			G_segment_range_m13(void *level_header, SLICE_m13 *slice);
ui4			*G_segment_video_start_frames_m13(FPS_m13 *vid_inds_fps, ui4 *n_video_files);
tern			G_session_directory_m13(FPS_m13 *fps);
si1			*G_session_name_by_code_m13(si1 *name); // "Sess_" & 8 hex digits from system entropy (no date, no identity); name: SESS_NAME_BY_CODE_BYTES_m13 bytes, NULL => allocated; NULL (error set): no random source
tern			G_session_name_is_by_time_m13(const si1 *name); // TRUE_m13: name is G_session_name_by_time_m13()'s form (with or without a "_<n>" suffix)
tern			G_name_identifies_m13(const si1 *name, const si1 * const *strings, si4 n_strings, si1 *reason, si4 reason_bytes); // TRUE_m13: a date (day & month, or month & year) or one of strings; UNKNOWN_m13: 6+ digits in a row; FALSE_m13: neither
si1			*G_session_name_by_time_m13(si1 *name); // "Sess_Www_dd_Mmm_yyyy_hh-mm-ss" from the current local time; name: SESS_NAME_BY_TIME_BYTES_m13 bytes, NULL == allocated (caller owns)
si1			*G_session_path_for_path_m13(const si1 *path, si1 *sess_path);
si8			G_session_samples_m13(void *level_header, sf8 rate);  // TIME SERIES accessor: a video channel is REFUSED - use G_session_frames_m13()
si8			G_session_frames_m13(void *level_header, sf8 frame_rate);  // VIDEO twin: REQUIRES a video CHANNEL level header (cameras drop frames independently)
tern			G_set_anchor_public_key_m13(const ui1 *public_key, ui2 key_ID); // X25519 recovery anchor key for later session creation (NULL clears; set at startup); alone: creation refused
tern			G_set_anchor_MLKEM_public_key_m13(const ui1 *public_key, ui2 kem_key_ID); // configure the ML-KEM-768 half of the HYBRID recovery anchor (NULL clears). Both keys or neither - either alone is refused at session creation
tern			G_set_enforce_recommended_protection_m13(tern enforce);  // an app's rc "Enforce Recommended Protection" (FALSE_m13 relaxes, else enforces); returns the previous setting
tern			G_set_encryption_map_m13(UH_m13 *uh, si1 metadata_section_2, si1 metadata_section_3, si1 time_series_data, si1 video_data); // stamp the session-wide encryption levels into a UH at creation (call on every UH)
void			G_set_error_exec_m13(const si1 *function, si4 line, si4 code, const si1 *message, ...); // vararg(code == E_SIG_m13): si4 sig_num (followed by optional formatting string values)
tern			G_set_session_globals_m13(void *level_header, const si1 *MED_path, const si1 *password);
void			PROC_set_signal_traps_m13(tern set);
tern			HSIG_set_signing_key_m13(const ui1 *ed25519_seed, const ui1 *mldsa_seed); // WRITER's hybrid key, process-wide, set at startup: Ed25519 & ML-DSA-65 seeds; NULL, NULL: UNSIGNED v1.0
tern			G_set_time_constants_m13(void *level_header, TIMEZONE_INFO_m13 *timezone_info, si8 session_start_time, tern prompt); // level resolves the pg whose constants are set; NULL => current thread
Sgmt_REC_m13		*G_Sgmt_records_m13(void *level_header, si4 search_mode);
ui4			G_Sgmt_records_source_m13(void *level_header, Sgmt_REC_m13 *Sgmt_recs);
tern			G_show_behavior_m13(ui4 behavior_code);
tern			G_show_contigua_m13(void *level_header);
tern			G_show_daylight_change_code_m13(DAYLIGHT_TIME_CHANGE_CODE_m13 *code, const si1 *prefix);
tern			G_show_error_m13(void);
tern			G_show_file_times_m13(FILE_TIMES_m13 *ft);
si4			G_show_function_stack_m13(pid_t_m13 _id);
void			G_show_globals_m13(void);
tern			G_show_level_header_m13(void *level_header);
tern			G_show_level_header_flags_m13(ui8 flags);
tern			G_show_location_info_m13(LOCATION_INFO_m13 *li);
void			FLOCK_show_m13(FLOCK_ENTRY_m13 *lock);
tern			G_show_metadata_m13(FPS_m13 *fps, METADATA_m13 *md, ui4 type_code);
tern			G_show_password_data_m13(PASSWORD_DATA_m13 *pwd, si1 pw_level);
tern			G_show_password_hints_m13(PASSWORD_DATA_m13 *pwd, si1 pw_level); // for an app's prompt (G_message_m13()): an open never prints a hint
tern			G_show_proc_globs_m13(void *level_header);
tern			G_show_records_m13(FPS_m13 *rec_data_fps, si4 *record_filters);
tern			G_show_Sgmt_records_m13(void *level_header, Sgmt_REC_m13 *Sgmt);
tern 			G_show_slice_m13(SLICE_m13 *slice);
tern			G_show_timezone_info_m13(const TIMEZONE_INFO_m13 *timezone_entry, tern show_DST_detail);
tern			G_show_universal_header_m13(FPS_m13 *fps, UH_m13 *uh);
void			PROC_signal_trap_m13(si4 sig_num);
tern			HSIG_sign_ed25519_m13(ui1 *signature, const ui1 *message, si8 message_bytes); // 64-byte Ed25519 signature (TR key exchange, until TR v3); FALSE_m13: none registered / failed
tern			HSIG_sign_hybrid_m13(ui1 *signature, const si1 *purpose, const ui1 *message, si8 message_bytes); // hybrid signature under the registered key; FALSE_m13: none registered, or signer failed
tern			HSIG_signing_hybrid_public_key_m13(HSIG_PUBLIC_KEY_m13 *key); // TRUE_m13 & the registered key's public half (key may be NULL: a query); FALSE_m13 none registered
tern			HSIG_signing_public_key_m13(ui1 *public_key); // TRUE_m13 & 32-byte public key (NULL: a query); FALSE_m13: none registered
si4			HSIG_trusted_signing_keys_m13(const HSIG_PUBLIC_KEY_m13 **keys); // trust set: count, & entries if keys != NULL (read-only); 0: no trust set
tern			G_sort_channels_by_acq_num_m13(SESS_m13 *sess);
tern			G_rec_inds_ordered_m13(REC_IDX_m13 *inds, si8 n_recs); // backward abort-early order scan (TIME_NO_ENTRY counts as unordered)
tern			G_sort_records_m13(FPS_m13 *rec_inds_fps, FPS_m13 *rec_data_fps);
tern			G_swap_names_m13(void *level_header);
// returns TRUE_m13 if an operator responded (including an empty entry accepting the default),
// UNKNOWN_m13 if input was exhausted & the default was applied with nobody present, FALSE_m13 on
// error or a required entry with no input.  Prompts guarding irreversible actions must test for
// UNKNOWN_m13 & take the conservative branch rather than trusting the default.
void			G_task_begin_exec_m13(const si1 *function, si4 line, ui4 behavior); // see THE ERROR MODEL (MARK: MED Errors)
si4			G_task_end_exec_m13(const si1 *function, si4 line, E_REPORT_m13 *report); // returns the task's error code
tern			G_terminal_entry_m13(const si1 *prompt, si1 type, void *buffer, void *default_input, tern required, tern validate);
tern			G_terminal_password_bytes_m13(const si1 *password, si1 *password_bytes);
tern			G_ternary_entry_m13(const si1 *entry);
void			G_thread_exit_m13(void);
void			G_thread_job_exit_m13(pid_t_m13 _id, pid_t_m13 parent);  // what a thread's job leaves in the library: G_thread_exit_m13() minus the list entry
void			G_thread_keys_retire_m13(void);  // a host that unloads the library (MATLAB mex) must call this first
si8			G_time_for_index_m13(void *level_header, si8 target_index, ui4 mode, ...);  // varargs(level_header == NULL): si8 ref_index, si8 ref_time, sf8 rate
void			G_update_access_time_m13(void *level_header);
tern			G_update_channel_name_m13(CHAN_m13 *chan);
tern			G_update_channel_name_header_m13(const si1 *path, const si1 *fs_name, si8 record_time); // record_time: CSig carry's oUTC (TIME_NO_ENTRY_m13: carried records keep their time)
tern			G_update_MED_type_m13(void *level_header, const si1 *path, REKEY_CTX_m13 *rk, tern commit); // level_header: any lh of session; rk: re-key ctx (NULL: none); commit FALSE_m13: memory only
tern			G_update_MED_version_m13(FPS_m13 *fps);
tern			G_update_MED_version_repair_m13(FPS_m13 *fps, ui1 mode); // repair_MED's update: repairs damaged files up to the damage; mode: keep originals or not
tern			G_update_session_name_m13(FPS_m13 *fps);
tern			G_valid_file_code_m13(ui4 type_code);
tern			G_valid_level_code_m13(ui4 type_code);
tern			G_valid_name_m13(const si1 *name); // session/channel/segment base names; rejects the reserved "parity" prefix (for writers, at name creation time)
tern			G_valid_tern_m13(tern *val);
tern			G_validate_record_data_CRCs_m13(FPS_m13 *fps);
tern			G_validate_time_series_data_CRCs_m13(FPS_m13 *fps);
tern			G_validate_video_data_CRCs_m13(FPS_m13 *fps);
void			G_set_warning_hook_m13(void (*hook)(const si1 *warning));  // every G_warning_message_m13() line to an application's log, shown on screen or not; NULL disarms
void			G_warning_message_m13(const si1 *fmt, ...) FMT_ATTR_m13(1, 2);
void			RC_write_medlibrc_m13(const si1 *path);

// Prototypes (library internal)
void	G_behavior_stack_exec_reset_m13(const si1 *function, si4 line, ui4 code);
void	G_build_kdf_salt_m13(UH_m13 *uh, ui1 *salt);  // salt = session UID (8) then kdf_salt_extension (8) == 128 bits: SALT_BASE
sf8 G_channel_rate_m13(CHAN_m13 *chan);
tern	G_content_profile_core_m13(const si1 *md_path, si4 segment_number, si8 start_time, si8 end_time, ui1 *profile, tern *disagrees);
si4 G_DST_offset_lh_m13(void *level_header, si8 uutc);

// fork check & from-scratch reset (each module's part sits beside its state)
tern G_foreign_file_m13(void *fp, tern quiet, const si1 *function);
tern G_foreign_fps_m13(FPS_m13 *fps, tern quiet, const si1 *function);
void PROC_fork_check_m13(void);
void PROC_fork_child_end_m13(void);
tern	G_init_error_tables_m13(void);
ui4	G_level_from_base_name_m13(si1 *path, si1 *level_path);
tern	G_plain_stream_m13(FILE *fp);
tern G_proc_globs_ambiguous_m13(LH_m13 *lh);
CHAN_m13 *G_read_ref_chan_m13(SESS_m13 *sess);
void G_relayout_MED10_metadata_m13(ui1 *rd, ui4 metadata_type_code);
si1 *G_repair_dir_m13(const si1 *path, si1 *dir);
sf8	G_settled_tail_rate_m13(SEG_m13 *seg);
#ifdef WINDOWS_m13
tern	G_stdin_is_console_m13(void);
#endif
void		G_task_close_m13(E_TASK_THREAD_m13 *tt, E_TASK_m13 *cell);
E_TASK_m13	*G_task_effective_m13(tern *forwarded);
ERROR_m13	*G_task_error_m13(E_TASK_m13 *cell);
ui8		G_task_launch_pin_m13(void);
E_TASK_m13	*G_task_open_m13(E_TASK_THREAD_m13 *tt);
void		G_task_pin_m13(ui8 id);
E_TASK_THREAD_m13	*G_task_thread_m13(tern create);
void		G_task_thread_enter_m13(ui8 joined_id, tern own_task);
void		G_task_unpin_m13(ui8 id);
tern G_rename_header_ok_m13(const UH_m13 *uh, const si1 *path);

// Prototypes (library internal)
tern	G_chan_name_conflicts_m13(const si1 *chan_path, const si1 *sess_dir, const si1 *fs_name, const si1 *uh_name);
tern	G_chan_name_dirs_m13(const si1 *chan_path, const si1 *fs_name, const si1 *uh_name, const si1 *seg_ext);
tern	G_chan_name_file_update_m13(const si1 *dir, const si1 *fs_name, const si1 *uh_name, const si1 *sufx, const si1 *ext, si8 record_time);
tern	G_anchor_seal_m13(const UH_m13 *uh, METADATA_SECTION_1_m13 *md1, const ui1 *K_3);
tern	G_anchor_unseal_m13(const UH_m13 *uh, const METADATA_SECTION_1_m13 *md1, const ui1 *anchor_private_key, const ui1 *kem_secret_key, ui1 *K_3);
tern	RC_apply_medlibrc_m13(si1 *buffer, tern sequential, tern *missing_fields);
tern	G_behavior_stack_grow_m13(BEHAVIOR_STACK_m13 *stack);
#if (defined MACOS_m13 || defined LINUX_m13)
void	G_behavior_stack_reclaim_m13(void *ptr);
void	G_behavior_stack_key_create_m13(void);
void	G_behavior_stack_register_m13(BEHAVIOR_m13 *behaviors);
#endif
#if defined(WINDOWS_m13)
VOID WINAPI	G_behavior_stack_reclaim_m13(PVOID ptr);
BOOL CALLBACK	G_behavior_stack_key_create_m13(PINIT_ONCE once, PVOID param, PVOID *ctx);
void	G_behavior_stack_register_m13(BEHAVIOR_m13 *behaviors);
#endif
tern	G_chan_produced_m13(CHAN_m13 *chan, si4 last_seg_idx);
tern	G_chan_time_base_m13(CHAN_m13 *chan, sf8 *factor, si1 *units);
si8	G_commit_session_crypto_m13(const si1 *sess_path, const UH_m13 *old_uh, const UH_m13 *scratch, const METADATA_SECTION_1_m13 *md1_tmpl);
si8	G_convert_to_mode_K_core_m13(const si1 *sess_path, UH_m13 *uh, METADATA_SECTION_1_m13 *md1, ui1 (*K)[CRYPTO_K_BYTES_m13], tern *K_valid, si1 access, const ui1 *grantee_public_key, ui2 key_id, si1 grant_level, const ui1 *verify_private_key, si4 anchor_policy);
void	G_copy_password_data_m13(UH_m13 *dst, const UH_m13 *src);
ui4	G_default_behavior_code_m13(void);
void	G_derive_from_K_m13(PASSWORD_DATA_m13 *pwd, si1 level, const ui1 *K);
void	G_derive_level_key_m13(const ui1 *K, const si1 *label, si1 level, ui1 *key);
#if (defined MACOS_m13 || defined LINUX_m13)
void	G_dir_unopenable_m13(const si1 *level, const si1 *path);
#endif
SESS_m13	*G_empty_session_m13(SESS_m13 *sess, SLICE_m13 *slice);
void	G_empty_Sgmt_recs_list_m13(Sgmt_RECS_LIST_m13 *list);
#if defined(FT_DEBUG_m13)
const si1	*G_error_chain_name_m13(pid_t_m13 _id);
#endif
void	G_error_copy_m13(ERROR_m13 *dst, ERROR_m13 *src);
void	G_error_reset_m13(ERROR_m13 *err);
void	G_error_to_report_m13(ERROR_m13 *err, E_REPORT_m13 *report);
#if !defined(MATLAB_m13)
void	PROC_exit_backstop_m13(void);
#endif
void	G_fork_reset_m13(PROC_PROCESS_m13 *p);
void	G_fork_thread_m13(PROC_PROCESS_m13 *p);
si8	G_index_for_ref_index_m13(CHAN_m13 *chan, CHAN_m13 *ref_chan, si8 ref_idx);
void	*G_init_alloc_m13(size_t n_members, size_t el_size);
void	G_init_crypto_ctl_m13(UH_m13 *uh);
void	G_kek_m13(const UH_m13 *uh, const UH_SLOT_HDR_m13 *hdr, const ui1 *secret, si4 secret_bytes, ui1 *kek);
tern	G_live_ephemeral_strip_m13(void *level_header, FPS_m13 *test_fps);
si8	G_live_segment_start_time_m13(SEG_m13 *seg);
sf8	G_live_tail_rate_m13(SEG_m13 *seg);
tern	G_local_timezone_at_m13(TIMEZONE_INFO_m13 *timezone_info, si8 ref_time);
void	G_local_timezone_no_DST_m13(TIMEZONE_INFO_m13 *timezone_info);
tern	G_location_info_token_file_m13(si1 *path, const si1 *token);
void	G_lock_key_memory_m13(void *p, si8 n);
void	G_md1_sync_grants_m13(const UH_m13 *uh, METADATA_SECTION_1_m13 *md1);
si8	RC_medlibrc_lock_m13(const si1 *path);
void	RC_medlibrc_unlock_m13(si8 lock);
tern	G_metadata_body_CRC_ok_m13(const UH_m13 *uh, const METADATA_m13 *md, const si1 *path);
si1	*G_password_class_list_m13(ui1 classes, si1 *buf);
PROC_GLOBS_m13	*G_proc_globs_open_m13(LH_m13 *lh);
#if !defined(MATLAB_m13)
tern	PROC_process_here_m13(void);
#endif
void	PROC_process_init_m13(void);
void	PROC_process_reset_m13(void);
pid_t_m13	PROC_process_root_m13(void);
void	G_profile_add_index_m13(const si1 *ri_path, si8 start_time, si8 end_time, G_PROFILE_ACC_m13 *acc, si4 *n_acc, tern *disagrees);
si4	G_profile_cmp_m13(const void *a, const void *b);
si4	G_profile_rank_m13(ui4 type_code, ui1 *flags);
#if (defined MACOS_m13 || defined LINUX_m13)
si4	G_read_password_line_m13(si1 *buf);
#endif
tern	G_read_session_head_m13(const si1 *sess_path, UH_m13 *uh, METADATA_SECTION_1_m13 *md1, si1 *md_path);
void	G_read_ts_error_m13(SEG_m13 *seg, si8 block, const si1 *cause, tern newer);
tern	G_record_pair_m13(const si1 *dir, const si1 *name);
tern	G_record_pairs_m13(const si1 *dir);
tern	FILE_replace_keep_m13(const si1 *path, const si1 *held, ui1 mode, si1 *kept_path);
tern	FILE_replace_listed_m13(const si1 *path, tern add);
tern	FILE_replace_sync_m13(const si1 *path);
tern	G_restore_pre_sort_m13(const si1 *path, const si1 *tmp_path);
tern	G_rewrite_crypto_header_m13(const si1 *path, const UH_m13 *tmpl, const METADATA_SECTION_1_m13 *tmpl_md1, tern zero_hints, tern re_attest, si8 record_time);
si8	G_rewrite_session_crypto_m13(const si1 *sess_path, const UH_m13 *tmpl, const METADATA_SECTION_1_m13 *tmpl_md1, tern zero_hints, tern re_attest);
si8	G_rewrite_session_crypto_walk_m13(const si1 *dir, const UH_m13 *tmpl, const METADATA_SECTION_1_m13 *tmpl_md1, tern zero_hints, tern re_attest, si8 record_time, si4 mode, si8 *n_refused);
si8	G_rewrite_session_crypto_walk_inner_m13(const si1 *sess_path, const UH_m13 *tmpl, const METADATA_SECTION_1_m13 *tmpl_md1, tern zero_hints, tern re_attest);
void	G_seg_file_unopenable_m13(SEG_m13 *seg, const si1 *path, E_REPORT_m13 *rep);
si8	G_session_count_m13(void *level_header, sf8 rate, ui4 type_code, ui8 chan_UID);
tern	G_session_open_by_grant_m13(const si1 *sess_path, const ui1 *grant_private_key, UH_m13 *uh, METADATA_SECTION_1_m13 *md1, ui1 (*K)[CRYPTO_K_BYTES_m13], tern *K_valid, ui1 *access);
tern	G_settle_time_base_m13(PROC_GLOBS_m13 *pg, const si1 *what, CHAN_m13 **ts, si4 n_ts, CHAN_m13 **vid, si4 n_vid);
void	G_Sgmt_record_v11_m13(Sgmt_REC_m13 *Sgmt_rec, const ui1 *rec);
void	G_shared_password_levels_m13(const UH_m13 *uh, const si1 *pw_bytes, si1 skip_level, tern *shared, ui1 *exps, ui1 (*K)[CRYPTO_K_BYTES_m13]);
void	G_show_crypto_slot_m13(const si1 *name, const UH_SLOT_HDR_m13 *hdr);
void	G_show_crypto_slots_m13(const UH_m13 *uh);
tern	G_show_error_record_m13(ERROR_m13 *err);
void	G_slot_unwrap_m13(const UH_m13 *uh, const UH_SLOT_HDR_m13 *hdr, const ui1 *wrap, si4 payload_bytes, const ui1 *secret, si4 secret_bytes, ui1 *payload);
tern	G_slot_write_m13(const UH_m13 *uh, UH_SLOT_HDR_m13 *hdr, ui1 *wrap, si4 payload_bytes, si1 level, ui1 key_source, ui1 flags, ui2 exponent_or_key_id, const ui1 *secret, si4 secret_bytes, const ui1 *payload);
#if defined(WINDOWS_m13)
si4	G_read_password_line_m13(si1 *buf);
#endif
tern	G_string_opens_level_m13(const UH_m13 *uh, const si1 *string, si1 level, const ui1 *K_expected);
E_TASK_m13	*G_task_cell_m13(ui8 id);
void	G_task_fork_thread_m13(void);
void	G_task_forward_m13(E_TASK_m13 *cell);
void	G_task_release_m13(E_TASK_m13 *cell);
#if defined(FT_DEBUG_m13)
FT_SNAPSHOT_m13	*G_task_snapshot_m13(E_TASK_m13 *cell, tern create);
#endif
void	G_task_thread_exit_m13(void);
void	G_task_thread_leave_m13(E_TASK_THREAD_m13 *tt);
#if (defined MACOS_m13 || defined LINUX_m13)
void	G_task_thread_reclaim_m13(void *ptr);
void	G_task_thread_key_create_m13(void);
#endif
#if defined(WINDOWS_m13)
VOID WINAPI	G_task_thread_reclaim_m13(PVOID ptr);
BOOL CALLBACK	G_task_thread_key_create_m13(PINIT_ONCE once, PVOID param, PVOID *ctx);
#endif
void	G_task_thread_register_m13(E_TASK_THREAD_m13 *tt);
si1	G_top_level_m13(const UH_m13 *uh);
#if defined(WINDOWS_m13)
DWORD WINAPI	PROC_trap_watchdog_m13(LPVOID arg);
#endif
tern	G_try_grant_slots_m13(const UH_m13 *uh, const METADATA_SECTION_1_m13 *md1, const ui1 *private_key, ui1 (*K)[CRYPTO_K_BYTES_m13], tern *K_valid, ui1 *access_level);
tern	G_try_password_slots_m13(const UH_m13 *uh, const si1 *pw_bytes, ui1 (*K)[CRYPTO_K_BYTES_m13], tern *K_valid, si1 (*pw)[PASSWORD_BYTES_m13 + 1], ui1 *access_level);
tern	G_uh_write_mode_P_m13(UH_m13 *uh, si1 (*pw_bytes)[PASSWORD_BYTES_m13], const tern *present, const ui1 *exps, ui1 (*K)[CRYPTO_K_BYTES_m13], const tern *have_K);
tern	G_update_keep_original_m13(const si1 *path, si1 *kept_path);
void	G_update_MED_walk_m13(void *level_header, const si1 *dir, REKEY_CTX_m13 *rk, si4 mode, UPDATE_WALK_m13 *walk);
tern	G_update_write_temp_m13(const si1 *path, ui1 *data, si8 len);
si4	UTF8_seq_len_m13(si4 lead);
void	G_verifier_m13(const ui1 *K_1, ui1 *verifier);
tern	G_verify_hints_zero_walk_m13(const si1 *dir);
tern	G_verify_new_grant_m13(const UH_m13 *scratch, const METADATA_SECTION_1_m13 *md1, const ui1 *verify_private_key, si1 level, const ui1 *K_level);
ui8	G_video_chan_UID_m13(CHAN_m13 *chan);
tern	G_walk_chain_m13(const UH_m13 *uh, si1 level, const ui1 *K_level, ui1 (*K)[CRYPTO_K_BYTES_m13], tern *K_valid, si1 (*pw)[PASSWORD_BYTES_m13 + 1]);
void	G_warn_absent_segments_m13(SESS_m13 *sess, si4 start_seg_num, si4 end_seg_num);
si4	NM_alnum_lower_m13(const si1 *s, si1 *out, si4 out_bytes);
tern	NM_month_m13(const si1 *s, si4 *len);
si4	PW_char_pool_m13(const si1 *password, si4 len);
sf8	PW_dictionary_cost_m13(const si1 *lower, const si1 *unleet, const si1 *orig, si4 start, si4 len);
tern	PW_keyboard_adjacent_m13(si1 a, si1 b);
sf8	PW_log2_m13(sf8 x);
sf8	PW_token_cost_m13(const si1 *lower, const si1 *unleet, const si1 *orig, si4 start, si4 len, si4 pool);
si1	PW_unleet_m13(si1 c);
si8	G_relabel_record_time_m13(void *level_header);
tern	G_sess_name_check_m13(const si1 *dir);
void	XTS_block_m13(ui1 *in, ui1 *out, const ui1 *t, ui1 *key, tern encrypt, ui1 state[][4]);
tern	XTS_crypt_m13(ui1 *data, si8 len, const ui1 *tweak, ui1 *data_key, ui1 *tweak_key, tern encrypt);
void	XTS_mul_alpha_m13(ui1 *t);
#if defined(MATLAB_m13)
si4	G_mexPrintf_m13(const si1 *str);
#endif



//**********************************************************************************//
//***********************  Windows-specific (WN) Functions  ************************//
//**********************************************************************************//

#ifdef WINDOWS_m13

// function typedefs for NTdll dylib()

typedef struct _IO_STATUS_BLOCK {
	union {
		NTSTATUS Status;
		PVOID Pointer;
	};
	ULONG_PTR Information;
} IO_STATUS_BLOCK, *PIO_STATUS_BLOCK;

typedef enum _FILE_INFORMATION_CLASS {
	FileDirectoryInformation = 1,
	FileFullDirectoryInformation = 2,
	FileBothDirectoryInformation = 3,
	FileBasicInformation = 4,  // supported by WN_query_file_information_m13()
	FileStandardInformation = 5,
	FileInternalInformation = 6,
	FileEaInformation = 7,
	FileAccessInformation = 8,  // supported by WN_query_file_information_m13()
	FileNameInformation = 9,
	FileRenameInformation = 10,
	FileLinkInformation = 11,
	FileNamesInformation = 12,
	FileDispositionInformation = 13,
	FilePositionInformation = 14,
	FileFullEaInformation = 15,
	FileModeInformation = 16,
	FileAlignmentInformation = 17,
	FileAllInformation = 18,
	FileAllocationInformation = 19,
	FileEndOfFileInformation = 20,
	FileAlternateNameInformation = 21,
	FileStreamInformation = 22,
	FilePipeInformation = 23,
	FilePipeLocalInformation = 24,
	FilePipeRemoteInformation = 25,
	FileMailslotQueryInformation = 26,
	FileMailslotSetInformation = 27,
	FileCompressionInformation = 28,
	FileObjectIdInformation = 29,
	FileCompletionInformation = 30,
	FileMoveClusterInformation = 31,
	FileQuotaInformation = 32,
	FileReparsePointInformation = 33,
	FileNetworkOpenInformation = 34,
	FileAttributeTagInformation = 35,
	FileTrackingInformation = 36,
	FileIdBothDirectoryInformation = 37,
	FileIdFullDirectoryInformation = 38,
	FileValidDataLengthInformation = 39,
	FileShortNameInformation = 40,
	FileIoCompletionNotificationInformation = 41,
	FileIoStatusBlockRangeInformation = 42,
	FileIoPriorityHintInformation = 43,
	FileSfioReserveInformation = 44,
	FileSfioVolumeInformation = 45,
	FileHardLinkInformation = 46,
	FileProcessIdsUsingFileInformation = 47,
	FileNormalizedNameInformation = 48,
	FileNetworkPhysicalNameInformation = 49,
	FileIdGlobalTxDirectoryInformation = 50,
	FileIsRemoteDeviceInformation = 51,
	FileUnusedInformation = 52,
	FileNumaNodeInformation = 53,
	FileStandardLinkInformation = 54,
	FileRemoteProtocolInformation = 55,
	FileRenameInformationBypassAccessCheck = 56,
	FileLinkInformationBypassAccessCheck = 57,
	FileVolumeNameInformation = 58,
	FileIdInformation = 59,
	FileIdExtdDirectoryInformation = 60,
	FileReplaceCompletionInformation = 61,
	FileHardLinkFullIdInformation = 62,
	FileIdExtdBothDirectoryInformation = 63,
	FileDispositionInformationEx = 64,
	FileRenameInformationEx = 65,
	FileRenameInformationExBypassAccessCheck = 66,
	FileDesiredStorageClassInformation = 67,
	FileStatInformation = 68,
	FileMemoryPartitionInformation = 69,
	FileStatLxInformation = 70,
	FileCaseSensitiveInformation = 71,
	FileLinkInformationEx = 72,
	FileLinkInformationExBypassAccessCheck = 73,
	FileStorageReserveIdInformation = 74,
	FileCaseSensitiveInformationForceAccessCheck = 75,
	FileKnownFolderInformation = 76,
	FileStatBasicInformation = 77,
	FileId64ExtdDirectoryInformation = 78,
	FileId64ExtdBothDirectoryInformation = 79,
	FileIdAllExtdDirectoryInformation = 80,
	FileIdAllExtdBothDirectoryInformation = 81,
	FileStreamReservationInformation,
	FileMupProviderInfo,
	FileMaximumInformation
} FILE_INFORMATION_CLASS, *PFILE_INFORMATION_CLASS;

typedef struct _FILE_BASIC_INFORMATION {
	LARGE_INTEGER	CreationTime;
	LARGE_INTEGER	LastAccessTime;
	LARGE_INTEGER	LastWriteTime;
	LARGE_INTEGER	ChangeTime;
	ULONG		FileAttributes;
} FILE_BASIC_INFORMATION, *PFILE_BASIC_INFORMATION;

typedef DWORD	ACCESS_MASK;

typedef struct _FILE_ACCESS_INFORMATION {
  ACCESS_MASK	AccessFlags;
} FILE_ACCESS_INFORMATION, *PFILE_ACCESS_INFORMATION;

// function typedef for WN_query_information_file_m13()
typedef HRESULT (CALLBACK* NTQUERYINFOFILETYPE)(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, FILE_INFORMATION_CLASS);

// function typedefs for WN_sleep_m13()
typedef HRESULT (CALLBACK* ZWSETTIMERRESTYPE)(ULONG, BOOLEAN, ULONG *);
typedef HRESULT (CALLBACK* NTDELAYEXECTYPE)(BOOLEAN, LARGE_INTEGER *);
typedef HRESULT (CALLBACK* NTQUERYSEMAPHORETYPE)(HANDLE, ULONG, PVOID, ULONG, PULONG);  // ntdll's NtQuerySemaphore(): sem_getvalue_m13()
typedef struct {  // NtQuerySemaphore()'s SemaphoreBasicInformation (class 0)
	LONG	CurrentCount;
	LONG	MaximumCount;
} SEMAPHORE_BASIC_INFORMATION_m13;

// Prototypes
tern		WN_cleanup_m13(void);
tern		WN_clear_m13(void);
si8		WN_date_to_uutc_m13(sf8 date);
tern		WN_init_terminal_m13(void);
si4 		WN_ls_1d_to_buf_m13(const si1 **dir_strs, si4 n_dirs, tern full_path, si1 **buffer);
si4		WN_ls_1d_to_tmp_m13(const si1 **dir_strs, si4 n_dirs, tern full_path, si1 *temp_file);
void		WN_nap_m13(ui8 ns);  // total nanoseconds (no timespec: UCRT tv_nsec is 4 bytes)
void		*WN_query_information_file_m13(void *fp, si4 info_class, void *fi);
tern		WN_reset_terminal_m13(void);
tern		WN_socket_startup_m13(void);
si4		WN_system_m13(const si1 *command);
si8		WN_time_to_uutc_m13(FILETIME win_time);
sf8		WN_uutc_to_date_m13(si8 uutc);
FILETIME	WN_uutc_to_win_time_m13(si8 uutc);
tern		WN_windify_file_paths_m13(si1 *target, const si1 *source);
si1		*WN_windify_format_string_m13(const si1 *fmt);
#endif // WINDOWS_m13
si8		WN_filetime_to_uutc_m13(ui1 *win_filetime); // for conversion of windows file time to uutc on any platform (defined outside the guard - keep this prototype outside too)

// Prototypes (library internal)
si8	WN_DATE_to_uutc_m13(sf8 date);
#ifdef WINDOWS_m13
BOOL CALLBACK	WN_ntdll_init_m13(PINIT_ONCE once, PVOID param, PVOID *ctx);
#endif
#ifdef WINDOWS_m13
si4 WN_open_share_delete_m13(const si1 *path, si4 oflag, si4 pmode);
#endif



//**********************************************************************************//
//*******************  MED Alignment Checking (ALCK) Functions  ********************//
//**********************************************************************************//

// Prototypes



//**********************************************************************************//
//********************  MED Allocation Tracking (AT) Functions  ********************//
//**********************************************************************************//

// AT MAP, the always-on tier (compile out with AT_OFF_m13): live-allocation map, address -> bytes
// answers heap_allocated_m13() & malloc_size_m13() exactly; separate from the AT list (hot path vs on demand)
// its own memory uses raw calloc/realloc/free, never the *_m13 wrappers (they call into this map: recursion)

#ifndef AT_OFF_m13

#define AT_MAP_SHARD_BITS_m13		6  // 64 shards: contention is 1/64, & each shard grows independently
#define AT_MAP_SHARDS_m13		(1 << AT_MAP_SHARD_BITS_m13)
#define AT_MAP_INIT_SHARD_SLOTS_m13	256  // per shard (16384 slots total initially): 256 KB, grown as needed
#define AT_MAP_TOMBSTONE_m13		((void *) (ui8) 1)  // deleted slot: probe continues past it, insert may reuse it

typedef struct {
	void	*address;  // NULL: never used (probe stops); AT_MAP_TOMBSTONE_m13: deleted (probe continues)
	ui8	bytes;  // REQUESTED bytes (not the allocator's rounded-up usable size - see malloc_size_m13())
} AT_SLOT_m13;

typedef struct {  // multiple thread access
	pthread_mutex_t_m13	mutex;
	AT_SLOT_m13		*slots;
	si8			capacity;  // always a power of 2 (mask-indexed)
	si8			count;  // live entries
	si8			tombstones;  // counted so a rehash can reclaim them before capacity is grown
	tern			forgotten;  // forked child's: emptied at fork; a miss is a parent-era block, declined quietly
} AT_MAP_SHARD_m13;

typedef struct {
	AT_MAP_SHARD_m13	shards[AT_MAP_SHARDS_m13];
	_Atomic tern		initialized;  // UNKNOWN before init: all operations are no-ops & report UNKNOWN
} AT_MAP_m13;

tern	AT_map_init_m13(void);
void	AT_map_free_m13(void);
tern	AT_map_insert_m13(void *address, ui8 bytes);  // TRUE inserted; FALSE on failure; replaces any existing entry
tern	AT_map_remove_m13(void *address);  // TRUE if it was present & live
tern	AT_map_find_m13(void *address, ui8 *bytes);  // TRUE if live (bytes may be NULL); UNKNOWN if map not initialized
si8	AT_map_live_count_m13(void);
ui8	AT_map_live_bytes_m13(void);

#endif // AT_OFF_m13

// declared unconditionally: the one deregistration point for both AT tiers (live map & AT_DEBUG_m13 list)
// free_m13() & AT_aligned_free_m13() = deregister, then free; handing ownership out of the library = this, no free
tern	AT_remove_entry_m13(const si1 *function, si4 line, void *address);  // does NOT free the memory - marks it no longer live

#ifdef AT_DEBUG_m13

// the AT list keeps freed entries (so a double free reports its first free site), so it grows: not a leak

// Prototypes
ui8	AT_actual_size_m13(void *address);
tern	AT_add_entry_m13(const si1 *function, si4 line, void *address, ui8 requested_bytes);
tern	AT_freeable_m13(void *address);
ui8	AT_requested_size_m13(void *address);
tern	AT_freed_m13(void *address);  // TRUE only if the address IS in the AT list & HAS been freed (distinct from "not found")
void	AT_entry_sites_m13(void *address, const si1 **alloc_fn, si4 *alloc_line, const si1 **free_fn, si4 *free_line);
tern	AT_set_quarantined_m13(void *address, tern state);  // protect/release an entry while its block is held
tern	AT_quarantine_active_m13(void);  // TRUE when blocks are being held (suppresses the AT list's trim)

// QUARANTINE: delayed free, so a stale double free is caught before the address is recycled
// freed blocks are poisoned (0xDD) & held in a FIFO; poison checked at age-out detects use-after-free writes
// 0xFD (red-zone fences) reserved, not yet built
#define AT_QUARANTINE_BYTES_DEFAULT_m13	((ui8) 64 * 1024 * 1024)  // held before the oldest block is really freed
#define AT_QUARANTINE_SLOTS_m13		((si8) 65536)  // FIFO depth; a block also ages out when this wraps
#define AT_QUARANTINE_POISON_m13	((ui1) 0xDD)  // MSVC debug-heap "dead memory"
#define AT_QUARANTINE_VERIFY_MAX_m13	((ui8) 65536)  // cap the poison re-scan per block (huge blocks: check the head)

typedef struct {
	void	*address;
	ui8	requested_bytes;
} AT_QUAR_ENTRY_m13;

typedef struct {  // multiple thread access
	pthread_mutex_t_m13	mutex;
	AT_QUAR_ENTRY_m13	*entries;  // FIFO ring
	si8			head;  // oldest occupied slot
	si8			count;
	ui8			bytes_held;
	ui8			max_bytes;  // 0 disables quarantine entirely
	ui8			uaf_writes;  // poison violations seen (use-after-free WRITES)
} AT_QUAR_m13;

tern	AT_quarantine_init_m13(void);
void	AT_quarantine_end_m13(void);  // drain & really free everything (call at teardown)
tern	AT_quarantine_add_m13(void *address, ui8 requested_bytes);  // TRUE => held; caller must NOT free
void	AT_quarantine_set_bytes_m13(ui8 max_bytes);  // 0 disables; takes effect on the next free
ui8	AT_quarantine_uaf_writes_m13(void);
ui8	AT_live_bytes_m13(si8 *n_entries); // sum of actual_bytes over live entries (+ live count): tracked-vs-raw leak discriminator, sampled against RSS
void	AT_show_entries_m13(void);
	void	AT_show_entry_m13(void *address);
tern	AT_update_entry_m13(const si1 *function, si4 line, void *orig_address, void *new_address, ui8 requested_bytes);

// AT replacement functions for alloc standard functions (these do not need to be called directly)
void	*AT_aligned_alloc_m13(const si1 *function, si4 line, si8 alignment, si8 n_bytes);
tern	AT_aligned_free_m13(const si1 *function, si4 line, void *ptr);
void	*AT_calloc_m13(const si1 *function, si4 line, ui8 n_members, si8 el_size);
void	**AT_calloc_2D_m13(const si1 *function, si4 line, ui8 dim1, ui8 dim2, si8 el_size);
tern	AT_free_m13(const si1 *function, si4 line, void *ptr);
void	AT_free_all_m13(const si1 *function, si4 line);
void	AT_free_2D_m13(const si1 *function, si4 line, void **ptr, ui8 dim1);
void	*AT_malloc_m13(const si1 *function, si4 line, si8 n_bytes);
void	**AT_malloc_2D_m13(const si1 *function, si4 line, ui8 dim1, si8 dim2_bytes);
void	*AT_realloc_m13(const si1 *function, si4 line, void *ptr, si8 n_bytes);
void	*AT_recalloc_m13(const si1 *function, si4 line, void *ptr, ui8 curr_members, ui8 new_members, si8 el_size);

// preprocessor directives to replace standard alloc functions with AT versions
#define aligned_alloc_m13(a, b)			AT_aligned_alloc_m13(__FUNCTION__, __LINE__, a, b)
#define aligned_free_m13(a)			AT_aligned_free_m13(__FUNCTION__, __LINE__, a)
#define calloc_m13(a, b)			AT_calloc_m13(__FUNCTION__, __LINE__, a, b)
#define calloc_2D_m13(a, b, c)			AT_calloc_2D_m13(__FUNCTION__, __LINE__, a, b, c)
#define free_m13(a)				AT_free_m13(__FUNCTION__, __LINE__, a)
#define free_all_m13()				AT_free_all_m13(__FUNCTION__, __LINE__)
#define free_2D_m13(a, b)			AT_free_2D_m13(__FUNCTION__, __LINE__, a, b)
#define malloc_m13(a)				AT_malloc_m13(__FUNCTION__, __LINE__, a)
#define malloc_2D_m13(a, b)			AT_malloc_2D_m13(__FUNCTION__, __LINE__, a, b)
#define realloc_m13(a, b)			AT_realloc_m13(__FUNCTION__, __LINE__, a, b)
#define recalloc_m13(a, b, c, d)		AT_recalloc_m13(__FUNCTION__, __LINE__, a, b, c, d)

#endif // AT_DEBUG_m13

// Prototypes (library internal)
#ifndef AT_OFF_m13
ui8	AT_map_hash_m13(void *address);
#endif
#ifndef AT_OFF_m13
void AT_map_reset_m13(void);
#endif
#ifdef AT_DEBUG_m13
void AT_quarantine_reset_m13(void);
#endif

// Prototypes (library internal)
#if !defined(AT_OFF_m13)
tern	AT_map_shard_grow_m13(AT_MAP_SHARD_m13 *shard);
tern	AT_map_forgotten_m13(void *address);
#endif
#if defined(AT_DEBUG_m13)
void	AT_quarantine_release_oldest_m13(void);
#endif



//**********************************************************************************//
//**************************  MED String (STR) Functions  **************************//
//**********************************************************************************//

// Prototypes; void * string args: standard strings or pstrs, freely mixed (by tag)
// pstr outputs grow as needed & must be valid initialized pstrs (PSTR_alloc_m13()), else written as standard strings
// void * returns: the output arg; if passed NULL it is allocated (pstr if the source is a pstr)
void		*STR_bin_m13(void *str, void *num_ptr, ui8 num_bytes, const void *byte_separator, tern numeric_order);
const si1	*STR_bool_m13(ui8 val, tern colored);
wchar_t		*STR_char2wchar_m13(wchar_t *target, const void *source);
ui4		STR_check_spaces_m13(const void *string);
si4		STR_compare_m13(const void *a, const void *b); // qsort() comparator: elements are standard string or pstr pointers, freely mixed
tern		STR_contains_formatting_m13(const void *string, void *plain_string);
tern		STR_contains_regex_m13(const void *string);
void 		*STR_duration_m13(void *dur_str, si8 int_usecs, tern abbreviated, tern two_level);
tern		STR_escape_chars_m13(void *string, si1 target_char, si8 buffer_len); // buffer_len ignored for pstrs (msize authoritative)
void		*STR_fixed_width_int_m13(void *string, si4 string_bytes, si8 number);
void		*STR_hex_m13(void *str, void *num_ptr, si8 num_bytes, const void *byte_separator, tern numeric_order);
tern		STR_is_empty_m13(const void *string); // O(1) for pstrs
si1		*STR_match_end_m13(const void *pattern, const void *buffer); // returns position within buffer string
si1		*STR_match_end_bin_m13(const void *pattern, const si1 *buffer, si8 buf_len); // buffer is raw bytes (may contain zeros), not a string
si1		*STR_match_line_end_m13(const void *pattern, const void *buffer); // returns position within buffer string
si1		*STR_match_line_start_m13(const void *pattern, const void *buffer); // returns position within buffer string
si1		*STR_match_start_m13(const void *pattern, const void *buffer); // returns position within buffer string
si1		*STR_match_start_bin_m13(const void *pattern, const si1 *buffer, si8 buf_len); // buffer is raw bytes (may contain zeros), not a string
void 		*STR_re_escape_m13(const void *str, void *esc_str);
tern 		STR_replace_char_m13(si1 c, si1 new_c, void *buffer);
void		*STR_replace_pattern_m13(const void *pattern, const void *new_pattern, void *buffer, void *new_buffer);
void		*STR_size_m13(void *size_str, si8 n_bytes, tern base_two);
tern		STR_sort_m13(void *string_array, si8 n_strings); // elements are standard string or pstr pointers, freely mixed
tern		STR_strip_character_m13(void *string, si1 character);
const si1	*STR_tern_m13(tern val, tern colored);
void		*STR_time_m13(void *level_header, si8 uutc_time, void *time_str, tern fixed_width, tern relative_days, si4 colored_text, ...);  // varargs (colored_text == TRUE_m13): si1 *date_color, *time_color; time_str: TIME_STRING_BYTES_m13
tern		STR_to_lower_m13(void *string);
tern		STR_to_title_m13(void *string);
tern		STR_to_upper_m13(void *string);
tern		STR_unescape_chars_m13(void *string, si1 target_char);
void		*STR_wchar2char_m13(void *target, const wchar_t *source);



//**********************************************************************************//
//***********************  CMP (COMPRESSION / COMPUTATION)  ************************//
//**********************************************************************************//

// CMP: Miscellaneous Constants
#define CMP_SAMPLE_VALUE_NO_ENTRY_m13		NAN_SI4_m13
#define CMP_SPLINE_TAIL_LEN_m13			6
#define CMP_SPLINE_UPSAMPLE_SF_RATIO_m13	((sf8) 3.0)
#define CMP_MAK_PAD_SAMPLES_m13			3
#define CMP_MAK_INPUT_BUFFERS_m13		8
#define CMP_MAK_IN_Y_BUF			0
#define CMP_MAK_IN_X_BUF			1
#define CMP_MAK_OUTPUT_BUFFERS_m13		4
#define CMP_MAK_OUT_Y_BUF			0
#define CMP_MAK_OUT_X_BUF			1
#define CMP_VDS_INPUT_BUFFERS_m13		(CMP_MAK_INPUT_BUFFERS_m13 + 6)  // +1 template[8], +2 dirty-interval scratch[9,10], +3 defer scratch[11,12,13]
#define CMP_VDS_DIRTY_LO_BUF_m13		9  // VDS refine: dirty-interval lo bounds (local re-interpolation)
#define CMP_VDS_DIRTY_HI_BUF_m13		10 // VDS refine: dirty-interval hi bounds
#define CMP_VDS_CAND_BUF_m13			11 // VDS defer refine: candidate list (also reused as raw interval list for merge)
#define CMP_VDS_DEFER_BUF_m13			12 // VDS defer refine: deferred-candidate sample positions (carried forward)
#define CMP_VDS_ACCEPT_BUF_m13			13 // VDS defer refine: accepted candidate anchor-indices (blast-exclusion scan)
#define CMP_VDS_DEFER_DENSITY_SHIFT_m13		6  // defer refine when post-spurious anchors <= block_samps >> 6 (~1.5%); denser: local refine
#define CMP_VDS_BLAST_COUPLING_m13		3  // Akima coupling radius: inserting near anchor i perturbs the fit for anchors within +-3
#define CMP_VDS_OUTPUT_BUFFERS_m13		CMP_MAK_OUTPUT_BUFFERS_m13
#define CMP_VDS_LOWPASS_ORDER_m13		6
#define CMP_VDS_MINIMUM_SAMPLES_m13		10
#define CMP_VDS_MEDIAN_SPAN_MIN_m13			((si8) 13) // minimum running-median window, in SAMPLES (scale-independent).
					// 13: spans must be odd (an even median window has no center sample); at the measured knee
					// measured (255 Hz EEG): floor 5 -> 77.7% of lossless, 12 -> 48.5%, 32 -> 43.1%; not the sf/5 cutoff cap above
#define CMP_SRRED_BOTTOM_SCALE_m13		((sf8) 0.005) // minimum search scale (scale search starts here)
#define CMP_SRRED_TOP_SCALE_m13			((sf8) 0.995) // maximum search scale (usually exits well before here)
#define CMP_SRRED_SCALE_STEP_m13		((sf8) 0.0001) // scale search increment
#define CMP_SRRED_MINIMUM_SAMPLES_m13		((ui4) 10) // minimum block samples to measure SRRED parameters (fewer: MBE); separate from VDS so they can diverge
#define CMP_SRRED_RANK_SCALE_m13		((sf8) 0.2) // fixed scale at which SRRED ranks derivative levels (best at the scale it will use, not scale 1.0)
// SRRED scale-search defaults for CPS params.SRRED_scale_window / _refresh / _bailout_mult; or use a preset
// larger window / smaller refresh / smaller bailout: more thorough, slower (the log table accelerates it)
#define CMP_SRRED_SCALE_WINDOW_DEFAULT_m13		((si4) 100) // tracker half-width in scale steps (0: full scan each block); measured within 0.1% of full scan
#define CMP_SRRED_SCALE_REFRESH_DEFAULT_m13		((si8) 128) // blocks between forced full-range anchor scans (catches drift/jumps the local window misses)
#define CMP_SRRED_OVF_HIST_MAX_SPAN_m13			((si8) 1 << 20) // widest overflow range the value histogram covers (4 MB of ui4); wider: raw overflow walk
#define CMP_SRRED_SCALE_BAILOUT_MULT_DEFAULT_m13	((sf8) 2.5) // scan until scale > this x best-so-far (0.0: full scan); measured ~22-25x faster, <=0.02% size cost
#define CMP_SRRED_SCALE_BAILOUT_SPAN_m13		((sf8) 0.05) // min absolute span past best before bailing (2x the largest observed shelf-to-optimum bridge)
// preset sets (assign all three fields together):
#define CMP_SRRED_SCALE_WINDOW_MAX_COMPRESSION_m13		((si4) 0)   // window 0 + bailout 0.0: exhaustive scan each block; more compute for a bit more ratio
#define CMP_SRRED_SCALE_REFRESH_MAX_COMPRESSION_m13		((si8) 1)
#define CMP_SRRED_SCALE_BAILOUT_MULT_MAX_COMPRESSION_m13	((sf8) 0.0)
#define CMP_SRRED_SCALE_WINDOW_MAX_SPEED_m13			((si4) 30)  // narrow window, rare re-anchoring; margin above the ~20-step fidelity cliff
#define CMP_SRRED_SCALE_REFRESH_MAX_SPEED_m13			((si8) 512)
#define CMP_SRRED_SCALE_BAILOUT_MULT_MAX_SPEED_m13		((sf8) 2.5)
#define CMP_SRRED_SCRAP_BUFFERS_m13		2
#define CMP_RED_TO_PRED_m13			TRUE_m13 // for CMP_swap_RED_PRED_m13()
#define CMP_PRED_TO_RED_m13			FALSE_m13 // for CMP_swap_RED_PRED_m13()
#define CMP_RED_PRED_SWAP_m13			UNKNOWN_m13  // for CMP_swap_RED_PRED_m13()

// CMP: Block Fixed Header Offset Constants
#define CMP_BLOCK_FIXED_HDR_BYTES_m13				56 // fixed region only
#define CMP_BLOCK_START_UID_m13					((ui8) 0x0123456789ABCDEF) // ui8 (decimal 81,985,529,216,486,895); (note this is same as PCRC_TAG_m13 - benign mistake)
#define CMP_BLOCK_START_UID_OFFSET_m13				0
#define CMP_BLOCK_CRC_OFFSET_m13				8 // ui4
#define CMP_BLOCK_CRC_NO_ENTRY_m13				CRC_NO_ENTRY_m13
#define CMP_BLOCK_BLOCK_FLAGS_OFFSET_m13			12 // ui4
#define CMP_BLOCK_BLOCK_FLAGS_NO_ENTRY_m13			0
#define CMP_BLOCK_CRC_START_OFFSET_m13				CMP_BLOCK_BLOCK_FLAGS_OFFSET_m13
#define CMP_BLOCK_START_TIME_OFFSET_m13				16 // si8
#define CMP_BLOCK_START_TIME_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define CMP_BLOCK_ACQUISITION_CHANNEL_NUMBER_OFFSET_m13		24 // si4
#define CMP_BLOCK_ACQUISITION_CHANNEL_NUMBER_NO_ENTRY_m13	-1
#define CMP_BLOCK_TOTAL_BLOCK_BYTES_OFFSET_m13			28 // ui4
#define CMP_BLOCK_TOTAL_BLOCK_BYTES_NO_ENTRY_m13		0
#define CMP_BLOCK_NUMBER_OF_SAMPLES_OFFSET_m13			32 // ui4
// BLOCK ENCRYPTION MAP: one contiguous AES-256 ECB span (ciphertext stealing); fixed header [0..56) clear
// [56, 56+N) encrypted: N = what the signal cannot be rebuilt without (MBE all; RED/PRED/PANS model + 16 B; VDS amp.)
// N rounds up to AES blocks, clamped to payload; CMP_crypt_span_m13() is the one place, in two stages
#define CMP_BLOCK_ENCRYPTION_START_OFFSET_m13			CMP_BLOCK_RECORDS_REGION_OFFSET_m13 // 56 == CMP_BLOCK_FIXED_HDR_BYTES_m13
#define CMP_BLOCK_MINIMUM_PAYLOAD_BYTES_m13			ENCRYPTION_BLOCK_BYTES_m13 // 16: every block has an AES block past the header (0-bit MBE is padded), so all can be encrypted
// round up to whole AES blocks: the two-stage split must be block-aligned (two AES calls == one)
#define CMP_AES_ROUND_UP_m13(bytes)				((((si8) (bytes)) + (ENCRYPTION_BLOCK_BYTES_m13 - 1)) & ~((si8) (ENCRYPTION_BLOCK_BYTES_m13 - 1)))
#define CMP_BLOCK_NUMBER_OF_SAMPLES_NO_ENTRY_m13		0xFFFFFFFF
#define CMP_BLOCK_NUMBER_OF_RECORDS_OFFSET_m13			36 // ui2
#define CMP_BLOCK_NUMBER_OF_RECORDS_NO_ENTRY_m13		0xFFFF
#define CMP_BLOCK_RECORD_REGION_BYTES_OFFSET_m13		38 // ui2
#define CMP_BLOCK_RECORD_REGION_BYTES_NO_ENTRY_m13		0xFFFF
#define CMP_BLOCK_PARAMETER_FLAGS_OFFSET_m13			40 // ui4
#define CMP_BLOCK_PARAMETER_FLAGS_NO_ENTRY_m13			0
#define CMP_BLOCK_PARAMETER_REGION_BYTES_OFFSET_m13		44 // ui2
#define CMP_BLOCK_PARAMETER_REGION_BYTES_NO_ENTRY_m13		0xFFFF
#define CMP_BLOCK_PROTECTED_REGION_BYTES_OFFSET_m13		46 // ui2
#define CMP_BLOCK_PROTECTED_REGION_BYTES_NO_ENTRY_m13		0xFFFF
#define CMP_BLOCK_DISCRETIONARY_REGION_BYTES_OFFSET_m13		48 // ui2
#define CMP_BLOCK_DISCRETIONARY_REGION_BYTES_NO_ENTRY_m13	0xFFFF
#define CMP_BLOCK_MODEL_REGION_BYTES_OFFSET_m13			50 // ui2
#define CMP_BLOCK_MODEL_REGION_BYTES_NO_ENTRY_m13		0xFFFF
#define CMP_BLOCK_TOTAL_HEADER_BYTES_OFFSET_m13			52 // ui4
#define CMP_BLOCK_TOTAL_HEADER_BYTES_NO_ENTRY_m13		0xFFFFFFFF // ui4 field
#define CMP_BLOCK_RECORDS_REGION_OFFSET_m13			56

// CMP: Record Header Offset Constants
#define CMP_REC_HDR_BYTES_m13				8
#define CMP_REC_HDR_TYPE_CODE_OFFSET_m13		0 // ui4
#define CMP_REC_HDR_TYPE_CODE_NO_ENTRY_m13		0
#define CMP_REC_HDR_VERSION_MAJOR_OFFSET_m13		4 // ui1
#define CMP_REC_HDR_VERSION_MAJOR_NO_ENTRY_m13		0xFF
#define CMP_REC_HDR_VERSION_MINOR_OFFSET_m13		5 // ui1
#define CMP_REC_HDR_VERSION_MINOR_NO_ENTRY_m13		0xFF
#define CMP_REC_HDR_TOTAL_BYTES_OFFSET_m13		6 // ui2
#define CMP_REC_HDR_TOTAL_BYTES_NO_ENTRY_m13		0xFFFF // Note maximum CMP record size is 65k - smaller than MED record

// CMP: RED (Range Encoded Derivatives) Model Offset Constants
#define CMP_RED_MODEL_NUMBER_OF_KEYSAMPLE_BYTES_OFFSET_m13 	0 // ui4
#define CMP_RED_MODEL_DERIVATIVE_LEVEL_OFFSET_m13		4 // ui1
#define CMP_RED_MODEL_PAD_OFFSET_m13				5 // ui1[3]
#define CMP_RED_MODEL_NUMBER_OF_STATISTICS_BINS_OFFSET_m13	8  // ui2
#define CMP_RED_MODEL_FLAGS_OFFSET_m13				10 // ui2
#define CMP_RED_MODEL_FIXED_HDR_BYTES_m13			12
// RED Model Flags
#define CMP_RED_FLAGS_NO_ZERO_COUNTS_m13			((ui2) 1 << 0) // bit 0
#define CMP_RED_FLAGS_POSITIVE_DERIVATIVES_m13			((ui2) 1 << 1) // bit 1
#define CMP_RED_FLAGS_2_BYTE_OVERFLOWS_m13				((ui2) 1 << 2) // bit 2
#define CMP_RED_FLAGS_3_BYTE_OVERFLOWS_m13				((ui2) 1 << 3) // bit 3
#define CMP_RED_FLAGS_OVERFLOW_BYTES_MASK_m13				( CMP_RED_FLAGS_2_BYTE_OVERFLOWS_m13 | CMP_RED_FLAGS_3_BYTE_OVERFLOWS_m13 )

// CMP: PRED (Predictive RED) Model Offset Constants
#define CMP_PRED_MODEL_NUMBER_OF_KEYSAMPLE_BYTES_OFFSET_m13 		0 // ui4
#define CMP_PRED_MODEL_DERIVATIVE_LEVEL_OFFSET_m13 			4 // ui1
#define CMP_PRED_MODEL_PAD_OFFSET_m13					5 // ui1[3]
#define CMP_PRED_MODEL_NUMBERS_OF_STATISTICS_BINS_OFFSET_m13		8 // ui2[3]
#define CMP_PRED_MODEL_NUMBER_OF_NIL_STATISTICS_BINS_OFFSET_m13		CMP_PRED_MODEL_NUMBERS_OF_STATISTICS_BINS_OFFSET_m13 // ui2
#define CMP_PRED_MODEL_NUMBER_OF_POS_STATISTICS_BINS_OFFSET_m13		10 // ui2
#define CMP_PRED_MODEL_NUMBER_OF_NEG_STATISTICS_BINS_OFFSET_m13		12 // ui2
#define CMP_PRED_MODEL_FLAGS_OFFSET_m13					14 // ui2
#define CMP_PRED_MODEL_FIXED_HDR_BYTES_m13				16
// PRED Model Flags
#define CMP_PRED_FLAGS_NO_ZERO_COUNTS_m13				((ui2) 1 << 0) // bit 0
#define CMP_PRED_FLAGS_BIT_1_m13					((ui2) 1 << 1) // bit 1 Note: this is used for positive derivatives in RED, left empty here to keep bits same
#define CMP_PRED_FLAGS_2_BYTE_OVERFLOWS_m13					((ui2) 1 << 2) // bit 2
#define CMP_PRED_FLAGS_3_BYTE_OVERFLOWS_m13					((ui2) 1 << 3) // bit 3
#define CMP_PRED_FLAGS_OVERFLOW_BYTES_MASK_m13				( CMP_PRED_FLAGS_2_BYTE_OVERFLOWS_m13 | CMP_PRED_FLAGS_3_BYTE_OVERFLOWS_m13 )

// CMP: SRRED (Scaled + Residuals RED) Model Offset Constants
#define CMP_SRRED_MODEL_SCALED_BLOCK_SCALE_OFFSET_m13			0 // sf4  (note this is independent of block header gradient parameter)
#define CMP_SRRED_MODEL_SCALED_BLOCK_TOTAL_BYTES_OFFSET_m13		4 // ui4
#define CMP_SRRED_MODEL_SCALED_BLOCK_MODEL_BYTES_OFFSET_m13		8 // ui2
#define CMP_SRRED_MODEL_RESIDUALS_BLOCK_MODEL_BYTES_OFFSET_m13 		10 // ui2
#define CMP_SRRED_MODEL_DERIVATIVE_LEVEL_OFFSET_m13 			12 // ui1
#define CMP_SRRED_MODEL_PAD_OFFSET_m13					13 // ui1
#define CMP_SRRED_MODEL_FLAGS_OFFSET_m13				14 // ui2
#define CMP_SRRED_MODEL_FIXED_HDR_BYTES_m13				16
// SRRED Model Flags
#define CMP_SRRED_FLAGS_SCALED_PRED_m13				((ui4) 1 << 0) // bit 0
#define CMP_SRRED_FLAGS_SCALED_MBE_m13				((ui4) 1 << 1) // bit 1
#define CMP_SRRED_FLAGS_RESIDUALS_RED_m13			((ui4) 1 << 2) // bit 2
#define CMP_SRRED_FLAGS_RESIDUALS_MBE_m13			((ui4) 1 << 3) // bit 3
#define CMP_SRRED_FLAGS_SCALED_ALGORITHMS_MASK_m13			( CMP_SRRED_FLAGS_SCALED_PRED_m13 | CMP_SRRED_FLAGS_SCALED_MBE_m13 )
#define CMP_SRRED_FLAGS_RESIDUALS_ALGORITHMS_MASK_m13			( CMP_SRRED_FLAGS_RESIDUALS_RED_m13 | CMP_SRRED_FLAGS_RESIDUALS_MBE_m13 )
#define CMP_SRRED_FLAGS_ALGORITHMS_MASK_m13				( CMP_SRRED_FLAGS_SCALED_ALGORITHMS_MASK_m13 | CMP_SRRED_FLAGS_RESIDUALS_ALGORITHMS_MASK_m13 )

// CMP: SSE (Symbol Sequence Encoding) Model Offset Constants
#define CMP_SSE_MODEL_NUMBER_OF_KEYSAMPLE_BYTES_OFFSET_m13	0 // ui4
#define CMP_SSE_MODEL_DERIVATIVE_LEVEL_OFFSET_m13		4 // ui1
#define CMP_SSE_MODEL_PAD_BYTES_OFFSET_m13			5 // ui1[3]
#define CMP_SSE_MODEL_NUMBER_OF_STATISTICS_BINS_OFFSET_m13	8 // ui2
#define CMP_SSE_MODEL_FLAGS_OFFSET_m13				10 // ui2
#define CMP_SSE_MODEL_FIXED_HDR_BYTES_m13			12
// SSE Model Flags
#define CMP_SSE_FLAGS_BIT_0_m13						((ui2) 1 << 0) // bit 0 Note: this is left empty to keep bits same as RED & PRED
#define CMP_SSE_FLAGS_BIT_1_m13						((ui2) 1 << 1) // bit 1 Note: this is left empty to keep bits same as RED & PRED
#define CMP_SSE_2_BYTE_OVERFLOWS_MASK_m13				((ui2) 1 << 2)		// bit 2
#define CMP_SSE_3_BYTE_OVERFLOWS_MASK_m13				((ui2) 1 << 3)		// bit 3
#define CMP_SSE_OVERFLOW_BYTES_MASK_m13					(CMP_SSE_2_BYTE_OVERFLOWS_MASK_m13 | CMP_SSE_3_BYTE_OVERFLOWS_MASK_m13)

// CMP: MBE (Minimal Bit Encoding) Model Offset Constants
#define CMP_MBE_MODEL_MINIMUM_VALUE_OFFSET_m13			0 // si4
#define CMP_MBE_MODEL_BITS_PER_SAMPLE_OFFSET_m13		4 // ui1
#define CMP_MBE_MODEL_DERIVATIVE_LEVEL_OFFSET_m13 		5 // ui1
#define CMP_MBE_MODEL_FLAGS_OFFSET_m13				6 // ui2
#define CMP_MBE_MODEL_FIXED_HDR_BYTES_m13			8
// MBE Model Flags; retired: handoff moved to CPS_PARAMS_m13.MBE_preprocessed; kept for CMP_show_block_m13()
#define CMP_MBE_FLAGS_PREPROCESSED_MASK_m13		((ui2) 1 << 0) // bit 0 - no longer written

// CMP: VDS (Variably Decimated Stream) Model Offset Constants
#define CMP_VDS_MODEL_NUMBER_OF_VDS_SAMPLES_OFFSET_m13		0 // ui4
#define CMP_VDS_MODEL_AMPLITUDE_BLOCK_TOTAL_BYTES_OFFSET_m13	4 // ui4
#define CMP_VDS_MODEL_AMPLITUDE_BLOCK_MODEL_BYTES_OFFSET_m13	8 // ui2
#define CMP_VDS_MODEL_TIME_BLOCK_MODEL_BYTES_OFFSET_m13 	10 // ui2
#define CMP_VDS_MODEL_FLAGS_OFFSET_m13				12 // ui4 (more options for VDS)
#define CMP_VDS_MODEL_FIXED_HDR_BYTES_m13			16
#define CMP_SUB_MODEL_FITS_m13(bh, sub, model_type)		(((ui1 *) (sub) >= (ui1 *) (bh) && (si8) ((ui1 *) (sub) - (ui1 *) (bh)) + (si8) sizeof(model_type) <= (si8) (bh)->total_block_bytes) ? TRUE_m13 : FALSE_m13) // a sub-block's model fixed header lies inside its block
// VDS Model Flags
#define CMP_VDS_FLAGS_AMPLITUDE_RED1_m13	((ui4) 1 << 0)  // bit 0
#define CMP_VDS_FLAGS_AMPLITUDE_PRED1_m13	((ui4) 1 << 1)  // bit 1
#define CMP_VDS_FLAGS_AMPLITUDE_MBE_m13		((ui4) 1 << 2)  // bit 2
#define CMP_VDS_FLAGS_AMPLITUDE_RED2_m13	((ui4) 1 << 3)  // bit 3
#define CMP_VDS_FLAGS_AMPLITUDE_PRED2_m13	((ui4) 1 << 4)  // bit 4
#define CMP_VDS_FLAGS_TIME_RED1_m13		((ui4) 1 << 5)  // bit 5
#define CMP_VDS_FLAGS_TIME_MBE_m13		((ui4) 1 << 7)  // bit 7
#define CMP_VDS_FLAGS_TIME_RED2_m13		((ui4) 1 << 8)  // bit 8
#define CMP_VDS_FLAGS_AMPLITUDE_PANS_m13	((ui4) 1 << 10)  // bit 10
#define CMP_VDS_FLAGS_TIME_PANS_m13		((ui4) 1 << 11)  // bit 11
#define CMP_VDS_AMPLITUDE_ALGORITHMS_MASK_m13	( CMP_VDS_FLAGS_AMPLITUDE_PANS_m13 | CMP_VDS_FLAGS_AMPLITUDE_RED1_m13 | CMP_VDS_FLAGS_AMPLITUDE_PRED1_m13 | CMP_VDS_FLAGS_AMPLITUDE_MBE_m13 \
						| CMP_VDS_FLAGS_AMPLITUDE_RED2_m13 | CMP_VDS_FLAGS_AMPLITUDE_PRED2_m13 )
#define CMP_VDS_TIME_ALGORITHMS_MASK_m13	( CMP_VDS_FLAGS_TIME_PANS_m13 | CMP_VDS_FLAGS_TIME_RED1_m13 | CMP_VDS_FLAGS_TIME_MBE_m13 | CMP_VDS_FLAGS_TIME_RED2_m13 )
#define CMP_VDS_ALGORITHMS_MASK_m13		( CMP_VDS_AMPLITUDE_ALGORITHMS_m13 | CMP_VDS_TIME_ALGORITHMS_m13 )

// CMP: PANS (Predictive ANS) Model Offset Constants
// MODEL: PRED, CTX, CODE, CHK, varint (word bytes / 2), varint (escape bytes), ui4 lane states [lanes]; then (hashed) GRID, varint (p),
// varint (c), MX, anchors, LPC, tables.
// DATA (after the model): low bits, escape bits, rANS words. Varints are LEB128; anchors are varints of the zig-zagged value.
#define CMP_PANS_MODEL_PRED_OFFSET_m13			0 // ui1
#define CMP_PANS_MODEL_CTX_OFFSET_m13			1 // ui1
#define CMP_PANS_MODEL_CODE_OFFSET_m13			2 // ui1
#define CMP_PANS_MODEL_CHK_OFFSET_m13			3 // ui1
#define CMP_PANS_MODEL_FIXED_HDR_BYTES_m13		4
#define CMP_PANS_MODEL_MIN_BYTES_m13			15 // 0 samples: fixed header, two 1-byte varints, two lane states, the offset
// PRED byte
#define CMP_PANS_PRED_LEVEL_MASK_m13			((ui1) 0x0F) // derivative level 0-8
#define CMP_PANS_PRED_LPC_m13				((ui1) 1 << 4) // linear prediction of the first differences (level 1)
#define CMP_PANS_PRED_LPC_ORDER_SHIFT_m13		5 // bits 5-7: LPC order - 1
// CTX byte
#define CMP_PANS_CTX_CONTEXTS_MASK_m13			((ui1) 0x03) // contexts - 1 (0-2)
#define CMP_PANS_CTX_FLIP_SHIFT_m13			2 // bits 2-3: CMP_PANS_FLIP_*_m13
#define CMP_PANS_CTX_FLIP_MASK_m13			((ui1) 0x0C)
#define CMP_PANS_CTX_SCALE_4096_m13			((ui1) 1 << 4) // M = 4096 (one context only), else 2048
#define CMP_PANS_CTX_RESERVED_MASK_m13			((ui1) 0xE0)
// CODE byte
#define CMP_PANS_CODE_LANES_MASK_m13			((ui1) 0x03) // lanes = 2 << code (0-2)
#define CMP_PANS_CODE_K_SHIFT_m13			2 // bits 2-5: low bits per value (0-15)
#define CMP_PANS_CODE_K_MASK_m13			((ui1) 0x3C)
#define CMP_PANS_CODE_GRID_m13				((ui1) 1 << 6) // the values are grid indices: GRID, p & c lead the hashed part
#define CMP_PANS_CODE_RESERVED_MASK_m13			((ui1) 0x80)
// GRID byte: sample = R((p n + c) / 2^s), n the decoded value (2^s < p < 2^32, 0 <= c < p)
#define CMP_PANS_GRID_ROUND_MASK_m13			((ui1) 0x03) // R: CMP_PANS_ROUND_*_m13 (s = 0: HALF_UP)
#define CMP_PANS_GRID_SHIFT_SHIFT_m13			2 // bits 2-6: s (0-31)
#define CMP_PANS_GRID_SHIFT_MASK_m13			((ui1) 0x7C)
#define CMP_PANS_GRID_RESERVED_MASK_m13			((ui1) 0x80)
#define CMP_PANS_ROUND_HALF_UP_m13			0 // ties toward +infinity
#define CMP_PANS_ROUND_HALF_EVEN_m13			1
#define CMP_PANS_ROUND_HALF_AWAY_m13			2 // ties away from zero
#define CMP_PANS_ROUND_FLOOR_m13			3
#define CMP_PANS_GRID_MAX_BYTES_m13			11 // GRID + two 5-byte varints
// MX byte (2 or 3 contexts)
#define CMP_PANS_MX_A1_MASK_m13				((ui1) 0x0F) // magnitude thresholds |value| >= 2^a1, 2^(a1 + 1) (3 contexts; a1 <= 14)
#define CMP_PANS_MX_DECAY_m13				((ui1) 1 << 6) // 3 contexts: step down one state at a time
#define CMP_PANS_MX_RESERVED_MASK_m13			((ui1) 0xB0)
// LPC byte
#define CMP_PANS_LPC_SHIFT_MASK_m13			((ui1) 0x0F)
// table byte
#define CMP_PANS_TABLE_KIND_MASK_m13			((ui1) 0x03) // CMP_PANS_TABLE_*_m13
#define CMP_PANS_TABLE_SKEW_SHIFT_m13			2 // bits 2-6: skew 0-24 (12 = none)
#define CMP_PANS_TABLE_SKEW_MASK_m13			((ui1) 0x7C)
#define CMP_PANS_TABLE_RESERVED_MASK_m13		((ui1) 0x80)
#define CMP_PANS_TABLE_EXPLICIT_m13			0
#define CMP_PANS_TABLE_LAPLACE_m13			1
#define CMP_PANS_TABLE_GEN_GAUSSIAN_m13			2
// flip
#define CMP_PANS_FLIP_NONE_m13				0
#define CMP_PANS_FLIP_PREVIOUS_m13			1 // negate after a negative value
#define CMP_PANS_FLIP_STICKY_m13			2 // negate after a negative value, kept through zeros
// codec constants
#define CMP_PANS_MAX_LANES_m13				8
#define CMP_PANS_MAX_LEVEL_m13				8
#define CMP_PANS_MAX_ENCODER_LEVEL_m13			3 // levels the encoder searches (4-8 only when set)
#define CMP_PANS_MAX_LPC_ORDER_m13			8
#define CMP_PANS_MAX_K_m13				15
#define CMP_PANS_MAX_CONTEXTS_m13			3
#define CMP_PANS_MAX_SAMPLES_m13			((ui4) 1 << 29) // exclusive
#define CMP_PANS_STATE_LOW_m13				((ui4) 1 << 16)
#define CMP_PANS_DIRECT_m13				99 // |value| <= 99: zig-zag symbols 0-198
#define CMP_PANS_CLASS_LO_m13				6 // escapes: class floor(log2 |value|) 6-31, sign
#define CMP_PANS_CLASS_BASE_m13				199 // escape symbol = 199 + 2 (class - 6) + negative
#define CMP_PANS_SYMBOLS_m13				251
#define CMP_PANS_MAX_SUPPORT_LEVEL_m13			125 // symbol level: |value| (direct), 94 + class (escape)
#define CMP_PANS_DECODE_SLOTS_m13			6144 // contexts x M
#define CMP_PANS_BATCH_STEPS_m13			8
#define CMP_PANS_TAIL_BYTES_m13				512 // >= 64 x lanes - 3
#define CMP_PANS_PAD_BYTES_m13				32
#define CMP_PANS_MAX_TABLE_BYTES_m13			(2 + CMP_PANS_SYMBOLS_m13 * 3)
#define CMP_PANS_MAX_MODEL_BYTES_m13			(4 + 10 + 4 * CMP_PANS_MAX_LANES_m13 + CMP_PANS_GRID_MAX_BYTES_m13 + 1 + 5 * CMP_PANS_MAX_LEVEL_m13 + 1 + 2 * CMP_PANS_MAX_LPC_ORDER_m13 + CMP_PANS_MAX_CONTEXTS_m13 * CMP_PANS_MAX_TABLE_BYTES_m13)
// parametric tables
#define CMP_PANS_SCALES_m13				128 // scale alpha = 2^(-2 + i / 4)
#define CMP_PANS_SHAPES_m13				16 // shape beta = 2^((j - 7) / 5); j = 7 is Laplace
#define CMP_PANS_SKEWS_m13				25
#define CMP_PANS_EDGES_m13				126 // symbol edges: v + 1/2 (v 0-99), class upper edges 2^(c + 1) - 1/2 (c 6-31)
#define CMP_PANS_GG_POINTS_m13				1537 // log2 z = -32 + t / 32
#define CMP_PANS_LOG2_ENTRIES_m13			4097 // Q16 log2 of 0-4096
#define CMP_PANS_TABLES_CHECK_m13			((ui8) 0x59669bbc0ea92636ULL) // FNV-1a 64 of the built tables (little-endian)
// encoder profiles (2 directive bits)
#define CMP_PANS_PROFILE_DEFAULT_m13			0 // lambda 0.25 bits / sample per ns / sample of decode
#define CMP_PANS_PROFILE_SPEED_m13			1 // DEFAULT's lambda, decode within 1.10 x the reference coder's (one table or three sign contexts)
#define CMP_PANS_PROFILE_SIZE_m13			2 // lambda 0
#define CMP_PANS_PROFILE_PARAM_m13			3 // lambda from params.PANS_lambda
#define CMP_PANS_DEFAULT_LAMBDA_m13			((sf8) 0.25)
#define CMP_PANS_SPEED_CEILING_PCT_m13			110 // SPEED: decode within 1.10 x the reference coder's
// decode cost model (ns / sample, Q10), for the encoder's choices
#define CMP_PANS_D_BASE_Q10_m13				1640 // one table, 8 lanes
#define CMP_PANS_D_BLOCK_NS_m13				300 // per block
#define CMP_PANS_D_TABLE_NS_m13				260 // per 2048-slot table fill
#define CMP_PANS_D_PARAM_TABLE_NS_m13			400 // per parametric table build
#define CMP_PANS_D_ESCAPE_Q10_m13			8192 // per escape
#define CMP_PANS_D_MACHINE_PCT_m13			22 // contexts > 1
#define CMP_PANS_D_LANES4_PCT_m13			20
#define CMP_PANS_D_LANES2_PCT_m13			70
#define CMP_PANS_D_FLIP_Q10_m13				140 // (sticky: x 2)
#define CMP_PANS_D_LOW_Q10_m13				400
#define CMP_PANS_D_LPC_BASE_Q10_m13			500
#define CMP_PANS_D_LPC_TAP_Q10_m13			190
#define CMP_PANS_D_MBE_Q10_m13				700
#define CMP_PANS_D_REF_SIGNS_PCT_m13			18
#define CMP_PANS_D_REF_TAIL_NS_m13			720 // the reference coder's checked tail, per block
#define CMP_PANS_GG_SCALE_OFFSETS_m13			{ -19, -14, -10, -7, -5, -3, -1, 0, 1, 2, 2, 3, 3, 4, 4, 4 } // 4 log2(G(1 / beta) / G(2 / beta)): scale index from the mean
#define CMP_PANS_CANDIDATES_m13				38 // predictors (2; SIZE 3) x k (2) x shortlist (3) x (1 + a 4096 or DECAY variant), + 2
#define CMP_PANS_HYSTERESIS_PER_MIL_m13			5 // a slower model must save 0.5% of the block's bits
#define CMP_PANS_LANE_NET_BITS_Q16_m13			((ui8) 1605632) // a lane state's net cost: 32 bits less ~7.5 of payload (Q16)
#define CMP_PANS_LANE_PAYLOAD_BITS_Q16_m13		((ui8) 491520) // 7.5 bits (Q16)
#define CMP_PANS_FOUR_LN2_Q16_m13			((si8) 181704) // 4 ln 2 (Q16): the skew from log2 of the sign balance
#define CMP_PANS_LOG2_2E_Q16_m13			((si8) 160084) // log2(2e) (Q16): a Laplacian's bits per value from its mean
#define CMP_PANS_D_GRID_Q10_m13				300 // a grid's samples from their indices
// grid search (encoder)
#define CMP_PANS_GRID_MIN_SAMPLES_m13			256
#define CMP_PANS_GRID_WINDOW_BITS_m13			((ui4) 1 << 20) // the central window of values searched (a 128 KB bitmap)
#define CMP_PANS_GRID_RUN_m13				32 // consecutive grid points that seed the step
#define CMP_PANS_GRID_MIN_VALUES_m13			8 // distinct values a block needs for a search (a step >= 2: half of them one-step gaps)
#define CMP_PANS_GRID_MAX_VERTICES_m13			64
#define CMP_PANS_GRID_MAX_CHECKS_m13			16 // exact checks of candidate grids per block
#define CMP_PANS_GRID_MAX_SKIPPED_m13			256 // ambiguous values revisited
#define CMP_PANS_GRID_PHASE_STEPS_m13			2048 // the phase-coherence scan: steps tried
#define CMP_PANS_GRID_PHASE_TERMS_m13			131072 // & terms summed in all (values subsampled to fit)
#define CMP_PANS_GRID_ADJACENT_PER_MIL_m13		750 // no grid if >75% of window values have their successor (seeks steps > 1.25)
#define CMP_PANS_GRID_MIN_STEP_m13			((sf8) 1.25) // the smallest step a grid may take: smaller ones save little & fit ordinary
							    // integers over short spans
#define CMP_PANS_GRID_MIN_GAIN_PER_MIL_m13		30 // grid used when a one-pass estimate puts its indices 3% under the samples (small steps: PANS tables)
#define CMP_PANS_GRID_REFRESH_m13			16 // blocks skipped after a no-grid block (grids come from the source): bounds delay, fast fail 1 in 16
#if defined __GNUC__ || defined __clang__
	#define CMP_PANS_INLINE_m13			inline __attribute__((always_inline))
	#define CMP_PANS_UNLIKELY_m13(x)		__builtin_expect(!!(x), 0)
#else
	#define CMP_PANS_INLINE_m13			__forceinline
	#define CMP_PANS_UNLIKELY_m13(x)		(x)
#endif
// decoder loops
#define CMP_PANS_LAYOUT_ONE_m13		0 // one table, M = 2048
#define CMP_PANS_LAYOUT_MACHINE_m13	1 // 2 or 3 tables, M = 2048
#define CMP_PANS_LAYOUT_4096_m13	2 // one table, M = 4096

// CMP Block Flag Masks
#define CMP_BF_BLOCK_FLAG_BITS_m13		32
#define CMP_BF_DISCONTINUITY_m13		((ui4) 1 << 0)  // bit 0
#define CMP_BF_ENCRYPTED_m13			((ui4) 1 << 1)  // bit 1 (block is currently encrypted - get level from universal header)
#define CMP_BF_LINE_NOISE_FILTERED_m13		((ui4) 1 << 2)  // bit 2 (line noise filter was applied to this block's samples before encoding;
							// the line-noise score byte, if present, records what was removed (filtering may toggle mid-recording)
#define CMP_BF_RED1_ENCODING_m13		((ui4) 1 << 8)  // bit 8
#define CMP_BF_PRED1_ENCODING_m13		((ui4) 1 << 9)  // bit 9
#define CMP_BF_MBE_ENCODING_m13			((ui4) 1 << 10)  // bit 10
#define CMP_BF_VDS_ENCODING_m13			((ui4) 1 << 11)  // bit 11 (whatever its sub-blocks: the VDS model flags name each sub-block's coder)
#define CMP_BF_RED2_ENCODING_m13		((ui4) 1 << 12)  // bit 12 (fastest lossless)
#define CMP_BF_PRED2_ENCODING_m13		((ui4) 1 << 13)  // bit 13 (fast lossless; better compression than RED)
// bits 14 & 15: unassigned (in no MED file); the SRRED & SSE codecs stay as code with no block-flag bit
#define CMP_BF_PANS_ENCODING_m13		((ui4) 1 << 16)  // bit 16 (lossless; fastest decode)
// bit 17: unassigned (a block with it set reads as written by newer MED software)

#define CMP_BF_ALGORITHMS_MASK_m13		( CMP_BF_RED1_ENCODING_m13 | CMP_BF_PRED1_ENCODING_m13 | CMP_BF_MBE_ENCODING_m13 \
						| CMP_BF_VDS_ENCODING_m13 | CMP_BF_RED2_ENCODING_m13 | CMP_BF_PRED2_ENCODING_m13 \
						| CMP_BF_PANS_ENCODING_m13 )
#define CMP_VDS_BLOCK_m13(block_flags)		(((block_flags) & CMP_BF_ALGORITHMS_MASK_m13) == CMP_BF_VDS_ENCODING_m13)  // a VDS block
#define CMP_BF_ALGORITHM_FIELD_MASK_m13		((ui4) 0x00FFFF00)  // bits 8-23: one algorithm bit per block (bits 0-7: block state)
#define CMP_BF_DISCRETIONARY_MASK_m13		((ui4) 0xFF000000)  // bits 24-31: an application's own (params.user_block_flags) - MED never sets or interprets them
#define CMP_BF_NEWER_ALGORITHMS_MASK_m13	( CMP_BF_ALGORITHM_FIELD_MASK_m13 & ~CMP_BF_ALGORITHMS_MASK_m13 )  // algorithms added after this library
// CMP Parameter Map Indices
#define CMP_PF_INTERCEPT_IDX_m13		((ui4) 0) // parameter flags bit 0
#define CMP_PF_GRADIENT_IDX_m13			((ui4) 1) // parameter flags bit 1
// parameter flag bits 3 & 4 were deleted block scaling (in no file); noise scores are in bit 2
#define CMP_PF_NOISE_SCORES_IDX_m13		((ui4) 2) // parameter flags bit 2
// bits 3-15: protected, reserved; 16-31: discretionary, set in params.user_parameter_flags
#define CMP_PF_FIRST_DISCRETIONARY_IDX_m13	((ui4) 16)

// NOISE SCORES: four one-byte scores in the ui4 of parameter bit 2; 0 clean .. CMP_NS_MAX_m13 (254) worst
// CMP_NS_NO_ENTRY_m13 (0xFF) == not computed (the only absence marker); measured on the raw block, before detrending
#define CMP_NS_LINE_NOISE_IDX_m13	((ui4) 0) // byte 0: proportion of the high band phase-locked to the mains
#define CMP_NS_ENTROPY_DEFICIT_IDX_m13		((ui4) 1) // byte 1: entropy DEFICIT - information loss (dropout, stuck bits, over-quantization)
#define CMP_NS_NON_NORMALITY_IDX_m13	((ui4) 2) // byte 2: Kolmogorov-Smirnov D
#define CMP_NS_LLP_IDX_m13		((ui4) 3) // byte 3: local linear prediction residual vs white noise
#define CMP_NS_BYTES_m13		4
#define CMP_NS_NO_ENTRY_m13		((ui1) 0xFF)
#define CMP_NS_MAX_m13			((ui1) 254)
#define CMP_NS_ENTROPY_BINS_m13		256 // histogram resolution for the entropy score (see CMP_entropy_deficit_m13())
// selector mask for CMP_noise_scores_m13(): the three library scores share data passes
#define CMP_NS_ENTROPY_DEFICIT_SEL_m13		((ui4) 1 << CMP_NS_ENTROPY_DEFICIT_IDX_m13)
#define CMP_NS_NON_NORMALITY_SEL_m13	((ui4) 1 << CMP_NS_NON_NORMALITY_IDX_m13)
#define CMP_NS_LLP_SEL_m13		((ui4) 1 << CMP_NS_LLP_IDX_m13)
#define CMP_NS_ALL_SEL_m13		( CMP_NS_ENTROPY_DEFICIT_SEL_m13 | CMP_NS_NON_NORMALITY_SEL_m13 | CMP_NS_LLP_SEL_m13 )
#define CMP_NS_SCORE_BYTE_m13(x)	( (ui1) ((((x) >= (sf8) 1.0) ? (sf8) 1.0 : (((x) <= (sf8) 0.0) ? (sf8) 0.0 : (x))) * (sf8) CMP_NS_MAX_m13 + (sf8) 0.5) )

// CMP Parameter Flag Masks
#define CMP_PF_PARAMETER_FLAG_BITS_m13		32
#define CMP_PF_INTERCEPT_m13			((ui4) 1 << CMP_PF_INTERCEPT_IDX_m13) // bit 0
#define CMP_PF_GRADIENT_m13			((ui4) 1 << CMP_PF_GRADIENT_IDX_m13) // bit 1
#define CMP_PF_NOISE_SCORES_m13			((ui4) 1 << CMP_PF_NOISE_SCORES_IDX_m13) // bit 2

// PARAMETER MAP: block_parameter_map[] maps a parameter's bit index to its offset in the packed parameter region
// absent parameters hold CMP_PF_MAP_NO_ENTRY_m13 (a stale offset would read a different parameter)
#define CMP_PF_MAP_NO_ENTRY_m13			((ui4) 0xFFFFFFFF)

// access a block parameter: 4 bytes each, map offsets in 4-byte units; the cast is centralized here
#define CMP_BLOCK_PARAM_PRESENT_m13(cps, idx)	( (cps)->params.block_parameter_map[idx] != CMP_PF_MAP_NO_ENTRY_m13 )
#define CMP_BLOCK_PARAM_m13(cps, idx, type)	( *(type *) ((cps)->block_parameters + (cps)->params.block_parameter_map[idx]) )

// Compression Modes
#define CMP_COMPRESSION_MODE_NO_ENTRY_m13	((ui1) 0)
#define CMP_DECOMPRESSION_MODE_m13		((ui1) 1)
#define CMP_COMPRESSION_MODE_m13		((ui1) 2)

// Lossy Compression Modes

// Compression Algorithms (use CMP block flag codes)
#define CMP_RED1_COMPRESSION_m13	CMP_BF_RED1_ENCODING_m13
#define CMP_RED2_COMPRESSION_m13	CMP_BF_RED2_ENCODING_m13
#define CMP_RED_COMPRESSION_m13		CMP_RED2_COMPRESSION_m13 // use RED v2 as default RED
#define CMP_PRED1_COMPRESSION_m13	CMP_BF_PRED1_ENCODING_m13
#define CMP_PRED2_COMPRESSION_m13	CMP_BF_PRED2_ENCODING_m13
#define CMP_PRED_COMPRESSION_m13	CMP_PRED2_COMPRESSION_m13 // use PRED v2 as default PRED
#define CMP_MBE_COMPRESSION_m13		CMP_BF_MBE_ENCODING_m13
#define CMP_VDS_COMPRESSION_m13		CMP_BF_VDS_ENCODING_m13
#define CMP_PANS_COMPRESSION_m13	CMP_BF_PANS_ENCODING_m13
#define CMP_PANS_SPEED_COMPRESSION_m13	(CMP_BF_PANS_ENCODING_m13 | ((ui4) 1 << 4))  // PANS at its SPEED profile: a CS / app value, never a block's flags

// Directives Flags (data encryption is set & read via universal_header->encryption_1, not here)
#define CPS_DF_COMPRESSION_MODE_m13			((ui8) 1 << 0) // unset == decompressio, set == compression
#define CPS_DF_RED1_ALGORITHM_m13			((ui8) 1 << 1)
#define CPS_DF_RED2_ALGORITHM_m13			((ui8) 1 << 2)
#define CPS_DF_RED_ALGORITHM_m13			CPS_DF_RED2_ALGORITHM_m13 // default RED
#define CPS_DF_PRED1_ALGORITHM_m13			((ui8) 1 << 3)
#define CPS_DF_PRED2_ALGORITHM_m13			((ui8) 1 << 4)
#define CPS_DF_PRED_ALGORITHM_m13			CPS_DF_PRED2_ALGORITHM_m13 // default PRED
#define CPS_DF_SRRED_ALGORITHM_m13			((ui8) 1 << 5)
#define CPS_DF_SSE_ALGORITHM_m13			((ui8) 1 << 6)
#define CPS_DF_MBE_ALGORITHM_m13			((ui8) 1 << 7)
#define CPS_DF_VDS_ALGORITHM_m13			((ui8) 1 << 8)
#define CPS_DF_PANS_ALGORITHM_m13			((ui8) 1 << 28)

// BUFFER OWNERSHIP (bits 9 & 10): set == caller owns the buffer (mxArray, mmap, pinned): never freed or moved,
// still bounds-checked, fails loudly if a request does not fit; pointer & size go in CPS_PARAMS_m13
// two bits: decompressed & compressed owners can differ; only DATA buffers can be caller-owned
#define CPS_DF_CALLER_OWNS_DECOMPRESSED_m13		((ui8) 1 << 9)
#define CPS_DF_CALLER_OWNS_COMPRESSED_m13		((ui8) 1 << 10)


#define CPS_DF_CPS_POINTER_RESET_m13			((ui8) 1 << 12)
#define CPS_DF_CPS_CACHING_m13				((ui8) 1 << 13)
#define CPS_DF_FALL_THROUGH_TO_BEST_ENCODING_m13	((ui8) 1 << 14)
#define CPS_DF_RESET_DISCONTINUITY_m13			((ui8) 1 << 15)
#define CPS_DF_NO_ZERO_COUNTS_m13			((ui8) 1 << 17)
#define CPS_DF_SET_OVERFLOW_BYTES_m13			((ui8) 1 << 18) // user sets value in parameters
#define CPS_DF_FIND_OVERFLOW_BYTES_m13			((ui8) 1 << 19) // determine overflow bytes on a block by block basis
// RETIRED: no encoder consults this; setting it is inert. Bit reserved: decoders still honour the header flag
// CMP_RED_FLAGS_POSITIVE_DERIVATIVES_m13 in older files (it promised all-positive derivatives, dropping the sign bit)
#define CPS_DF_POSITIVE_DERIVATIVES_m13 		((ui8) 1 << 20)
#define CPS_DF_SET_DERIVATIVE_LEVEL_m13			((ui8) 1 << 21)	 // user sets level in parameters
#define CPS_DF_FIND_DERIVATIVE_LEVEL_m13		((ui8) 1 << 22)
#define CPS_DF_CONVERT_TO_NATIVE_UNITS_m13		((ui8) 1 << 23)

// NOISE SCORES: one directive per score, in byte order; any subset (absent bytes read CMP_NS_NO_ENTRY_m13)
// entropy & normality share passes (selecting one costs as much as both); omitting LINE NOISE saves the most time
// a line-noise value deposited in params.noise_scores[CMP_NS_LINE_NOISE_IDX_m13] wins; else the fast estimate runs
#define CPS_DF_LINE_NOISE_SCORE_m13		((ui8) 1 << 24)
// set by the application when true line-noise filtering is on: samples are filtered, encoder stamps
// CMP_BF_LINE_NOISE_FILTERED_m13, & the deposited line-noise byte is the pre-filter score (what was removed)
#define CPS_DF_LINE_NOISE_FILTERED_m13		((ui8) 1 << 16)
#define CPS_DF_ENTROPY_DEFICIT_SCORE_m13	((ui8) 1 << 25)
#define CPS_DF_NON_NORMALITY_SCORE_m13		((ui8) 1 << 26)
#define CPS_DF_LLP_SCORE_m13			((ui8) 1 << 27)
#define CPS_DF_ALL_NOISE_SCORES_m13		( CPS_DF_LINE_NOISE_SCORE_m13 | CPS_DF_ENTROPY_DEFICIT_SCORE_m13 | \
						CPS_DF_NON_NORMALITY_SCORE_m13 | CPS_DF_LLP_SCORE_m13 )

// directives flags (lossy)
#define CPS_DF_DETREND_DATA_m13				((ui8) 1 << 32)

// PANS encoder profile (bits 33-34): CMP_PANS_PROFILE_*_m13 (0: DEFAULT)
#define CPS_DF_PANS_PROFILE_SHIFT_m13			33
#define CPS_DF_PANS_PROFILE_MASK_m13			((ui8) 3 << CPS_DF_PANS_PROFILE_SHIFT_m13)
#define CPS_DF_PANS_SPEED_m13				(CPS_DF_PANS_ALGORITHM_m13 | ((ui8) CMP_PANS_PROFILE_SPEED_m13 << CPS_DF_PANS_PROFILE_SHIFT_m13))  // "PANS SPEED": a writer's codec (WRT_OPTIONS_m13.codec, WRT_set_codec_m13())

// masks
#define CPS_DF_ALGORITHM_MASK_m13			( CPS_DF_RED1_ALGORITHM_m13 | CPS_DF_PRED1_ALGORITHM_m13 | CPS_DF_RED2_ALGORITHM_m13 | \
							CPS_DF_PRED2_ALGORITHM_m13 | CPS_DF_VDS_ALGORITHM_m13 | CPS_DF_MBE_ALGORITHM_m13 | \
							CPS_DF_SRRED_ALGORITHM_m13 | CPS_DF_SSE_ALGORITHM_m13 | CPS_DF_PANS_ALGORITHM_m13 )

// directive defaults
#define CPS_DIRECTIVES_COMPRESSION_MODE_DEFAULT_m13			FALSE_m13 // TRUE_m13 == compression, FALSE_m13 == decompression
#define CPS_DIRECTIVES_RED_ALGORITHM_DEFAULT_m13			FALSE_m13 // algorithm defaults are mutually exclusive (one, & only one, must be true)
#define CPS_DIRECTIVES_PRED_ALGORITHM_DEFAULT_m13			FALSE_m13 // algorithm defaults are mutually exclusive (one, & only one, must be true)
#define CPS_DIRECTIVES_VDS_ALGORITHM_DEFAULT_m13			FALSE_m13 // algorithm defaults are mutually exclusive (one, & only one, must be true)
#define CPS_DIRECTIVES_MBE_ALGORITHM_DEFAULT_m13			FALSE_m13 // algorithm defaults are mutually exclusive (one, & only one, must be true)
#define CPS_DIRECTIVES_PANS_ALGORITHM_DEFAULT_m13			TRUE_m13 // algorithm defaults are mutually exclusive (one, & only one, must be true)
#define CPS_DIRECTIVES_LEVEL_1_ENCRYPTION_DEFAULT_m13			FALSE_m13 // encryption defaults are mutually exclusive (one, & only one, can be true, but neither must be)
#define CPS_DIRECTIVES_LEVEL_2_ENCRYPTION_DEFAULT_m13			FALSE_m13 // encryption defaults are mutually exclusive (one, & only one, can be true, but neither must be)
#define CPS_DIRECTIVES_CPS_POINTER_RESET_DEFAULT_m13			TRUE_m13
#define CPS_DIRECTIVES_CPS_CACHING_DEFAULT_m13				TRUE_m13
#define CPS_DIRECTIVES_FALL_THROUGH_TO_BEST_ENCODING_DEFAULT_m13	TRUE_m13
#define CPS_DIRECTIVES_RESET_DISCONTINUITY_DEFAULT_m13			TRUE_m13
#define CPS_DIRECTIVES_NO_ZERO_COUNTS_DEFAULT_m13			FALSE_m13
#define CPS_DIRECTIVES_SET_OVERFLOW_BYTES_DEFAULT_m13			FALSE_m13 // user sets value in parameters
#define CPS_DIRECTIVES_FIND_OVERFLOW_BYTES_DEFAULT_m13			TRUE_m13 // determine overflow bytes on a block by block basis
#define CPS_DIRECTIVES_SET_DERIVATIVE_LEVEL_DEFAULT_m13			FALSE_m13 // user sets level in parameters
#define CPS_DIRECTIVES_FIND_DERIVATIVE_LEVEL_DEFAULT_m13		TRUE_m13 // neither set: CMP_differentiate_m13() just uses level 1
#define CPS_DIRECTIVES_CONVERT_TO_NATIVE_UNITS_DEFAULT_m13		TRUE_m13
// directive defaults (lossy)
#define CPS_DIRECTIVES_DETREND_DATA_DEFAULT_m13				FALSE_m13
#define CPS_DIRECTIVES_ALGORITHM_DEFAULT_m13				CMP_PANS_COMPRESSION_m13
#define CPS_DIRECTIVES_ENCRYPTION_LEVEL_DEFAULT_m13			NO_ENCRYPTION_m13

// parameters defaults
#define CPS_PARAMS_NUMBER_OF_BLOCK_PARAMS_DEFAULT_m13		0
#define CPS_PARAMS_MINIMUM_SAMPLE_VALUE_DEFAULT_m13		CMP_SAMPLE_VALUE_NO_ENTRY_m13
#define CPS_PARAMS_MAXIMUM_SAMPLE_VALUE_DEFAULT_m13		CMP_SAMPLE_VALUE_NO_ENTRY_m13
#define CPS_PARAMS_DISCONTINUITY_DEFAULT_m13			UNKNOWN_m13
#define CPS_PARAMS_DERIVATIVE_LEVEL_DEFAULT_m13			((ui1) 1)
#define CPS_PARAMS_OVERFLOW_BYTES_DEFAULT_m13			4
// SRRED scale-search defaults & presets: see CMP_SRRED_SCALE_*_{DEFAULT,MAX_COMPRESSION,MAX_SPEED}_m13
// parameters defaults (lossy)
#define CPS_PARAMS_VDS_GOAL_ATTEMPTS_DEFAULT_m13		20
#define CPS_PARAMS_VDS_THRESHOLD_DEFAULT_m13			((sf8) 5.0) // generally an integer, but any float value is fine. Range 0.0 to 10.0; default == 5.0 (0.0 == lossless compression)
#define CMP_VDS_LOSSLESS_NONE_m13				0  // params.VDS_lossless: VDS blocks kept whatever their size
#define CMP_VDS_LOSSLESS_EXACT_m13				1  // lossless when the lossless PANS block is no larger (both encoded)
#define CMP_VDS_LOSSLESS_GATE_m13				2  // EXACT only in the close band: CMP_PANS_quick_estimate_bytes_m13() decides outside the margins below
#define CMP_VDS_LOSSLESS_AUTO_m13				3  // EXACT below CMP_VDS_LOSSLESS_GATE_THRESHOLD_m13, GATE from it (CMP_VDS_lossless_mode_m13())
#define CPS_PARAMS_VDS_LOSSLESS_DEFAULT_m13			CMP_VDS_LOSSLESS_AUTO_m13
// AUTO: EXACT below CMP_VDS_LOSSLESS_GATE_THRESHOLD_m13 (sizes close), GATE from 5 (VDS wins widely)
// the gate rests on a measured envelope (real PANS block vs cheap estimate, widened by 0.02), not a law
// if broken a VDS block can exceed its lossless block, never wrong data; re-measure: vds_gate_envelope.sh
#define CMP_VDS_LOSSLESS_GATE_THRESHOLD_m13		((sf8) 5.0)  // the VDS threshold from which AUTO takes the GATE
#define CMP_VDS_GATE_LO_m13				((sf8) 0.667)
#define CMP_VDS_GATE_HI_m13				((sf8) 1.585)
#define CMP_VDS_GATE_ABS_m13				((sf8) 128.0)
#define CPS_PARAMS_VDS_LFP_FC_DEFAULT_m13			((sf8) 600.0) // VDS: median-window cutoff used when NO LFP cutoff is
					// default VDS_LFP_high_fc (when 0) is 600 Hz; a default only: a caller's cutoff is respected as given
					// parameters defaults (variable region)
#define CMP_USER_NUMBER_OF_RECORDS_DEFAULT_m13			((ui2) 0)
#define CMP_USER_RECORD_REGION_BYTES_DEFAULT_m13		((ui2) 0)
#define CMP_USER_PARAMETER_FLAGS_DEFAULT_m13			((ui4) 0)
#define CMP_PROTECTED_REGION_BYTES_DEFAULT_m13			((ui2) 0)
#define CMP_USER_DISCRETIONARY_REGION_BYTES_DEFAULT_m13		((ui2) 0)

// RED/PRED Codec Constants
#define CMP_SI1_KEYSAMPLE_FLAG_m13 		((si1) 0x80) // -128 as si1
#define CMP_UI1_KEYSAMPLE_FLAG_m13 		((ui1) 0x80) // +128 as ui1
#define CMP_POS_DERIV_KEYSAMPLE_FLAG_m13	((ui1) 0x00) // no zero differences expected in positive derivative model
#define CMP_RED_TOTAL_COUNTS_m13 		((ui4) 0x10000) // 2^16
#define CMP_RED_MAXIMUM_RANGE_m13 		((ui8) 0x1000000000000) // 2^48
#define CMP_RED_RANGE_MASK_m13			((ui8) 0xFFFFFFFFFFFF) // 2^48 - 1
#define CMP_RED_MAX_STATS_BINS_m13 		256
#define CMP_RED_CODER_OVERHEAD_m13		((sf8) 1.0015) // RED estimate's entropy-term multiplier; measured actual/estimate 1.0008-1.0020 (2890 streams)
// range coder output bound (x keysample bytes) for CMP_max_compressed_bytes_m13() when FALL_THROUGH is clear
// derived, not fitted (1.5 x 1.125; 1.7 airtight); worst measured 4.83 vs 8.5 bytes/sample bound
#define CMP_RED_CODER_WORST_CASE_MULT_m13	((sf8) 1.7)

// cushion on CMP_max_compressed_bytes_m13()'s MBE-sized branch: measured actual <= estimate + 168 over 3087 blocks;
// 1024 is ~6x the worst. Empirical: not the coder's worst case (CMP_RED_CODER_WORST_CASE_MULT_m13)
#define CMP_ESTIMATE_CUSHION_BYTES_m13		((si8) 1024)

// ceiling on CMP_differentiate_m13()'s FIND search (6 is the highest observed): uncapped bloats the block bound
// SET_DERIVATIVE_LEVEL callers are not clamped: sizing uses the greater of this & their goal level
#define CMP_MAX_DERIVATIVE_LEVEL_m13		((ui1) 8)

// CMP_RED2/PRED2_encode_m13() scale their estimate by this vs the exact MBE total: RED/PRED must beat MBE by it
// a speed knob (1.01 costs +0.006% size); the cushion was fitted with it in force: re-measure if lowered to 1.0
#define CMP_MBE_BIAS_m13			((sf8) 1.01)
#define CMP_PRED_CATS_m13 			3
#define CMP_PRED_NIL_m13 			0
#define CMP_PRED_POS_m13 			1
#define CMP_PRED_NEG_m13			2

// RETIRED, DO NOT REINTRODUCE: 8 bytes of buffer padding for MBE out-of-bounds access at a 64-bit boundary
// the MBE loops now peel the last sample; the padding also let the encoder spend the decoder's margin

// Macros
#define CMP_MAX_KEYSAMPLE_BYTES_m13(block_samps)		( block_samps * 5 ) // full si4 plus 1 keysample flag byte per sample
// SUPERSEDED by CMP_max_compressed_bytes_m13(): do not use in new code (pass 0 to CMP_allocate_CPS_m13())
// bounds only a full-range MBE block with no variable region: under-bounds RED/PRED (fall-through clear), SRRED & VDS
#define CMP_MAX_COMPRESSED_BYTES_m13(block_samps, n_blocks)	( ((block_samps * 4) + CMP_BLOCK_FIXED_HDR_BYTES_m13 + CMP_MBE_MODEL_FIXED_HDR_BYTES_m13 + 7) * n_blocks )
#define CMP_PRED_CAT_m13(x)					( (x) ? (((x) & 0x80) ? CMP_PRED_NEG_m13 : CMP_PRED_POS_m13) : CMP_PRED_NIL_m13 )
#define CMP_IS_DETRENDED_m13(bh_ptr)				( (bh_ptr->parameter_flags & CMP_PF_INTERCEPT_m13) && (bh_ptr->parameter_flags & CMP_PF_GRADIENT_m13) )
#define CMP_VARIABLE_REGION_BYTES_v1_m13(bh_ptr)		( (ui4) (bh_ptr)->record_region_bytes + (ui4) (bh_ptr)->parameter_region_bytes + \
								(ui4) (bh_ptr)->protected_region_bytes + (ui4) (bh_ptr)->discretionary_region_bytes )
#define CMP_VARIABLE_REGION_BYTES_v2_m13(bh_ptr)		( (ui4) (bh_ptr)->total_header_bytes - ((ui4) CMP_BLOCK_FIXED_HDR_BYTES_m13 + \
								( (ui4) (bh_ptr)->model_region_bytes) )

// Update CPS Pointer Flags
#define CMP_UPDATE_ORIGINAL_PTR_m13		((ui1) 1 << 0)
#define CMP_RESET_ORIGINAL_PTR_m13 		((ui1) 1 << 1)
#define CMP_UPDATE_BLOCK_HDR_PTR_m13		((ui1) 1 << 2)
#define CMP_RESET_BLOCK_HDR_PTR_m13		((ui1) 1 << 3)
#define CMP_UPDATE_DECOMPRESSED_PTR_m13		((ui1) 1 << 4)
#define CMP_RESET_DECOMPRESSED_PTR_m13		((ui1) 1 << 5)

// Binterpolate() center mode codes
#define CMP_CENT_MODE_NONE_m13		0 // extrema only
#define CMP_CENT_MODE_MIDPOINT_m13	1 // best performance if extrema needed: (min + max) / 2
#define CMP_CENT_MODE_MEAN_m13		2 // best performance if extrema not needed
#define CMP_CENT_MODE_MEDIAN_m13	3 // best measure of central tendency
#define CMP_CENT_MODE_FASTEST_m13	4 // CMP_CENT_MODE_MIDPOINT_m13 if extrema requested, CMP_CENT_MODE_MEAN_m13 if not
#define CMP_CENT_MODE_DEFAULT_m13	CMP_CENT_MODE_MEAN_m13

// Normal cumulative distribution function values from -3 to +3 standard deviations in 0.1 sigma steps
#define CMP_NORMAL_CDF_TABLE_ENTRIES_m13 61

// CMP_KS_score_m13() null correction D_null(N) = COEF/sqrt(N) + FLOOR, fitted over N = 128..262144
// the constant term is empirical & unexplained (not truncation); re-fit with ks_score_test.c if bin width changes
#define CMP_KS_NULL_COEF_m13		((sf8) 0.529152)
#define CMP_KS_NULL_FLOOR_m13		((sf8) 0.000354)
#define CMP_LOG_TABLE_ENTRIES_m13	(1 << 16)  // CMP_log_table[n] = log2(n) for n in [0, 65536); entropy-estimator LUT (counts >= this fall back to a live log2())
#define CMP_NORMAL_CDF_TABLE_m13 {	0.00134989803163010, 0.00186581330038404, 0.00255513033042794, 0.00346697380304067, \
					0.00466118802371875, 0.00620966532577614, 0.00819753592459614, 0.01072411002167580, \
					0.01390344751349860, 0.01786442056281660, 0.02275013194817920, 0.02871655981600180, \
					0.03593031911292580, 0.04456546275854310, 0.05479929169955800, 0.06680720126885810, \
					0.08075665923377110, 0.09680048458561040, 0.11506967022170800, 0.13566606094638300, \
					0.15865525393145700, 0.18406012534676000, 0.21185539858339700, 0.24196365222307300, \
					0.27425311775007400, 0.30853753872598700, 0.34457825838967600, 0.38208857781104700, \
					0.42074029056089700, 0.46017216272297100, 0.50000000000000000, 0.53982783727702900, \
					0.57925970943910300, 0.61791142218895300, 0.65542174161032400, 0.69146246127401300, \
					0.72574688224992600, 0.75803634777692700, 0.78814460141660300, 0.81593987465324100, \
					0.84134474606854300, 0.86433393905361700, 0.88493032977829200, 0.90319951541439000, \
					0.91924334076622900, 0.93319279873114200, 0.94520070830044200, 0.95543453724145700, \
					0.96406968088707400, 0.97128344018399800, 0.97724986805182100, 0.98213557943718300, \
					0.98609655248650100, 0.98927588997832400, 0.99180246407540400, 0.99379033467422400, \
					0.99533881197628100, 0.99653302619695900, 0.99744486966957200, 0.99813418669961600, \
					0.99865010196837000 }


// VDS user threshold u (0-10) -> m, multiple of block baseline: thresh = max(m(u) x baseline, ..._FLOOR_m13)
// baseline = median |y - running median|; multiplicative: gain & sampling-rate invariant (measured)
// anchors measured: m = 4 the knee (u = 5), m = 8 saturation (u = 10); m doubles every 5 units
#define CMP_VDS_THRESHOLD_BASE_m13		((sf8) 2.0)  // m(0); u == 0 never reaches here (redirects to PRED)
#define CMP_VDS_THRESHOLD_DOUBLING_m13		((sf8) 5.0)  // threshold units per doubling of m
#define CMP_VDS_THRESHOLD_FLOOR_m13		((sf8) 1.0)  // 1 LSB: the data cannot express a smaller difference, so a
					// floor in counts (keeps gain invariance): below it +/-1 dither is stored verbatim; covers baseline 0

// OBSOLETE: user->algorithm threshold table unused (CMP_VDS_get_theshold_m13() computes m(u)); safe to delete
#define CMP_VDS_THRESHOLD_MAP_TABLE_ENTRIES_m13	101
#define CMP_VDS_THRESHOLD_MAP_TABLE_m13 { \
	{ 0.0, 0.653145437887747, 0.087080239615529 }, \
	{ 0.1, 0.666524244368605, 0.096431833334447 }, \
	{ 0.2, 0.679901382612239, 0.105786886279366 }, \
	{ 0.3, 0.693195278745327, 0.115136328803986 }, \
	{ 0.4, 0.706328010262686, 0.124471091262003 }, \
	{ 0.5, 0.719312446055280, 0.133782104007116 }, \
	{ 0.6, 0.732256199033084, 0.143060297393023 }, \
	{ 0.7, 0.745271324448842, 0.152296601773421 }, \
	{ 0.8, 0.758469877555299, 0.161481947502008 }, \
	{ 0.9, 0.771963913605199, 0.170607264932484 }, \
	{ 1.0, 0.785865487851287, 0.179663484418544 }, \
	{ 1.1, 0.800286655103895, 0.188641536313887 }, \
	{ 1.2, 0.815276097313215, 0.197532350972212 }, \
	{ 1.3, 0.830643391297273, 0.206329712723042 }, \
	{ 1.4, 0.846141732247177, 0.215054845489400 }, \
	{ 1.5, 0.861524315354039, 0.223744284804766 }, \
	{ 1.6, 0.876544335808968, 0.232434732668414 }, \
	{ 1.7, 0.890954988803074, 0.241162891079617 }, \
	{ 1.8, 0.904515693506558, 0.249965462037652 }, \
	{ 1.9, 0.917339694399690, 0.258879147541791 }, \
	{ 2.0, 0.930077675257187, 0.267940649591310 }, \
	{ 2.1, 0.943425290156307, 0.277186670185483 }, \
	{ 2.2, 0.958078193174307, 0.286653911323584 }, \
	{ 2.3, 0.974732038388447, 0.296379075004888 }, \
	{ 2.4, 0.994082479875984, 0.306398209551974 }, \
	{ 2.5, 1.016674233046698, 0.316738820477894 }, \
	{ 2.6, 1.041615782368465, 0.327422417795757 }, \
	{ 2.7, 1.067220754080376, 0.338470387411485 }, \
	{ 2.8, 1.091794360492593, 0.349904115230999 }, \
	{ 2.9, 1.113758598041713, 0.361744987160223 }, \
	{ 3.0, 1.133017949669186, 0.374014389105076 }, \
	{ 3.1, 1.150496180583432, 0.386733706971483 }, \
	{ 3.2, 1.167137104226452, 0.399924326665363 }, \
	{ 3.3, 1.183884534040251, 0.413618810138173 }, \
	{ 3.4, 1.201682114424834, 0.427895185364072 }, \
	{ 3.5, 1.221180179543847, 0.442843040517614 }, \
	{ 3.6, 1.242133433412453, 0.458551963775380 }, \
	{ 3.7, 1.264126230660231, 0.475111543313956 }, \
	{ 3.8, 1.286742925916765, 0.492611367309924 }, \
	{ 3.9, 1.309573914909860, 0.511146276456767 }, \
	{ 4.0, 1.332419792627307, 0.530891512927402 }, \
	{ 4.1, 1.355340749569296, 0.552085150181815 }, \
	{ 4.2, 1.378413034757496, 0.574966933045358 }, \
	{ 4.3, 1.401712891490464, 0.599776606343383 }, \
	{ 4.4, 1.425298489977415, 0.626806804776781 }, \
	{ 4.5, 1.449169878829132, 0.656567276545111 }, \
	{ 4.6, 1.473315445926537, 0.689623472979960 }, \
	{ 4.7, 1.497723579150550, 0.726578911803450 }, \
	{ 4.8, 1.522488258560118, 0.768420064481964 }, \
	{ 4.9, 1.548262083298817, 0.816356801068373 }, \
	{ 5.0, 1.575881693662255, 0.871725955480487 }, \
	{ 5.1, 1.606179052450206, 0.936062669220404 }, \
	{ 5.2, 1.638914040756128, 1.010951239878917 }, \
	{ 5.3, 1.671426199703439, 1.097583980703378 }, \
	{ 5.4, 1.700723162658563, 1.195933599766891 }, \
	{ 5.5, 1.725174105101550, 1.305244713299358 }, \
	{ 5.6, 1.748170849533368, 1.423680806598649 }, \
	{ 5.7, 1.774263115611458, 1.548589345494656 }, \
	{ 5.8, 1.807974531435571, 1.678111066838628 }, \
	{ 5.9, 1.849031541061601, 1.810472754539325 }, \
	{ 6.0, 1.886797330616806, 1.944453521649560 }, \
	{ 6.1, 1.910022474285093, 2.079203902778041 }, \
	{ 6.2, 1.922265774682071, 2.214633042233715 }, \
	{ 6.3, 1.940778181878725, 2.350143024521086 }, \
	{ 6.4, 1.983325396122841, 2.485226121348756 }, \
	{ 6.5, 2.061401451135639, 2.619918574839387 }, \
	{ 6.6, 2.133662260846322, 2.754123018668519 }, \
	{ 6.7, 2.176369286579269, 2.887938280170844 }, \
	{ 6.8, 2.208654721196260, 3.021880758743963 }, \
	{ 6.9, 2.244989253035562, 3.156354273762239 }, \
	{ 7.0, 2.288044683671034, 3.290783349148508 }, \
	{ 7.1, 2.338500365190698, 3.425483693188855 }, \
	{ 7.2, 2.390947777679918, 3.560967005267627 }, \
	{ 7.3, 2.438785285059024, 3.697362380003563 }, \
	{ 7.4, 2.488873238561683, 3.834765208006531 }, \
	{ 7.5, 2.551586167259061, 3.973524655912109 }, \
	{ 7.6, 2.621198805891288, 4.113956660573023 }, \
	{ 7.7, 2.687949002958154, 4.256298709504494 }, \
	{ 7.8, 2.749458372117692, 4.400925898369564 }, \
	{ 7.9, 2.819492290144386, 4.548231341439871 }, \
	{ 8.0, 2.895978757474240, 4.698585849519076 }, \
	{ 8.1, 2.955556103053909, 4.852443976714582 }, \
	{ 8.2, 3.069362319165638, 5.010398618334849 }, \
	{ 8.3, 3.168267272628890, 5.172880252796954 }, \
	{ 8.4, 3.259217694239259, 5.340703709726352 }, \
	{ 8.5, 3.372393284309650, 5.514642980430471 }, \
	{ 8.6, 3.480506090966784, 5.695814408509766 }, \
	{ 8.7, 3.613539318894531, 5.885218071139942 }, \
	{ 8.8, 3.746867732981435, 6.084360685571760 }, \
	{ 8.9, 3.892198202949155, 6.294816359498106 }, \
	{ 9.0, 4.047865691316694, 6.518719318957218 }, \
	{ 9.1, 4.238233461465871, 6.758827410761595 }, \
	{ 9.2, 4.427441777303221, 7.018317189344236 }, \
	{ 9.3, 4.652784008515709, 7.301166878082886 }, \
	{ 9.4, 4.900609519620827, 7.612468057618706 }, \
	{ 9.5, 5.207111696945288, 7.960975856395534 }, \
	{ 9.6, 5.573339028134005, 8.358863805875041 }, \
	{ 9.7, 6.028522124546244, 8.820648191204029 }, \
	{ 9.8, 6.700281313487421, 9.364866314353193 }, \
	{ 9.9, 7.649180239136531, 10.019987941003953 }, \
	{ 10.0, 9.326074985746468, 10.846993908980265 } \
}


// Typedefs & Structures
typedef struct { // requires 4-byte alignment
	ui4	n_keysample_bytes;
	ui1	derivative_level;
	ui1	pad[3];
	ui2	n_statistics_bins;
	ui2	flags;
} CMP_RED_MODEL_FIXED_HDR_m13;

typedef struct { // requires 4-byte alignment
	ui4	n_keysample_bytes;
	ui1	derivative_level;
	ui1	pad[3];
	union {
		ui2	n_statistics_bins[3];
		struct {
			ui2	n_nil_statistics_bins;
			ui2	n_pos_statistics_bins;
			ui2	n_neg_statistics_bins;
		};
	};
	ui2	flags;
} CMP_PRED_MODEL_FIXED_HDR_m13;

typedef struct { // requires 4-byte alignment
	sf4	scale;
	ui4	scaled_block_total_bytes;
	ui2	scaled_block_model_bytes;
	ui2	residuals_block_model_bytes;
	ui1	derivative_level;
	ui1	pad;
	ui2	flags;
} CMP_SRRED_MODEL_FIXED_HDR_m13;

typedef struct { // requires 4-byte alignment
	si4	minimum_value; // of highest derivative
	ui1	bits_per_sample;
	ui1	derivative_level;
	ui2	flags;
} CMP_MBE_MODEL_FIXED_HDR_m13;

typedef struct {  // requires 4-byte alignment
	ui4	n_keysample_bytes;
	ui1	derivative_level;
	ui1	pad[3];
	ui2	n_statistics_bins;
	ui2	flags;
} CMP_SSE_MODEL_FIXED_HDR_m13;

typedef struct { // requires 4-byte alignment
	ui4	n_VDS_samples;
	ui4	amplitude_block_total_bytes;
	ui2	amplitude_block_model_bytes;
	ui2	time_block_model_bytes;
	ui4	flags; // potentially more options for VDS, so 32 bits
} CMP_VDS_MODEL_FIXED_HDR_m13;

typedef struct {
	ui1	pred; // level, LPC, LPC order
	ui1	ctx; // contexts, flip, scale
	ui1	code; // lanes, low bits
	ui1	lane_state_check;
} CMP_PANS_MODEL_FIXED_HDR_m13;

typedef struct { // the parametric & cost tables, built once (integer arithmetic only)
	ui4	theta[CMP_PANS_SCALES_m13]; // Q32 e^(-1 / alpha)
	ui4	phi[CMP_PANS_SCALES_m13]; // Q32 e^(-1 / (2 alpha))
	si4	edge_log2[CMP_PANS_EDGES_m13]; // Q16 log2 of the symbol edges
	ui4	skew[CMP_PANS_SKEWS_m13]; // Q16 e^((l - 12) / 8)
	ui4	log2[CMP_PANS_LOG2_ENTRIES_m13]; // Q16 log2 (0 at 0)
	ui4	gg_tail[CMP_PANS_SHAPES_m13][CMP_PANS_GG_POINTS_m13]; // Q32 one-sided tail Q(1 / beta, z^beta) / 2
} CMP_PANS_TABLES_m13;

typedef struct { // one context's table
	ui4	kind; // CMP_PANS_TABLE_*_m13
	ui4	skew, scale, shape, support_level; // parametric: l, i, j, lev
	ui4	n_symbols;
	ui1	symbol[CMP_PANS_SYMBOLS_m13]; // slot order
	ui2	freq[CMP_PANS_SYMBOLS_m13];
} CMP_PANS_TABLE_m13;

typedef struct { // a block's model
	ui4			n_samps, n_values; // n, m = n - level
	ui4			level, lpc_order, lpc_shift;
	ui4			n_ctx, flip, scale_bits, lanes, k;
	ui4			a1, decay;
	ui4			grid, grid_p, grid_c, grid_s, grid_round; // grid: the values are indices (GRID byte)
	ui4			lane_states[CMP_PANS_MAX_LANES_m13];
	ui4			anchors[CMP_PANS_MAX_LEVEL_m13]; // level 0: the offset
	si4			lpc_coefficients[CMP_PANS_MAX_LPC_ORDER_m13];
	ui8			word_bytes, escape_bytes, low_bytes, model_bytes, hashed_offset;
	CMP_PANS_TABLE_m13	tables[CMP_PANS_MAX_CONTEXTS_m13];
} CMP_PANS_MODEL_m13;

typedef struct { // decoder scratch (per block)
	ui4	slots[CMP_PANS_DECODE_SLOTS_m13]; // freq | next context << 11 | bias << 13 | value byte << 24 (M = 4096: freq | bias << 12 | value byte << 24)
	ui1	tail[CMP_PANS_TAIL_BYTES_m13];
	ui1	low_pad[CMP_PANS_PAD_BYTES_m13];
	ui1	esc_pad[CMP_PANS_PAD_BYTES_m13];
} CMP_PANS_DECODE_SCRATCH_m13;

typedef struct { // encoder choices (-1: search)
	si4	level, lpc_order, lpc_shift, k, n_ctx, a1, decay, flip, scale_4096, lanes, kind, skew;
	si4	lpc_coefficients[CMP_PANS_MAX_LPC_ORDER_m13];
	tern	find; // search levels & LPC
	ui4	profile;
	sf8	lambda; // PARAM profile
	ui4	features; // CMP_PANS_FEATURE_*_m13 the search may use
} CMP_PANS_POLICY_m13;
#define CMP_PANS_FEATURE_SCALE_4096_m13			((ui4) 1 << 0)
#define CMP_PANS_FEATURE_DECAY_m13			((ui4) 1 << 1)
#define CMP_PANS_FEATURE_STICKY_FLIP_m13		((ui4) 1 << 2)
#define CMP_PANS_FEATURE_ALL_m13			((ui4) 0x07)

typedef struct { // a candidate model & its price
	CMP_PANS_MODEL_m13	md;
	ui4			pred; // predictor index
	ui8			bits_q16, J_q16;
	ui4			D_q10;
} CMP_PANS_CANDIDATE_m13;

typedef struct { // encoder scratch (per block)
	ui4			hist[3][18][CMP_PANS_SYMBOLS_m13]; // flip x bucket of the previous |value| x symbol (then cumulative over buckets)
	ui4			ctx_hist[CMP_PANS_MAX_CONTEXTS_m13][CMP_PANS_SYMBOLS_m13];
	ui4			ref_hist[3][CMP_PANS_SYMBOLS_m13]; // the reference coder's sign contexts (SPEED)
	ui4			enc_freq[CMP_PANS_MAX_CONTEXTS_m13][CMP_PANS_SYMBOLS_m13];
	ui4			enc_cum[CMP_PANS_MAX_CONTEXTS_m13][CMP_PANS_SYMBOLS_m13];
	ui1			model_buf[CMP_PANS_MAX_MODEL_BYTES_m13 + 64];
	CMP_PANS_CANDIDATE_m13	cand[CMP_PANS_CANDIDATES_m13];
	CMP_PANS_TABLE_m13	fit;
	ui8			grid_bits[CMP_PANS_GRID_WINDOW_BITS_m13 / 64 + 1]; // the grid search's window
} CMP_PANS_ENCODE_SCRATCH_m13;

typedef struct { // a grid: sample = R((p n + c) / 2^s)
	ui4	p, c, s, round; // p == 0: none
} CMP_PANS_GRID_m13;

typedef struct { // decoder run state
	ui4		S[CMP_PANS_MAX_LANES_m13], C[CMP_PANS_MAX_LANES_m13];
	ui8		F; // the lanes' flips: byte j 0xFF = lane j negates its next value
	si4		*out[CMP_PANS_MAX_LANES_m13]; // lane j's first value
	ui4		base, rem, lanes, k, flip;
	const ui1	*rp, *wend; // words (block, then the tail copy)
	const ui1	*low, *esc;
	ui8		low_bytes, esc_bytes, esc_pos, esc_limit, esc_mark;
	void		(*out_fn)(void *r, si4 (*val)[8], ui4 t0); // a full batch's values to their lanes (flip, low bits)
	CMP_PANS_DECODE_SCRATCH_m13	*scr;
} CMP_PANS_RUN_m13;

typedef struct { // the encoder's per-lane walk in decode order
	ui4	state[CMP_PANS_MAX_LANES_m13], F[CMP_PANS_MAX_LANES_m13];
	ui4	hist[CMP_PANS_MAX_LANES_m13][CMP_PANS_MAX_LPC_ORDER_m13]; // LPC: the lane's last first differences
	ui4	o[CMP_PANS_MAX_LANES_m13], len[CMP_PANS_MAX_LANES_m13], base, rem;
} CMP_PANS_WALK_m13;

typedef struct { // a predictor candidate
	ui4	level, lpc_order, lpc_shift;
	si4	lpc_coefficients[CMP_PANS_MAX_LPC_ORDER_m13];
	ui8	abs_sum, n_esc; // sum |value|, values beyond the direct range (k = 0)
	si8	J_q16; // ranking proxy
} CMP_PANS_PREDICTOR_m13;

typedef struct {
	ui4	type_code; // note this is not null terminated and so cannot be treated as a string as in REC_HDR_m13 structure
	ui1	version_major;
	ui1	version_minor;
	ui2	total_bytes; // note maximum record size is 65535 - smaller than in REC_HDR_m13 structure
} CMP_REC_HDR_m13;

// CMP_FIXED_BH_m13 declared above

// CMP header layouts (compile-time; see LAYOUT_*_m13 note); CMP_FIXED_BH_m13 is declared before the macros
LAYOUT_SIZE_m13(CMP_FIXED_BH_m13, CMP_BLOCK_FIXED_HDR_BYTES_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, block_start_UID, CMP_BLOCK_START_UID_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, block_CRC, CMP_BLOCK_CRC_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, block_flags, CMP_BLOCK_BLOCK_FLAGS_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, start_time, CMP_BLOCK_START_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, acquisition_channel_number, CMP_BLOCK_ACQUISITION_CHANNEL_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, total_block_bytes, CMP_BLOCK_TOTAL_BLOCK_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, number_of_samples, CMP_BLOCK_NUMBER_OF_SAMPLES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, number_of_records, CMP_BLOCK_NUMBER_OF_RECORDS_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, record_region_bytes, CMP_BLOCK_RECORD_REGION_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, parameter_flags, CMP_BLOCK_PARAMETER_FLAGS_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, parameter_region_bytes, CMP_BLOCK_PARAMETER_REGION_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, protected_region_bytes, CMP_BLOCK_PROTECTED_REGION_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, discretionary_region_bytes, CMP_BLOCK_DISCRETIONARY_REGION_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, model_region_bytes, CMP_BLOCK_MODEL_REGION_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_FIXED_BH_m13, total_header_bytes, CMP_BLOCK_TOTAL_HEADER_BYTES_OFFSET_m13);
LAYOUT_SIZE_m13(CMP_REC_HDR_m13, CMP_REC_HDR_BYTES_m13);
LAYOUT_FIELD_m13(CMP_REC_HDR_m13, type_code, CMP_REC_HDR_TYPE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_REC_HDR_m13, version_major, CMP_REC_HDR_VERSION_MAJOR_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_REC_HDR_m13, version_minor, CMP_REC_HDR_VERSION_MINOR_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_REC_HDR_m13, total_bytes, CMP_REC_HDR_TOTAL_BYTES_OFFSET_m13);
LAYOUT_SIZE_m13(CMP_PANS_MODEL_FIXED_HDR_m13, CMP_PANS_MODEL_FIXED_HDR_BYTES_m13);
LAYOUT_FIELD_m13(CMP_PANS_MODEL_FIXED_HDR_m13, pred, CMP_PANS_MODEL_PRED_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_PANS_MODEL_FIXED_HDR_m13, ctx, CMP_PANS_MODEL_CTX_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_PANS_MODEL_FIXED_HDR_m13, code, CMP_PANS_MODEL_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(CMP_PANS_MODEL_FIXED_HDR_m13, lane_state_check, CMP_PANS_MODEL_CHK_OFFSET_m13);

typedef struct {
	ui4 count;
	union {
		si1	value;
		ui1	pos_value;
	};
} CMP_STATISTICS_BIN_m13;

typedef struct {
	si8	n_buffers;
	si8 	n_elements;
	si8	element_size;
	void	**buffer;
 // used internally
	ui8		total_allocated_bytes;
	tern	locked;
	tern	page_aligned;  // TRUE => allocated via aligned_alloc_m13() (lock_memory path) => free with aligned_free_m13()
	tern	freeable;  // TRUE: struct is the library's to free (CMP_allocate_buffers_m13()); unset for caller-owned
} CMP_BUFFERS_m13;

// checkout/return depot of CMP_BUFFERS bundles: per-block scratch pooled to the concurrency level
// see CMP_checkout_buffers_m13() / CMP_return_buffers_m13()
typedef struct {
	tern			in_use;
	CMP_BUFFERS_m13		*buffers;
} CMP_BUFFER_DEPOT_ENTRY_m13;

struct CMP_BUFFER_DEPOT_m13 {  // tag matches the forward decl before GLOBALS_m13
	CMP_BUFFER_DEPOT_ENTRY_m13	*entries;
	si8				count;		// entries created
	si8				allocated;	// capacity of the entries array
	pthread_mutex_t_m13		mutex;
};

typedef struct {
	si8	cache_offset;
	ui4	block_samples; // the samples the decode wrote from the block's start (CPS_PARAMS_m13.decoded_samples); 0: not cached
	si4	block_number;
} CMP_CACHE_BLOCK_INFO_m13;

typedef struct NODE_STRUCT_m13 {
	si4	val;
	ui4	count;
	struct NODE_STRUCT_m13	*prev, *next;
} CMP_NODE_m13;

// directives determine behavior of CPS; parameters for directives that require them are in the CPS_PARAMS_m13 structure
typedef struct {
	ui8	flags;
} CPS_DIRECS_m13; // structure for future directives that may not work well as flags

// parameters contain "mechanics" of CPS
typedef struct {
	// cache parameters
	CMP_CACHE_BLOCK_INFO_m13	*cached_blocks;
	si4				cached_block_list_len;
	si4				cached_block_cnt;
	si4				*cache;
	
	// memory parameters
	si8	allocated_block_samples;
	si8	allocated_keysample_bytes;
	si8	allocated_compressed_bytes; // == time series data fps: (raw_data_bytes - UH_BYTES_m13)
	si8	allocated_decompressed_samples;
	
	// compression parameters
	ui1	goal_derivative_level; // used with set_derivative_level directive
	ui1	derivative_level; // goal/actual pairs because not always possible
	ui1	goal_overflow_bytes; // used with set_overflow_bytes directive
	tern	MBE_preprocessed; // RED/PRED -> MBE fallback handoff: the caller has already computed lmin,
			// derivative_level & bits_per_sample for CMP_MBE_encode_m13(), which consumes & clears this
			// in the CPS, not the never-zeroed block buffer, whose header bits the encoder must not trust
	ui1	overflow_bytes; // goal/actual pairs because not always possible
	
	// block parameters
	tern	discontinuity; // set if block is first after a discontinuity, passed in compression, returned in decompression
	ui4	block_start_index; // block relative: first sample of the next decode (VDS begins there; other codecs at 0)
	ui4	block_end_index; // block relative: last sample asked (0xFFFFFFFF: block end); VDS stops there, others decode all
	ui4	decoded_start_index; // set by decode: block relative first sample written, at decompressed_ptr
	ui4	decoded_samples; // set by decode: how many samples it wrote
	si4	*refused_blocks; // corrupt blocks the reader has reported (once each per open segment)
	si4	n_refused_blocks;
	si4	n_block_parameters;
	ui4	block_parameter_map[CMP_PF_PARAMETER_FLAG_BITS_m13];
	si4	minimum_sample_value; // found on compression, stored for general use (and MBE, if used)
	si4	maximum_sample_value; // found on compression, stored for general use (and MBE, if used)
	si4	minimum_difference_value;
	si4	maximum_difference_value;
	ui2	user_number_of_records; // set by user
	ui2	user_record_region_bytes; // set by user to reserve bytes for records in block header
	ui4	user_parameter_flags; // user bits to be set in parameter flags of block header (library flags will be set automatically)
	ui4	user_block_flags; // application's own block flag bits: only 24-31 (CMP_BF_DISCRETIONARY_MASK_m13) set; MED never reads them
	ui2	protected_region_bytes; // not currently used, set to zero (allows for future expansion)
	ui2	user_discretionary_region_bytes; // set by user to reserve bytes for discretionary region in header
	ui4	variable_region_bytes; // value calculated and set by library based on parameters & directives
	ui4	n_derivative_bytes; // values in derivative or difference buffer
	
	// lossless compression parameters
	sf4	SRRED_scale;
	si4	SRRED_scale_window; // tracker half-width in scale steps (0: full scan each block); see CMP_SRRED_SCALE_* presets
	si8	SRRED_scale_refresh; // blocks between forced full-range anchor scans (smaller: more scans)
	sf8	SRRED_scale_bailout_mult; // anchor-scan bailout multiple (0.0: no bailout, full scan)
	si8	SRRED_overflow_samples; // number of samples in the overflow buffer
	sf8	SRRED_scale_center; // tracker: previous block's best scale (< 0.0: none yet, full scan; 0.0: NO-SCALE, RED2 until refresh)
	si8	SRRED_scale_refresh_ctr; // blocks since the last full anchor scan; forces a periodic re-anchor (SRRED_scale_refresh)
	CMP_BUFFERS_m13	*SRRED_scan_buffers; // overflow-value histogram for the scale scan, built once per block; freed by CMP_free_CPS_m13()
	si4	SRRED_ovf_hist_base; // value of histogram bin 0 (the block's minimum overflow value)
	si4	SRRED_ovf_hist_span; // number of bins; 0 => histogram absent (estimator walks the raw overflow array)
	tern	SRRED_sub_encode; // TRUE only while CMP_SRRED_encode_m13() runs a sub-stream: MBE raw mode would encode the outer block
	si8	n_stats_entries; // number of bins in the counts array (also used in find derivative level)
	sf8	PANS_lambda; // PANS PARAM profile: bits/sample traded per ns/sample of decode (R MB/s per decode thread: R / 125)
	si4	PANS_grid_skip; // PANS: blocks before the next grid search (CMP_PANS_GRID_REFRESH_m13 after a block with none)
	ui4	PANS_grid[4]; // PANS: the last block's grid (p, c, s, rounding; p 0: none), tried first
	tern	PANS_no_grid; // PANS: TRUE_m13 - no grid search (VDS's sub-blocks)

	// lossy compression parameters
	ui1	noise_scores[CMP_NS_BYTES_m13]; // staging for the packed block parameter. Initialized to CMP_NS_NO_ENTRY_m13
					// library fills bytes 1-3 per block; byte 0 (line noise) is deposited by a filtering application
					// before each CMP_encode_m13(); consumed & reset to NO_ENTRY every block
	si4	VDS_goal_attempts; // maximum VDS anchor-refinement rounds before the block is redirected to PRED
	sf8	VDS_LFP_high_fc; // lowpass filter cutoff for VDS encoding (0.0 for no filter)
	sf8	VDS_threshold; // generally an integer; range 0.0 to 10.0; default 5.0 (0.0: lossless)
	ui1	VDS_lossless; // VDS block not smaller than its lossless PANS block is written lossless: AUTO (default), EXACT, GATE, NONE
	sf8	sampling_frequency; // channel sampling frequency. Used by VDS to preserve units during LFP filtering (not
			    // used if no filtering is specified) & by the forced line-noise score; not VDS-specific
	sf8	line_frequency; // mains frequency for the forced line-noise score (TS metadata section 2 carries it as
			// power_line_frequency). RATE_NO_ENTRY_m13 => no forced score.
	
	// compression arrays
	si1			*keysample_buffer; // passed in both compression & decompression
	// derivative_buffer & next_derivative_buffer are retaskable views, not ownership (FIND swaps them; SRRED retargets)
	// ownership lives in derivative_bufs[], touched only by CMP_free_CPS_m13() / CMP_realloc_CPS_m13()
	si4			*derivative_bufs[2]; // OWNS the pair. Deliberately two separate allocations, NOT one carved
					// bundle: adjacency would turn an overrun into a silent write into the neighbour, not a redzone hit
	si4			*derivative_buffer; // VIEW: current derivative stream (also the codec input channel). Never freed through this field
	si4			*next_derivative_buffer; // VIEW: the search's candidate scratch. Never freed through this field
	si4			*overflows_buffer; // used in SRRED: separated overflows for the count-domain scale search (compression)
	si4			*residuals_buffer; // SRRED residual stream (both modes); derivatives, residuals & overflows are live together: no sharing
	ui4			scratch_block_samples; // high-water block_samples the block-sized scratch above is sized for
					// (derivative_bufs, overflows_buffer, residuals_buffer) is sized for. Sized at the first fit: on decode that
					// can be a small partial block, which a later full SRRED block overflowed
	si4			*detrended_buffer; // used if needed in compression, size of decompressed block
	tern			detrend_block; // block detrended (CMP_encode_m13 decides); FALSE if a special value or unusual difference forbids it
	sf8			detrend_m, detrend_b; // the block's fitted line (sf4 & si4 precision), when detrend_block
	CMP_BUFFERS_m13		*scrap_buffers; // multipurpose, CALLER-OWNED scratch (e.g. a recorder). The library neither
					// allocates nor reads it, but CMP_free_CPS_m13() frees it when non-NULL; invariant: NULL unless a caller set it
					// see CMP_init_params_m13()
	CMP_BUFFERS_m13		*noise_score_buffers; // sf8 y/fy for the forced line-noise score (library owned, lazily sized; kept at its largest)
	CMP_BUFFERS_m13		*line_noise_buffers; // FILT_line_noise_m13()'s own scratch, kept across blocks so it is not
					// reallocated per block (kept at its largest)
	CMP_BUFFERS_m13		*VDS_input_buffers;
	CMP_BUFFERS_m13		*VDS_output_buffers;
	struct FILTPS_m13	**filtps;
	si4			n_filtps;
	ui1			*model_region;
	void			*count; // used by RED/PRED encode & decode (ui4 * or ui4 **)
	void			*sorted_count; // used by RED/PRED encode & decode (CMP_STATISTICS_BIN_m13 * or CMP_STATISTICS_BIN_m13 **)
	void			*cumulative_count; // used by RED/PRED encode & decode (ui8 * or ui8 **)
	void			*minimum_range; // used by RED/PRED encode & decode (ui8 * or ui8 **)
	void			*symbol_map; // used by RED/PRED encode & decode (ui1 * or ui1 **)
	
	// pointer copies for switching between RED & PRED (Note: memory must be allocated for PRED initially)
	void			*PRED_base_count;
	void			*PRED_base_sorted_count;
	void			*PRED_base_symbol_map;
	void			*PRED_base_cumulative_count;
	void			*PRED_base_minimum_range;
} CPS_PARAMS_m13;

typedef struct CPS_m13 {  // one thread at a time: its buffers are resized without a lock (one CPS per thread)
	CPS_DIRECS_m13			direcs;
	CPS_PARAMS_m13			params;
	si4				*input_buffer; // pointer that is updated depending on processing options (e.g. points to detrended data, scaled daata, etc.)
	ui1				*compressed_data; // points to base of FPS time_series_data array, NOT an allocated pointer => do not free; should not be updated
	CMP_FIXED_BH_m13		*block_header; // == FPS time_series_data; points to beginning of current block within compressed_data array, updatable
	si4				*decompressed_data; // returned in decompression or if lossy data requested, used in some compression modes, should not be updated
	si4				*decompressed_ptr; // points to beginning of current block within decompressed_data array, updatable
	si4				*original_data; // passed in compression, should not be updated
	si4				*original_ptr; // points to beginning of current block within original_data array, updatable
	ui1				*block_records; // pointer beginning of records region of block header
	ui4				*block_parameters; // pointer beginning of parameter region of block header
	ui1				*discretionary_region;
} CPS_m13;

// Function Prototypes
CMP_BUFFERS_m13	*CMP_allocate_buffers_m13(CMP_BUFFERS_m13 *buffers, si8 n_buffers, si8 n_elements, si8 element_size, tern zero_data, tern lock_memory);
CMP_BUFFERS_m13	*CMP_checkout_buffers_m13(si8 n_buffers, si8 n_elements, si8 element_size);  // depot: get a locked/aligned bundle of this exact shape
tern		CMP_return_buffers_m13(CMP_BUFFERS_m13 *buffers);  // depot: release a checked-out bundle
void		CMP_free_buffer_depot_m13(void);  // depot: free all pooled bundles (teardown)
si8	CMP_max_compressed_bytes_m13(CPS_m13 *cps, si8 block_samps, si8 n_blocks);
CPS_m13	*CMP_allocate_CPS_m13(FPS_m13 *fps, ui4 mode, si8 data_samples, si8 compressed_data_bytes, si8 keysample_bytes, ui4 block_samples, CPS_DIRECS_m13 *direcs, CPS_PARAMS_m13 *parameters);
tern	CMP_binterpolate_sf8_m13(sf8 *in_data, si8 in_len, sf8 *out_data, si8 out_len, ui4 center_mode, tern extrema, sf8 *minima, sf8 *maxima);
ui4	CMP_block_keysample_bytes_m13(CMP_FIXED_BH_m13 *bh);  // keysample bytes a block's decode needs (max over sub-streams; MBE 0); header & model must be plaintext
tern	CMP_byte_to_hex_m13(ui1 byte, si1 *hex);
sf8	CMP_calculate_mean_residual_ratio_m13(si4 *original_data, si4 *lossy_data, ui4 n_samps);
tern	CMP_calculate_noise_scores_m13(CPS_m13 *cps, si4 *data, si8 len);  // fills params.noise_scores & writes the packed ui4 block parameter
tern	CMP_calculate_statistics_m13(REC_Stat_v10_m13 *stats_ptr, si4 *data, si8 len, CMP_NODE_m13 *nodes);
sf8	CMP_RED_estimate_bytes_m13(ui4 *cnts, si8 n_bins);  // estimated RED size of a histogram (entropy/8 + 3 bytes/nonzero symbol)
sf8	CMP_PRED_estimate_bytes_m13(ui4 **cat_cnts);  // estimated PRED size (sum of per-category RED estimates)
si8	CMP_MBE_estimate_bytes_m13(CPS_m13 *cps, tern *use_raw, si4 *bits_per_sample);  // exact total MBE block size (8-byte padded); outputs use_raw & bits_per_sample
si4	CMP_compare_sf8_m13(const void *a, const void * b);
si4	CMP_compare_si4_m13(const void *a, const void * b);
si4	CMP_compare_si8_m13(const void *a, const void * b);
tern	CMP_decode_m13(FPS_m13 *fps);  // fps's CPS: one thread at a time
tern	CMP_crypt_block_m13(UH_m13 *uh, PASSWORD_DATA_m13 *pwd, si1 enc_level, CMP_FIXED_BH_m13 *bh, tern encrypt); // SOLE issuer of the block AES calls, both directions (see the block encryption map above)
si8	CMP_crypt_hdr_span_m13(CMP_FIXED_BH_m13 *bh); // stage 1 of the encryption span: through the block header, from clear fields; -1 (error set) if malformed
si8	CMP_crypt_span_m13(CMP_FIXED_BH_m13 *bh); // total span per codec, the one place the rule lives; needs plaintext model region; -1 (error set) if malformed
tern	CMP_decrypt_m13(FPS_m13 *fps); // single block decrypt (see also decrypt_time_series_data_m13)
tern	CMP_detrend_m13(si4 *input_buffer, si4 *output_buffer, si8 len, CPS_m13 *cps);
tern	CMP_detrend_sf8_m13(sf8 *input_buffer, sf8 *output_buffer, si8 len);
sf8	CMP_entropy_deficit_m13(si4 *data, si8 len);  // entropy DEFICIT in [0,1]: 0 == fills its range, 1 == no information (thin wrapper over CMP_noise_scores_m13())
ui1	CMP_differentiate_m13(CPS_m13 *cps);
ui1	CMP_dispersion_m13(CPS_m13 *cps, si4 *deriv_p, ui1 n_derivs);
tern	CMP_encode_m13(FPS_m13 *fps, si8 start_time, si4 acquisition_channel_number, ui4 n_samples);  // fps's CPS: one thread at a time
tern	CMP_encrypt_m13(FPS_m13 *fps); // single block encrypt (see also encrypt_time_series_data_m13)
si8	*CMP_find_crits_m13(sf8 *data, si8 data_len, si8 *n_crits, si8 *crit_xs);
tern	CMP_find_crits_2_m13(sf8 *data, si8 data_len, si8 *n_peaks, si8 *peak_xs, si8 *n_troughs, si8 *trough_xs);
tern	CMP_find_extrema_m13(si4 *input_buffer, si8 len, si4 *min, si4 *max, CPS_m13 *cps);
tern	CMP_free_buffers_m13(CMP_BUFFERS_m13 **buffers_ptr);
tern	CMP_free_CPS_cache_m13(CPS_m13 *cps);
tern	CMP_free_CPS_m13(CPS_m13 *cps, tern free_structure);
sf8	CMP_gamma_cdf_m13(sf8 x, sf8 k, sf8 theta, sf8 offset);
sf8	CMP_gamma_cf_m13(sf8 a, sf8 x, sf8 *g_ln);
sf8	CMP_gamma_inv_cdf_m13(sf8 p, sf8 k, sf8 theta, sf8 offset);
sf8	CMP_gamma_inv_p_m13(sf8 p, sf8 a);
sf8	CMP_gamma_ln_m13(sf8 xx);
sf8	CMP_gamma_p_m13(sf8 a, sf8 x);
sf8	CMP_gamma_ser_m13(sf8 a, sf8 x, sf8 *g_ln);
tern	CMP_generate_parameter_map_m13(CPS_m13 *cps);
void	CMP_get_counts_m13(CPS_m13 *cps, tern overflows);
ui1	CMP_get_overflow_bytes_m13(CPS_m13 *cps, ui4 mode, ui4 algorithm);
tern	CMP_get_variable_region_m13(CPS_m13 *cps);
tern	CMP_hex_to_int_m13(si1 *hex_str, void *hex_val, si4 val_bytes);
CPS_DIRECS_m13	*CMP_init_direcs_m13(CPS_DIRECS_m13 *direcs, ui1 compression_mode);
CPS_PARAMS_m13	*CMP_init_params_m13(CPS_PARAMS_m13 *params);
tern	CMP_init_tables_m13(void);
tern	CMP_integrate_m13(CPS_m13 *cps);
tern	CMP_lad_reg_2_sf8_m13(sf8 *x_input_buffer, sf8 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
sf8	CMP_KS_score_m13(si4 *data, ui4 n_samps);  // Kolmogorov-Smirnov D: 0 == normal, 1 == maximally non-normal (a DEGRADATION measure; byte = round(254 * D))
tern	CMP_lad_reg_2_si4_m13(si4 *x_input_buffer, si4 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
tern	CMP_lad_reg_sf8_m13(sf8 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
tern	CMP_lad_reg_si4_m13(si4 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
sf8	*CMP_lin_interp_2_sf8_m13(si8 *in_x, sf8 *in_y, si8 in_len, sf8 *out_y, si8 *out_len);
sf8	*CMP_lin_interp_sf8_m13(sf8 *in_data, si8 in_len, sf8 *out_data, si8 out_len);
si4	*CMP_lin_interp_si4_m13(si4 *in_data, si8 in_len, si4 *out_data, si8 out_len);
tern	CMP_lin_reg_2_sf8_m13(sf8 *x_input_buffer, sf8 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
tern	CMP_lin_reg_2_si4_m13(si4 *x_input_buffer, si4 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
tern	CMP_lin_reg_sf8_m13(sf8 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
tern	CMP_lin_reg_si4_m13(si4 *y_input_buffer, si8 len, sf8 *m, sf8 *b);
sf8	CMP_LLP_score_m13(si4 *data, si8 len);  // local linear prediction residual / sqrt(3); 0 == perfectly predictable, 1 == white noise or worse
ui4	CMP_block_noise_scores_m13(CMP_FIXED_BH_m13 *bh);  // the block's packed noise scores (byte i = score i) from its header in memory, or 0xFFFFFFFF if it carries none
void	CMP_noise_score_summary_m13(ui8 n, ui8 s1, ui8 s2, ui1 *mean, ui1 *sd);  // one score's segment summary bytes from its sample-weighted sums (exact integers)
tern	CMP_noise_score_summary_absent_m13(TS_METADATA_SECTION_2_m13 *tmd2);  // all 8 summary bytes zero: written before the summary existed
tern	CMP_noise_scores_m13(si4 *data, si8 len, sf8 *scores, ui4 which);  // scores[] is sf8[CMP_NS_BYTES_m13] in [0,1]; only the selected (which) entries are written
tern	CMP_lock_buffers_m13(CMP_BUFFERS_m13 *buffers);
tern	CMP_MBE_decode_m13(CPS_m13 *cps);
tern	CMP_MBE_encode_m13(CPS_m13 *cps);
sf8	*CMP_mak_interp_sf8_m13(CMP_BUFFERS_m13 *in_bufs, si8 in_len, CMP_BUFFERS_m13 *out_bufs, si8 out_len);
tern	CMP_several_algorithms_m13(ui4 block_flags);  // TRUE_m13: more than one algorithm bit (bits 8-23) - a malformed block
si1	*CMP_algorithm_bits_string_m13(ui4 block_flags, si1 *str, size_t bytes);  // the algorithm bits set, e.g. "11 & 17"
tern	CMP_newer_algorithm_m13(CMP_FIXED_BH_m13 *bh);  // a whole block, as stored: TRUE_m13 if written with an algorithm added after this library
sf8	CMP_p2z_m13(sf8 p);
tern	CMP_PANS_decode_m13(CPS_m13 *cps);
tern	CMP_PANS_encode_m13(CPS_m13 *cps);
si8	CMP_PANS_estimate_bytes_m13(CPS_m13 *cps);  // estimated TOTAL block (8-byte padded; CMP_MBE_estimate_bytes_m13()'s domain), or -1
si8	CMP_PANS_quick_estimate_bytes_m13(CPS_m13 *cps);  // a cheap estimate of that block (one pass, no predictor search), or -1
tern	CMP_PRED1_decode_m13(CPS_m13 *cps);
tern	CMP_PRED2_decode_m13(CPS_m13 *cps);
tern	CMP_PRED2_encode_m13(CPS_m13 *cps);
sf8	CMP_quantval_m13(sf8 *data, si8 len, sf8 quantile, tern preserve_input, sf8 *buf);
CPS_m13	*CMP_realloc_CPS_m13(FPS_m13 *fps, ui4 compression_mode, si8 data_samples, ui4 block_samples);
tern	CMP_rectify_m13(si4 *input_buffer, si4 *output_buffer, si8 len);
tern	CMP_RED1_decode_m13(CPS_m13 *cps);
tern	CMP_RED2_decode_m13(CPS_m13 *cps);
tern	CMP_RED2_encode_m13(CPS_m13 *cps);
si8	CMP_range_encode_m13(si4 *derivatives, si8 n_samps, ui1 deriv_level);
tern	CMP_retrend_si4_m13(si4 *in_y, si4 *out_y, si8 len, sf8 m, sf8 b);
tern	CMP_retrend_2_sf8_m13(sf8 *in_x, sf8 *in_y, sf8 *out_y, si8 len, sf8 m, sf8 b);
si2	CMP_round_si2_m13(sf8 val);
si4	CMP_round_si4_m13(sf8 val);
tern	CMP_set_variable_region_m13(CPS_m13 *cps);
tern	CMP_sf8_to_si2_m13(sf8 *sf8_arr, si2 *si2_arr, si8 len, tern round);
tern	CMP_sf8_to_sf4_m13(sf8 *sf8_arr, sf4 *sf4_arr, si8 len, tern round);
tern	CMP_sf8_to_si4_m13(sf8 *sf8_arr, si4 *si4_arr, si8 len, tern round);
tern	CMP_sf8_to_si4_and_scale_m13(sf8 *sf8_arr, si4 *si4_arr, si8 len, sf8 scale);
tern	CMP_show_block_header_m13(void *level_header, CMP_FIXED_BH_m13 *bh);
tern	CMP_show_block_model_m13(CPS_m13 *cps, tern recursed_call);
tern	CMP_si4_to_sf8_m13(si4 *si4_arr, sf8 *sf8_arr, si8 len);
sf8	*CMP_spline_interp_sf8_m13(sf8 *in_data, si8 in_len, sf8 *out_data, si8 out_len, CMP_BUFFERS_m13 *spline_bufs);
si4	*CMP_spline_interp_si4_m13(si4 *in_data, si8 in_len, si4 *out_data, si8 out_len, CMP_BUFFERS_m13 *spline_bufs);
sf8	CMP_splope_m13(sf8 *xa, sf8 *ya, sf8 *d2y, sf8 x, si8 lo_pt, si8 hi_pt);
tern	CMP_SRRED_decode_m13(CPS_m13 *cps);
tern	CMP_SRRED_encode_m13(CPS_m13 *cps);
tern	CMP_SRRED_find_parameters_m13(CPS_m13 *cps);
sf8	CMP_SRRED_estimate_bytes_m13(CPS_m13 *cps, sf8 scale);
tern	CMP_SRRED_show_model_m13(CPS_m13 *cps, ui1 *model_region, const si1 *indent);
tern    CMP_SSE_decode_m13(CPS_m13 *cps);
tern    CMP_SSE_encode_m13(CPS_m13 *cps);
tern	CMP_SSE_show_model_m13(ui1 *model_region, const si1 *indent);
tern	CMP_swap_RED_PRED_m13(CPS_m13 *cps, tern RED_to_PRED);
sf8	CMP_trace_amplitude_m13(sf8 *y, sf8 *buffer, si8 len, tern detrend);
si8	CMP_ts_sort_m13(si4 *x, si8 len, CMP_NODE_m13 *nodes, CMP_NODE_m13 *head, CMP_NODE_m13 *tail, si4 return_sorted_ts, ...);
tern	CMP_unlock_buffers_m13(CMP_BUFFERS_m13 *buffers);
CMP_FIXED_BH_m13	*CMP_update_CPS_pointers_m13(FPS_m13 *fps, ui1 flags);
tern	CMP_VDS_decode_m13(CPS_m13 *cps);
tern	CMP_VDS_encode_m13(CPS_m13 *cps);
tern	CMP_VDS_generate_template_m13(CPS_m13 *cps, si8 data_len);
sf8	CMP_VDS_get_theshold_m13(CPS_m13 *cps);
ui1	CMP_VDS_lossless_mode_m13(CPS_PARAMS_m13 *params);  // the never-larger check in effect (AUTO resolved by the threshold)
sf8	CMP_z2p_m13(sf8 z);
tern	CMP_zero_buffers_m13(CMP_BUFFERS_m13 *buffers);

// VDS "defer" refine candidate + comparators (CMP_VDS_encode_m13): largest deviation first, ties by sample
typedef struct {
	sf8	resid;
	si8	sample;
	si8	idx;
} CMP_VDS_CAND_m13;

// Prototypes (library internal)
tern CMP_fit_counts_m13(CPS_m13 *cps, tern compression);
tern CMP_fit_CPS_scratch_m13(CPS_m13 *cps, ui4 mode, ui4 block_samples);
void CMP_newer_algorithm_error_m13(FPS_m13 *fps, CMP_FIXED_BH_m13 *bh);
void CMP_reset_buffer_depot_m13(void);

// Prototypes (library internal)
void	CMP_derivative_window_m13(tern pos_derivs, si4 *low_d, si4 *high_d, ui1 *ks_flag);
si4	*CMP_grow_si4_m13(si4 *old, si8 n_samps);
void	CMP_NS_mul_128_m13(ui8 a, ui8 b, ui8 *hi, ui8 *lo);
ui1	CMP_overflow_bytes_for_extrema_m13(si8 min_val, si8 max_val, tern pos_derivs);
void	CMP_PANS_anchors_m13(const si4 *x, CMP_PANS_MODEL_m13 *md);
ui4	CMP_PANS_bit_length_m13(ui8 m);
ui8	CMP_PANS_block_bytes_m13(ui8 end);
ui4	CMP_PANS_bucket_m13(ui4 s);
void	CMP_PANS_build_tables_m13(CMP_PANS_TABLES_m13 *tab);
void	CMP_PANS_choose_m13(const si4 *x, ui4 n, const CMP_PANS_POLICY_m13 *pol, CMP_PANS_ENCODE_SCRATCH_m13 *es, const CMP_PANS_TABLES_m13 *tab, CMP_PANS_CANDIDATE_m13 *pick);
void	CMP_PANS_context_hists_m13(CMP_PANS_ENCODE_SCRATCH_m13 *es, ui4 flip, ui4 n_ctx, ui4 a1, ui4 a2);
tern	CMP_PANS_copy_out_m13(CMP_PANS_RUN_m13 *r, ui1 (*stage)[CMP_PANS_MAX_LANES_m13], ui4 rows, ui4 t0, tern any);
void	CMP_PANS_decay_pass_m13(const si4 *x, const CMP_PANS_MODEL_m13 *md, CMP_PANS_ENCODE_SCRATCH_m13 *es);
const si1	*CMP_PANS_decode_block_m13(const ui1 *model, ui8 avail, ui4 n_samps, si4 *x, CMP_PANS_DECODE_SCRATCH_m13 *scr, const CMP_PANS_TABLES_m13 *tab, CMP_PANS_MODEL_m13 *mdp, ui8 *used);
ui4	CMP_PANS_decode_cost_m13(const CMP_PANS_MODEL_m13 *md, ui4 n_param, ui8 n_esc);
sf8	CMP_PANS_diff_bits_m13(const si4 *x, ui4 n);
ui8	CMP_PANS_div_128_m13(ui8 hi, ui8 lo, ui8 den);
ui8	CMP_PANS_emit_m13(const si4 *x, CMP_PANS_MODEL_m13 *md, ui1 *out, ui8 cap, ui1 *belt, CMP_PANS_ENCODE_SCRATCH_m13 *es, const CMP_PANS_TABLES_m13 *tab);
tern	CMP_PANS_escape_m13(CMP_PANS_RUN_m13 *r, ui4 b, si4 *val, tern *edge);
void	CMP_PANS_exact_m13(const CMP_PANS_TABLES_m13 *tab, CMP_PANS_ENCODE_SCRATCH_m13 *es, CMP_PANS_CANDIDATE_m13 *cd, ui8 esc_bits, ui8 n_esc, ui8 lambda_q16, tern thorough);
ui8	CMP_PANS_exp2_frac_m13(ui8 f, const ui8 *exp2_tab, ui8 ln2);
ui8	CMP_PANS_exp_neg_m13(ui8 x, const ui8 *exp2_tab, ui8 ln2, ui8 log2e);
ui8	CMP_PANS_exp_series_m13(ui8 x, tern neg);
void	CMP_PANS_explicit_table_m13(const ui4 *hist, ui4 M, CMP_PANS_TABLE_m13 *t);
void	CMP_PANS_fill_slots_m13(ui4 *slots, const CMP_PANS_MODEL_m13 *md);
ui8	CMP_PANS_fit_table_m13(const CMP_PANS_TABLES_m13 *tab, const ui4 *h, ui4 scale_bits, tern thorough, CMP_PANS_TABLE_m13 *best, CMP_PANS_TABLE_m13 *work);
void	CMP_PANS_fit_try_m13(const CMP_PANS_TABLES_m13 *tab, const ui4 *h, const ui1 *present, ui4 n_present, ui4 scale_bits, ui4 kind, ui4 scale, ui4 shape, ui4 skew, ui4 lev, CMP_PANS_TABLE_m13 *work, CMP_PANS_TABLE_m13 *best, ui8 *best_bits);
ui4	CMP_PANS_fix_value_m13(const ui4 *u, ui4 level, ui4 i, ui4 offset);
ui8	CMP_PANS_flip_bytes_m13(ui1 (*stage)[CMP_PANS_MAX_LANES_m13], ui8 F, ui4 flip, ui8 lane_mask);
si8	CMP_PANS_floor_div_m13(si8 a, si8 b);
si8	CMP_PANS_floor_shift_m13(si8 v, ui4 s);
ui4	CMP_PANS_get_u16_m13(const ui1 *p);
tern	CMP_PANS_grid_m13(CPS_m13 *cps, const si4 *x, ui4 n, CMP_PANS_ENCODE_SCRATCH_m13 *es, CMP_BUFFERS_m13 **idx_buf, CMP_PANS_GRID_m13 *gr);
const si1	*CMP_PANS_grid_apply_m13(si4 *x, ui4 n, const CMP_PANS_MODEL_m13 *md);
ui4	CMP_PANS_grid_clip_m13(sf8 (*poly)[2], ui4 nv, sf8 m, sf8 lo, sf8 hi);
void	CMP_PANS_grid_extent_m13(const sf8 (*poly)[2], ui4 nv, sf8 m, sf8 *lo, sf8 *hi, sf8 *g_lo, sf8 *g_hi);
tern	CMP_PANS_grid_find_m13(const si4 *x, ui4 n, ui8 *bm, si4 *idx, CMP_PANS_GRID_m13 *gr);
tern	CMP_PANS_grid_index_m13(const si4 *x, ui4 n, const CMP_PANS_GRID_m13 *gr, si4 *idx, si8 *bad);
void	CMP_PANS_grid_pick_m13(const si4 *idx, ui4 n, const CMP_PANS_GRID_m13 *gr, const CMP_PANS_POLICY_m13 *pol, CMP_PANS_ENCODE_SCRATCH_m13 *es, const CMP_PANS_TABLES_m13 *tab, CMP_PANS_CANDIDATE_m13 *pick);
ui4	CMP_PANS_grid_point_m13(sf8 (*poly)[2], ui4 nv, sf8 u, tern *ambiguous);
si8	CMP_PANS_grid_round_m13(si8 v, ui4 s, ui4 rnd);
void	CMP_PANS_grid_span_m13(const sf8 (*poly)[2], ui4 nv, sf8 g, sf8 *c_lo, sf8 *c_hi);
tern	CMP_PANS_grid_worth_m13(const si4 *x, const si4 *idx, ui4 n, const CMP_PANS_GRID_m13 *gr);
void	CMP_PANS_hist_pass_m13(const si4 *x, const CMP_PANS_MODEL_m13 *pm, ui4 n_flips, tern ref, CMP_PANS_ENCODE_SCRATCH_m13 *es, ui8 *esc_bits, ui8 *n_esc);
void	CMP_PANS_integrate_m13(si4 *x, ui4 n, ui4 level);
ui8	CMP_PANS_lambda_q16_m13(const CMP_PANS_POLICY_m13 *pol);
ui1	CMP_PANS_lane_state_check_m13(const ui4 *lane_states, ui4 lanes, ui8 word_bytes);
tern	CMP_PANS_lanes_m13(CMP_PANS_RUN_m13 *r, const ui4 LANES, const ui4 LAYOUT);
tern	CMP_PANS_lanes_2_4096_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_2_machine_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_2_one_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_4_4096_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_4_machine_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_4_one_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_8_4096_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_8_machine_m13(CMP_PANS_RUN_m13 *r);
tern	CMP_PANS_lanes_8_one_m13(CMP_PANS_RUN_m13 *r);
ui4	CMP_PANS_lanes_for_m13(ui4 n_values, ui4 n_samps, ui4 profile, ui8 lambda_q16);
ui4	CMP_PANS_lg_m13(const CMP_PANS_TABLES_m13 *tab, ui8 v);
ui8	CMP_PANS_load_bits_m13(const ui1 *s, ui8 len, const ui1 *pad, ui8 byte);
si8	CMP_PANS_log2_m13(ui8 v, ui4 frac_bits);
ui4	CMP_PANS_lpc_fit_m13(const si4 *x, ui4 n, ui4 p_max, CMP_PANS_PREDICTOR_m13 *pr);
void	CMP_PANS_lpc_lanes_m13(si4 *x, const CMP_PANS_MODEL_m13 *md, const ui4 TAPS);
void	CMP_PANS_mbe_m13(CPS_m13 *cps, si4 *x, ui4 n_samps);
void	CMP_PANS_mbe_prepare_m13(CPS_m13 *cps, const si4 *x, ui4 n_samps, ui4 level);
ui8	CMP_PANS_model_overhead_bits_m13(const CMP_PANS_MODEL_m13 *md, ui8 esc_bits);
const si1	*CMP_PANS_model_valid_m13(const CMP_PANS_MODEL_m13 *md, tern tables);
ui8	CMP_PANS_mul_shift_m13(ui8 a, ui8 b, ui4 s);
ui4	CMP_PANS_negate_symbol_m13(ui4 s, ui4 u);
ui4	CMP_PANS_next_state_m13(const CMP_PANS_MODEL_m13 *md, ui4 state, ui4 s);
void	CMP_PANS_out_m13(CMP_PANS_RUN_m13 *r, si4 (*val)[8], ui4 t0, const ui4 FLIP, const tern LOW);
void	CMP_PANS_out_flip1_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_out_flip1_low_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_out_flip2_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_out_flip2_low_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_out_low_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_out_plain_m13(void *r, si4 (*val)[8], ui4 t0);
void	CMP_PANS_param_freqs_m13(const CMP_PANS_TABLES_m13 *tab, CMP_PANS_TABLE_m13 *t, ui4 M);
const si1	*CMP_PANS_parse_model_m13(const ui1 *model, ui8 avail, ui4 n_samps, CMP_PANS_MODEL_m13 *md);
void	CMP_PANS_policy_m13(CPS_m13 *cps, CMP_PANS_POLICY_m13 *pol);
ui4	CMP_PANS_popcount_m13(ui8 v);
void	CMP_PANS_predictor_sums_m13(const si4 *x, ui4 n, CMP_PANS_PREDICTOR_m13 *pr, ui4 n_pr, ui4 lanes, ui4 offset);
ui8	CMP_PANS_price_m13(ui8 bits_q16, ui4 D_q10, ui4 n_samps, ui8 lambda_q16);
tern	CMP_PANS_read_varint_m13(const ui1 **pp, const ui1 *end, ui4 *val);
ui4	CMP_PANS_reference_cost_m13(const CMP_PANS_TABLES_m13 *tab, CMP_PANS_ENCODE_SCRATCH_m13 *es, ui4 n_samps, ui8 n_esc);
ui4	CMP_PANS_refill_m13(ui4 S, ui4 nw, ui4 w);
tern	CMP_PANS_resolve_m13(CMP_PANS_RUN_m13 *r, ui1 (*stage)[CMP_PANS_MAX_LANES_m13], si4 (*val)[8], tern *edge);
si4	CMP_PANS_round_q32_q16_m13(si8 v);
void	CMP_PANS_screen_m13(const CMP_PANS_TABLES_m13 *tab, CMP_PANS_ENCODE_SCRATCH_m13 *es, ui4 f, ui4 n_ctx, ui4 a1, ui4 a2, ui8 *bits_q16, tern *empty);
void	CMP_PANS_show_model_m13(CPS_m13 *cps, ui1 *model_region, const si1 *indent);
si4	CMP_PANS_si4_order_m13(const void *a, const void *b);
void	CMP_PANS_start_states_m13(const CMP_PANS_MODEL_m13 *md, const ui1 *fixed, const ui1 *hashed, ui8 hashed_bytes, const ui1 *raw, ui4 *Z);
ui4	CMP_PANS_step_m13(ui4 *S, ui4 *C, const ui1 **rp, const ui4 *slots, const ui4 LAYOUT);
ui4	CMP_PANS_symbol_m13(ui4 u, ui4 *cls, ui4 *mant);
ui4	CMP_PANS_symbol_level_m13(ui4 s);
ui8	CMP_PANS_table_bits_m13(const CMP_PANS_TABLES_m13 *tab, const ui4 *h, const ui1 *present, ui4 n_present, const CMP_PANS_TABLE_m13 *t, ui4 scale_bits);
ui4	CMP_PANS_table_bytes_m13(const CMP_PANS_TABLE_m13 *t, ui4 M);
const CMP_PANS_TABLES_m13	*CMP_PANS_tables_m13(void);
ui8	CMP_PANS_tables_check_m13(const CMP_PANS_TABLES_m13 *tab);
ui4	CMP_PANS_value_byte_m13(ui4 s);
ui4	CMP_PANS_varint_bytes_m13(ui4 v);
void	CMP_PANS_walk_init_m13(const CMP_PANS_MODEL_m13 *md, CMP_PANS_WALK_m13 *wk);
ui4	CMP_PANS_walk_value_m13(const si4 *x, const CMP_PANS_MODEL_m13 *md, CMP_PANS_WALK_m13 *wk, ui4 j, ui4 t, ui4 *low);
ui1	*CMP_PANS_write_hashed_m13(ui1 *p, const CMP_PANS_MODEL_m13 *md);
ui1	*CMP_PANS_write_varint_m13(ui1 *p, ui4 v);
void	CMP_qv_heapsort_m13(sf8 *x, si8 n);
si8	CMP_qv_med3_m13(const sf8 *x, si8 a, si8 b, si8 c);
sf8	CMP_qv_select_m13(sf8 *x, si8 len, sf8 quantile, tern ordinary);
sf8	CMP_qv_wirth_m13(sf8 *x, si8 len, sf8 quantile);
tern	CMP_set_side_m13(void **current, void *base, tern to_RED);
tern	CMP_show_model_m13(CPS_m13 *cps, ui4 algorithm, ui1 *model_region, const si1 *indent);
void	CMP_show_model_flags_m13(const si1 *indent, const si1 *label, const void *flags_p, si4 flag_bytes);
si4	CMP_VDS_cand_cmp_m13(const void *a, const void *b);
sf8	CMP_VDS_delta_at_m13(si8 *in_x, sf8 *in_y, si8 in_len, si8 k);
void	CMP_VDS_eval_seg_m13(si8 *in_x, sf8 *in_y, si8 in_len, si8 j, si8 block_samps, sf8 *template, sf8 *out_y, sf8 *resids, tern *packing);
tern	CMP_VDS_MBE_fits_m13(ui1 *sub, si8 sub_bytes, ui2 model_bytes, ui4 n_samps);
si4	CMP_VDS_si8_cmp_m13(const void *a, const void *b);
sf8	CMP_VDS_slope_at_m13(si8 *in_x, sf8 *in_y, si8 in_len, si8 i, tern *packing);



//**********************************************************************************//
//*************************************  CRC  **************************************//
//**********************************************************************************//

// ATTRIBUTION
//
// Basic CRC-32 manipulation routines
// by Mark Adler (madler@alumni.caltech.edu)
// placed in the public domain 29 Apr 2015
//
// "This library provides general CRC calculation & validation functions and an
// operation to combine the CRCs of two sequences of bytes into a single CRC.
// The routines in this libary only work with the particular CRC-32 polynomial
// provided here."
//
// Minor modifications for compatibility with the MED Library.
// The CRC routines are customized for little endian machines.

// Typedefs
typedef ui4	crc4;

// Constants
#define CRC_BYTES_m13		4
#define CRC_TABLES_m13		8
#define CRC_TABLE_ENTRIES_m13	256
#define CRC_POLYNOMIAL_m13	((crc4) 0x82F63B78) // CRC-32C (Castagnoli, reflected): the MED 1.1+ polynomial; standard-finalized, matches GCS/S3 CRC32C; KAT 0xE3069283
#define CRC_POLYNOMIAL_1_0_m13	((crc4) 0xEDB88320) // MED 1.0 leg (CRC-32/IEEE): read-only; _1_0 variants keyed by MED_VER_1_0_m13(uh); lazy tables; KAT 0xCBF43926
#define CRC_START_VALUE_m13	((crc4) 0x0)
#define CRC_NO_ENTRY_m13	CRC_START_VALUE_m13 // (crc(empty) == 0 under both polynomials - the no-entry identity holds on both legs)

// CRC Modes
#define CRC_IGNORE_m13		((ui4) 0) // ignore CRCs
#define CRC_VALIDATE_m13	((ui4) 1 << 0) // validate on input
#define CRC_CALCULATE_m13	((ui4) 1 << 1) // calculate on output
#define CRC_MODES_ALL_m13	( CRC_VALIDATE_m13 | CRC_CALCULATE_m13 ) // validate on input & calculate on output

// Macros
#define CRC_SWAP4_m13(x)	( (((x) >> 24) & 0x000000ff) + (((x) >> 8) & 0x0000ff00) + (((x) & 0x0000ff00) << 8) + (((x) & 0x000000ff) << 24) )

// Function Prototypes
crc4	CRC_calculate_m13(const ui1 *block_ptr, si8 block_bytes);
crc4	CRC_combine_m13(crc4 block_1_crc, crc4 block_2_crc, si8 block_2_bytes);
tern	CRC_init_tables_m13(void);
void	CRC_matrix_square_m13(crc4 *square, const crc4 *mat);
crc4	CRC_matrix_times_m13(const crc4 *mat, crc4 vec);
crc4	CRC_remove_m13(crc4 crc, const ui1 *tail_ptr, si8 tail_bytes);  // inverse of appending: CRC(prefix || tail) + tail -> CRC(prefix)
crc4	CRC_update_m13(const ui1 *block_ptr, si8 block_bytes, crc4 current_crc);  // hardware (SSE4.2 / ARMv8) if detected, else tables; env MEDLIB_CRC32C_TABLE_m13 forces tables
tern	CRC_validate_m13(const ui1 *block_ptr, si8 block_bytes, crc4 crc_to_validate);
tern	CRC_judge_m13(tern (*crc_vfn)(const ui1 *, si8, crc4), const ui1 *block_ptr, si8 block_bytes, crc4 stored_crc); // TRUE match, UNKNOWN stored 0 never calculated, FALSE mismatch
tern	(*CRC_validator_m13(UH_m13 *uh, const si1 *path))(const ui1 *, si8, crc4); // version + CRC-ID keyed selection; NULL: unregistered CRC ID (skip validation, file stays readable)
crc4	(*CRC_updater_m13(UH_m13 *uh, const si1 *path))(const ui1 *, si8, crc4); // the matching streaming calculator (start CRC_START_VALUE_m13); NULL == unregistered CRC ID
// MED 1.0 leg: read-only validation of 1.0 files (where MED_VER_1_0_m13(uh)); lazy tables; writes use 1.1 functions
crc4	CRC_calculate_1_0_m13(const ui1 *block_ptr, si8 block_bytes);
tern	CRC_init_tables_1_0_m13(void);
crc4	CRC_update_1_0_m13(const ui1 *block_ptr, si8 block_bytes, crc4 current_crc);
tern	CRC_validate_1_0_m13(const ui1 *block_ptr, si8 block_bytes, crc4 crc_to_validate);

// a video member's own pcrc, checked in PRTY_build_m13() during the xor pass; n_blocks == 0: no trailer
typedef struct {
	ui4	*crcs;		// the trailer's block crcs (read once: n_blocks x 4 bytes)
	si8	len;		// the member's covered bytes, [0, len) == [0, pcrc_offset)
	ui4	n_blocks, block_bytes;
	ui4	block;		// the block being folded
	si8	fill;		// its bytes seen so far
	crc4	running;
	si8	n_bad;		// blocks whose crc failed
	si8	first_bad;	// file offset of the first (-1: none)
	tern	footerless;	// no valid video universal header footer: never certified; the group fails
} PRTY_MEMBER_CHECK_m13;

// Prototypes (library internal)
#if ((defined(__aarch64__) && defined(__ARM_FEATURE_CRC32)))
ui4	CRC_crc32c_hw_m13(const ui1 *block_ptr, si8 block_bytes, ui4 c);
#endif
void	PRTY_member_check_feed_m13(PRTY_MEMBER_CHECK_m13 *mc, const ui1 *bytes, si8 n_bytes);



//**********************************************************************************//
//************************************  UTF-8  *************************************//
//**********************************************************************************//

// Prototypes
tern		UTF8_1_byte_char_m13(const si1 *c);
tern		UTF8_2_byte_char_m13(const si1 *c);
tern		UTF8_3_byte_char_m13(const si1 *c);
tern		UTF8_4_byte_char_m13(const si1 *c);
si4		UTF8_char_bytes_m13(const si1 *c);
ui8		UTF8_strchar_m13(const si1 *s);
ui8		UTF8_strlen_m13(const si1 *s);
tern		UTF8_valid_char_m13(const si1 *c);
tern		UTF8_valid_str_m13(const si1 *s);



//**********************************************************************************//
//***********************************  AES-128  ************************************//
//**********************************************************************************//

// ATRIBUTION
//
// Advanced Encryption Standard implementation in C.
// By Niyaz PK
// E-mail: niyazlife@gmail.com
// Downloaded from Website: http://www.hoozi.com
//
// "This is the source code for encryption using the latest AES algorithm.
// The AES algorithm is also called Rijndael algorithm. The AES algorithm is
// recommended for non-classified use by the National Institute of Standards
// and Technology (NIST), USA."
//
// For the complete description of the algorithm, see:
// http://www.csrc.nist.gov/publications/fips/fips197/fips-197.pdf
//
// The code in this libaray is set for AES 128-bit encryption / decryption only.
//
// Minor modifications were made for compatibility with the MED Library.

#define AES_KEY_BYTES_128_m13		16 // pinned: AES-128 key width, independent of PASSWORD_BYTES_m13 (no LAYOUT assert covers it)
#define AES_EXPANDED_KEY_BYTES_128_m13	ENCRYPTION_KEY_BYTES_m13 // AES-128 == ((AES_NR + 1) * AES_NK * AES_NB)

#define AES_NR_128_m13		10 // The number of rounds in AES Cipher
#define AES_NK_128_m13		4 // The number of 32 bit words in the key (128 bits)
#define AES_NB_m13		4 // The number of columns comprising a state in AES
#define AES_NS_m13		( AES_NK_128_m13 * AES_NB_m13 )  // the number of bytes in the state matrix
#define AES_NR_m13		14 // The number of rounds in AES-256 Cipher
#define AES_NK_m13		8 // The number of 32 bit words in an AES-256 key (256 bits)
#define AES_KEY_BYTES_m13	( AES_NK_m13 * 4 ) // 32 (binary key, e.g. KDF-derived: null bytes are valid & not conditioned away)
#define AES_EXPANDED_KEY_BYTES_m13	( (AES_NR_m13 + 1) * AES_NB_m13 * 4 ) // 240
#define AES_XTIME_m13(x)	( (x << 1) ^ (((x >> 7) & 1) * 0x1b) ) // AES_XTIME is a macro that finds the product of 0x02 and the argument to AES_XTIME modulo 0x1b
#define AES_MULTIPLY_m13(x, y)	( ((y & 1) * x) ^ ((y >> 1 & 1) * AES_XTIME_m13(x)) ^ ((y >> 2 & 1) * AES_XTIME_m13(AES_XTIME_m13(x))) ^ \
				((y >> 3 & 1) * AES_XTIME_m13(AES_XTIME_m13(AES_XTIME_m13(x)))) ^ ((y >> 4 & 1) * \
				AES_XTIME_m13(AES_XTIME_m13(AES_XTIME_m13(AES_XTIME_m13(x))))) ) // Multiply is a macro used to multiply numbers in the field GF(2^8)

#define AES_SBOX_ENTRIES_m13	256
#define AES_SBOX_m13 {		0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76, \
				0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0, \
				0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15, \
				0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75, \
				0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84, \
				0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf, \
				0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8, \
				0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2, \
				0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73, \
				0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb, \
				0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79, \
				0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08, \
				0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a, \
				0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e, \
				0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf, \
				0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16 }

#define AES_RSBOX_ENTRIES_m13	256
#define AES_RSBOX_m13 {		0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38, 0xbf, 0x40, 0xa3, 0x9e, 0x81, 0xf3, 0xd7, 0xfb, \
				0x7c, 0xe3, 0x39, 0x82, 0x9b, 0x2f, 0xff, 0x87, 0x34, 0x8e, 0x43, 0x44, 0xc4, 0xde, 0xe9, 0xcb, \
				0x54, 0x7b, 0x94, 0x32, 0xa6, 0xc2, 0x23, 0x3d, 0xee, 0x4c, 0x95, 0x0b, 0x42, 0xfa, 0xc3, 0x4e, \
				0x08, 0x2e, 0xa1, 0x66, 0x28, 0xd9, 0x24, 0xb2, 0x76, 0x5b, 0xa2, 0x49, 0x6d, 0x8b, 0xd1, 0x25, \
				0x72, 0xf8, 0xf6, 0x64, 0x86, 0x68, 0x98, 0x16, 0xd4, 0xa4, 0x5c, 0xcc, 0x5d, 0x65, 0xb6, 0x92, \
				0x6c, 0x70, 0x48, 0x50, 0xfd, 0xed, 0xb9, 0xda, 0x5e, 0x15, 0x46, 0x57, 0xa7, 0x8d, 0x9d, 0x84, \
				0x90, 0xd8, 0xab, 0x00, 0x8c, 0xbc, 0xd3, 0x0a, 0xf7, 0xe4, 0x58, 0x05, 0xb8, 0xb3, 0x45, 0x06, \
				0xd0, 0x2c, 0x1e, 0x8f, 0xca, 0x3f, 0x0f, 0x02, 0xc1, 0xaf, 0xbd, 0x03, 0x01, 0x13, 0x8a, 0x6b, \
				0x3a, 0x91, 0x11, 0x41, 0x4f, 0x67, 0xdc, 0xea, 0x97, 0xf2, 0xcf, 0xce, 0xf0, 0xb4, 0xe6, 0x73, \
				0x96, 0xac, 0x74, 0x22, 0xe7, 0xad, 0x35, 0x85, 0xe2, 0xf9, 0x37, 0xe8, 0x1c, 0x75, 0xdf, 0x6e, \
				0x47, 0xf1, 0x1a, 0x71, 0x1d, 0x29, 0xc5, 0x89, 0x6f, 0xb7, 0x62, 0x0e, 0xaa, 0x18, 0xbe, 0x1b, \
				0xfc, 0x56, 0x3e, 0x4b, 0xc6, 0xd2, 0x79, 0x20, 0x9a, 0xdb, 0xc0, 0xfe, 0x78, 0xcd, 0x5a, 0xf4, \
				0x1f, 0xdd, 0xa8, 0x33, 0x88, 0x07, 0xc7, 0x31, 0xb1, 0x12, 0x10, 0x59, 0x27, 0x80, 0xec, 0x5f, \
				0x60, 0x51, 0x7f, 0xa9, 0x19, 0xb5, 0x4a, 0x0d, 0x2d, 0xe5, 0x7a, 0x9f, 0x93, 0xc9, 0x9c, 0xef, \
				0xa0, 0xe0, 0x3b, 0x4d, 0xae, 0x2a, 0xf5, 0xb0, 0xc8, 0xeb, 0xbb, 0x3c, 0x83, 0x53, 0x99, 0x61, \
				0x17, 0x2b, 0x04, 0x7e, 0xba, 0x77, 0xd6, 0x26, 0xe1, 0x69, 0x14, 0x63, 0x55, 0x21, 0x0c, 0x7d };

#define AES_RCON_ENTRIES_m13	255
#define AES_RCON_m13 {		0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36, 0x6c, 0xd8, 0xab, 0x4d, 0x9a, \
				0x2f, 0x5e, 0xbc, 0x63, 0xc6, 0x97, 0x35, 0x6a, 0xd4, 0xb3, 0x7d, 0xfa, 0xef, 0xc5, 0x91, 0x39, \
				0x72, 0xe4, 0xd3, 0xbd, 0x61, 0xc2, 0x9f, 0x25, 0x4a, 0x94, 0x33, 0x66, 0xcc, 0x83, 0x1d, 0x3a, \
				0x74, 0xe8, 0xcb, 0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36, 0x6c, 0xd8, \
				0xab, 0x4d, 0x9a, 0x2f, 0x5e, 0xbc, 0x63, 0xc6, 0x97, 0x35, 0x6a, 0xd4, 0xb3, 0x7d, 0xfa, 0xef, \
				0xc5, 0x91, 0x39, 0x72, 0xe4, 0xd3, 0xbd, 0x61, 0xc2, 0x9f, 0x25, 0x4a, 0x94, 0x33, 0x66, 0xcc, \
				0x83, 0x1d, 0x3a, 0x74, 0xe8, 0xcb, 0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, \
				0x36, 0x6c, 0xd8, 0xab, 0x4d, 0x9a, 0x2f, 0x5e, 0xbc, 0x63, 0xc6, 0x97, 0x35, 0x6a, 0xd4, 0xb3, \
				0x7d, 0xfa, 0xef, 0xc5, 0x91, 0x39, 0x72, 0xe4, 0xd3, 0xbd, 0x61, 0xc2, 0x9f, 0x25, 0x4a, 0x94, \
				0x33, 0x66, 0xcc, 0x83, 0x1d, 0x3a, 0x74, 0xe8, 0xcb, 0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, \
				0x40, 0x80, 0x1b, 0x36, 0x6c, 0xd8, 0xab, 0x4d, 0x9a, 0x2f, 0x5e, 0xbc, 0x63, 0xc6, 0x97, 0x35, \
				0x6a, 0xd4, 0xb3, 0x7d, 0xfa, 0xef, 0xc5, 0x91, 0x39, 0x72, 0xe4, 0xd3, 0xbd, 0x61, 0xc2, 0x9f, \
				0x25, 0x4a, 0x94, 0x33, 0x66, 0xcc, 0x83, 0x1d, 0x3a, 0x74, 0xe8, 0xcb, 0x8d, 0x01, 0x02, 0x04, \
				0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36, 0x6c, 0xd8, 0xab, 0x4d, 0x9a, 0x2f, 0x5e, 0xbc, 0x63, \
				0xc6, 0x97, 0x35, 0x6a, 0xd4, 0xb3, 0x7d, 0xfa, 0xef, 0xc5, 0x91, 0x39, 0x72, 0xe4, 0xd3, 0xbd, \
				0x61, 0xc2, 0x9f, 0x25, 0x4a, 0x94, 0x33, 0x66, 0xcc, 0x83, 0x1d, 0x3a, 0x74, 0xe8, 0xcb };

// Function Prototypes
void	AES_add_round_key_m13(si4 round, ui1 state[][4], ui1 *round_key);
void	AES_cipher_128_m13(ui1 *in, ui1 *out, ui1 state[][4], ui1 *round_key);
void	AES_cipher_nr_m13(ui1 *in, ui1 *out, ui1 state[][4], ui1 *round_key, si4 nr);
void	AES_ctr_blocks_m13(ui1 *data, si8 len, si4 phase, const ui1 *init_ctr_block, ui1 *round_key_256);  // low-level CTR engine: explicit initial counter block, NIST SP 800-38A semantics
tern	AES_ctr_crypt_m13(ui1 *data, si8 offset, si8 len, ui8 nonce, const ui1 *key, ui1 *expanded_key);  // CTR (encrypt == decrypt); FALSE_m13: no key (data untouched); offset = byte offset; forward schedule only
tern	AES_decrypt_128_m13(ui1 *data, si8 len, const si1 *password, ui1 *inv_expanded_key); // inv_expanded_key from AES_inv_key_expansion_128_m13() (NOT the encryption schedule)
tern	AES_decrypt_m13(ui1 *data, si8 len, const ui1 *key, ui1 *inv_expanded_key); // inv_expanded_key from AES_inv_key_expansion_m13() (NOT the encryption schedule)
tern	AES_encrypt_128_m13(ui1 *data, si8 len, const si1 *password, ui1 *expanded_key);
tern	AES_encrypt_m13(ui1 *data, si8 len, const ui1 *key, ui1 *expanded_key);
// XTS-AES-256 (IEEE 1619, SP 800-38E): one data unit in place, 16 bytes to XTS_UNIT_MAX_BLOCKS_m13 AES blocks
// data key's encryption schedule to encrypt, equivalent-inverse to decrypt; tweak: encryption; FALSE_m13: out of range
#define XTS_TWEAK_BYTES_m13		16
#define XTS_UNIT_MAX_BLOCKS_m13		((si8) 1 << 20) // SP 800-38E: 2^20 AES blocks (16 MiB) per data unit
#define XTS_DOMAIN_BLOCK_m13		((ui1) 1) // tweak's first byte: signal block (data file UID; index = block start time, unique in a file)
#define XTS_DOMAIN_SECTION_m13		((ui1) 2) // a metadata section (its file's UID; index = the section number)
#define XTS_DOMAIN_RECORD_m13		((ui1) 3) // a record body (its records data file's UID; index = the record's byte offset in that file)
#define CMP_BLOCK_TWEAK_SPAN_m13	((si8) 1 << 56) // a data file's block start times lie within this span (time-base units): the block tweak takes their low 56 bits
#define XTS_DOMAIN_BLOCK_2_m13		((ui1) 4) // a VDS block's second stage (as XTS_DOMAIN_BLOCK_m13)
void	XTS_tweak_m13(ui1 *tweak, ui1 domain, ui8 uid, ui8 index); // [domain][UID 8, little endian][index 7, little endian]
tern	XTS_encrypt_m13(ui1 *data, si8 len, const ui1 *tweak, ui1 *data_key, ui1 *tweak_key);
tern	XTS_decrypt_m13(ui1 *data, si8 len, const ui1 *tweak, ui1 *data_inv_key, ui1 *tweak_key);
tern	AES_init_tables_m13(void);
void	AES_inv_cipher_128_m13(ui1 *in, ui1 *out, ui1 state[][4], ui1 *round_key);
void	AES_inv_cipher_nr_m13(ui1 *in, ui1 *out, ui1 state[][4], ui1 *round_key, si4 nr);
ui1	*AES_inv_key_expansion_128_m13(ui1 *inv_expanded_key, const si1 *key);
ui1	*AES_inv_key_expansion_m13(ui1 *inv_expanded_key, const ui1 *key);
ui1	*AES_inv_key_schedule_m13(ui1 *inv_expanded_key, const ui1 *expanded_key, si4 nr); // encryption schedule -> equivalent-inverse-cipher schedule (in place OK)
void	AES_inv_mix_columns_m13(ui1 state[][4]);
void	AES_inv_shift_rows_m13(ui1 state[][4]);
void	AES_inv_sub_bytes_m13(ui1 state[][4]);
ui1	*AES_key_expansion_128_m13(ui1 *round_key, const si1 *key);
ui1	*AES_key_expansion_m13(ui1 *round_key, const ui1 *key);
void	AES_mix_columns_m13(ui1 state[][4]);
tern	AES_partial_decrypt_m13(si4 n_bytes, ui1 *data, ui1 *round_key); // (round_key == NULL) => keyless decryption; FALSE_m13: a negative count (error set)
tern	AES_partial_encrypt_m13(si4 n_bytes, ui1 *data, ui1 *round_key); // (round_key == NULL) => keyless encryption; FALSE_m13: a negative count (error set)
void	AES_shift_rows_m13(ui1 state[][4]);
void	AES_sub_bytes_m13(ui1 state[][4]);

// Prototypes (library internal)
#if defined(HW_CRYPTO_m13)
tern	AES_hw_ready_m13(void);
#endif
#if defined(HW_CRYPTO_m13) && (defined __x86_64__ || defined __i386__)
HW_AES_FN_ATTR_m13
void	AES_cipher_hw_m13(ui1 *in, ui1 *out, ui1 *round_key, si4 nr);
HW_AES_FN_ATTR_m13
void	AES_inv_cipher_hw_m13(ui1 *in, ui1 *out, ui1 *round_key, si4 nr);
#endif
#if defined(HW_CRYPTO_m13) && defined(__aarch64__)
HW_AES_FN_ATTR_m13
void	AES_cipher_hw_m13(ui1 *in, ui1 *out, ui1 *round_key, si4 nr);
HW_AES_FN_ATTR_m13
void	AES_inv_cipher_hw_m13(ui1 *in, ui1 *out, ui1 *round_key, si4 nr);
#endif



//**********************************************************************************//
//******************************  SHA-256 FUNCTIONS  *******************************//
//**********************************************************************************//

// ATTRIBUTION:
//
// Author:	Brad Conte (brad@bradconte.com)
// Disclaimer:	This code is presented "as is" without any guarantees.
// Details:	Implementation of the SHA-256 hashing algorithm.
//		Algorithm specification can be found here:
//	 	http://csrc.nist.gov/publications/fips/fips180-2/fips180-2withchangenotice.pdf
//		This implementation uses little endian byte order.
//
// Code:	https://github.com/B-Con/crypto-algorithms/blob/master/sha256.c
//
// Only SHA-256 functions are included in the MED library.
// The version below contains minor modifications for compatibility with the MED Library.


// Constants
#define SHA_HASH_BYTES_m13	32 // 256 bit
#define SHA_LOW_BYTE_MASK_m13	((ui4) 0x000000FF)

#define	SHA_H0_ENTRIES_m13	8
#define	SHA_H0_m13 {		0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 }

#define	SHA_K_ENTRIES_m13	64
#define	SHA_K_m13 {		0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, \
 				0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, \
 				0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, \
 				0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, \
 				0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, \
 				0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, \
 				0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, \
				0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 }

// Macros
#define SHA_ROTLEFT_m13(a,b)	( ((a) << (b)) | ((a) >> (32-(b))) )
#define SHA_ROTRIGHT_m13(a,b)	( ((a) >> (b)) | ((a) << (32-(b))) )
#define SHA_CH_m13(x,y,z)	( ((x) & (y)) ^ (~(x) & (z)) )
#define SHA_MAJ_m13(x,y,z)	( ((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)) )
#define SHA_EP0_m13(x)		( SHA_ROTRIGHT_m13(x,2) ^ SHA_ROTRIGHT_m13(x,13) ^ SHA_ROTRIGHT_m13(x,22) )
#define SHA_EP1_m13(x)		( SHA_ROTRIGHT_m13(x,6) ^ SHA_ROTRIGHT_m13(x,11) ^ SHA_ROTRIGHT_m13(x,25) )
#define SHA_SIG0_m13(x)		( SHA_ROTRIGHT_m13(x,7) ^ SHA_ROTRIGHT_m13(x,18) ^ ((x) >> 3) )
#define SHA_SIG1_m13(x)		( SHA_ROTRIGHT_m13(x,17) ^ SHA_ROTRIGHT_m13(x,19) ^ ((x) >> 10) )

// Typedefs & Structures
typedef struct {
	ui1	data[64];
	ui4	state[8];
	ui8	bitlen;
	ui4	datalen;
} SHA_CTX_m13;

// Function Prototypes
void	SHA_finalize_m13(SHA_CTX_m13 *ctx, ui1 *hash);
ui1	*SHA_hash_m13(const ui1 *data, si8 len, ui1 *hash);
ui1	*SHA_hmac_m13(const ui1 *key, si4 key_bytes, const ui1 *data, si8 data_bytes, ui1 *mac);
void	SHA_init_m13(SHA_CTX_m13 *ctx);
tern	SHA_init_tables_m13(void);
ui1	*SHA_pbkdf2_m13(const ui1 *pw, si4 pw_bytes, const ui1 *salt, si4 salt_bytes, ui4 iterations, ui1 *dk);
ui1	*SHA_pbkdf2_resume_m13(const ui1 *pw, si4 pw_bytes, const ui1 *salt, si4 salt_bytes, ui4 from_iter, ui4 to_iter, ui1 *u, ui1 *dk); // resumable PBKDF2: advance (u,dk) state from_iter->to_iter; dk snapshot at any to_iter == PBKDF2(that count). from_iter 0 initializes.
void	SHA_transform_m13(SHA_CTX_m13 *ctx, const ui1 *data);
void	SHA_update_m13(SHA_CTX_m13 *ctx, const ui1 *data, si8 len);

// Prototypes (library internal)
#if defined(HW_CRYPTO_m13)
tern	SHA_hw_ready_m13(void);
#endif
#if defined(HW_CRYPTO_m13) && (defined __x86_64__ || defined __i386__)
HW_SHA_FN_ATTR_m13
void	SHA_transform_hw_m13(SHA_CTX_m13 *ctx, const ui1 *data);
#endif
#if defined(HW_CRYPTO_m13) && defined(__aarch64__)
HW_SHA_FN_ATTR_m13
void	SHA_transform_hw_m13(SHA_CTX_m13 *ctx, const ui1 *data);
#endif



//**********************************************************************************//
//******************************  SHA-512 FUNCTIONS  *******************************//
//**********************************************************************************//

// FIPS 180-4 SHA-512, streaming; used by EDDSA (Ed25519); the library's SHA_*_m13 remain SHA-256
// constants generated by exact integer arithmetic, checked by the NIST KATs in kat_test.c

// Constants
#define SHA_HASH_BYTES_512_m13		64 // 512 bit
#define SHA_BLOCK_BYTES_512_m13		128 // 1024 bit
#define SHA_PAD_LIMIT_512_m13		112 // last byte offset (exclusive) before the 128-bit length field

#define	SHA_H0_ENTRIES_512_m13		8
#define	SHA_H0_512_m13 {		0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL, \
					0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL }

#define	SHA_K_ENTRIES_512_m13		80
#define	SHA_K_512_m13 {			0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL, \
					0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL, \
					0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL, \
					0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL, \
					0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL, \
					0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL, \
					0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL, \
					0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL, \
					0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL, \
					0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL, \
					0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, \
					0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL, \
					0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL, \
					0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL, \
					0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL, \
					0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL, \
					0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, \
					0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL, \
					0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL, \
					0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL }

// Macros (FIPS 180-4 section 4.1.3; operands are ui8)
#define SHA_ROTRIGHT_512_m13(a,b)	( ((a) >> (b)) | ((a) << (64-(b))) )
#define SHA_CH_512_m13(x,y,z)		( ((x) & (y)) ^ (~(x) & (z)) )
#define SHA_MAJ_512_m13(x,y,z)		( ((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)) )
#define SHA_EP0_512_m13(x)		( SHA_ROTRIGHT_512_m13(x,28) ^ SHA_ROTRIGHT_512_m13(x,34) ^ SHA_ROTRIGHT_512_m13(x,39) )
#define SHA_EP1_512_m13(x)		( SHA_ROTRIGHT_512_m13(x,14) ^ SHA_ROTRIGHT_512_m13(x,18) ^ SHA_ROTRIGHT_512_m13(x,41) )
#define SHA_SIG0_512_m13(x)		( SHA_ROTRIGHT_512_m13(x,1) ^ SHA_ROTRIGHT_512_m13(x,8) ^ ((x) >> 7) )
#define SHA_SIG1_512_m13(x)		( SHA_ROTRIGHT_512_m13(x,19) ^ SHA_ROTRIGHT_512_m13(x,61) ^ ((x) >> 6) )

// Typedefs & Structures
typedef struct {
	ui1	data[SHA_BLOCK_BYTES_512_m13];	// partial block buffer
	ui8	state[8];			// H0..H7
	ui8	bitlen[2];			// 128-bit count of bits already compressed: [0] low 64 bits, [1] high 64 bits
	ui4	datalen;			// bytes currently buffered in data[] (0 .. 127 between calls)
} SHA_CTX_512_m13;

// Function Prototypes
void	SHA_finalize_512_m13(SHA_CTX_512_m13 *ctx, ui1 *hash); // writes 64 bytes; ERASES the context (it may hold key material)
ui1	*SHA_hash_512_m13(const ui1 *data, si8 len, ui1 *hash); // one-shot; hash == NULL => allocated (caller frees)
void	SHA_init_512_m13(SHA_CTX_512_m13 *ctx);
void	SHA_update_512_m13(SHA_CTX_512_m13 *ctx, const ui1 *data, si8 len); // any chunking; len <= 0 is a no-op

// Prototypes (library internal)
void	SHA_transform_512_m13(SHA_CTX_512_m13 *ctx, const ui1 *data);



//**********************************************************************************//
//***************************  Session Key Cache (SKC)  ****************************//
//**********************************************************************************//

#if SKC_BACKEND_m13 == SKC_BACKEND_KEYRING_m13 && !defined KEY_SPEC_SESSION_KEYRING
	#define KEY_SPEC_SESSION_KEYRING	(-3)  // (headers that lack it)
#endif

// Prototypes (backend selection & GLOBALS_SESSION_KEY_CACHE_* constants are near the top of the file)
tern	SKC_evict_m13(const ui1 *cache_id);
tern	SKC_get_m13(const ui1 *cache_id, ui1 *master, ui1 *fp_out);		// TRUE: hit (master filled; fp_out may be NULL); FALSE: miss/expired/unavailable
void	SKC_id_m13(UH_m13 *uh, ui1 *cache_id);					// cache_id = SHA-256(KDF salt || kdf_exponent)[0:SESSION_KEY_CACHE_ID_BYTES_m13]
tern	SKC_put_m13(const ui1 *cache_id, const ui1 *master, const ui1 *fp, si4 timeout_sec);	// store/refresh (resets expiry); fp NULL => zeros; timeout clamped to ..._TIMEOUT_MAX_m13

// Prototypes (library internal)
void SKC_cache_master_m13(const ui1 *cache_id, const ui1 *master, const si1 *pw_bytes, const ui1 *salt);
void SKC_fingerprint_m13(const ui1 *master, const si1 *pw_bytes, const ui1 *salt, ui1 *fp_out);

// Prototypes (library internal)
tern	SKC_boot_id_m13(ui1 *boot_id);
#if (SKC_BACKEND_m13 == SKC_BACKEND_KEYRING_m13)
si8	SKC_find_m13(const si1 *acct);
tern	SKC_store_m13(const si1 *acct, const ui1 *blob, si8 len, si4 timeout);
si8	SKC_fetch_m13(const si1 *acct, ui1 *blob, si8 max);
tern	SKC_remove_m13(const si1 *acct);
#endif
void	SKC_hex_m13(const ui1 *id, si1 *hex);
#if (SKC_BACKEND_m13 == SKC_BACKEND_KEYCHAIN_m13)
CFMutableDictionaryRef	SKC_item_query_m13(void);
tern	SKC_item_store_m13(const ui1 *table, si8 len);
si8	SKC_item_fetch_m13(ui1 *table, si8 max);
tern	SKC_item_remove_m13(void);
si8	SKC_lock_m13(void);
void	SKC_unlock_m13(si8 lock);
#endif
si8	SKC_now_m13(void);
#if (SKC_BACKEND_m13 == SKC_BACKEND_KEYCHAIN_m13 || SKC_BACKEND_m13 == SKC_BACKEND_CREDMAN_m13)
tern	SKC_row_live_m13(const ui1 *row, si8 now, const ui1 *boot_id);
tern	SKC_table_write_m13(const si1 *acct, const ui1 *blob);
void	SKC_unhex_m13(const si1 *hex, ui1 *id);
tern	SKC_store_m13(const si1 *acct, const ui1 *blob, si8 len, si4 timeout);
si8	SKC_fetch_m13(const si1 *acct, ui1 *blob, si8 max);
tern	SKC_remove_m13(const si1 *acct);
#endif
#if (SKC_BACKEND_m13 == SKC_BACKEND_NONE_m13)
tern	SKC_store_m13(const si1 *acct, const ui1 *blob, si8 len, si4 timeout);
si8	SKC_fetch_m13(const si1 *acct, ui1 *blob, si8 max);
tern	SKC_remove_m13(const si1 *acct);
#endif
#if (SKC_BACKEND_m13 == SKC_BACKEND_CREDMAN_m13)
void	SKC_target_m13(si1 *target);
tern	SKC_item_store_m13(const ui1 *table, si8 len);
si8	SKC_item_fetch_m13(ui1 *table, si8 max);
tern	SKC_item_remove_m13(void);
si8	SKC_lock_m13(void);
void	SKC_unlock_m13(si8 lock);
#endif


//**********************************************************************************//
//******************  X25519 Elliptic Curve Diffie-Hellman (XEC)  ******************//
//**********************************************************************************//

// X25519 (RFC 7748) used only for the recovery-anchor sealed box: a writer seals the password to the anchor's key
// sealing needs no secret or network; only the anchor private key (never on the writing system) opens it
// private keys come from G_random_bytes_m13(), not rand64_m13(): a predictable key would open the box

// Constants
#define XEC_KEY_BYTES_m13		32 // public key, private key, & shared secret are all 32 bytes
#define XEC_SEALED_BOX_BYTES_m13	(XEC_KEY_BYTES_m13 + ENCRYPTION_BLOCK_BYTES_m13) // ephemeral public key (32) + AES-256 block (16) == ANCHOR_ESCROW_FIELD_BYTES_m13

// Function Prototypes
tern	XEC_keypair_m13(ui1 *public_key, ui1 *private_key); // fresh keypair from system entropy (private key clamped per RFC 7748)
void	XEC_scalarmult_m13(ui1 *out, const ui1 *scalar, const ui1 *point); // X25519(scalar, point); out == 32 bytes
void	XEC_scalarmult_base_m13(ui1 *public_key, const ui1 *private_key); // public key from private key (base point 9)
// a sealed slot's secret: 32 bytes the slot machinery wraps K_L under (CRYPTO_KEK_STRING_m13); ephemeral pub in slot
tern	XEC_seal_secret_m13(ui1 *ephemeral_public_key, ui1 *secret, const ui1 *recipient_public_key); // generates the ephemeral keypair (private half discarded internally); secret = HMAC(X25519 shared, "MED anchor") (32)
tern	XEC_unseal_secret_m13(ui1 *secret, const ui1 *ephemeral_public_key, const ui1 *recipient_private_key); // the recipient's side (fails on a low-order / all-zero shared secret)
#define XEC_MLKEM_COMBINER_INPUT_BYTES_m13	( MLKEM_SHARED_SECRET_BYTES_m13 + 3 * XEC_KEY_BYTES_m13 + MLKEM_CIPHERTEXT_BYTES_m13 + MLKEM_PUBLIC_KEY_BYTES_m13 ) // 2400
#define XEC_MLKEM_EK_OFFSET_m13			1152 // the ML-KEM-768 encapsulation key inside its secret key (FIPS 203: dk = dk_PKE || ek || H(ek) || z)
void	XEC_MLKEM_combine_m13(ui1 *secret, const si1 *label, const ui1 *kem_shared, const ui1 *x_shared, const ui1 *ephemeral_public_key, const ui1 *x_public_key, const ui1 *kem_ciphertext, const ui1 *kem_public_key); // bound hybrid secret (X-Wing style): HMAC-SHA-256(label; ML-KEM & X25519 shared, X25519 pubs, KEM ct & key)
tern	XEC_MLKEM_seal_secret_m13(ui1 *ephemeral_public_key, ui1 *kem_ciphertext, ui1 *secret, const ui1 *x_public_key, const ui1 *kem_public_key); // HYBRID: secret = XEC_MLKEM_combine_m13(CRYPTO_ANCHOR_HYBRID_STRING_m13, ...); the 1088-byte ciphertext goes to metadata section 1
tern	XEC_MLKEM_seal_secret_label_m13(const si1 *label, ui1 *ephemeral_public_key, ui1 *kem_ciphertext, ui1 *secret, const ui1 *x_public_key, const ui1 *kem_public_key); // the same with the combiner's label given (CRYPTO_ANCHOR_HYBRID_STRING_m13, CRYPTO_GRANT_HYBRID_STRING_m13)
tern	XEC_MLKEM_unseal_secret_label_m13(const si1 *label, ui1 *secret, const ui1 *ephemeral_public_key, const ui1 *kem_ciphertext, const ui1 *x_private_key, const ui1 *kem_secret_key);
tern	XEC_MLKEM_unseal_secret_m13(ui1 *secret, const ui1 *ephemeral_public_key, const ui1 *kem_ciphertext, const ui1 *x_private_key, const ui1 *kem_secret_key); // needs both private keys; a tampered ciphertext gives a different secret (implicit rejection): caller validates

typedef si8	XEC_gf_m13[16];

// Prototypes (library internal)
void XEC_add_m13(XEC_gf_m13 o, const XEC_gf_m13 a, const XEC_gf_m13 b);
void XEC_inv25519_m13(XEC_gf_m13 o, const XEC_gf_m13 i);
void XEC_mul_m13(XEC_gf_m13 o, const XEC_gf_m13 a, const XEC_gf_m13 b);

// XEC field helpers Ed25519 needs

// TweetNaCl's neq25519, par25519, pow2523 & set25519 in the library's form (same public-domain source as above).

// static declarations using types defined in this section
si4	XEC_neq25519_m13(const XEC_gf_m13 a, const XEC_gf_m13 b);
void XEC_pack25519_m13(ui1 *o, const XEC_gf_m13 n);
ui1	XEC_par25519_m13(const XEC_gf_m13 a);
void	XEC_pow2523_m13(XEC_gf_m13 o, const XEC_gf_m13 i);
void XEC_sel25519_m13(XEC_gf_m13 p, XEC_gf_m13 q, si8 b);
void	XEC_set25519_m13(XEC_gf_m13 r, const XEC_gf_m13 a);
void XEC_sqr_m13(XEC_gf_m13 o, const XEC_gf_m13 a);
void XEC_sub_m13(XEC_gf_m13 o, const XEC_gf_m13 a, const XEC_gf_m13 b);
void XEC_unpack25519_m13(XEC_gf_m13 o, const ui1 *n);

// Prototypes (library internal)
void	XEC_car25519_m13(XEC_gf_m13 o);


//**********************************************************************************//
//**************  Edwards-Curve Digital Signature Algorithm (EDDSA)  ***************//
//**********************************************************************************//

// pure Ed25519 (RFC 8032 5.1) for CSig signing; strict verification (S < L, canonical & non-small-order A, R)
// signing & key derivation constant time; verification variable time (public inputs only)
// EDDSA_sign_m13() re-derives the public key from the seed & refuses a mismatch (else leaks the secret scalar)

// Constants
#define EDDSA_SEED_BYTES_m13		32 // RFC 8032 "private key": 32 random bytes
#define EDDSA_PUBLIC_KEY_BYTES_m13	32 // encoded point A
#define EDDSA_SIGNATURE_BYTES_m13	64 // R (32, encoded point) || S (32, little-endian scalar < L)

// Function Prototypes
tern	EDDSA_public_key_m13(ui1 *public_key, const ui1 *seed); // 32-byte seed -> 32-byte public key
tern	EDDSA_self_test_m13(void); // RFC 8032 7.1 TEST 1 roundtrip (+ one tampered signature must fail)
tern	EDDSA_sign_m13(ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *seed, const ui1 *public_key); // public_key may be NULL (derived); non-NULL must match the seed, else FALSE (signature zeroed)
tern	EDDSA_verify_m13(const ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *public_key); // TRUE valid / FALSE invalid (strict)

// Prototypes (library internal)
void	EDDSA_add_m13(XEC_gf_m13 p[4], XEC_gf_m13 q[4]);
void	EDDSA_cswap_m13(XEC_gf_m13 p[4], XEC_gf_m13 q[4], ui1 b);
void	EDDSA_derive_m13(ui1 *az, ui1 *public_key, const ui1 *seed);
tern	EDDSA_is_small_order_m13(XEC_gf_m13 p[4]);
void	EDDSA_modL_m13(ui1 *r, si8 x[64]);
void	EDDSA_pack_m13(ui1 *r, XEC_gf_m13 p[4]);
void	EDDSA_reduce_m13(ui1 *r);
tern	EDDSA_scalar_is_canonical_m13(const ui1 *s);
void	EDDSA_scalarbase_m13(XEC_gf_m13 p[4], const ui1 *s);
void	EDDSA_scalarmult_m13(XEC_gf_m13 p[4], XEC_gf_m13 q[4], const ui1 *s);
tern	EDDSA_unpackneg_m13(XEC_gf_m13 r[4], const ui1 *p, const si1 *label);


//**********************************************************************************//
//*************************  ML-KEM-768 (MLKEM) FUNCTIONS  *************************//
//**********************************************************************************//

// FIPS 203 ML-KEM-768: post-quantum half of the hybrid (type 3) recovery anchor (X25519/XEC the classical half)
// vendored PQClean reference in mlkem/, own archive member (mlkem_m13.c); nothing links until an entry point is called

// Constants
#define MLKEM_PUBLIC_KEY_BYTES_m13	1184
#define MLKEM_SECRET_KEY_BYTES_m13	2400
LAYOUT_ASSERT_m13(XEC_MLKEM_EK_OFFSET_m13 + MLKEM_PUBLIC_KEY_BYTES_m13 + 64 == MLKEM_SECRET_KEY_BYTES_m13, "ML-KEM-768's secret key holds its encapsulation key at XEC_MLKEM_EK_OFFSET_m13");
#define MLKEM_CIPHERTEXT_BYTES_m13	1088 // the hybrid anchor's: in metadata section 1's anchor block (too big for the universal header)
#define MLKEM_SHARED_SECRET_BYTES_m13	32
#define MLKEM_SEED_BYTES_m13		64 // FIPS 203 KeyGen seed d||z: the whole key pair regenerates from it (MLKEM_keypair_from_seed_m13())
typedef si1 METADATA_anchor_ct_size_check_m13[(METADATA_ANCHOR_KEM_CIPHERTEXT_BYTES_m13 == MLKEM_CIPHERTEXT_BYTES_m13) ? 1 : -1]; // the metadata section-1 block & the KEM must agree

// Function Prototypes
tern	MLKEM_keypair_m13(ui1 *public_key, ui1 *secret_key); // fresh keypair from system entropy (G_random_bytes_m13)
tern	MLKEM_keypair_from_seed_m13(ui1 *public_key, ui1 *secret_key, const ui1 *seed); // key holder's own keys only: pair from a 64-byte seed d||z (G_random_bytes_m13()); the seed is the secret
tern	MLKEM_encaps_m13(ui1 *ciphertext, ui1 *shared_secret, const ui1 *public_key); // fresh shared secret wrapped to the recipient
tern	MLKEM_decaps_m13(ui1 *shared_secret, const ui1 *ciphertext, const ui1 *secret_key); // NOTE: a corrupt ciphertext does NOT fail - implicit rejection yields a different secret (FIPS 203)
tern	MLKEM_self_test_m13(void); // roundtrip + implicit rejection (the FIPS 203 vector suite gates the type-3 anchor pipeline)



//**********************************************************************************//
//*************************  ML-DSA-65 (MLDSA) FUNCTIONS  **************************//
//**********************************************************************************//

// FIPS 204 ML-DSA-65: post-quantum half of hybrid signatures (Ed25519/EDDSA the classical half); PQClean

// Constants
#define MLDSA_PUBLIC_KEY_BYTES_m13	1952
#define MLDSA_SECRET_KEY_BYTES_m13	4032
#define MLDSA_SIGNATURE_BYTES_m13	3309
#define MLDSA_SEED_BYTES_m13		32 // FIPS 204 ML-DSA.KeyGen's seed: the whole key pair, regenerated exactly from it (MLDSA_keypair_from_seed_m13())
#define MLDSA_CONTEXT_MAX_BYTES_m13	255 // FIPS 204 context string

// Function Prototypes
tern	MLDSA_keypair_m13(ui1 *public_key, ui1 *secret_key); // fresh key pair from system entropy (G_random_bytes_m13)
tern	MLDSA_keypair_from_seed_m13(ui1 *public_key, ui1 *secret_key, const ui1 *seed); // the key pair FIPS 204 derives from a 32-byte seed (the seed IS the secret; it must come from G_random_bytes_m13())
tern	MLDSA_sign_m13(ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *context, si4 context_bytes, const ui1 *secret_key); // hedged (fresh 32-byte rnd from system entropy); context: 0 to 255 bytes (NULL when 0); FALSE = signature zeroed
tern	MLDSA_verify_m13(const ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *context, si4 context_bytes, const ui1 *public_key); // TRUE valid / FALSE invalid (the same context as signed)
tern	MLDSA_self_test_m13(void); // NIST ACVP known answer + hedged roundtrip; tampered signature, message & context must fail

// Prototypes (library internal)
tern	MLDI_signature_with_rnd_m13(ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *context, si4 context_bytes, const ui1 *rnd, const ui1 *secret_key);  // (ML-DSA's, above: fixed-vector tests)



//**********************************************************************************//
//***************************  HYBRID SIGNATURES (HSIG)  ***************************//
//**********************************************************************************//

// Ed25519 (EDDSA) & ML-DSA-65 (MLDSA) over the same message: both must verify; 64 + 3309 bytes
// signed message M' = HSIG_VERSION_LABEL_m13 0x00 || purpose 0x00 || M; ML-DSA context = the purpose; hedged
// carrying formats put the algorithm code inside their signed bytes, so a stripped half fails the signature

// Constants
#define HSIG_ALGORITHM_ED25519_m13	((ui4) 1) // Ed25519 alone: verified for development-era files, never written
#define HSIG_ALGORITHM_HYBRID_m13	((ui4) 2) // Ed25519 + ML-DSA-65
#define HSIG_VERSION_LABEL_m13		"MED-sig-v1"
#define HSIG_PURPOSE_ATTESTATION_m13	"attestation" // the purposes: an unknown one is refused
#define HSIG_PURPOSE_SEAL_m13		"seal"
#define HSIG_PURPOSE_NOTE_m13		"note"
#define HSIG_PURPOSE_LICENCE_m13	"licence"
#define HSIG_PURPOSE_TRANSCRIPT_m13	"transcript"
#define HSIG_PURPOSE_DATA_USE_m13	"data-use"
#define HSIG_PURPOSE_DATA_USE_POLICY_m13	"data-use policy" // a site's signed permission-sets file
#define HSIG_ED25519_OFFSET_m13		0
#define HSIG_MLDSA_OFFSET_m13		EDDSA_SIGNATURE_BYTES_m13 // 64
#define HSIG_SIGNATURE_BYTES_m13	( EDDSA_SIGNATURE_BYTES_m13 + MLDSA_SIGNATURE_BYTES_m13 ) // 3373

// Structures
struct HSIG_PUBLIC_KEY_m13 {  // a signer's public key (a trust-set entry); typedef HSIG_PUBLIC_KEY_m13 (above)
	ui4	algorithm; // HSIG_ALGORITHM_*
	ui1	ed25519[EDDSA_PUBLIC_KEY_BYTES_m13];
	ui1	mldsa65[MLDSA_PUBLIC_KEY_BYTES_m13]; // zeros for HSIG_ALGORITHM_ED25519_m13
	ui4	pad; // zero
	si8	valid_from, valid_until; // µUTC (real time); UUTC_NO_ENTRY_m13: unbounded
};
LAYOUT_ASSERT_m13(sizeof(HSIG_PUBLIC_KEY_m13) == 8 + EDDSA_PUBLIC_KEY_BYTES_m13 + MLDSA_PUBLIC_KEY_BYTES_m13 + 16, "a trust-set entry has no hidden padding (its bytes are compared whole)");
#define HSIG_WINDOW_INSIDE_m13		((si4) 1) // the signed time is inside the key's valid time (or the key is unbounded)
#define HSIG_WINDOW_OUTSIDE_m13		((si4) 2) // signed outside the key's valid time
#define HSIG_WINDOW_NOT_CHECKABLE_m13	((si4) 3) // signed time not checkable here: an offset time & no recording time offset given

// Function Prototypes
tern	HSIG_purpose_ok_m13(const si1 *purpose); // TRUE: one of the HSIG_PURPOSE_*_m13 labels
tern	HSIG_sign_m13(ui1 *signature, const si1 *purpose, const ui1 *message, si8 message_bytes, const ui1 *ed25519_seed, const ui1 *ed25519_public_key, const ui1 *mldsa_secret_key); // HSIG_SIGNATURE_BYTES_m13 into signature (hedged); ed25519_public_key may be NULL (derived); FALSE: zeroed (error set)
tern	HSIG_verify_m13(const ui1 *signature, const si1 *purpose, const ui1 *message, si8 message_bytes, const HSIG_PUBLIC_KEY_m13 *key); // TRUE both halves verify under a hybrid key; FALSE otherwise
si4	HSIG_key_window_m13(const HSIG_PUBLIC_KEY_m13 *key, si8 signed_time, si8 recording_time_offset); // HSIG_WINDOW_*_m13: signed_time is a session (offset) time; recording_time_offset from a caller that has it, else UUTC_NO_ENTRY_m13
tern	HSIG_signature_with_rnd_m13(ui1 *signature, const si1 *purpose, const ui1 *message, si8 message_bytes, const ui1 *ed25519_seed, const ui1 *mldsa_secret_key, const ui1 *rnd); // FIXED-VECTOR TESTS ONLY: ML-DSA's 32-byte rnd given (all zeros: FIPS 204's deterministic variant)

// Prototypes (library internal)
si8	HSIG_message_m13(ui1 **out, const si1 *purpose, const ui1 *message, si8 message_bytes);
tern	HSIG_sign_rnd_m13(ui1 *signature, const si1 *purpose, const ui1 *message, si8 message_bytes, const ui1 *ed25519_seed, const ui1 *ed25519_public_key, const ui1 *mldsa_secret_key, const ui1 *rnd);



//**********************************************************************************//
//************************  Canonical File Digests (DGST)  *************************//
//**********************************************************************************//
// ONE digest per file: SHA-256 over the
// file's DATA REGION - the universal header is never digested. A standard file: [UH_BYTES_m13, end of covered data) (a pcrc trailer
// excluded, as parity coverage is). A video container (its UH is the FOOTER): [0, footer) in HEAD-LAST order - bytes [head, end) then
// [0, head), head = min(DGST_VIDEO_HEAD_BYTES_m13, data_bytes): the live writer patches the container head (the mdat size) at the
// finalize, so the head is digested last & a live digest needs no re-read; the CSig record states the head size it used
// (digest_head_bytes), so a verifier never infers it from a file name. The header's identity text is bound by the signed CSig record
// instead (REC_CSig_identity_digest_m13(), medrec_m13.h); no other header field is a custody matter.
// The body/full/resume triplet, the resume state & the carry of 2026-09 are GONE (test sessions only carried them; no compat).
// External verification of a standard file without pcrcs:	tail -c +1025 file | shasum -a 256
// Consumed by the CSig record type (REC_build_CSig_body_m13(), medrec_m13) & check_MED (MCHK_check_csigs_m13())

// Constants
#define DGST_BYTES_m13			SHA_HASH_BYTES_m13 // 32
#define DGST_CHUNK_BYTES_m13		((si8) 1 << 22) // 4 MiB streaming-read chunk (constant memory at any file size)
#define DGST_VIDEO_HEAD_BYTES_m13	4096 // the video head digested LAST (== VID_LIVE_CRC_HEAD_BYTES_m13, the head the live writer keeps in memory - asserted in medlib_m13.c)

// Typedefs & Structures
typedef struct DGST_RESULT_m13 {
	ui1	digest[DGST_BYTES_m13]; // SHA-256 of the data region (video: head-last order)
	si8	data_bytes; // bytes digested: the data region's length (video: [0, footer UH))
	ui4	head_bytes; // leading data-region bytes digested LAST: 0 == natural order (standard files); video: min(DGST_VIDEO_HEAD_BYTES_m13, data_bytes)
	ui4	pad;
} DGST_RESULT_m13;

typedef struct DGST_STREAM_m13 {  // a standard file's digest accumulated as written (video: the live writer's SHA, or a re-read)
	SHA_CTX_m13	ctx; // the data-region bytes, in order
	si8		high_water; // data-region bytes absorbed so far
	tern		dirty; // invalidated (rewrite below high water, gapped write): finalize returns UNKNOWN_m13; caller re-reads
	tern		no_trailer; // writer's stream (DGST_begin_fresh_m13()): no pcrc trailer can be appended; finalize uses the handle's length
} DGST_STREAM_m13;

// Function Prototypes
tern	DGST_begin_fresh_m13(FILE_m13 *fp); // writer's attach to a just-created (empty / UH only) standard file; a video container is REFUSED (UNKNOWN_m13)
tern	DGST_begin_m13(FILE_m13 *fp); // attach to a standard MED file open for writing (data caught up by read); video REFUSED (UNKNOWN_m13)
tern	DGST_file_m13(const si1 *path, DGST_RESULT_m13 *result); // the digest of an existing file by streamed read (video: head-last); fills data_bytes & head_bytes
tern	DGST_finalize_m13(FILE_m13 *fp, DGST_RESULT_m13 *result); // emit digest & detach; UNKNOWN_m13: stream unusable (use DGST_file_m13()); FALSE_m13: error
si8	DGST_uncollected_count_m13(void); // streams freed by fclose_m13() without a finalize: a tripwire the writer's stats surface
void	DGST_free_m13(FILE_m13 *fp); // detach & free stream state without producing a digest (also called by fclose_m13())
void	DGST_update_m13(FILE_m13 *fp, const void *ptr, si8 n_bytes, si8 offset); // fwrite_m13() hook (internal use)
void	DGST_note_uncollected_m13(void); // fclose_m13() hook (internal use): a stream freed without a finalize
tern	DGST_video_finish_m13(SHA_CTX_m13 *ctx, const ui1 *head, si8 data_bytes, DGST_RESULT_m13 *result); // live video path: ctx absorbed [head, data_bytes) + final head bytes in memory => head-last digest (ctx consumed)

// Prototypes (library internal)
void DGST_fork_reset_m13(void);

// Prototypes (library internal)
tern	DGST_absorb_range_m13(SHA_CTX_m13 *ctx, FILE_m13 *fp, ui1 *buffer, si8 start, si8 len, const si1 *path);
tern	DGST_bounds_m13(FILE_m13 *fp, FILE_m13 *read_fp, const si1 *path, si8 *data_start, si8 *data_len, ui4 *head_bytes);
si8	DGST_real_length_m13(FILE_m13 *fp);



//**********************************************************************************//
//****************************  Video Containers (VID)  ****************************//
//**********************************************************************************//

// WALK: enumerates a container's keyframes from its own tables (offset, frame number, time) when indices are written
// WALK: enumerates a container's keyframes from its own tables (offset, frame number, time) when indices are written
// backends: AVI (idx1) & ISO-BMFF (stts/stss/stsc/stco/co64/stsz; avcC/hvcC to codec_config); not yet: elst, fragmented

// Constants
#define VID_WALK_CONTAINER_UNKNOWN_m13	((ui4) 0)
#define VID_WALK_CONTAINER_AVI_m13	((ui4) 1)
#define VID_WALK_CONTAINER_BMFF_m13	((ui4) 2)

// AVI (RIFF) internals
#define VID_AVI_FOURCC_m13(a, b, c, d)	( (ui4) (a) | ((ui4) (b) << 8) | ((ui4) (c) << 16) | ((ui4) (d) << 24) )
#define VID_AVI_IDX1_KEYFRAME_m13	((ui4) 0x00000010) // AVIIF_KEYFRAME

// a run of more than this many dropped frames is a discontinuity (a single one is absorbed)
#define VID_DISCONTINUITY_FRAME_THRESHOLD_m13	((si8) 1)

// Typedefs & Structures
typedef struct {
	si8	file_offset; // byte offset of the keyframe's coded data within the video file
	si8	frame_num; // zero-based present-frame number in the file (dropped placeholders excluded); segment-relative is the caller's
	sf8	time_offset; // seconds from file start (from the container frame ordinal, so placeholders advance the clock)
	tern	discontinuity; // dropped-frame run > threshold preceded this keyframe in the file (first never; cross-file gaps: caller's)
} VID_KEYFRAME_m13;

typedef struct {
	ui4			container; // VID_WALK_CONTAINER_*
	ui4			video_stream; // video stream index within the container
	si1			codec[8]; // fourcc as string (e.g. "XVID")
	ui4			horizontal_pixels;
	ui4			vertical_pixels;
	sf8			frame_rate; // frames per second (from container header)
	si8			n_frames; // present (readable) frames in the file, excluding dropped-frame placeholders
	si8			n_dropped_frames; // dropped-frame placeholder chunks (zero-size): counted for timing, not numbered as frames
	tern			has_audio; // audio stream(s) present (they travel in the container; MED indexes video only)
	ui4			codec_config_bytes; // out-of-band decoder config (BMFF avcC/hvcC, verbatim); 0 if in-band (AVI) or over the maximum
	ui1			codec_config[VID_METADATA_CODEC_CONFIG_MAX_BYTES_m13]; // -> video metadata section 2 codec_config (a tail-indexed container's config is lost on damage; MED copy survives)
	si8			n_keyframes;
	VID_KEYFRAME_m13	*keyframes; // ordered by frame number; freed by VID_walk_free_m13()
	si8			extent_usecs; // frames' extent from the first's start (BMFF: sum of durations; AVI: entries / frame rate); 0: unknown
} VID_WALK_m13;
// the AVI walk reads through a reader: fseek_m13() + fread_m13() of the file, or the AVI splice's plaintext shadow
// (the file on disk is ciphertext); returns bytes read at offset, fewer at the container's end
typedef si8	(*VID_WALK_READ_m13)(void *source, si8 offset, void *buf, si8 n_bytes);
// source of the walk's decrypting reader (library-internal): MED video file, AES-256-CTR under footer UID if key
// decrypted in the reader's buffer only: nothing on disk changes
typedef struct {
	FILE_m13	*fp;
	ui8		file_UID;	// the CTR nonce
	ui1		*key;		// the file's level's expanded key (PASSWORD_DATA_m13); NULL: the container is clear
} VID_CRYPT_SRC_m13;

// Prototypes
tern		VID_keyframe_to_index_m13(const VID_KEYFRAME_m13 *kf, si8 file_start_time_uutc, si8 file_start_frame_num, ui4 vid_file_num, VID_IDX_m13 *vi); // keyframe facts -> a video index entry (converters loop the walk; live acquisition calls per emitted keyframe)
VID_IDX_m13	*VID_rebuild_index_m13(const si1 *seg_path, const si1 *password, si8 *n_entries, UH_m13 *md_uh); // index entries rebuilt from the video files (caller free_m13()s); *md_uh may be NULL; NULL (error set): not guessed
VID_WALK_m13	*VID_walk_m13(const si1 *path); // walk a finished container's tables; NULL on error
VID_WALK_m13	*VID_walk_moov_m13(const ui1 *moov_payload, si8 moov_bytes); // walk an ISO-BMFF moov in memory: its payload (after the 8-byte box header); NULL on error
void		VID_walk_free_m13(VID_WALK_m13 **walk);


// MUX: the plain-MP4 (ISO-BMFF) writer, one file per ~minute of H.264; the moov is written at close
// SPS/PPS kept in a table by parsed id & injected in-band before every IDR lacking them (mixed encoders need both)
// failure latch: after a failed write/alloc/seek/flush/truncate input is refused (VID_mux_failed_m13(): ask pre-close)

// Constants (mux)
#define VID_MUX_TIMESCALE_m13		((ui4) 90000)	// the RTP clock of H.264: durations are RTP deltas, exact
#define VID_MUX_MAX_SPS_BYTES_m13	512
#define VID_MUX_MAX_PPS_BYTES_m13	256
#define VID_MUX_MAX_PS_SETS_m13		4		// per kind (format allows 31 SPS / 255 PPS); a camera plus one rebuild encoder needs 2
#define VID_MUX_PS_ID_NONE_m13		((si4) -1)
#define VID_MUX_SAMPLES_GROW_m13	4096
#define VID_MUX_RTP_UNKNOWN_m13		((ui8) 0xFFFFFFFFFFFFFFFF)	// sample with no timestamp (first packet before RTCP sync): nominal duration, next stamp back-fills
#define VID_MUX_AV_OFFSET_UNKNOWN_m13	((si8) 0x8000000000000000)
#define VID_MUX_AV_OFFSET_MAX_USECS_m13	((si8) 10000000)	// beyond this the two streams' clocks were not aligned (no RTCP yet): no edit list
#define VID_MUX_PS_CONFLICT_m13		((si8) -2)	// VID_mux_write_au_m13(): a parameter set contradicts one in this file (nothing written; caller ends the file)
#define VID_MUX_PS_BLOB_MAX_BYTES_m13	((si8) (2 * VID_MUX_MAX_PS_SETS_m13 * (4 + VID_MUX_MAX_SPS_BYTES_m13) + VID_MUX_MAX_PS_SETS_m13 * (4 + VID_MUX_MAX_PPS_BYTES_m13)))
							// the largest blob VID_mux_camera_sets_m13() writes: most sets a file holds, each with a 4-byte start code
#define VID_MUX_CODEC_H264_m13		((ui4) 0)	// VID_mux_set_codec_m13() default (calloc)
#define VID_MUX_CODEC_H265_m13		((ui4) 1)	// HEVC: hvc1 / hvcC, VPS + SPS + PPS, IRAP keyframes
#define VID_MUX_AU_BUF_MIN_BYTES_m13	((si8) 65536)	// the assembly buffer's first size (it grows to the largest access unit seen)
#define VID_MUX_HEAD_BYTES_m13		((si8) 48)	// ftyp (32) + the 64-bit mdat header (16): the container's fixed head ...
#define VID_MUX_LARGESIZE_OFFSET_m13	((si8) 40)	// ... whose last 8 bytes (mdat largesize) are the one rewrite: placeholder, patched at finalize
// TEST SEAMS (VID_mux_test_seams_m13(); positive controls of vid_fps_live_test.c). 0 in production.
#define VID_MUX_TEST_PLACEHOLDER_FLAGGED_m13	((ui4) 1)	// placeholder written as an ordinary write: flagged twice, the accumulator must refuse
#define VID_MUX_TEST_FOOTER_TWICE_m13		((ui4) 2)	// backend 2 writes its footer universal header twice (flagged both times): the accumulator must refuse

// LIVE VIDEO CRCs (backend 2): file CRCs are kept in memory as it grows; the close reads nothing back.
// FOLD RULES: write at 0 restarts; at the cursor continues; inside the head rewrites it; any other
// offset POISONS (UNKNOWN: no body_CRC, read-back pcrc). Footer bytes enter the pcrc blocks only.
#define VID_LIVE_CRC_HEAD_BYTES_m13	((si8) PCRC_BLOCK_BYTES_DEFAULT_m13)
#define VID_LIVE_CRC_BODY_m13		((ui4) 0)	// VID_live_crc_feed_m13() kinds: container (or pad) bytes - body_CRC & the pcrc blocks
#define VID_LIVE_CRC_PLACEHOLDER_m13	((ui4) 1)	// ... bytes to be rewritten before the close: the head only (inside it, or refused)
#define VID_LIVE_CRC_FOOTER_m13		((ui4) 2)	// ... the footer universal header: the pcrc blocks only, & the body is closed

// Typedefs & Structures (mux)
// one stored parameter set, keyed by its own id; `camera` marks ORIGIN (not id value), which the prepend needs
typedef struct {
	ui1	nal[VID_MUX_MAX_SPS_BYTES_m13];	// the bare NAL (no start code, no length prefix)
	ui4	bytes;
	si4	id;				// seq_parameter_set_id (SPS) / pic_parameter_set_id (PPS); VID_MUX_PS_ID_NONE_m13 = empty
	si4	sps_id;				// PPS only: the SPS it references
	tern	camera;				// TRUE = the camera's, FALSE = the rebuild encoder's
} VID_MUX_PS_m13;

// the muxer handle; callers read some fields directly (a recorder: path, nominal_delta, n_samples, a_n)
typedef struct {
	FILE_m13	*fp;		// FILE_m13 (not stdio FILE *)
	si1	path[PATH_BYTES_m13];
	si8	mdat_pos;		// file offset of the mdat box header (size patched at close)
	si8	data_pos;		// file offset of the first sample byte
	si8	n_samples, cap;
	ui4	*sizes;			// per sample
	ui4	*durations;		// per sample, ticks (the LAST sample's duration is the nominal one: nothing follows it)
	si8	*offsets;		// per sample: file offset (one chunk per sample -> stco entry per sample; stsc says 1 sample per chunk)
	ui4	*sync;			// 1-based sample numbers of keyframes
	si8	n_sync, sync_cap;
	ui8	last_rtp;		// RTP timestamp of the previous sample (90 kHz); the delta is the previous sample's duration
	tern	have_last_rtp;
	ui4	nominal_delta;		// ticks per frame at the nominal rate (3000 @ 30 fps): the last sample's duration, & the fallback
	VID_MUX_PS_m13	sps[VID_MUX_MAX_PS_SETS_m13], pps[VID_MUX_MAX_PS_SETS_m13];
	si4		n_sps, n_pps;
	tern		ps_conflict;	// a same-id/different-bytes set arrived: this file can no longer describe itself
	ui4	width, height;
	si8	first_rtp;		// RTP timestamp of the first sample (for the caller's bookkeeping)
	// least-queueing anchor: min of each sample's (arrival - rtp offset) vs the first's = the file's true start
	si8	first_arrival;		// caller's arrival stamp of sample 0 (usecs)
	si8	min_anchor_offset;	// min over samples of (arrival_i - first_arrival) - (rtp_i - first_rtp) * 1e6 / 90000  (usecs, <= 0)
	// AUDIO track (AAC-LC as the cameras send it; none when audio_config_bytes == 0)
	ui1	audio_config[16];	// AudioSpecificConfig (the SDP's config=, e.g. 11 90 = AAC-LC 48 kHz stereo)
	ui4	audio_config_bytes;
	ui4	audio_rate;		// sampling rate = the audio RTP clock (mpeg4-generic/48000)
	ui4	audio_channels;
	si8	a_n, a_cap;
	ui4	*a_sizes, *a_durations;	// per audio sample (AAC frame): bytes, ticks (1024 per frame at the nominal rate)
	si8	*a_offsets;
	ui8	a_last_rtp;
	tern	a_have_last;
	ui4	a_nominal_delta;	// 1024 samples per AAC frame
	si8	a_first_rtp;		// the first audio sample's stamp (back-filled over unstamped leading frames), audio clock
	tern	a_have_first;
	si8	av_offset_usecs;	// at close: first audio - first video; VID_MUX_AV_OFFSET_UNKNOWN_m13 if unknown or implausible
	tern	failed;			// FAILURE LATCH: TRUE after any failed alloc/write/seek/flush/truncate; nothing more is taken
	ui1	*au_buf;		// one access unit's sample, assembled so it lands in ONE write
	si8	au_buf_cap;		// au_buf's bytes
	si8	good_end;		// offset just past the last COMPLETE write: where a failed file is finalized
	si8	n_refused, a_refused;	// access units / audio frames lost to the latch: the one that failed & every one refused after it
	// tail-trim re-mux of B-frame sources needs composition offsets; the live path never sets either
	si4	*cts;			// per-sample composition offsets (ticks), VID_mux_set_cts_m13(); NULL (the live path) == no ctts box
	si8	cts_cap;		// cts's entries
	si8	video_media_time;	// video edit-list media_time (ticks), VID_mux_set_video_edit_m13(); 0 = none
	tern	finalized;		// VID_mux_finalize_m13() has run: moov written; handle takes nothing more
	tern	finalize_ok;		// ... & its answer (the close's, when the caller finalized first)
	// BACKEND 2 (VID_mux_open_fps_m13()): written through the CALLER'S FPS (encrypted per write, live CRCs,
	// parity). fp stays NULL; append position is good_end. Backend 1 never sets these.
	FPS_m13			*fps;		// the caller's FPS (NOT the muxer's to free); NULL == backend 1
	struct VID_LIVE_CRC_m13	*live_crc;	// the live CRCs (the muxer's; params.vid_crc points at it while the file is written)
	tern			head_written;	// the container's head [0,48) is on disk (the first access unit's writes): nothing is on disk before it
	si8			max_clip_bytes;	// finalize: the largest keyframe-to-keyframe run (the footer's maximum_entry_size - adoption's definition)
	// largesize_final: final largesize landed at [40,48); a discard keys on it for the placeholder's flag.
	// pcrc_from_memory: trailer used the in-memory crcs; FALSE = read-back fallback (silent in the bytes)
	tern			largesize_final;
	tern			pcrc_from_memory;
	// fps_handover (set by the library's splice): finalize writes moov & largesize only, leaving the
	// FPS OPEN & LIVE (live CRCs become the caller's to free) for the landing's later footer.
	// A discard closes, withdraws & removes. FALSE: plain finalize
	tern			fps_handover;
	// H.265 (VID_mux_set_codec_m13(), before the first sample): VPSs here; keyframes are IRAP (16-21); hvc1
	ui4			codec;		// VID_MUX_CODEC_*
	VID_MUX_PS_m13		vps[VID_MUX_MAX_PS_SETS_m13];
	si4			n_vps;
	ui8			owner;		// opening process: another process is REFUSED (file & offset shared) - G_foreign_m13()
	tern			time_from_arrival;	// TRUE (live recorder, set before first sample): each sample lasts until next frame's arrival
	si8			arrival_pos;		// (time_from_arrival) the latest sample's start, in ticks from the first's
	si8			a_first_t, a_arrival_pos;	// (time_from_arrival) the audio track's first frame time (usecs) & its latest frame's start (audio ticks)
	tern			a_have_t;		// ... a_first_t is set
} VID_MUX_m13;

// the live CRCs of a video data file written in order (see LIVE VIDEO CRCs above)
typedef struct VID_LIVE_CRC_m13 {
	ui1	head[VID_LIVE_CRC_HEAD_BYTES_m13];	// file bytes [0, 4096) as they stand on disk (ciphertext): pcrc block 0 & body_CRC's head
	si8	cursor;			// file bytes accounted for: the next write must land here (or inside the head)
	si8	body_end;		// -1 while the body is open; the footer's offset once its bytes were fed (body_CRC covers [0, body_end))
	crc4	fold;			// CRC of the BODY bytes in [4096, cursor) (the footer's never enter it)
	crc4	blk_running;		// the pcrc block being filled (file bytes past the head) ...
	si8	blk_fill;		// ... & its bytes so far
	ui4	*blocks;		// completed pcrc block crcs for blocks 1, 2, ... (block 0 is the head's, computed when asked)
	si8	n_blocks, alloc_blocks;
	tern	poisoned;		// an out-of-order write, or a failed allocation: nothing here can be vouched for (UNKNOWN answers)
	SHA_CTX_m13	sha;		// SHA-256 of body bytes past the head, in landing order; head absorbed last (DGST_video_finish_m13())
	tern	digest;			// TRUE: sha is fed (file will be attested); see FPS_DF_VID_DIGEST_m13
} VID_LIVE_CRC_m13;
LAYOUT_ASSERT_m13(DGST_VIDEO_HEAD_BYTES_m13 == VID_LIVE_CRC_HEAD_BYTES_m13, "the video head digested last must be the head the live writer keeps in memory (VID_LIVE_CRC_m13)");

// a growable box builder (the moov is built in memory, then written once)
typedef struct {
	ui1	*b;
	si8	len, cap;
	tern	failed;		// an allocation failed: nothing more appended; close reports it (see VID_mux_bb_reserve_m13())
} VID_BOXBUF_m13;

// minimal RBSP bit reader (emulation-prevention removed, unsigned Exp-Golomb); first few header fields only
typedef struct {
	ui1	rb[VID_MUX_MAX_SPS_BYTES_m13];
	ui4	n, bp;
} VID_PSBITS_m13;

// ---- H.265 / HEVC ---- IRAP keyframes (16-21); VPS 32, SPS 33, PPS 34. ID REWRITE: the rebuild
// encoder's ids are renumbered to those the camera leaves free (VID_h265_remap_au_m13()); long-term refs,
// ref-list modification, PPS extensions, a 2nd encoder id: REFUSED (fail closed)
#define VID_H265_NAL_IRAP_FIRST_m13	16	// BLA_W_LP
#define VID_H265_NAL_IRAP_LAST_m13	21	// CRA_NUT (22 & 23 are reserved IRAP types)
#define VID_H265_NAL_IDR_W_RADL_m13	19
#define VID_H265_NAL_IDR_N_LP_m13	20
#define VID_H265_NAL_VPS_m13		32
#define VID_H265_NAL_SPS_m13		33
#define VID_H265_NAL_PPS_m13		34
#define VID_H265_MAX_VPS_ID_m13		15
#define VID_H265_MAX_SPS_ID_m13		15
#define VID_H265_MAX_PPS_ID_m13		63
#define VID_H265_MAX_RPS_m13		65	// num_short_term_ref_pic_sets 0..64 (+ a slice's own)
#define VID_H265_MAX_DELTAS_m13		16	// pictures on either side of an RPS (<= sps_max_dec_pic_buffering_minus1 + 1 <= 16)
#define VID_H265_WHY_BYTES_m13		256

typedef struct {	// a bit reader over an UNESCAPED buffer (an RBSP, after the 2-byte NAL header)
	const ui1	*b;
	si8		n, bp;	// bytes; the bit position
	tern		over;	// a read past the end (it reads zeros)
} VID_H265_BR_m13;

typedef struct {	// a growable bit writer (the RBSP being rebuilt)
	ui1		*b;
	si8		cap, bp;
	tern		fail;	// an allocation failed
} VID_H265_BW_m13;

typedef struct {	// one short-term reference picture set (7.4.8), as derived
	si4	n_neg, n_pos;
	si4	delta_s0[VID_H265_MAX_DELTAS_m13], delta_s1[VID_H265_MAX_DELTAS_m13];
	ui1	used_s0[VID_H265_MAX_DELTAS_m13], used_s1[VID_H265_MAX_DELTAS_m13];
} VID_H265_RPS_m13;

typedef struct {	// an SPS, parsed through sps_temporal_mvp_enabled_flag (what a slice header & the sample description need)
	tern			valid;
	si4			vps_id, sps_id, max_sub_layers_minus1;
	tern			temporal_id_nesting;
	ui1			ptl[12];		// general profile_tier_level as it lies (RBSP bytes 1-12): the hvcC record's own 12 bytes
	ui4			profile_idc, level_idc;
	si4			chroma_format_idc, separate_colour_plane, chroma_array_type;
	ui4			coded_width, coded_height;	// pic_width / height_in_luma_samples
	ui4			width, height;			// less the conformance window (the displayed picture)
	si4			bit_depth_luma, bit_depth_chroma;
	si4			log2_max_poc_lsb;
	si4			max_dec_pic_buffering_minus1;	// the highest sub-layer's (the decoded-picture-buffer size the rebuild encoder must match)
	si4			log2_ctb, pic_size_in_ctbs;
	tern			sao, long_term_refs, temporal_mvp;
	si4			num_st_rps;
	VID_H265_RPS_m13	rps[VID_H265_MAX_RPS_m13];
	ui4			num_units_in_tick, time_scale;	// VUI timing (0: none)
} VID_H265_SPS_m13;

typedef struct {	// a PPS, parsed whole (an extension refuses)
	tern	valid;
	si4	pps_id, sps_id;
	tern	dependent_slices, output_flag_present, cabac_init_present, slice_chroma_qp_offsets_present, weighted_pred, weighted_bipred;
	tern	tiles, entropy_sync, loop_filter_across_slices, deblocking_override_enabled, deblocking_disabled, lists_modification, slice_header_extension;
	si4	num_extra_slice_header_bits, num_ref_idx_l0_default_minus1, num_ref_idx_l1_default_minus1;
} VID_H265_PPS_m13;

typedef struct {	// renumbering of ONE encoder's stream (VID_h265_remap_init_m13(), then _au_m13() per access unit)
	si4			vps_to, sps_to, pps_to;	// the targets
	VID_H265_SPS_m13	sps;			// the encoder's (one of each: a second id refuses), as seen in its stream
	VID_H265_PPS_m13	pps;
	si8			n_nals, n_refused;
	si1			why[VID_H265_WHY_BYTES_m13];	// the last refusal
} VID_H265_REMAP_m13;

// Prototypes (mux)
tern		VID_h264_au_is_idr_m13(const ui1 *au, si8 au_bytes); // does the access unit (Annex-B or AVCC) contain an IDR NAL (type 5)?
si4		VID_h264_free_ps_id_m13(const ui1 *blob, si8 bytes); // lowest id in 1..31 the camera's Annex-B sets do not use; VID_MUX_PS_ID_NONE_m13 if none
si4		VID_h264_sps_max_ref_frames_m13(const ui1 *blob, si8 bytes); // max_num_ref_frames of the SPS in an Annex-B blob (or a bare SPS); -1 when none
tern		VID_h265_au_is_irap_m13(const ui1 *au, si8 au_bytes); // does the access unit (Annex-B or 4-byte length-prefixed) hold an IRAP slice (16-21)?
tern		VID_h265_free_ps_ids_m13(const ui1 *blob, si8 bytes, si4 *vps_id, si4 *sps_id, si4 *pps_id); // lowest free VPS/SPS 1..15, PPS 1..63 vs the camera's sets; FALSE: a kind has none
tern		VID_h265_parse_pps_m13(const ui1 *nal, si8 len, VID_H265_PPS_m13 *p); // PPS NAL (2-byte header first, escaped) -> p; FALSE: malformed or extension (fail closed)
tern		VID_h265_parse_sps_m13(const ui1 *nal, si8 len, VID_H265_SPS_m13 *s); // SPS NAL -> s (through sps_temporal_mvp_enabled_flag); FALSE: malformed
tern		VID_h265_remap_au_m13(VID_H265_REMAP_m13 *rm, const ui1 *au, si8 au_bytes, ui1 **out, si8 *out_bytes); // renumber an encoder access unit into *out (caller frees); FALSE: refused (rm->why)
void		VID_h265_remap_init_m13(VID_H265_REMAP_m13 *rm, si4 vps_to, si4 sps_to, si4 pps_to); // renumber to these ids (the encoder's sets are learned from its stream)
si8		VID_live_crc_blocks_m13(const VID_LIVE_CRC_m13 *lc, ui4 *crcs, si8 max_crcs); // pcrc block crcs of [0, cursor), last partial; count, -1 poisoned/too small (NULL crcs: count only)
crc4		VID_live_crc_body_m13(const VID_LIVE_CRC_m13 *lc, tern *valid); // body_CRC; *valid (may be NULL) FALSE & CRC_NO_ENTRY_m13 returned when poisoned
tern		VID_live_crc_feed_m13(VID_LIVE_CRC_m13 *lc, si8 offset, const ui1 *bytes, si8 n_bytes, ui4 kind); // n_bytes at `offset` LANDED (kind VID_LIVE_CRC_*); TRUE taken, UNKNOWN poisoned, FALSE bad args
void		VID_live_crc_free_m13(VID_LIVE_CRC_m13 *lc); // releases the block table (the structure is the caller's)
void		VID_live_crc_init_m13(VID_LIVE_CRC_m13 *lc); // empty state (cursor 0, body open); free a used state first
si8		VID_mux_anchor_offset_usecs_m13(VID_MUX_m13 *m); // the least-queueing anchor: file start = first arrival + this (<= 0)
si8		VID_mux_av_offset_usecs_m13(VID_MUX_m13 *m); // first audio - first video (usecs); VID_MUX_AV_OFFSET_UNKNOWN_m13 when unknown or implausible
si8		VID_mux_camera_sets_m13(VID_MUX_m13 *m, const ui1 *au, si8 au_bytes, ui1 *out, si8 out_bytes); // camera's sets as an Annex-B blob (seeds the NEXT file after a PS conflict); bytes, 0 none, -1 bad args
tern		VID_mux_close_m13(VID_MUX_m13 **mp); // finalize (unless done), flush, close, free, *mp = NULL; FALSE: close failed or head never landed (discard)
tern		VID_mux_discard_m13(VID_MUX_m13 **mp); // closed & REMOVED (LITERAL path, never a glob), *mp = NULL; backend 2 withdraws the member too
si8		VID_mux_duration_usecs_m13(VID_MUX_m13 *m); // the video's duration so far from the sample durations (RTP clock)
tern		VID_mux_failed_m13(VID_MUX_m13 *m); // has an alloc/write/seek/flush/truncate failed? (caller ends the file; ask before the close)
tern		VID_mux_finalize_m13(VID_MUX_m13 *m, VID_WALK_m13 **walk); // build moov, write at mdat's end, patch size; handle stays open; *walk (may be NULL); once
VID_MUX_m13	*VID_mux_open_fps_m13(FPS_m13 *fps, ui4 nominal_delta_ticks); // BACKEND 2: written THROUGH fps, nothing on disk before the first AU; NULL on error
VID_MUX_m13	*VID_mux_open_m13(const si1 *path, ui4 nominal_delta_ticks); // create the file: ftyp + 64-bit mdat header (patched at close); NULL on error (file removed)
tern		VID_mux_ps_conflict_m13(VID_MUX_m13 *m); // has a same-id/different-bytes parameter set arrived? (the caller must end the file)
si8		VID_mux_samples_after_usecs_m13(const VID_MUX_m13 *m, si8 end_usecs, si8 *n_audio); // samples (& *n_audio frames) VID_mux_trim_usecs_m13() WOULD drop; changes nothing (either backend)
void		VID_mux_set_audio_m13(VID_MUX_m13 *m, const ui1 *asc, si8 asc_bytes, ui4 rate, ui4 channels); // declare the AAC track (once, before its first frame)
tern		VID_mux_set_codec_m13(VID_MUX_m13 *m, ui4 codec); // codec (VID_MUX_CODEC_*), BEFORE anything else reaches the handle; backend 1 rewrites ftyp brands
tern		VID_mux_set_cts_m13(VID_MUX_m13 *m, si8 sample, si4 offset_ticks); // composition offset (ticks) of an ALREADY written sample; first call adds a ctts box; FALSE: failed
void		VID_mux_set_parameter_sets_m13(VID_MUX_m13 *m, const ui1 *sps, si8 sps_bytes, const ui1 *pps, si8 pps_bytes, tern camera); // seed SPS/PPS (Annex-B or bare NALs) by id; the CAMERA's first
void		VID_mux_set_video_edit_m13(VID_MUX_m13 *m, si8 media_time_ticks); // video edit list skips media_time_ticks of media (B-frame presentation delay); 0 = none
void		VID_mux_test_fail_also_m13(si8 n); // TEST ONLY: while armed, ALSO fail the n-th operation; cleared by every _fail_m13() call
si8		VID_mux_test_fail_m13(si8 n); // TEST ONLY: n > 0 fails the n-th operation, 0 disarms, < 0 reads; returns count. Single-threaded
ui4		VID_mux_test_seams_m13(ui4 seams); // TEST ONLY: VID_MUX_TEST_* bits (0 = production); returns previous. Process-wide; single-threaded
si8		VID_mux_trim_usecs_m13(VID_MUX_m13 *m, si8 end_usecs); // drop samples starting after end_usecs; frames dropped, -1 failed. BACKEND 1 ONLY (-1 on backend 2)
si8		VID_mux_write_au_m13(VID_MUX_m13 *m, const ui1 *au, si8 au_bytes, ui8 rtp_ts, si8 arrival_usecs, tern *is_keyframe, tern foreign); // one AU in ONE write; sample number, -1 error, VID_MUX_PS_CONFLICT_m13 (-2); nothing written on either
si8		VID_mux_write_audio_m13(VID_MUX_m13 *m, const ui1 *frame, si8 frame_bytes, ui8 rtp_ts); // one raw AAC frame (audio clock); its 0-based number, -1 on error
si8		VID_mux_write_audio_t_m13(VID_MUX_m13 *m, const ui1 *frame, si8 frame_bytes, ui8 rtp_ts, si8 t_usecs); // same at its own time (t_usecs: time_from_arrival files; TIME_NO_ENTRY_m13: audio clock's)


// ---- CUT: head rebuild & its codec PROVIDER ---- a boundary between keyframes is CUT by re-encoding the
// boundary picture (from the GOP buffer, VID_cut_gop_push_m13() on EVERY frame) as ONE keyframe, then later frames.
// The library CHECKS codec output; a refusal ENDS the run until the next keyframe. One thread
#define VID_CODEC_H264_m13		((ui4) 1)
#define VID_CODEC_MPEG4_PART2_m13	((ui4) 2)	// (the converters' Natus AVIs: their heads)
#define VID_CODEC_H265_m13		((ui4) 3)
#define VID_CODEC_CAP_DEC_m13(c)	((ui4) 1 << (((c) - 1) * 2))
#define VID_CODEC_CAP_ENC_m13(c)	((ui4) 2 << (((c) - 1) * 2))
#define VID_CUT_GOP_MAX_FRAMES_m13	240	// GOP buffer caps (8 s at 30 fps; a recorder's GOP caps): beyond them: keyframe cut
#define VID_CUT_GOP_MAX_BYTES_m13	(24 * 1024 * 1024)
#define VID_CUT_SETS_MAX_BYTES_m13	1024	// the rebuild encoder's harvested parameter sets
#define VID_CUT_WHY_BYTES_m13		192

typedef struct {	// an MPEG-4 Part 2 VOL header's decode-relevant fields (VID_m4v_parse_vol_m13(); ISO/IEC 14496-2 6.2.3)
	si4		verid, object_type;
	si4		shape, width, height, chroma_format;
	si4		time_inc_res;		// vop_time_increment_resolution (the bit width of every VOP's time increment)
	si4		fixed_vop_rate, fixed_vop_time_inc;
	si4		low_delay;		// -1: not stated (no vol_control_parameters)
	si4		interlaced, obmc_disable, sprite_enable, not_8_bit, quant_precision;
	si4		quant_type, load_intra, load_inter;
	ui1		intra_matrix[64], inter_matrix[64];	// natural order (when loaded)
	si4		quarter_sample, complexity_estimation_disable, resync_marker_disable, data_partitioned, reversible_vlc;
	si4		newpred, reduced_res, scalability;
	tern		parsed;			// the whole VOL was read (FALSE: none, or a field a rebuild cannot match)
} VID_M4V_VOL_m13;

typedef struct {	// the stream a cut rebuilds: CALLER's facts & LIBRARY's parse (VID_cut_init_m13() fills those)
	ui4		codec;			// CALLER: VID_CODEC_*_m13
	si4		width, height;		// CALLER: the stream's coded size
	si4		fr_num, fr_den;		// CALLER: the stream's average frame rate (never derived from a tick delta: 90000 / 2970 = 30.303)
	si1		full_range;		// CALLER: the colour description - video_full_range_flag: 1 full, 0 limited, -1 unspecified
	ui1		colour_primaries, transfer_characteristics, matrix_coefficients;	// ... H.273 code points (2: unspecified)
	si1		chroma_sample_loc;	// ... chroma_sample_loc_type 0-5, -1 unspecified
	const ui1	*config;		// CALLER: stream's parameter sets (Annex-B, as an RTSP SDP carries them); a copy is kept
	si8		config_bytes;
	si4		profile_idc, level_idc;	// LIBRARY: the camera's SPS (-1: not found)
	si4		chroma_format_idc;	// LIBRARY: camera's PIXEL FORMAT (0-3: 4:0:0/4:2:0/4:2:2/4:4:4) & bit depths; encoder must match
	si4		bit_depth_luma, bit_depth_chroma;	//   & its harvested sets must say so (an avcC / hvcC records ONE chroma format & bit depth)
	si4		max_ref_frames;		// LIBRARY - H.264: camera's max_num_ref_frames; H.265: its sps_max_dec_pic_buffering_minus1
	si4		ps_id;			// LIBRARY - H.264: the id the encoder's SPS & PPS carry (one the camera does not use; x264's 'sps-id')
	si4		vps_id, sps_id, pps_id;	// LIBRARY - H.265: the ids the encoder's output is RENUMBERED to (ones the camera does not use)
	VID_M4V_VOL_m13	vol;			// LIBRARY - MPEG-4 Part 2: stream's VOL, from config (the encoder is configured to it)
} VID_CODEC_PARAMS_m13;

typedef tern	(*VID_CODEC_SINK_m13)(void *sink_ctx, const ui1 *au, si8 bytes, tern key);  // the LIBRARY's: one encoded access unit (FALSE: refused)
typedef struct VID_CODEC_m13 {	// a codec PROVIDER: the library calls it, in one thread, for one cut at a time
	ui4		caps;			// the VID_CODEC_CAP_*_m13 bits available in THIS process
	const si1	*name;			// provenance ("libavcodec <ver> (<configuration>) enc=libx264", "stub")
	void		*(*open)(const VID_CODEC_PARAMS_m13 *p, si1 *why, si4 why_bytes);	// a session: one rebuilt run, or a harvest; NULL + why
	tern		(*harvest)(void *s, ui1 *sets, si8 *sets_bytes, si8 cap);		// the encoder's parameter sets (Annex-B), no frame encoded
	tern		(*begin)(void *s, const ui1 * const *aus, const si8 *bytes, si4 n, ui8 key_pts, VID_CODEC_SINK_m13 k, void *kc, si1 *why, si4 why_bytes);  // decode the n, emit ONE keyframe of the last picture; FALSE + why
	tern		(*frame)(void *s, const ui1 *au, si8 bytes, ui8 pts, VID_CODEC_SINK_m13 k, void *kc, si1 *why, si4 why_bytes);	// decode one, emit it re-encoded (not a keyframe); FALSE + why
	tern		(*decode_check)(void *s, const ui1 * const *aus, const si8 *bytes, si4 n, si4 *pictures);  // decode a spliced head's units strictly: TRUE & *pictures (may be NULL)
	void		(*close)(void **s);
} VID_CODEC_m13;

typedef struct {	// a camera's CUT: GOP buffer, provider, run in progress (zero before VID_cut_init_m13())
	VID_CODEC_m13		codec;			// the provider (a copy - caps 0: keyframe cuts only)
	VID_CODEC_PARAMS_m13	params;			// the stream's, the library's fields filled (params.config: the copy below)
	ui1			*config;		// the owned copy of the stream's parameter sets
	ui1			enc_sets[VID_CUT_SETS_MAX_BYTES_m13];	// the rebuild encoder's sets, harvested ONCE (H.265: renumbered) - to seed into every file
	si8			enc_sets_bytes;		// 0: no rebuild can run on this stream (keyframe cuts only - why says why)
	ui1			**au;			// the GOP buffer: every access unit since the camera's last keyframe, as the camera sent it
	si8			*bytes;
	ui8			*pts;			// each one's stamp & time, replayed onto the rebuilt frames
	si8			*t_otc;
	si4			n, cap;
	si8			total_bytes;
	tern			overflowed;		// a cap was hit: this GOP cannot be replayed (a boundary in it falls back to a keyframe cut)
	tern			keyed;			// buffer began at a camera keyframe: nothing is buffered until the next keyframe after init/reset
	void			*session;		// the provider's session while a run is active
	tern			active;			// a rebuilt run: re-encoding until the camera's own next keyframe
	tern			await_key;		// a run ENDED EARLY (or a cut fell back): nothing is written until the camera's own next keyframe
	VID_H265_REMAP_m13	*remap;			// H.265: the renumbering of the encoder's output
	ui1			*pend;			// the unit the provider emitted in this call - CHECKED (& H.265: renumbered), written only once the call
	si8			pend_bytes, pend_cap;	//   returned having emitted exactly one: nothing of a refused call reaches the file
	si4			sink_n;			// the units emitted in this call
	tern			sink_ok, sink_want_key;
	si1			why[VID_CUT_WHY_BYTES_m13];	// the last fallback's reason
	si8			n_cuts, n_rebuilt, n_fallbacks, n_refused;	// rebuilt cuts; frames rebuilt (keyframes included); fallbacks; provider outputs refused
	tern			m4v_same_vol;		// MPEG-4 Part 2: encoder's VOPs decode under the stream's VOL (else its own VOL travels) ...
	const si1		*m4v_differs;		// ... & the first field that differs (NULL: none)
} VID_CUT_m13;

// Prototypes (cut)
tern			VID_cut_active_m13(const VID_CUT_m13 *cut); // a rebuilt run is in progress (camera frames go through VID_cut_frame_m13())
tern			VID_cut_awaiting_key_m13(const VID_CUT_m13 *cut); // a run ended early or a cut fell back: nothing written until the camera's next keyframe
tern			VID_cut_begin_m13(VID_CUT_m13 *cut, VID_MUX_m13 *mux, const si1 **why); // boundary frame pushed LAST: ONE rebuilt keyframe into mux; FALSE: fell back (*why), await_key set
tern			VID_cut_can_rebuild_m13(const VID_CUT_m13 *cut); // provider has the stream's decode & encode & harvested sets (else keyframe cuts only)
const ui1		*VID_cut_enc_sets_m13(const VID_CUT_m13 *cut, si8 *bytes); // rebuild encoder's sets to seed into EVERY file (camera FALSE); NULL & 0 when none
void			VID_cut_end_m13(VID_CUT_m13 *cut); // camera's own keyframe arrived: run ends, frames written verbatim from here
tern			VID_cut_frame_m13(VID_CUT_m13 *cut, VID_MUX_m13 *mux, const ui1 *au, si8 bytes, ui8 pts, si8 t_otc); // during a run, the frame re-encoded into mux; FALSE: run ended early (await_key set)
void			VID_cut_free_m13(VID_CUT_m13 *cut); // releases everything the cut holds (the structure is the caller's)
void			VID_cut_gop_push_m13(VID_CUT_m13 *cut, const ui1 *au, si8 bytes, ui8 pts, si8 t_otc, tern key); // EVERY camera frame, before it is written; a keyframe restarts the GOP & clears await_key
void			VID_cut_gop_reset_m13(VID_CUT_m13 *cut); // stream break or change: the buffered GOP cannot serve the next frames
tern			VID_cut_init_m13(VID_CUT_m13 *cut, const VID_CODEC_m13 *codec, const VID_CODEC_PARAMS_m13 *stream); // parses sets, picks ids, harvests ONCE; FALSE: bad args (no-rebuild cut is TRUE); free a USED cut first
const VID_CODEC_m13	*VID_default_codec_m13(void); // the process's provider (NULL: none)
tern			VID_declared_rate_m13(const ui1 *config, si8 bytes, ui4 codec, si4 *fr_num, si4 *fr_den); // frame rate the stream DECLARES (SPS VUI timing), reduced; FALSE: no SPS or no timing
tern			VID_h264_sps_info_m13(const ui1 *config, si8 bytes, VID_CODEC_PARAMS_m13 *p); // first SPS -> p's profile, level, chroma, bit depths, max_ref_frames; FALSE: none/truncated
tern			VID_h264_sps_signal_m13(const ui1 *config, si8 bytes, si4 *full_range, ui4 *colour_primaries, ui4 *transfer_characteristics, ui4 *matrix_coefficients); // first SPS's VUI: full_range 1/0, -1 unstated; H.273 code points (2 unspecified); NULLs ok; FALSE: no SPS
si8			VID_m4v_config_bytes_m13(const ui1 *p, si8 n); // MPEG-4 Part 2 unit's leading headers (VOS, VO, VOL) when they hold a VOL; 0: none
tern			VID_m4v_parse_vol_m13(const ui1 *p, si8 n, VID_M4V_VOL_m13 *v); // first VOL in p; FALSE (v->parsed FALSE): none, or one a rebuild cannot match
const si1		*VID_m4v_vol_compatible_m13(const VID_M4V_VOL_m13 *src, const VID_M4V_VOL_m13 *enc); // NULL when the encoder's VOPs decode under the source's VOL; else the first differing field
void			VID_set_default_codec_m13(const VID_CODEC_m13 *c); // the process's provider: set once at startup (a copy is kept); NULL: none


// ---- READER: decrypting random-access reader ----
// Container [0, header_offset) is AES-256-CTR encrypted in place (nonce = file UID, position = offset);
// footer & pcrc trailer are clear. Serves the plaintext at any offset, never the footer. Thread-safe.
typedef struct {
	FILE_m13		*fp;
	pthread_mutex_t_m13	mutex;
	si8			container_bytes; // [0, container_bytes): what the reader serves (the footer UH & pcrc follow it & are never served)
	ui8			file_UID; // the CTR nonce
	si1			enc_level; // the file's video data encryption level on disk (NO_ENCRYPTION_m13: the bytes are served as they lie)
	ui1			enc_key[ENCRYPTION_KEY_BYTES_256_m13]; // the level's AES-256 expanded key, COPIED from the caller's password data (scrubbed at close)
	si1			path[PATH_BYTES_m13];
	si8			file_start_time, file_end_time; // footer's span (oUTC): the file's place on its channel's timeline
	ui8			owner; // opening process: another process is REFUSED (its offset & mutex are its own) - G_foreign_m13()
} VID_READER_m13;

void		VID_reader_close_m13(VID_READER_m13 **r); // closes the file, scrubs the key, frees, NULLs *r (NULL / *r NULL: nothing to do)
VID_READER_m13	*VID_reader_open_m13(const si1 *path, const PASSWORD_DATA_m13 *pwd); // footer read KEYLESSLY; NULL (error set): not a MED 1.1 video file, or pwd below file's level (NULL ok if clear)
si8		VID_reader_read_m13(VID_READER_m13 *r, void *buf, si8 offset, si8 len); // container's PLAINTEXT [offset, offset + len), clamped: bytes read (0 at end), FALSE_m13 on error

// ---- SERVER: loopback video server (spec §8) ---- 127.0.0.1 ONLY, OS port, random TOKEN in every path;
// in memory (nothing plaintext on disk); credential never in HTTP; Linux refuses other OS users; stops when idle.
// HLS routes /<token>/c/<ch>.m3u8?start&end, c/i/<file>.mp4, c/p/<file>/<k>.m4s. MP4 only (AVI REFUSED)
#define VID_SERVER_TOKEN_BYTES_m13	16		// the URL's random token (32 hex characters)
#define VID_SERVER_MAX_FILES_m13	4096
#define VID_SERVER_MAX_CHANNELS_m13	64
#define VID_SERVER_HLS_CACHE_m13	4		// files whose sample tables stay parsed (least recently used out)
#define VID_HLS_ORIGIN_LEAD_USECS_m13	((si8) 1000000)	// channel timeline origin = first file's start less this (early audio edit stays >= 0)
#define VID_SERVER_IDLE_DEFAULT_m13	600		// seconds
#define VID_SERVER_CHUNK_BYTES_m13	((si8) 1 << 18)	// 256 KiB per send
#define VID_SERVER_REQUEST_BYTES_m13	8192		// the largest request head accepted
#define VID_SERVER_RECV_TIMEOUT_m13	30		// seconds a kept-alive connection may sit without a request

typedef struct {	// one HLS piece: index entry k of a file to the next (or the file's end)
	si8	start_otc;		// the index entry's time
	si8	v_first, v_end;		// the video samples [v_first, v_end)
	si8	a_first, a_end;		// the audio samples [a_first, a_end) (equal: none)
	si8	dur_ticks;		// the video's decode span (video timescale): the EXTINF
	tern	discontinuity;		// the index entry's flag
} VID_HLS_PIECE_m13;

typedef struct {	// a registered channel file's HLS facts (its bytes: readers[file_index])
	si4			file_index;
	si8			start_otc, end_otc;	// the footer's span
	si8			n_pieces;
	VID_HLS_PIECE_m13	*pieces;
	ui1			*init;			// the fMP4 initialization section
	si8			init_bytes;
	ui4			config_crc;		// the sample descriptions & timescales: a change between files is an EXT-X-DISCONTINUITY
	ui4			v_timescale, a_timescale, v_track_ID, a_track_ID;
	tern			has_audio, reordered;	// an AAC track carried; the video has B-frames (an `end` keeps the GOP whole)
	si8			v_base, a_base;		// fragment decode time = base + the sample's own (the file's place on the channel timeline, edits folded in)
	si4			v_cts_shift;		// added to each composition offset (- the video edit's media time)
	si8			frame_ticks;		// a nominal video frame (the timeline-step tolerance)
	void			*tables;		// the parsed sample tables (library-internal) while cached; NULL otherwise
	si4			refs;			// requests using the tables
	si8			last_used;		// the cache's clock
} VID_HLS_FILE_m13;

typedef struct {
	si1			name[PATH_BYTES_m13];	// the channel directory's name
	si8			origin_otc;		// the timeline's zero
	si4			n_files;
	VID_HLS_FILE_m13	**files;		// in time order
} VID_HLS_CHANNEL_m13;

typedef struct {
	void			*listener; // TR_INFO_m13 * (the TR module is declared after this one)
	pthread_t_m13		thread;
	pthread_mutex_t_m13	mutex; // the file table
	ui2			port;
	si1			token[(VID_SERVER_TOKEN_BYTES_m13 << 1) + 1];
	si4			n_files;
	VID_READER_m13		*readers[VID_SERVER_MAX_FILES_m13];
	si1			*exts[VID_SERVER_MAX_FILES_m13]; // each file's native extension (the URL's & the Content-Type's)
	si4			idle_seconds;
	_Atomic si8		last_activity; // unix seconds of the last request (or the start)
	_Atomic si4		n_active; // connections being served
	_Atomic tern		stop; // TRUE: asked to stop
	_Atomic tern		running; // FALSE once the accept thread has exited
	_Atomic si8		n_requests, n_refused_user, n_user_ok; // counters (tests, diagnostics): requests; connections refused as another user / matched to this one (Linux)
	// HLS channels
	si4			n_channels;
	VID_HLS_CHANNEL_m13	*channels[VID_SERVER_MAX_CHANNELS_m13];
	VID_HLS_FILE_m13	*hls[VID_SERVER_MAX_FILES_m13]; // a channel file's HLS facts (NULL: a file added on its own)
	si4			n_cached; // files whose tables are parsed
	si8			cache_clock;
	_Atomic si8		n_parses; // sample-table parses on demand (tests: the cache works)
	ui8			owner; // starting process: another process is REFUSED (its threads & sockets exist only in the starter)
} VID_SERVER_m13;

si4		VID_server_add_channel_m13(VID_SERVER_m13 *s, const si1 *chan_path, const PASSWORD_DATA_m13 *pwd); // video CHANNEL dir (.vicd), also served by byte range; channel index, -1 REFUSED (error set), nothing kept
si4		VID_server_add_file_m13(VID_SERVER_m13 *s, const si1 *path, const PASSWORD_DATA_m13 *pwd); // a video data file through its own VID_READER_m13 (refused as the reader refuses): its index, -1 refused
si1		*VID_server_files_url_m13(VID_SERVER_m13 *s, si4 channel, si1 *url); // ".../<token>/c/<channel>/files.json" into url (PATH_BYTES_m13), or NULL
si1		*VID_server_playlist_url_m13(VID_SERVER_m13 *s, si4 channel, si8 start_otc, si8 end_otc, si1 *url); // ".../<token>/c/<channel>.m3u8[?start=][&end=]" into url, or NULL; TIME_NO_ENTRY_m13: bound open
tern		VID_server_running_m13(VID_SERVER_m13 *s); // FALSE once the server stopped (asked, or idle)
VID_SERVER_m13	*VID_server_start_m13(si4 idle_seconds); // listens on 127.0.0.1 (OS port), fresh token; idle_seconds <= 0: VID_SERVER_IDLE_DEFAULT_m13
void		VID_server_stop_m13(VID_SERVER_m13 **s); // stops the accept thread, waits for the connections, closes every reader (keys scrubbed), frees, NULLs
si1		*VID_server_url_m13(VID_SERVER_m13 *s, si4 index, si1 *url); // "http://127.0.0.1:<port>/<token>/v/<index>.<ext>" into url (PATH_BYTES_m13), or NULL

// ---- SPLICE: tail trims BY COPY ---- video past an end is TRIMMED; the source is never modified, kept frames go
// to a NEW file. A frame that STARTS at or before the end stays whole. MP4 re-muxed; AVI idx1 rebuilt.
// THE HEAD (VID_HEAD_m13): a time-aligned keyframe at the cut (rebuilt via provider), else the next one

// Constants (splice)
#define VID_TRIM_UNSUPPORTED_m13	((si8) -2)	// VID_avi_splice_copy_m13(): this container cannot be cut (nothing written)
#define VID_HEAD_NONE_m13		((si4) 0)	// VID_TRIM_RESULT_m13.head: no head change
#define VID_HEAD_REBUILT_m13		((si4) 1)	// ... a time-aligned keyframe at the cut (rebuilt, or the source's own on screen there)
#define VID_HEAD_KEYFRAME_m13		((si4) 2)	// ... the first keyframe at or after the cut (no provider could rebuild one)

// Typedefs & Structures (splice)
typedef struct {	// a clip's HEAD: its frames before cut_otc go - see THE HEAD above
	si8			cut_otc;	// the cut (the clip's segment start), in the timeline of the clip's start
	const VID_CODEC_m13	*codec;		// the provider that rebuilds a time-aligned keyframe (NULL: the keyframe cut)
} VID_HEAD_m13;

typedef struct {	// what a splice did (both containers)
	tern	written;		// dst was written - FALSE: no video frame had to go (dst untouched), or none could stay
	si8	frames_in, frames_kept;	// PRESENT video frames (AVI: dropped-frame placeholders excluded, as the walk numbers frames)
	si8	chunks_in, chunks_kept;	// video chunks incl. placeholders (AVI); == the frames for MP4
	si8	audio_in, audio_kept;	// audio chunks (AVI) / frames (MP4), every audio stream
	si8	anchor_moved;		// chunks (AVI with B-VOPs) or samples (MP4 with B-frames) the cut gave up to fall before an anchor
	si8	last_kept_usecs;	// the last kept video frame's start, from the file's first frame (-1: none kept)
	si8	bytes_out;		// dst's length (0 when not written)
	const si1	*why;		// why the container CANNOT be cut (static string); NULL otherwise
	si4	head;			// the head (VID_HEAD_*_m13)
	si8	head_dropped;		// PRESENT source frames before the copy's first
	si8	head_rebuilt;		// frames re-encoded (the keyframe included; 0: the source's own keyframe was on screen at the cut)
	si8	head_first_usecs;	// the copy's first frame: its source time from the clip's first
	si8	head_shift_usecs;	// output time - source time (a rebuilt head: less than one frame period; a keyframe cut: 0)
	si8	tail_dropped;		// PRESENT source frames past the bound
	si1	head_why[VID_CUT_WHY_BYTES_m13];	// why no time-aligned keyframe (a keyframe cut): no provider, one that cannot, a fallback
	tern	output_opened;		// output opened (after a refusal an FPS output is no longer the caller's to reuse)
} VID_TRIM_RESULT_m13;

typedef struct {	// the AVI splice's plan (design section B, "AVI / MPEG-4 Part 2 head rebuild")
	si8		source_start_otc;	// the clip's start (the caller's time)
	si8		out_start_otc;		// output's first-frame time (the floored start)
	si8		shift_usecs;		// output time - source time of the same frame (the floor shift)
	si8		keep_end_otc;		// the bound, OUTPUT timeline: source frames starting after keep_end_otc - shift_usecs are dropped
	const VID_HEAD_m13	*head;		// head to cut (NULL or cut <= source_start_otc: none); out_start_otc & shift_usecs are then the result's
	ui4		fr_num, fr_den;		// the ONE frame period for walk, head & tail; 0 / 0: the walk's (strh rate, else avih)
} VID_AVI_SPLICE_m13;

typedef struct {	// one BMFF trak's samples expanded from its tables (bounded like VID_walk_moov_m13())
	ui4		handler;		// hdlr handler type ('vide', 'soun', ... - fourcc bytes in order)
	ui4		codec;			// the first sample entry's fourcc ('avc1', 'mp4a', ...)
	ui4		timescale;		// mdhd
	si8		n;			// samples
	si8		*offset;		// file-absolute byte offset of each sample
	si8		*dts;			// decode time (ticks from the first sample)
	si4		*cts;			// composition offset (ticks; ctts - 0 without one)
	ui4		*size;			// bytes
	ui1		*sync;			// 1 == a sync sample (stss; none == every sample)
	tern		reordered;		// a composition offset differs from the first's (B-frames)
	const ui1	*config;		// video: the avcC payload; audio: the AudioSpecificConfig (esds DecoderSpecificInfo) - pointers INTO the moov
	si8		config_bytes;
	ui1		nal_length_size;	// video: avcC lengthSizeMinusOne + 1
	ui4		channels, sample_rate;	// audio sample entry
	si8		edit_empty;		// summed empty edits before the media (movie ticks); -1: an edit list not taken
	si8		edit_media_time;	// ... & the one media edit's media_time (media ticks; 0 without an edit list)
	si8		dts_end;		// decode time after the last sample: the media duration
	ui4		width, height;		// video: the sample entry's
} VID_BMFF_TRAK_m13;

typedef struct {	// AVI splice OUTPUT: FILE_m13 or video FPS (encrypted, live-CRC'd, IN ORDER) & the plaintext SHADOW its walk reads
	FILE_m13	*fp;			// FILE output (NULL: FPS output)
	FPS_m13		*fps;			// FPS output (NULL: FILE output)
	si8		pos;			// the append position (the container's length so far)
	tern		failed;			// a write failed (nothing more is written)
	ui1		*head;			// the shadow: [0, head_bytes) - the header region & the movi LIST header
	si8		head_bytes;
	ui1		*idx1;			// ... [idx1_at, idx1_at + idx1_bytes) - the idx1 chunk (header & entries) ...
	si8		idx1_at, idx1_bytes;
	si8		probe_at;		// ... & the 4 bytes the walk reads at 'movi' + the first idx1 entry's offset (its offset convention test)
	ui1		probe[8];
	si4		probe_n;		// probe bytes captured (the container may end inside the probe)
	tern		gap_read;		// the walk read a byte the shadow lacks: its answer is not the file's (the landing refuses it)
} VID_AVI_OUT_m13;

typedef struct {	// the AVI splice's head (VID_avi_head_m13()): the source as read & what the head decides
	FILE_m13		*fp;
	si8			flen, movi_fourcc, n_vid, over;	// over: the cut's time from the clip's first frame
	const ui1		*idx;
	const si8		*vid_entry;
	tern			absolute;
	ui4			digits;
	sf8			frame_rate;
	const VID_CODEC_m13	*codec;
	const ui1		*strf_extra;	// the video strf's extradata (an MPEG-4 stream's VOL may be there)
	si8			strf_extra_n;
	ui1			**rep_pre;	// per idx1 entry: head bytes & length, then source chunk from rep_skip (-1 as is; -2 none) & new flags
	si8			*rep_pre_n, *rep_skip;	//   its new flags (rep_flags: -1 kept)
	si4			*rep_flags;
	VID_TRIM_RESULT_m13	*res;
	si8			first;		// OUT: the first video entry the copy keeps
	ui1			*cfg, *hchunk, **units;	// OUT (the splice frees them): the source's VOL, the rebuilt head chunk, the rebuilt units
	si8			cfg_n;
	si4			n_units;
} VID_AVI_HEAD_m13;

typedef struct {	// the MP4 splice's head (VID_mp4_head_m13())
	FILE_m13		*fp;
	const si1		*src;
	const VID_BMFF_TRAK_m13	*vt;
	si8			over;		// the cut's time from the track's first presentation
	ui4			codec;		// VID_CODEC_H264_m13 / VID_CODEC_H265_m13
	const VID_CODEC_m13	*provider;
	VID_TRIM_RESULT_m13	*res;
	si8			first, k_next;	// OUT: the first kept sample (decode order); the rebuilt run is [first, k_next)
	ui1			*skip;		// OUT: per sample, 1 = dropped (a keyframe cut's leading pictures) - NULL: none
	ui1			**units;	// OUT: the rebuilt run's units (Annex-B) ...
	si8			*unit_n;
	si4			n_units;
	ui1			enc_sets[VID_CUT_SETS_MAX_BYTES_m13];	// ... & the encoder's sets (seeded into the copy after the source's)
	si8			enc_sets_bytes;
} VID_MP4_HEAD_m13;

// Prototypes (splice)
si8	VID_avi_splice_copy_m13(const si1 *src, const si1 *dst, const VID_AVI_SPLICE_m13 *plan, VID_TRIM_RESULT_m13 *res); // PRESENT frames dropped (>= 0) | FALSE_m13 failed (nothing at dst) | VID_TRIM_UNSUPPORTED_m13 (res->why)
void	VID_bmff_trak_free_m13(VID_BMFF_TRAK_m13 *t); // the sample arrays (the struct itself is the caller's)
tern	VID_bmff_trak_samples_m13(const ui1 *trak, si8 trak_bytes, si8 file_bytes, VID_BMFF_TRAK_m13 *t); // trak box PAYLOAD -> samples; FALSE (E_GEN) on overrunning tables, impossible counts, bad chunk map
tern	VID_mp4_splice_copy_m13(const si1 *src, const si1 *dst, si8 head_otc, si8 keep_end_otc, si8 shift_usecs, const VID_HEAD_m13 *head, VID_TRIM_RESULT_m13 *res); // TRUE (see res) | FALSE failed (nothing at dst) | UNKNOWN_m13 cannot be cut (res->why); head: NULL none

typedef struct {
	VID_SERVER_m13	*s;
	si4		fd;
} VID_CONN_m13;

// ---- v2: THE TIME-RANGE HLS PLAYLIST (routes, timeline & rules: see SERVER above) ----

typedef struct {	// a channel file's parsed sample tables (VID_HLS_FILE_m13.tables, while cached)
	VID_BMFF_TRAK_m13	v, a;
	tern			has_audio;
} VID_HLS_TABLES_m13;

typedef struct {	// what registration takes from a moov besides the tables: pointers into the moov buffer
	const ui1	*mvhd, *v_trak, *a_trak;
	si8		mvhd_bytes, v_trak_bytes, a_trak_bytes;
} VID_HLS_MOOV_m13;

// Prototypes (library internal)
si8 VID_avi_splice_core_m13(const si1 *src, const si1 *dst, FPS_m13 *fps, const VID_AVI_SPLICE_m13 *plan, VID_TRIM_RESULT_m13 *res, VID_WALK_m13 **walk, si8 *container_bytes);  // VID_avi_splice_copy_m13()'s body, to a file (dst) or through a video FPS
ui4 VID_avi_u32_m13(const ui1 *p);
const ui1 *VID_bmff_child_m13(const ui1 *buf, si8 len, ui4 fourcc, si8 *payload_bytes);
ui1 *VID_bmff_read_moov_m13(VID_WALK_READ_m13 rd, void *source, si8 flen, si8 *moov_bytes);  // through a reader (the splice's file; the rebuild's & checker's decrypting one)
ui4 VID_bmff_u32_m13(const ui1 *p);
void VID_file_entry_m13(VID_WALK_m13 *walk, si8 f, tern seg_first, si8 prev_end, si8 file_start, si8 seg_frames, ui4 file_number, VID_IDX_m13 *vi);  // THE index rule: one code path (record step & VID_rebuild_index_m13())
si4 VID_h265_ps_ids_m13(const ui1 *nal, si8 len, si4 *ref);
si4 VID_h265_slice_pps_id_m13(const ui1 *nal, si8 len);
tern VID_mp4_splice_core_m13(const si1 *src, const si1 *dst, FPS_m13 *fps, si8 head_otc, si8 keep_end_otc, si8 shift_usecs, const VID_HEAD_m13 *hd, VID_TRIM_RESULT_m13 *res, VID_WALK_m13 **walk, si8 *container_bytes);  // VID_mp4_splice_copy_m13()'s body, to a file (backend 1) or through a video FPS (backend 2)
si8 VID_walk_crypt_read_m13(void *source, si8 offset, void *buf, si8 n_bytes);  // the DECRYPTING file reader (index rebuild's walk & the checker's)

// Prototypes (library internal)
tern	VID_avi_entry_lands_m13(FILE_m13 *fp, si8 flen, si8 base, const ui1 *entry);
si8	VID_avi_head_m13(VID_AVI_HEAD_m13 *ah);
tern	VID_avi_head_bvops_m13(VID_AVI_HEAD_m13 *ah, si8 k);
ui1	*VID_avi_head_chunk_m13(VID_AVI_HEAD_m13 *ah, si8 k, si8 *n);
tern	VID_avi_head_key_m13(VID_AVI_HEAD_m13 *ah, si8 k);
tern	VID_avi_head_open_m13(VID_AVI_HEAD_m13 *ah, si8 k);
tern	VID_avi_head_real_m13(VID_AVI_HEAD_m13 *ah, si8 k);
si8	VID_avi_ordinal_usecs_m13(si8 k, sf8 frame_rate);
tern	VID_avi_out_m13(VID_AVI_OUT_m13 *o, ui1 *bytes, si8 n_bytes);
void	VID_avi_put32_m13(ui1 *p, ui4 v);
si8	VID_avi_shadow_read_m13(void *source, si8 offset, void *buf, si8 n_bytes);
tern	VID_avi_sizes_agree_m13(si8 idx1_size, si8 chunk_size);
ui4	VID_bmff_trak_handler_m13(const ui1 *trak, si8 trak_bytes);
ui8	VID_bmff_u64_m13(const ui1 *p);
tern	VID_caseeq_m13(const si1 *a, const si1 *b, si4 n);
const si1	*VID_content_type_m13(const si1 *ext);
tern	VID_cut_decode_check_m13(VID_CUT_m13 *cut, const ui1 * const *aus, const si8 *bytes, si4 n, const si1 **why);
tern	VID_cut_fail_m13(VID_CUT_m13 *cut, const si1 *why);
tern	VID_cut_h265_camera_sps_m13(const ui1 *config, si8 bytes, VID_H265_SPS_m13 *s);
tern	VID_cut_head_m13(VID_CUT_m13 *cut, const ui1 * const *gop, const si8 *gop_bytes, si4 n_gop, ui8 key_pts, const ui1 * const *run, const si8 *run_bytes, const ui8 *run_pts, si4 n_run, ui1 **units, si8 *unit_bytes);
tern	VID_cut_is_annexb_m13(const ui1 *au, si8 bytes);
si4	VID_cut_nal_type_m13(ui4 codec, const ui1 *nal);
tern	VID_cut_pixel_format_differs_m13(VID_CUT_m13 *cut, si4 cf, si4 bdl, si4 bdc);
tern	VID_cut_ps_nal_m13(ui4 codec, si4 type);
tern	VID_cut_sets_match_m13(ui4 codec, const ui1 *au, si8 au_bytes, const ui1 *sets, si8 sets_bytes, tern *carried);
tern	VID_cut_sink_m13(void *sink_ctx, const ui1 *au, si8 bytes, tern key);
tern	VID_cut_write_m13(VID_CUT_m13 *cut, VID_MUX_m13 *mux, ui8 pts, si8 t_otc);
const ui1	*VID_h264_au_first_nal_of_type_m13(const ui1 *au, si8 au_bytes, si4 want, si8 *len_out);
tern	VID_h264_au_has_sps_m13(const ui1 *au, si8 au_bytes);
const ui1	*VID_h264_nal_next_start_m13(const ui1 *p, const ui1 *end, si4 *sc_len);
void	VID_h264_parse_sps_dims_m13(const ui1 *sps, ui4 len, ui4 *w, ui4 *h, ui4 *num_units_in_tick, ui4 *time_scale);
void	VID_h264_parse_sps_vui_m13(const ui1 *sps, ui4 len, ui4 *w, ui4 *h, ui4 *num_units_in_tick, ui4 *time_scale, si4 *signal);
ui4	VID_h264_ps_bit_m13(VID_PSBITS_m13 *b);
void	VID_h264_ps_bits_init_m13(VID_PSBITS_m13 *b, const ui1 *nal, ui4 len);
si4	VID_h264_ps_pps_id_m13(const ui1 *nal, ui4 len, si4 *refers_to);
si4	VID_h264_ps_se_m13(VID_PSBITS_m13 *b);
si4	VID_h264_ps_slice_pps_id_m13(const ui1 *nal, ui4 len);
si4	VID_h264_ps_sps_id_m13(const ui1 *nal, ui4 len);
ui4	VID_h264_ps_u_m13(VID_PSBITS_m13 *b, ui4 n_bits);
ui4	VID_h264_ps_ue_m13(VID_PSBITS_m13 *b);
ui4	VID_h264_sps_dims_ue_m13(VID_PSBITS_m13 *b);
tern	VID_h265_au_has_sps_m13(const ui1 *au, si8 au_bytes);
void	VID_h265_copy_bits_m13(VID_H265_BW_m13 *w, const VID_H265_BR_m13 *r, si8 from, si8 to);
ui1	*VID_h265_escape_m13(const ui1 *hdr, const ui1 *rbsp, si8 n, si8 *out_bytes);
tern	VID_h265_nal_iter_m13(const ui1 *au, si8 au_bytes, tern annexb, si8 *pos, const ui1 **nal, si8 *len, si4 *sc_len);
void	VID_h265_ptl_m13(VID_H265_BR_m13 *r, si4 max_sub_layers_minus1, ui4 *profile_idc, ui4 *level_idc);
void	VID_h265_put_m13(VID_H265_BW_m13 *w, ui4 v, si4 n);
void	VID_h265_put_ue_m13(VID_H265_BW_m13 *w, ui4 v);
ui1	*VID_h265_remap_nal_m13(VID_H265_REMAP_m13 *rm, const ui1 *nal, si8 len, si8 *out_len);
void	VID_h265_scaling_list_m13(VID_H265_BR_m13 *r);
si4	VID_h265_se_m13(VID_H265_BR_m13 *r);
si8	VID_h265_slice_header_m13(VID_H265_BR_m13 *r, si4 nal_type, const VID_H265_SPS_m13 *s, const VID_H265_PPS_m13 *p, si8 *pps_id_at, si8 *pps_id_end, si4 *pps_id, si1 *why);
tern	VID_h265_st_rps_m13(VID_H265_BR_m13 *r, const VID_H265_RPS_m13 *rps, si4 idx, si4 num_st_rps, VID_H265_RPS_m13 *out);
si8	VID_h265_stop_bit_m13(const ui1 *b, si8 n);
ui4	VID_h265_u_m13(VID_H265_BR_m13 *r, si4 n);
ui4	VID_h265_ue_m13(VID_H265_BR_m13 *r);
ui1	*VID_h265_unescape_m13(const ui1 *nal, si8 len, si8 *rbsp_bytes);
si8	VID_hls_a_otc_m13(const VID_HLS_CHANNEL_m13 *ch, const VID_HLS_FILE_m13 *hf, const VID_BMFF_TRAK_m13 *a, si8 s);
VID_HLS_TABLES_m13	*VID_hls_acquire_m13(VID_SERVER_m13 *s, VID_HLS_FILE_m13 *hf);
void	VID_hls_box_copy_m13(VID_BOXBUF_m13 *bb, const ui1 *payload, si8 payload_bytes, si8 zero_at, si8 zero_bytes);
void	VID_hls_cut_m13(const VID_HLS_CHANNEL_m13 *ch, const VID_HLS_FILE_m13 *hf, const VID_HLS_TABLES_m13 *tb, const VID_HLS_PIECE_m13 *p, si8 end_otc, si8 *v1, si8 *a1);
si8	VID_hls_dur_m13(const VID_BMFF_TRAK_m13 *t, si8 s);
void	VID_hls_file_free_m13(VID_HLS_FILE_m13 **hf);
tern	VID_hls_file_setup_m13(VID_HLS_CHANNEL_m13 *ch, VID_HLS_FILE_m13 *hf, VID_READER_m13 *r, const VID_IDX_m13 *e, si8 n_e);
si1	*VID_hls_files_json_m13(VID_SERVER_m13 *s, const VID_HLS_CHANNEL_m13 *ch, si8 *bytes);
ui1	*VID_hls_init_m13(const VID_HLS_MOOV_m13 *m, tern with_audio, ui4 v_id, ui4 a_id, si8 *bytes);
tern	VID_hls_init_trak_m13(VID_BOXBUF_m13 *bb, const ui1 *trak, si8 trak_bytes);
void	VID_hls_iso8601_m13(si8 otc, si1 *out);
si1	**VID_hls_list_m13(const si1 *dir, ui4 type_code, si4 *n);
tern	VID_hls_parse_m13(VID_READER_m13 *r, VID_HLS_TABLES_m13 *tb, ui1 **moov_out, VID_HLS_MOOV_m13 *m);
ui1	*VID_hls_piece_m13(VID_SERVER_m13 *s, const VID_HLS_CHANNEL_m13 *ch, VID_HLS_FILE_m13 *hf, si8 k, si8 end_otc, si8 *bytes);
si1	*VID_hls_playlist_m13(VID_SERVER_m13 *s, const VID_HLS_CHANNEL_m13 *ch, si8 start, si8 end, si8 *bytes);
void	VID_hls_printf_m13(VID_BOXBUF_m13 *bb, const si1 *fmt, ...);
si8	VID_hls_read_m13(void *source, si8 offset, void *buf, si8 n_bytes);
void	VID_hls_release_m13(VID_SERVER_m13 *s, VID_HLS_FILE_m13 *hf);
tern	VID_hls_route_m13(VID_SERVER_m13 *s, const si1 *rest, ui1 **body, si8 *body_bytes, const si1 **ctype);
tern	VID_hls_samples_m13(VID_READER_m13 *r, const VID_BMFF_TRAK_m13 *t, si8 s0, si8 s1, ui1 *out);
si8	VID_hls_scale_m13(si8 x, si8 num, si8 den);
si4	VID_hls_strcmp_m13(const void *a, const void *b);
void	VID_hls_tables_free_m13(VID_HLS_TABLES_m13 **tb);
ui4	VID_hls_track_ID_m13(const ui1 *trak, si8 trak_bytes);
void	VID_hls_traf_m13(VID_BOXBUF_m13 *bb, ui4 track_ID, si8 base, const VID_BMFF_TRAK_m13 *t, si8 s0, si8 s1, tern video, si4 cts_shift, si8 *data_offset_at);
si8	VID_hls_v_otc_m13(const VID_HLS_CHANNEL_m13 *ch, const VID_HLS_FILE_m13 *hf, const VID_BMFF_TRAK_m13 *v, si8 s);
tern	VID_live_crc_push_block_m13(VID_LIVE_CRC_m13 *lc, crc4 crc);
si1	VID_lower_m13(si1 ch);
si4	VID_m4v_vop_type_m13(const ui1 *p, si8 n, tern *packed);
ui1	*VID_mp4_config_annexb_m13(const VID_BMFF_TRAK_m13 *vt, si8 *bytes);
si8	VID_mp4_desc_len_m13(const ui1 *p, si8 avail, si8 *hdr_bytes);
si8	VID_mp4_dt_m13(const VID_BMFF_TRAK_m13 *vt, si8 i);
si8	VID_mp4_head_m13(VID_MP4_HEAD_m13 *mh);
si8	VID_mp4_pt_m13(const VID_BMFF_TRAK_m13 *vt, si8 i);
tern	VID_mp4_sample_annexb_m13(FILE_m13 *fp, const si1 *src, const VID_BMFF_TRAK_m13 *vt, si8 i, ui1 **buf, si8 *cap, si8 *au_bytes);
tern	VID_mp4_sample_opens_m13(VID_MP4_HEAD_m13 *mh, si8 i);
void	VID_mux_bb_audio_trak_m13(VID_BOXBUF_m13 *bb, VID_MUX_m13 *m, si8 a_dur);
void	VID_mux_bb_bytes_m13(VID_BOXBUF_m13 *bb, const void *p, si8 n);
void	VID_mux_bb_close_m13(VID_BOXBUF_m13 *bb, si8 at);
void	VID_mux_bb_full_m13(VID_BOXBUF_m13 *bb, ui4 version, ui4 flags);
void	VID_mux_bb_hvcc_m13(VID_BOXBUF_m13 *bb, VID_MUX_m13 *m);
si8	VID_mux_bb_open_m13(VID_BOXBUF_m13 *bb, const si1 *fourcc);
void	VID_mux_bb_reserve_m13(VID_BOXBUF_m13 *bb, si8 n);
void	VID_mux_bb_sample_tables_m13(VID_BOXBUF_m13 *bb, ui4 *durations, ui4 *sizes, si8 *offsets, si8 n);
void	VID_mux_bb_u16_m13(VID_BOXBUF_m13 *bb, ui4 v);
void	VID_mux_bb_u32_m13(VID_BOXBUF_m13 *bb, ui4 v);
void	VID_mux_bb_u8_m13(VID_BOXBUF_m13 *bb, ui4 v);
void	VID_mux_bb_zeros_m13(VID_BOXBUF_m13 *bb, si8 n);
const si1	*VID_mux_brands_m13(ui4 codec);
void	VID_mux_build_moov_m13(VID_MUX_m13 *m, VID_BOXBUF_m13 *bb);
tern	VID_mux_discard_fps_m13(VID_MUX_m13 **mp);
tern	VID_mux_finalize_fps_m13(VID_MUX_m13 *m, VID_WALK_m13 **walk);
tern	VID_mux_fps_head_m13(VID_MUX_m13 *m);
tern	VID_mux_fps_write_m13(VID_MUX_m13 *m, si8 offset, ui1 *buf, si8 n_bytes, si8 n_items, tern placeholder);
tern	VID_mux_grow_samples_m13(VID_MUX_m13 *m);
tern	VID_mux_key_nal_m13(const VID_MUX_m13 *m, const ui1 *nal);
tern	VID_mux_latch_ps_m13(VID_MUX_m13 *m, const ui1 *nal, si8 len, tern camera);
si4	VID_mux_ps_kind_m13(const VID_MUX_m13 *m, const ui1 *nal);
tern	VID_mux_ps_sets_for_au_m13(VID_MUX_m13 *m, const ui1 *au, si8 au_bytes, const VID_MUX_PS_m13 **vps_out, const VID_MUX_PS_m13 **sps_out, const VID_MUX_PS_m13 **pps_out);
void	VID_mux_put16_m13(ui1 *p, ui4 v);
void	VID_mux_put32_m13(ui1 *p, ui4 v);
void	VID_mux_put64_m13(ui1 *p, ui8 v);
tern	VID_mux_scan_ps_in_au_m13(VID_MUX_m13 *m, const ui1 *au, si8 au_bytes, tern camera);
tern	VID_mux_test_fault_m13(void);
si8	VID_now_s_m13(void);
tern	VID_parse_range_m13(const si1 *range, si8 total, si8 *first, si8 *last);
tern	VID_parse_request_m13(si1 *head, si1 *method, si1 *path, si1 *range, tern *keep_alive);
tern	VID_query_si8_m13(const si1 *query, const si1 *key, si8 *v);
tern	VID_respond_body_m13(si4 fd, const si1 *ctype, const ui1 *body, si8 total, const si1 *range, tern head_only, tern keep_alive);
tern	VID_respond_status_m13(si4 fd, const si1 *status, si8 total, tern keep_alive);
tern	VID_send_all_m13(si4 fd, const void *buf, si8 len);
pthread_rval_m13	VID_server_accept_m13(void *arg);
pthread_rval_m13	VID_server_conn_m13(void *arg);
#if defined(LINUX_m13)
tern	VID_server_same_user_m13(si4 fd);
#endif
void	VID_sock_close_m13(si4 fd);
void	VID_thread_detach_m13(pthread_t_m13 t);
VID_WALK_m13	*VID_walk_adopted_m13(VID_CRYPT_SRC_m13 *src, si8 container_bytes);
VID_WALK_m13	*VID_walk_avi_m13(FILE_m13 *fp, si8 flen);
VID_WALK_m13	*VID_walk_avi_read_m13(VID_WALK_READ_m13 rd, void *source, si8 flen);
VID_WALK_m13	*VID_walk_bmff_m13(FILE_m13 *fp, si8 flen);
si8	VID_walk_container_end_m13(VID_WALK_READ_m13 rd, void *source, si8 flen);
si8	VID_walk_file_read_m13(void *source, si8 offset, void *buf, si8 n_bytes);



//**********************************************************************************//
//************************************  FILTER  ************************************//
//**********************************************************************************//

// ATTRIBUTION
//
// Some of the filter code was adapted from Matlab functions (MathWorks, Inc).
// www.mathworks.com
//
// The c code herein was written entirely from scratch.


// Constants
#define FILT_LOWPASS_TYPE_m13				1
#define FILT_BANDPASS_TYPE_m13				2
#define FILT_HIGHPASS_TYPE_m13				3
#define FILT_BANDSTOP_TYPE_m13				4
#define FILT_TYPE_DEFAULT_m13				FILT_LOWPASS_TYPE_m13
#define FILT_ORDER_DEFAULT_m13				5
#define FILT_PAD_SAMPLES_PER_POLE_m13			3 // minimum == 3
#define FILT_MAX_ORDER_m13				10
#define FILT_SOS_MAX_SECTIONS_m13			FILT_MAX_ORDER_m13 // bandpass / bandstop of order N: N sections
#define FILT_SOS_POLE_TOLERANCE_m13		((sf8) 1.0e-4) // pole shift from coefficient rounding over the pole distance from z = +/-1: above it, the design is refused
#define FILT_FILTFILT_TOLERANCE_DEFAULT_m13		((sf8) 0.5 / (sf8) 2147483648.0) // streaming filtfilt: anticausal truncation < 0.5 LSB at full-scale si4; looser trades guarantee for latency
#define FILT_BAD_FILTER_m13				-1
#define FILT_BAD_DATA_m13				-2
#define FILT_EPS_SF8_m13				((sf8) 2.22045e-16)
#define FILT_RADIX_m13					((sf8) 2.0)
#define FILT_LINE_NOISE_HARMONICS_DEFAULT_m13		10 // smoothing cutoff = this * line_freq; ABOVE the 5th-harmonic max on purpose (filtfilt knee would attenuate it)
#define FILT_LINE_NOISE_MIN_SAMPS_PER_CYCLE_m13		40 // below this many samples/cycle, upsample for template resolution (not to make samps/cycle integer)
#define FILT_LINE_NOISE_UPSAMPLE_CUTOFF_FRACTION_m13	((sf8) 0.95) // upsampler anti-image lowpass cutoff, fraction of the ORIGINAL Nyquist: as high as practical
// FILT_line_noise_m13() score NULL FLOOR: the median template holds residual even with no mains. MEASURED:
// floor = this / sqrt(cycles_per_template), flat over cycles 15..480, independent of spectral slope.
// Re-fit with dev/claude_tests/lnf_floor_test.c if the template or band-split logic changes.
#define FILT_LINE_NOISE_NULL_COEF_m13			((sf8) 1.136)
// FILT_line_noise_m13() minimum cycles (~60 per 1 s block at any rate); fewer: floor > ~0.3, score meaningless.
// Short blocks lose precision, not validity; the template window is clamped to the cycles the block holds.
#define FILT_LINE_NOISE_MIN_CYCLES_m13			15
// FILT_line_noise_estimate_m13(): differential cycle-lag autocorrelation isolates mains power. COMB_FACTOR is
// profile-dependent (1/k harmonics). NULL_FLOOR/GAIN/GAMMA = CALIBRATION MAP to the true score, FITTED ON REAL DATA
// (dev/claude_tests/lnf_est_calib.c; reads HIGH on synthetic): re-fit if the estimator or true score changes.
#define FILT_LINE_NOISE_EST_COMB_FACTOR_m13		((sf8) 1.128)
#define FILT_LINE_NOISE_EST_NULL_FLOOR_m13		((sf8) 0.150)
#define FILT_LINE_NOISE_EST_GAIN_m13			((sf8) 1.600)
#define FILT_LINE_NOISE_EST_GAMMA_m13			((sf8) 0.640)
#define FILT_LINE_NOISE_EST_MAX_CYCLE_MULT_m13		8
#define FILT_ANTIALIAS_FREQ_DIVISOR_DEFAULT_m13		((sf8) 4.0)
#define FILT_NFF_BUFFERS_m13				4
// FILT_VDS_TEMPLATE_*_PS, FILT_VDS_MIN_SAMPS_PER_CYCLE & FILT_VDS_MEDIAN_DECIM_WINDOW are gone: the VDS template
// no longer filters (CMP_VDS_generate_template_m13()); the exact FILT_quantfilt_m13() median is affordable (measured).

// Quantfilt Tail Options
#define FILT_TRUNCATE_m13			1
#define FILT_EXTRAPOLATE_m13			2
#define FILT_ZEROPAD_m13			3
#define FILT_DEFAULT_TAIL_OPTION_CODE_m13	FILT_TRUNCATE_m13

// Macros
#define FILT_ABS_m13(x)				( (x) >= ((sf8) 0.0) ? (x) : (-x) )
#define FILT_SIGN_m13(x, y)			( (y) >= ((sf8) 0.0) ? FILT_ABS_m13(x) : -FILT_ABS_m13(x) ) // y = abs(x)
#define FILT_POLES_m13(order, cutoffs)		( order * cutoffs )
#define FILT_FILT_PAD_SAMPLES_m13(poles)	( poles * FILT_PAD_SAMPLES_PER_POLE_m13 * 2 )
#define FILT_OFFSET_ORIG_DATA_m13(filtps)	( filtps->filt_data + (filtps->n_poles * FILT_PAD_SAMPLES_PER_POLE_m13) )

// Typedefs & Structs
typedef struct FILTPS_m13 {
	ui4	behavior;
	tern	freeable; // TRUE: library's to free (FILT_init_m13() heap); embedded/static instances stay UNKNOWN
	si4	order;
	si4	n_poles; // n_poles == order * n_cutoffs
	si4	type;
	sf8	sampling_frequency;
	si8	data_length;
	sf8	cutoffs[2];
	sf8	*numerators; // entries == n_poles + 1
	sf8	*denominators; // entries == n_poles + 1
	sf8	*initial_conditions; // entries == n_poles
	sf8	*orig_data;
	sf8	*filt_data;
	sf8	*buffer;
} FILTPS_m13;

typedef struct {
	sf8	real;
	sf8	imag;
} FILT_COMPLEX_m13;

// Butterworth filter as second-order sections (accurate at low cutoffs)
typedef struct {
	si4	order;
	si4	type;
	si4	n_poles; // order * n_cutoffs
	si4	n_sections;
	sf8	sampling_frequency;
	sf8	cutoffs[2];
	sf8	b[FILT_SOS_MAX_SECTIONS_m13][3]; // numerators
	sf8	a[FILT_SOS_MAX_SECTIONS_m13][3]; // denominators (a[k][0] == 1)
	sf8	zi[FILT_SOS_MAX_SECTIONS_m13][2]; // steady state, unit input (direct form II transposed)
	sf8	dc_gain;
} FILT_SOS_m13;
#define FILT_SOS_BUF_LEN_m13(sos, n)		((n) + ((si8) 2 * (sos)->n_poles * FILT_PAD_SAMPLES_PER_POLE_m13)) // FILT_sos_filtfilt_m13() buffer

typedef struct FILT_NODE_STRUCT {
	sf8				val;
	struct FILT_NODE_STRUCT		*prev, *next;
} FILT_NODE_m13;

typedef struct FILT_LN_CACHE_m13 {  // per-channel reusable state for FILT_line_noise_m13(): reuse unless a design parameter changed; zeroed = empty
	CMP_BUFFERS_m13			*bufs; // main-path work buffers (CMP_allocate_buffers_m13 reallocates in place)
	CMP_BUFFERS_m13			*up_bufs; // upsample-branch buffers (low-rate channels only)
	FILTPS_m13			*low_filtps; // pass-below-line/2 lowpass
	FILTPS_m13			*smooth_filtps; // template-smoothing lowpass
	FILTPS_m13			*up_filtps; // upsample anti-image lowpass
	FILT_NODE_m13			*qf_nodes; // quantfilt node buffer
	si8				qf_nodes_len; // elements allocated
	struct FILT_LN_CACHE_m13	*up_cache; // the recursion level's own cache (upsample branch re-enters at up_freq)
} FILT_LN_CACHE_m13;


typedef struct {
	sf8		quantile; // this entry's quantile
	sf8		low_val_q, high_val_q; // steady-state interpolation weights
	sf8		val; // the latest output
	FILT_NODE_m13	*node; // node at the low quantile position (maintained incrementally; NULL for the list ends: quantile 0 or 1)
	si4		out_idx; // place in the caller's quantile list
	si4		end; // -1: quantile 0 (the first node), 1: quantile 1 (the last), 0: tracked
} FILT_QUANTILE_m13;

typedef struct {
	// pure sliding-window machinery, NO caller buffers. Single-thread by contract.
	// NOT memcpy-relocatable (list points into by-value sentinels): use by pointer, never move by copy.
	si8			span, oldest_idx;
	si8			in_idx; // head: samples added so far (span once primed for mid)
	si4			n_quantiles;
	FILT_QUANTILE_m13	*q; // n_quantiles entries in quantile order (the tracked nodes are in list order); &q1 when n_quantiles == 1
	FILT_QUANTILE_m13	*q0; // the caller's first quantile's entry
	FILT_QUANTILE_m13	q1;
	FILT_NODE_m13		*nodes; // span + 1 entries (the + 1 is the empty spare that receives each incoming sample)
	FILT_NODE_m13		head, tail; // list sentinels (-DBL_MAX / DBL_MAX)
	FILT_NODE_m13		*oldest_node; // next node to evict (rotates through the circular node buffer)
	FILT_NODE_m13		*new_node, *prev_new_node; // empty spare & last insertion (insertion search seed)
	sf8			prev_new_val;
	tern			freeable; // TRUE: library's to free (FILT_quantfilt_head_init_m13()); FILT_quantfilt_free_m13() frees it
} QUANTFILT_DATA_m13;


// Prototypes
tern	FILT_balance_m13(sf8 **a, si4 poles);
si4	FILT_butter_m13(FILTPS_m13 *filtps);
void	FILT_complex_div_m13(FILT_COMPLEX_m13 *a, FILT_COMPLEX_m13 *b, FILT_COMPLEX_m13 *quotient);
void	FILT_complex_exp_m13(FILT_COMPLEX_m13 *exponent, FILT_COMPLEX_m13 *ans);
void	FILT_complex_mult_m13(FILT_COMPLEX_m13 *a, FILT_COMPLEX_m13 *b, FILT_COMPLEX_m13 *product);
tern	FILT_elmhes_m13(sf8 **a, si4 poles);
si4	FILT_filtfilt_m13(FILTPS_m13 *filtps);
tern	FILT_free_CPS_m13(CPS_m13 *cps, tern free_orig_data, tern free_filt_data, tern free_buffer);
tern	FILT_free_m13(FILTPS_m13 **filtps_ptr, tern free_orig_data, tern free_filt_data, tern free_buffer);
FILTPS_m13 *FILT_init_m13(si4 order, si4 type, sf8 samp_freq, si8 data_len, tern alloc_orig_data, tern alloc_filt_data, tern alloc_buffer, ui4 behavior_on_fail, sf8 cutoff_1, ...);
tern	FILT_generate_initial_conditions_m13(FILTPS_m13 *filtps);
tern	FILT_hqr_m13(sf8 **a, si4 poles, FILT_COMPLEX_m13 *eigs);
tern	FILT_invert_matrix_m13(sf8 **a, sf8 **inv_a, si4 order);
sf8	FILT_line_noise_m13(sf8 *y, sf8 *fy, si8 len, sf8 samp_freq, sf8 line_freq, si8 cycles_per_template, tern calculate_score, tern fast_mode, FILT_LN_CACHE_m13 *cache); // cache NULL = build & free everything per call (one-off callers)
sf8	FILT_line_noise_estimate_m13(si4 *data, si8 len, sf8 samp_freq, sf8 line_freq, CMP_BUFFERS_m13 *est_buffers);
void	FILT_mat_mult_m13(void *a, void *b, void *product, si4 outer_dim1, si4 inner_dim, si4 outer_dim2);
sf8	*FILT_moving_average_m13(sf8 *x, sf8 *ax, si8 len, si8 span, si1 tail_option_code);
sf8	*FILT_noise_floor_m13(sf8 *data, sf8 *filt_data, si8 data_len, sf8 rel_thresh, sf8 abs_thresh, CMP_BUFFERS_m13 *nff_buffers);
sf8	*FILT_quantfilt_m13(sf8 *x, sf8 *qx, si8 len, sf8 quantile, si8 span, si4 tail_option_code, ...); // varargs(tail_option_code negative): FILT_NODE_m13 *nodes (span + 1 entries, uninitialized OK; not freed)
									// Note: tail_option_code must be si4 (not si1): va_start() on a promoted parameter is undefined behavior
sf8	*FILT_quantfilt_k_m13(sf8 *x, sf8 *qx, si8 len, const sf8 *quantiles, si4 n_quantiles, si8 span, si4 tail_option_code, ...); // quantiles in [0, 1] (n >= 1, any order); PLANAR output (j's at qx + j * len); varargs as FILT_quantfilt_m13()
// Real-time sliding quantiles (split form, edges == FILT_TRUNCATE_m13): head primes the first window,
// mid is one in / one out (lag span / 2), tail flushes the right edge (qd reusable via head).
// to the full function; _k forms take the caller's fixed quantile set, PLANAR output
QUANTFILT_DATA_m13	*FILT_quantfilt_head_m13(QUANTFILT_DATA_m13 *qd, const sf8 *x, sf8 *qx, si8 span, sf8 quantile); // consumes x[0..span); writes (span + 1) / 2 outputs to qx; qd allocated if NULL; NULL on failure
QUANTFILT_DATA_m13	*FILT_quantfilt_head_k_m13(QUANTFILT_DATA_m13 *qd, const sf8 *x, sf8 *qx, si8 span, const sf8 *quantiles, si4 n_quantiles); // as head, (span + 1) / 2 outputs per quantile, planar
QUANTFILT_DATA_m13	*FILT_quantfilt_head_init_m13(QUANTFILT_DATA_m13 *qd, si8 span, const sf8 *quantiles, si4 n_quantiles); // starts a head fed by head_add; qd allocated if NULL; returns qd (NULL on failure)
tern	FILT_quantfilt_head_add_m13(QUANTFILT_DATA_m13 *qd, sf8 new_val, sf8 *q_vals); // one head sample in; TRUE_m13: q_vals (may be NULL) = next outputs; primed for mid after span
sf8	FILT_quantfilt_mid_m13(QUANTFILT_DATA_m13 *qd, sf8 new_val); // one sample in, one (centered, span / 2 delayed) quantile out
sf8	FILT_quantfilt_mid_k_m13(QUANTFILT_DATA_m13 *qd, sf8 new_val, sf8 *q_vals); // as mid, q_vals (n_quantiles, may be NULL) = every quantile's; returns the caller's first
si8	FILT_quantfilt_tail_m13(QUANTFILT_DATA_m13 *qd, sf8 *qx); // writes the span / 2 right-edge outputs to qx; returns the count; qd then reusable via head
si8	FILT_quantfilt_tail_k_m13(QUANTFILT_DATA_m13 *qd, sf8 *qx); // as tail, span / 2 outputs per quantile, planar; returns the count per quantile
void	FILT_quantfilt_free_m13(QUANTFILT_DATA_m13 **qd_ptr); // frees nodes, quantile entries & (if library-allocated) the structure; NULLs the caller's pointer

// Real-time zero-phase filtering (split form of FILT_filtfilt_m13()). Zero-phase IIR is ANTICAUSAL: the
// backward response is truncated at L samples (below "tolerance"); outputs lag L, tail EXACT. chunk == 1:
// one in/one out; chunk == 0 (=> L): burst every L. FILTPS is REFERENCED, not owned. Single-thread; not relocatable
typedef struct {
	FILTPS_m13	*filtps; // caller-built & caller-owned (FILT_init_m13()); only num/den/zi/n_poles read
	si8		L; // anticausal truncation length (measured from the impulse response at head time)
	si8		chunk; // emission chunk (see above)
	sf8		tolerance; // relative attenuation used to size L
	sf8		zc[FILT_MAX_ORDER_m13 * 2]; // forward filter state (direct form II transposed)
	sf8		*fwd_ring; // L + chunk forward-filtered samples (circular)
	si8		ring_len, w_idx, fill; // ring geometry: write index & current fill
	sf8		raw_tail[(FILT_MAX_ORDER_m13 * 2 * FILT_PAD_SAMPLES_PER_POLE_m13) + 1]; // last pad_len + 1 RAW samples (circular; for tail's reflection pad)
	si8		raw_idx, raw_fill;
	tern		freeable; // TRUE: library's to free (FILT_filtfilt_head_m13()); FILT_filtfilt_free_m13() frees it
} FILTFILT_DATA_m13;

FILTFILT_DATA_m13	*FILT_filtfilt_head_m13(FILTFILT_DATA_m13 *fd, FILTPS_m13 *filtps, const sf8 *x, sf8 *qx, si8 n, sf8 tolerance, si8 chunk, si8 *n_out); // x[0..n) (n >= n_poles * 3 + 1); emits ready outputs (*n_out); fd alloc'd if NULL; NULL: fail
si8	FILT_filtfilt_mid_m13(FILTFILT_DATA_m13 *fd, sf8 new_val, sf8 *qx); // one sample in; writes 0 or "chunk" outputs (L samples delayed) to qx; returns the count
si8	FILT_filtfilt_tail_m13(FILTFILT_DATA_m13 *fd, sf8 *qx); // flushes pending outputs (EXACT offline match); returns count; fd reusable via head
void	FILT_filtfilt_free_m13(FILTFILT_DATA_m13 **fd_ptr); // frees the ring & (if library-allocated) the structure; NULLs the caller's pointer
si4	FILT_sf8_sort_m13(const void *n1, const void *n2);
tern	FILT_show_processing_struct_m13(FILTPS_m13 *filt_ps);
tern	FILT_sos_design_m13(FILT_SOS_m13 *sos, si4 order, si4 type, sf8 samp_freq, sf8 cutoff_1, sf8 cutoff_2); // cutoff_2: bandpass & bandstop only; FALSE (E_FILT_m13) if it cannot be realized
tern	FILT_sos_filtfilt_m13(FILT_SOS_m13 *sos, const sf8 *x, sf8 *y, si8 n, sf8 *buf); // y may be x; buf: FILT_SOS_BUF_LEN_m13(sos, n); n > n_poles * 3
tern	FILT_unsymmeig_m13(sf8 **a, si4 poles, FILT_COMPLEX_m13 *eigs);

// Prototypes (library internal)
void	FILT_free_line_noise_cache_m13(FILT_LN_CACHE_m13 *cache);
tern	FILT_show_FILTPS_m13(FILTPS_m13 *filt_ps);

// Prototypes (library internal)
void	FILT_degenerate_design_warning_m13(FILTPS_m13 *filtps);
si8	FILT_filtfilt_feed_m13(FILTFILT_DATA_m13 *fd, sf8 new_val, sf8 *qx);
void	FILT_quantfilt_flush_m13(QUANTFILT_DATA_m13 *qd, sf8 *qx, si8 stride);
void	FILT_quantfilt_insert_m13(QUANTFILT_DATA_m13 *qd, FILT_NODE_m13 *new_node, sf8 new_val);
si4	FILT_quantfilt_q_cmp_m13(const void *a, const void *b);
QUANTFILT_DATA_m13	*FILT_quantfilt_setup_m13(QUANTFILT_DATA_m13 *qd, si8 span, const sf8 *quantiles, si4 n_quantiles, FILT_NODE_m13 *nodes, FILT_QUANTILE_m13 *q_buf);
void	FILT_quantfilt_slide_m13(QUANTFILT_DATA_m13 *qd, sf8 new_val);
void	FILT_quantfilt_walk_m13(QUANTFILT_DATA_m13 *qd, si8 n_minus_1);
FILTPS_m13	*FILT_reuse_lowpass_m13(FILTPS_m13 **cached, si4 order, sf8 samp_freq, si8 data_len, sf8 fc);



//**********************************************************************************//
//*******************************  DATA MATRIX (DM)  *******************************//
//**********************************************************************************//

//	Extent Mode (EXTMD) Flags:
//
//	DM_EXTMD_ABSOLUTE_LIMITS_m13: all samples that exist between slice is start & end (specified by either time or sample number) are returned
//		Time specified, no padding requested:
//			read session by time
//		Time specified, padding requested:
//			read session by time, discontinuous regions padded
//		Samples specified, no padding requested:
//			read session by sample numbers
//		Samples specified, padding requested:
//			NOTE: There is potential for huge discontinuities being padded in output matrix, so samples are treated as relative.
//			NOTE: If discontinuity does ocurr in the specified slice, a warning message is displayed that relative output was produced.
//			start_time = time of start sample number
//			duration = (end_sample_number - start_sample_number) / ref_chan_samp_freq;
//			end_time = start_time + duration
//			read session by time, discontinuous regions padded
//
//	DM_EXTMD_RELATIVE_LIMITS_m13: slice start is treated as absolute, slice end is treated as indication of desired slice extents as follows:
//		Time specified, no padding requested:
//			duration = (end_time - start_time)
//			start_sample_number = sample number of start time
//			end_sample_number = start_sample_number + (ref_chan_samp_freq * duration)
//			read session by sample numbers
//		Time specified, padding requested:
//			read session by time, discontinuous regions padded
//		Samples specified, no padding requested:
//			read session by sample numbers
//		Samples specified, padding requested:
//			start_time = time of start sample number
//			duration = (end_sample_number - start_sample_number) / ref_chan_samp_freq;
//			end_time = start_time + duration
//			read session by time, discontinuous regions padded
//
//	Matrix output size can be specified by sample count or resultant sampling frequency:
//	DM_EXTMD_SAMP_COUNT_m13: output sample_count specified when passing matrix
//	DM_EXTMD_SAMP_FREQ_m13: output sampling frequency specified when passing matrix ( == valid_samples / valid_time in slice - not affected by discontinuities)
//
//	These two modes are driven by to general use cases:
//	1) want matrix of this specific size (e.g. viewer window where sample count == pixel columns)
//	2) want all channels at the specified sampling frequency (e.g algorithm looking across channels)


// Flag Definitions:
#define DM_NO_FLAGS_m13				((ui8) NO_FLAGS_m13)
#define DM_TYPE_SI2_m13				((ui8) 1 << 1)
#define DM_TYPE_SI4_m13				((ui8) 1 << 2)
#define DM_TYPE_SF4_m13				((ui8) 1 << 3)
#define DM_TYPE_SF8_m13				((ui8) 1 << 4)
#define DM_TYPE_MASK_m13			( DM_TYPE_SI2_m13 | DM_TYPE_SI4_m13 | DM_TYPE_SF4_m13 | DM_TYPE_SF8_m13 )
#define DM_2D_INDEXING_m13			((ui8) 1 << 7)  // include array of pointers so that matrix[x][y] indexing is possible (expensive with large major dinensions)
#define DM_FMT_SAMPLE_MAJOR_m13			((ui8) 1 << 8)
#define DM_FMT_CHANNEL_MAJOR_m13		((ui8) 1 << 9)
#define DM_FMT_MASK_m13				( DM_FMT_SAMPLE_MAJOR_m13 | DM_FMT_CHANNEL_MAJOR_m13 )
#define DM_EXTMD_SAMP_COUNT_m13			((ui8) 1 << 12)
#define DM_EXTMD_SAMP_FREQ_m13			((ui8) 1 << 13)
#define DM_EXTMD_MASK_m13			( DM_EXTMD_SAMP_COUNT_m13 | DM_EXTMD_SAMP_FREQ_m13 )
#define DM_EXTMD_ABSOLUTE_LIMITS_m13		((ui8) 1 << 14)
#define DM_EXTMD_RELATIVE_LIMITS_m13		((ui8) 1 << 15)
#define DM_EXTMD_LIMIT_MASK_m13			( DM_EXTMD_ABSOLUTE_LIMITS_m13 | DM_EXTMD_RELATIVE_LIMITS_m13 )
#define DM_SCALE_m13				((ui8) 1 << 18)  // output multiplied by this number (unless 0 or 1)
#define DM_FILT_LOWPASS_m13			((ui8) 1 << 20)  // low cutoff == vararg 1
#define DM_FILT_HIGHPASS_m13			((ui8) 1 << 21)  // high cutoff == vararg 1
#define DM_FILT_BANDPASS_m13			((ui8) 1 << 22)  // low cutoff == vararg 1, high cutoff == vararg 2
#define DM_FILT_BANDSTOP_m13			((ui8) 1 << 23)  // low cutoff == vararg 1, high cutoff == vararg 2
#define DM_FILT_ANTIALIAS_m13			((ui8) 1 << 24)  // lowpass with high cutoff computed, no varargs
#define DM_FILT_CUTOFFS_MASK_m13		( DM_FILT_LOWPASS_m13 | DM_FILT_HIGHPASS_m13 | DM_FILT_BANDPASS_m13 | DM_FILT_BANDSTOP_m13 )
#define DM_FILT_MASK_m13			( DM_FILT_CUTOFFS_MASK_m13 | DM_FILT_ANTIALIAS_m13 )
#define DM_INTRP_LINEAR_m13			((ui8) 1 << 28)
#define DM_INTRP_MAKIMA_m13			((ui8) 1 << 29)
#define DM_INTRP_SPLINE_m13			((ui8) 1 << 30)
#define DM_INTRP_UP_MAKIMA_DN_LINEAR_m13	((ui8) 1 << 31)
#define DM_INTRP_MAKIMA_UPSAMPLE_SF_RATIO_m13	((sf8) 1.5)
#define DM_INTRP_UP_SPLINE_DN_LINEAR_m13	((ui8) 1 << 32)  // if sampling frequency ratio >= DM_INTRP_SPLINE_UPSAMPLE_SF_RATIO_m13
#define DM_INTRP_SPLINE_UPSAMPLE_SF_RATIO_m13	CMP_SPLINE_UPSAMPLE_SF_RATIO_m13 // require (out_sf / in_sf) be >= this before spline upsampling, if lower use linear (prevents unnatural spline turns)
#define DM_INTRP_BINTRP_MDPT_m13		((ui8) 1 << 33)  // binterpolate with midpoint center mode
#define DM_INTRP_BINTRP_MEAN_m13		((ui8) 1 << 34)  // binterpolate with mean center mode
#define DM_INTRP_BINTRP_MEDN_m13		((ui8) 1 << 35)  // binterpolate with median center mode
#define DM_INTRP_BINTRP_FAST_m13		((ui8) 1 << 36)  // binterpolate with fast center mode
#define DM_INTRP_BINTRP_MASK_d1			( DM_INTRP_BINTRP_MDPT_m13 | DM_INTRP_BINTRP_MEAN_m13 | DM_INTRP_BINTRP_MEDN_m13 | DM_INTRP_BINTRP_FAST_m13 )
#define DM_INTRP_MASK_m13			( DM_INTRP_LINEAR_m13 | DM_INTRP_MAKIMA_m13 | DM_INTRP_SPLINE_m13 | DM_INTRP_UP_MAKIMA_DN_LINEAR_m13 | \
						DM_INTRP_UP_SPLINE_DN_LINEAR_m13 | DM_INTRP_BINTRP_MASK_d1 )
#define DM_TRACE_RANGES_m13			((ui8) 1 << 40)  // return bin minima & maxima (equal in size, type, & format to data matrix)
#define DM_TRACE_EXTREMA_m13			((ui8) 1 << 41)  // return minima & maxima values also (minimum & maximum per channel, same type as data matrix)
#define DM_DETREND_m13				((ui8) 1 << 42)  // detrend traces (and trace range matrices if DM_TRACE_RANGES_m13 is set)
#define DM_DSCNT_CONTIG_m13			((ui8) 1 << 48)  // return contigua
#define DM_DSCNT_NAN_m13			((ui8) 1 << 49)  // fill absent samples with NaNs (locations specified in returned arrays)
#define DM_DSCNT_ZERO_m13			((ui8) 1 << 50)  // fill absent samples with zeros (locations specified in returned arrays)
#define DM_PAD_MASK_m13				( DM_DSCNT_NAN_m13 | DM_DSCNT_ZERO_m13 )
#define DM_DSCNT_MASK_m13			( DM_DSCNT_CONTIG_m13 | DM_PAD_MASK_m13 )

// Non-flag defines
#define DM_MAXIMUM_INPUT_FREQUENCY_m13		((sf8) -3.0) // value chosen to distinguish from FREQUENCY_NO_ENTRY_m13 (-1.0) & RATE_VARIABLE_m13 (-2.0)
#define DM_MAXIMUM_INPUT_COUNT_m13		((si8) -3) // value chosen to parallel DM_MAXIMUM_INPUT_FREQUENCY_m13 & not conflict with NUMBER_OF_SAMPLES_NO_ENTRY_m13 (-1)
#define DM_FILTER_ORDER_m13			4
#define DM_FILTER_DECIMATE_RATIO_m13		((sf8) 1.0e-4) // lowpass below this fc / fs: boxcar decimation first...
#define DM_FILTER_STAGE_RATIO_m13		((sf8) 1.0e-3) // ...to this fc / fs
#define DM_READ_MARGIN_SAMPLES_m13		4 // samples of the slowest channel read beyond each window end
#define DM_POSITION_FUZZ_m13			((sf8) 1.0e-6) // samples


// Note: if arrays are allocted as 2D arrays, array[0] is beginning of one dimensional array containing (channel_count * sample_count) values of specfified type
typedef struct {
	si8		channel_count;  // defines dimension of allocated matrix: updated based on active channels
	si8		sample_count;  // defines dimension of allocated matrix: if extent mode (EXTMD) == DM_EXTMD_SAMP_FREQ_m13, resultant sample count filled in
	sf8		sampling_frequency; // defines dimension of allocated matrix: if extent mode (EXTMD) == DM_EXTMD_SAMP_COUNT_m13, resultant sampling frequenc filled in
	sf8		scale_factor;  // optionally passed (can be passed in varargs), always returned
	sf8		filter_low_fc;  // optionally passed (can be passed in varargs), always returned
	sf8		filter_high_fc;  // optionally passed (can be passed in varargs), always returned
	void		*data;	  // alloced / realloced as needed (cast to type * or type **, if DM_2D_INDEXING_m13 is set)
	void		*range_minima;  // alloced / realloced as needed, present if DM_TRACE_RANGES_m13 bit is set, otherwise NULL (cast to type * or type **, if DM_2D_INDEXING_m13 is set)
	void		*range_maxima;  // alloced / realloced as needed, present if DM_TRACE_RANGES_m13 bit is set, otherwise NULL (cast to type * or type **, if DM_2D_INDEXING_m13 is set)
	void		*trace_minima;  // alloced / realloced as needed, present if DM_TRACE_EXTREMA_m13 bit is set, otherwise NULL (cast to type *)
	void		*trace_maxima;  // alloced / realloced as needed, present if DM_TRACE_EXTREMA_m13 bit is set, otherwise NULL (cast to type *)
	si4		n_contigua;
	CONTIGUON_m13	*contigua;  // sample indexes in matrix frame
 // internal processing elements
	si8		valid_sample_count;  // used with padding options
	ui8		flags;
	si8		maj_dim;
	si8		min_dim;
	si8		el_size;
	si8		data_bytes;
	si8		trace_extrema_bytes;  // capacity of trace_minima & trace_maxima, EACH: callers may lend buffers; DM replaces only if too small
	si8		n_proc_bufs;
	CMP_BUFFERS_m13	**in_bufs;
	CMP_BUFFERS_m13	**out_bufs;
	CMP_BUFFERS_m13	**mak_in_bufs;
	CMP_BUFFERS_m13	**mak_out_bufs;
	CMP_BUFFERS_m13	**spline_bufs;
	FILT_SOS_m13	**filt_sos;  // cached per-channel filters; reused while design params (order/type/freq/cutoffs) are unchanged
} DATA_MATRIX_m13;

typedef struct {  // samples with continuous timing
	si8	first; // offset in the channel's read
	si8	first_samp_num;
	si8	n;
	sf8	t_first; // us from the matrix window start
	sf8	t_step; // sample period (us), measured
	sf8	rate; // nominal
	si4	start_seg_num;
	si4	end_seg_num;
} DM_TIME_RUN_m13;

typedef struct {  // matrix columns over one reference run
	si8	col_start; // matrix frame
	si8	n_cols;
	sf8	t_col0; // us from the matrix window start
	sf8	col_period; // us, on the reference's clock
	sf8	samp_col0; // reference sample of column 0, from start_samp_num
	sf8	samp_period; // reference samples per column
	sf8	ref_rate; // reference run's nominal rate: channels at it use its sample numbers
	si8	ref_run;
	si8	i_lo; // reference run samples in window
	si8	i_hi;
	si8	start_samp_num; // reference run's first sample
	si4	start_seg_num;
	si4	end_seg_num;
} DM_COLUMN_RUN_m13;

typedef struct {
	DATA_MATRIX_m13		*dm;
	CHAN_m13		*chan;
	si8			chan_idx;
	DM_COLUMN_RUN_m13	*col_runs;
	si8			n_col_runs;
	si8			time_base; // us
} DM_CHANNEL_THREAD_INFO_m13;


// Prototypes
pthread_rval_m13	DM_channel_thread_m13(void *ptr);
tern			DM_free_matrix_m13(DATA_MATRIX_m13 **matrix, tern free_structure);  // members always freed; free_structure TRUE: free it & clear pointer, else zero it for reuse
DATA_MATRIX_m13 	*DM_get_matrix_m13(DATA_MATRIX_m13 *matrix, SESS_m13 *sess, SLICE_m13 *slice, si4 varargs, ...); // can't use tern to flag varargs (undefined behavior)
// DM_get_matrix_m13() varargs: si8 sample_count, sf8 sampling_frequency, ui8 flags, sf8 scale, sf8 fc1, sf8 fc2
//
// IMPORTANT: pass correct types for varargs - compiler cannot promote / convert to proper type because it doesn't know what they should be
//
// varargs DM_FILT_LOWPASS_m13 set: fc1 == high_cutoff
// varargs DM_FILT_HIGHPASS_m13 set: fc1 == low_cutoff
// varargs DM_FILT_BANDPASS_m13 set: fc1 == low_cutoff, fc2 == high_cutoff
// varargs DM_FILT_BANDSTOP_m13 set: fc1 == low_cutoff, fc2 == high_cutoff
tern			DM_show_flags_m13(ui8 flags);
DATA_MATRIX_m13		*DM_transpose_m13(DATA_MATRIX_m13 **in_matrix, DATA_MATRIX_m13 **out_matrix); // if *in_matrix == *out_matrix, done in place; if *out_matrix == NULL, allocated and returned
tern			DM_transpose_in_place_m13(DATA_MATRIX_m13 *matrix, void *base);
tern			DM_transpose_out_of_place_m13(DATA_MATRIX_m13 *in_matrix, DATA_MATRIX_m13 *out_matrix, void *in_base, void *out_base); // used by DM_transpose_m13(), assumes array allocation is taken care of, so use independently with care

// Prototypes (library internal)
void	DM_bin_m13(const sf8 *x, si8 m, sf8 p, sf8 h, si4 center_mode, sf8 *center, sf8 *bin_min, sf8 *bin_max, sf8 *q_buf);
void	DM_spline_m13(const sf8 *y, si8 n, sf8 *d2y, sf8 *u);
si8	DM_time_runs_m13(CHAN_m13 *chan, si8 time_base, DM_TIME_RUN_m13 **runs_p, si8 *runs_cap);



//**********************************************************************************//
//******************************  TRANSMISSION (TR)  *******************************//
//**********************************************************************************//

// Transmission Header Types
// • Type numbers 0-63 reserved for generic transmission types
// • Type numbers 64-255 used for application specific transmission types

#define TR_TYPE_GENERIC_MIN_m13					0
#define TR_TYPE_GENERIC_MAX_m13					63
#define TR_TYPE_APPLICATION_MIN_m13				64
#define TR_TYPE_APPLICATION_MAX_m13				255

// Generic Transmission Header (TH) Types
#define TR_TYPE_NO_ENTRY_m13					((ui1) 0)
#define TR_TYPE_KEEP_ALIVE_m13					((ui1) 1) // discarded if received by recv_transmission(), and waits for next transmission
#define TR_TYPE_ACK_OK_m13					((ui1) 2)
#define TR_TYPE_ACK_RETRANSMIT_m13				((ui1) 3)
#define TR_TYPE_MESSAGE_m13					((ui1) 4)
#define TR_TYPE_OPERATION_SUCCEEDED_m13				((ui1) 5)
#define TR_TYPE_OPERATION_SUCCEEDED_WITH_MESSAGE_m13		((ui1) 6)
#define TR_TYPE_OPERATION_FAILED_m13				((ui1) 7)
#define TR_TYPE_OPERATION_FAILED_WITH_WARNING_MESSAGE_m13	((ui1) 8)
#define TR_TYPE_OPERATION_FAILED_WITH_ERROR_MESSAGE_m13		((ui1) 9)
#define TR_TYPE_KEY_EXCHANGE_m13				((ui1) 10) // one half of a key exchange (TR_key_exchange_m13()): never encrypted

// Header Message Type Aliases (shorter :)
#define TR_ERROR_TYPE_m13	TR_TYPE_OPERATION_FAILED_WITH_ERROR_MESSAGE_m13
#define TR_WARNING_TYPE_m13	TR_TYPE_OPERATION_FAILED_WITH_WARNING_MESSAGE_m13
#define TR_SUCCESS_TYPE_m13	TR_TYPE_OPERATION_SUCCEEDED_WITH_MESSAGE_m13
#define TR_MESSAGE_TYPE_m13	TR_TYPE_MESSAGE_m13

// Transmission Error Codes (not enum so can make si8s)
#define TR_E_NONE_m13			((si8) E_NONE_m13) // zero (0)
#define TR_E_GEN_m13			((si8) FALSE_m13) // unknown or unspecified error
#define TR_E_SOCK_FAILED_m13		((si8) -2)
#define TR_E_SOCK_OPEN_m13		((si8) -3)
#define TR_E_SOCK_CLOSED_m13		((si8) -4)
#define TR_E_SOCK_TIMED_OUT_m13		((si8) -5)
#define TR_E_DATA_m13			((si8) -6)
#define TR_E_ID_m13			((si8) -7)
#define TR_E_TRANS_FAILED_m13		((si8) -8)
#define TR_E_CRC_m13			((si8) -9)
#define TR_E_ACK_m13			((si8) -10)
#define TR_E_SIZE_m13			((si8) -11)  // a transmission larger than this endpoint allows (refused before any allocation)
#define TR_E_KEY_m13			((si8) -12)  // encrypted transmission this endpoint will not or cannot decrypt (peer key refused, or no key)
#define TR_E_VERSION_m13		((si8) -13)  // the peer's transmission header is another TR version (TR_VERSION_m13 only): the peer needs an update
#define TR_E_AUTH_m13			((si8) -14)  // the peer's signature was required (require_peer_signature) & its half had none valid by a trusted key
#define TR_E_MAC_m13			((si8) -15)  // an encrypted transmission failed authentication (its MAC): altered, or not under this session's keys
#define TR_E_REPLAY_m13			((si8) -16)  // a one-shot transmission seen before, or outside the time window (TR_ONE_SHOT_WINDOW_SECS_m13)

// Transmission Error Strings
#define	TR_E_NONE_STR_m13		"no error"
#define	TR_E_GEN_STR_m13		"unspecified transmission error"
#define TR_E_SOCK_FAILED_STR_m13	"socket failed"
#define TR_E_SOCK_OPEN_STR_m13		"could not open socket"
#define TR_E_SOCK_CLOSED_STR_m13	"socket closed"
#define TR_E_SOCK_TIMED_OUT_STR_m13	"socket timed out"
#define TR_E_DATA_STR_m13		"no data available"
#define TR_E_ID_STR_m13			"transmission ID mismatch"
#define TR_E_TRANS_FAILED_STR_m13	"transmission failed"
#define TR_E_CRC_STR_m13		"checksum mismatch"
#define TR_E_ACK_STR_m13		"no acknowlegment"
#define TR_E_SIZE_STR_m13		"transmission size refused"
#define TR_E_KEY_STR_m13		"encryption key refused or missing"
#define TR_E_VERSION_STR_m13		"peer's transmission version not supported (update needed)"
#define TR_E_AUTH_STR_m13		"peer not verified (no valid signature by a trusted key)"
#define TR_E_MAC_STR_m13		"transmission failed authentication"
#define TR_E_REPLAY_STR_m13		"transmission replayed or out of time"

// Transmission Error Tags
#define	TR_E_NONE_TAG_m13		"TR_E_NONE"
#define	TR_E_GEN_TAG_m13		"TR_E_GEN"
#define TR_E_SOCK_FAILED_TAG_m13	"TR_E_SOCK_FAILED"
#define TR_E_SOCK_OPEN_TAG_m13		"TR_E_SOCK_OPEN"
#define TR_E_SOCK_CLOSED_TAG_m13	"TR_E_SOCK_CLOSED"
#define TR_E_SOCK_TIMED_OUT_TAG_m13	"TR_E_SOCK_TIMED_OUT"
#define TR_E_DATA_TAG_m13		"TR_E_DATA"
#define TR_E_ID_TAG_m13			"TR_E_ID"
#define TR_E_TRANS_FAILED_TAG_m13	"TR_E_TRANS_FAILED"
#define TR_E_CRC_TAG_m13		"TR_E_CRC"
#define TR_E_ACK_TAG_m13		"TR_E_ACK"
#define TR_E_KEY_TAG_m13		"TR_E_KEY"
#define TR_E_VERSION_TAG_m13		"TR_E_VERSION"
#define TR_E_AUTH_TAG_m13		"TR_E_AUTH"
#define TR_E_MAC_TAG_m13		"TR_E_MAC"
#define TR_E_REPLAY_TAG_m13		"TR_E_REPLAY"

// Transmission Flags
#define TR_FLAGS_DEFAULT_m13		((ui2) 0)
#define TR_FLAGS_BIG_ENDIAN_m13		((ui2) 1) // Bit 0 (LITTLE_ENDIAN == 0, BIG_ENDIAN == 1)
#define TR_FLAGS_UDP_m13		((ui2) 1 << 1) // Bit 1 (TCP == 0, UDP == 1)
#define TR_FLAGS_ENCRYPT_m13		((ui2) 1 << 2) // Bit 2: AES-256-CTR (nonce = transmission number) + TR_MAC_BYTES_m13 HMAC-SHA-256 trailer
#define TR_FLAGS_INCLUDE_KEY_m13	((ui2) 1 << 3) // Bit 3 RESERVED (removed sender-supplied key): such a transmission is refused (TR_E_KEY_m13)
#define TR_FLAGS_CLOSE_m13		((ui2) 1 << 4) // Bit 4 (close socket after send/recv)
#define TR_FLAGS_ACKNOWLEDGE_m13	((ui2) 1 << 5) // Bit 5 (UDP: receiver acknowledges: OK, or the missing parts, which the sender resends)
#define TR_FLAGS_CRC_m13		((ui2) 1 << 6) // Bit 6 (each packet carries a CRC of its own bytes - the crc field excepted - in its header's crc field)
#define TR_FLAGS_NO_DESTRUCT_m13	((ui2) 1 << 7) // Bit 7 (set if local memory should not be altered - applies to encrpyted transmissions & transmissions that exceed TR_MTU_BYTES_m13)
#define TR_FLAGS_TO_FILE_m13		((ui2) 1 << 8) // Bit 8 (set if received data should go to a file rather than buffer - pseudo FTP)
#define TR_FLAGS_ONE_SHOT_m13		((ui2) 1 << 9) // Bit 9: encrypted, no session: data begins with the one-shot preamble; set by the send

// Encryption (TR version 3): session keys from a key exchange (TR_key_exchange_m13(): X25519 + ML-KEM-768,
// confirmation both ways) or a one-shot (to the receiver's static keys)
#define TR_KEY_BYTES_m13			32  // AES-256 & HMAC keys
#define TR_MAC_BYTES_m13			32  // encrypted transmission's trailer (in transmission_bytes on the wire, not in what receive returns)
#define TR_EXCHANGE_LABEL_m13			"MED TR3 exchange"  // (16 bytes, no terminal zero, first in every signed message)
#define TR_ONE_SHOT_LABEL_m13			"MED TR3 one-shot"
#define TR_KEY_LABEL_ENC_I_R_m13		"MED TR3 enc I>R"  // the keys' expand labels (each || 0x01): I the initiator, R the responder
#define TR_KEY_LABEL_MAC_I_R_m13		"MED TR3 mac I>R"
#define TR_KEY_LABEL_ENC_R_I_m13		"MED TR3 enc R>I"
#define TR_KEY_LABEL_MAC_R_I_m13		"MED TR3 mac R>I"
#define TR_KEY_LABEL_CONFIRM_I_m13		"MED TR3 confirm I"
#define TR_KEY_LABEL_CONFIRM_R_m13		"MED TR3 confirm R"
#define TR_KEX_X25519_MLKEM768_m13		((ui2) 1)  // the key exchange algorithm (any other refused)
#define TR_SIG_NONE_m13				((ui2) 0)
#define TR_SIG_HYBRID_m13			((ui2) 2)  // Ed25519 + ML-DSA-65 (HSIG, purpose "transcript")
#define TR_MLKEM_EK_IN_SK_OFFSET_m13		1152  // an ML-KEM-768 secret key holds its encapsulation key here (FIPS 203)
// key exchange message (TR_TYPE_KEY_EXCHANGE_m13 data; subtype 1 initiator's half, 2 responder's half & confirmation,
// 3 initiator's confirmation). A half: fields below, credential, hybrid signature (zeros if unsigned)
#define TR_EXCHANGE_HALF_VERSION_m13		((ui1) 3)  // (a half of another version is refused - TR_E_VERSION_m13)
#define TR_EXCHANGE_SUBTYPE_INITIATOR_m13	((ui1) 1)
#define TR_EXCHANGE_SUBTYPE_RESPONDER_m13	((ui1) 2)
#define TR_EXCHANGE_SUBTYPE_CONFIRM_m13		((ui1) 3)
#define TR_EXCHANGE_ROLE_INITIATOR_m13		((ui1) 1)
#define TR_EXCHANGE_ROLE_RESPONDER_m13		((ui1) 2)
#define TR_EXCHANGE_VERSION_OFFSET_m13		0  // ui1
#define TR_EXCHANGE_FLAGS_OFFSET_m13		1  // ui1
#define TR_EXCHANGE_SIGNED_m13			((ui1) 1)  // (flags) signed: the signer's keys & signature are set
#define TR_EXCHANGE_ROLE_OFFSET_m13		2  // ui1 (TR_EXCHANGE_ROLE_*)
#define TR_EXCHANGE_KEX_OFFSET_m13		4  // ui2 (TR_KEX_*)
#define TR_EXCHANGE_SIG_OFFSET_m13		6  // ui2 (TR_SIG_*)
#define TR_EXCHANGE_PUBLIC_KEY_OFFSET_m13	8  // ui1[32]: a fresh X25519 public key
#define TR_EXCHANGE_NONCE_OFFSET_m13		40  // ui1[32]: random
#define TR_EXCHANGE_NONCE_BYTES_m13		32
#define TR_EXCHANGE_KEM_OFFSET_m13		72  // ui1[1184]: initiator's fresh ML-KEM-768 encapsulation key; responder's ciphertext (1088) & zeros
#define TR_EXCHANGE_KEM_BYTES_m13		MLKEM_PUBLIC_KEY_BYTES_m13
#define TR_EXCHANGE_SIGNER_OFFSET_m13		1256  // ui1[32]: the signer's Ed25519 public key (zeros: unsigned)
#define TR_EXCHANGE_SIGNER_MLDSA_OFFSET_m13	1288  // ui1[1952]: the signer's ML-DSA-65 public key
#define TR_EXCHANGE_CREDENTIAL_BYTES_OFFSET_m13	3240  // ui4: the credential's bytes (0: none)
#define TR_EXCHANGE_CREDENTIAL_OFFSET_m13	3248  // ui1[]: the credential (TR_INFO_m13.credential), then the signature
#define TR_EXCHANGE_HALF_BYTES_m13		TR_EXCHANGE_CREDENTIAL_OFFSET_m13  // a half before its credential
#define TR_CONFIRM_BYTES_m13			32  // a key confirmation: HMAC-SHA-256
#define TR_CREDENTIAL_MAX_BYTES_m13		16384  // a credential's bytes at most (a licence version 2 is 11120)
#define TR_EXCHANGE_MAX_BYTES_m13		(TR_EXCHANGE_CREDENTIAL_OFFSET_m13 + TR_CREDENTIAL_MAX_BYTES_m13 + HSIG_SIGNATURE_BYTES_m13 + TR_CONFIRM_BYTES_m13)  // an exchange message, at most
#define TR_EXCHANGE_SIGNED_MAX_BYTES_m13	(16 + 4 + SHA_HASH_BYTES_m13 + TR_EXCHANGE_CREDENTIAL_OFFSET_m13 + TR_CREDENTIAL_MAX_BYTES_m13)  // what a half's signature covers, at most
// a one-shot transmission's preamble (the first data bytes: MAC'd, not encrypted)
#define TR_ONE_SHOT_PUBLIC_KEY_OFFSET_m13	0  // ui1[32]: the sender's fresh X25519 public key
#define TR_ONE_SHOT_KEM_OFFSET_m13		32  // ui1[1088]: the ML-KEM-768 ciphertext to the receiver's static key
#define TR_ONE_SHOT_ID_OFFSET_m13		1120  // ui1[16]: random (remembered by the receiver for the window)
#define TR_ONE_SHOT_ID_BYTES_m13		16
#define TR_ONE_SHOT_TIME_OFFSET_m13		1136  // si8: the sender's clock (uutc)
#define TR_ONE_SHOT_SIGNER_OFFSET_m13		1144  // ui1[32]: the signer's Ed25519 public key (zeros: unsigned)
#define TR_ONE_SHOT_SIGNER_MLDSA_OFFSET_m13	1176  // ui1[1952]
#define TR_ONE_SHOT_SIGNATURE_OFFSET_m13	3128  // ui1[3373]: the hybrid signature over the label, the ID code & the preamble before it (zeros: unsigned)
#define TR_ONE_SHOT_PREAMBLE_BYTES_m13		6504  // (3128 + 3373, padded to 8)
#define TR_ONE_SHOT_WINDOW_SECS_m13		60  // a one-shot older or newer than this (receiver's clock) is refused; within it, an id seen before is a replay
#define TR_ONE_SHOT_SEEN_m13			1024  // one-shot ids remembered (process-wide); when full of live ids a new one-shot is refused (fails closed)
#define TR_TRUSTED_PEER_KEYS_m13		16  // hybrid public keys the TR trusted peer list holds (TR_add_trusted_peer_key_m13())

// TR Defaults
#define TR_VERSION_m13			((ui1) 3) // header version this library speaks (another version refused: TR_E_VERSION_m13)
#define TR_VERSION_DEFAULT_m13		TR_VERSION_m13
#define TR_TYPE_DEFAULT_m13		TR_TYPE_NO_ENTRY_m13
#define TR_ID_CODE_NO_ENTRY_m13		0 // ui4
#define TR_ID_CODE_DEFAULT		TR_ID_CODE_NO_ENTRY_m13

// Transmission Message
#define TR_MESSAGE_HDR_BYTES_m13			16
#define TR_MESSAGE_HDR_TIME_OFFSET_m13			0 // si8
#define TR_MESSAGE_HDR_NO_ENTRY_m13			TIME_NO_ENTRY_m13
#define TR_MESSAGE_HDR_MESSAGE_BYTES_OFFSET_m13		8 // si8
#define TR_MESSAGE_HDR_MESSAGE_BYTES_NO_ENTRY_m13	0

// Transmission Header (TH) Format Constants
#define TR_HDR_BYTES_m13				((si8) 40)  // version 2 (version 1: 32, no transmission number)
#define TR_HDR_COMMON_BYTES_m13				((si8) 16)  // the header bytes every TR version shares (crc, packet bytes, flags, ID code, type, subtype, version)
#define TR_MAX_TRANSMISSION_BYTES_m13	((si8) 1 << 36)  // ceiling on a transmission's CLAIMED size (64 GiB); endpoints set smaller via max_transmission_bytes
#define TR_CRC_OFFSET_m13				0		  // ui4
#define TR_PACKET_BYTES_OFFSET_m13			4		  // ui2
#define TR_FLAGS_OFFSET_m13				6	  // ui2
#define TR_ID_STRING_OFFSET_m13				8	  // ascii[4]
#define TR_ID_CODE_OFFSET_m13				TR_ID_STRING_OFFSET_m13  // ui4
// TR_ID_CODE_NO_ENTRY_m13 defined above
#define TR_TYPE_OFFSET_m13				13	  // ui1
#define TR_SUBTYPE_OFFSET_m13				14	  // ui1
#define TR_VERSION_OFFSET_m13				15	  // ui1
#define TR_VERSION_NO_ENTRY_m13				0
#define TR_TRANSMISSION_BYTES_OFFSET_m13		16		  // ui8
#define TR_TRANSMISSION_BYTES_NO_ENTRY_m13		0
#define TR_OFFSET_OFFSET_m13				24		  // ui8
#define TR_TRANSMISSION_NUMBER_OFFSET_m13		32		  // ui8
#define TR_TRANSMISSION_NUMBER_NO_ENTRY_m13		0

// Transmission Info Modes [set by TR_send_transmission_m13() & TR_recv_transmission_m13(), used by TR_close_transmission_m13()]
// indicates whether last transmission was a send or receive
#define TR_MODE_NONE_m13		0
#define TR_MODE_SEND_m13		1
#define TR_MODE_RECV_m13		2
#define TR_MODE_FORCE_CLOSE_m13		3 // set to force close a (TCP) socket

// Miscellaneous
#define TR_INET_MSS_BYTES_m13		1376	// highest multiple of 16, that stays below internet standard frame size (1500) minus [40 (TR header) + 40 (TCP/IP header)
						// + some extra (possible intermediary protocols like GRE, IPsec, PPPoE, or SNAP that may be in the route)]
#define TR_LO_MSS_BYTES_m13		65440 // highest multiple of 16, that stays below backplane (loopback) standard frame size (65535) minus [40 (TR header) + 40 (TCP/IP header)])
#define TR_PORT_STRLEN_m13		8
#define TR_TIMEOUT_NEVER_m13		((sf4) 0.0)
#define TR_PORT_ANY_m13			0 // system assigned port
#define TR_IFACE_ANY_m13		((void *) 0) // all interfaces
#define TR_IFACE_DFLT_m13		"" // default internet interface
#define TR_RETRANSMIT_ATTEMPTS_m13	3 // UDP acknowledged: resend rounds (sender) & ask rounds (receiver)
#define TR_ACK_WAIT_m13			((sf4) 2.0) // UDP acknowledged: seconds the sender waits for an answer each round
#define TR_ACK_QUIET_m13		((sf4) 0.25) // UDP acknowledged: seconds with no packet before the receiver asks for what it is missing
#define TR_ACK_MAX_RANGES_m13		64 // UDP acknowledged: missing ranges per answer (16 bytes each; rest next round)
#define TR_RECV_MAX_RANGES_m13		((si8) 65536) // UDP: separate pieces a transmission may arrive in before it is refused (each 16 bytes of the received-map)
#define TR_DEFAULT_MAX_TRANSMISSION_BYTES_m13	((si8) 64 << 20) // receive cap when the endpoint sets none (0): 64 MiB; endpoints moving more set their own
#define TR_CONNECT_MAX_ADDRESSES_m13	8 // a name's addresses a connect tries, in the resolver's order
#ifdef WINDOWS_m13
	#ifndef SIO_UDP_CONNRESET
		#define SIO_UDP_CONNRESET	((DWORD) 0x9800000C) // (mstcpip.h: _WSAIOW(IOC_VENDOR, 12))
	#endif
#endif


// Typedefs
typedef struct {
	ui4	crc;
	ui2	packet_bytes; // bytes in this packet (including header)
	ui2	flags;
	union {
		struct {
			si1	ID_string[TYPE_BYTES_m13]; // transmission ID is typically application specific
			ui1	type; // transmission type (general [0-63] or transmission ID specific [64-255])
			ui1	subtype; // rarely used
			ui1	version; // transmission header version
		};
		struct {
			ui4	ID_code; // transmission ID is typically application specific
			ui4	combined_check; // use to to check [terminal zero of ID_string, type, subtype, version] as a ui4
		};
	};
	si8	transmission_bytes; // full size of tramsmitted data in bytes (*** does not include header ***)
	si8	offset; // offset (in bytes) of packet data into full data (*** does not include header ***)
	ui8	transmission_number; // per direction, from 1, +1 per transmission; a resent packet keeps it
} TR_HDR_m13;

// transmission header layout (compile-time; see LAYOUT_*_m13 note)
LAYOUT_SIZE_m13(TR_HDR_m13, TR_HDR_BYTES_m13);
LAYOUT_FIELD_m13(TR_HDR_m13, crc, 0);
LAYOUT_FIELD_m13(TR_HDR_m13, packet_bytes, 4);
LAYOUT_FIELD_m13(TR_HDR_m13, flags, 6);
LAYOUT_FIELD_m13(TR_HDR_m13, ID_string, 8);
LAYOUT_FIELD_m13(TR_HDR_m13, ID_code, 8);
LAYOUT_FIELD_m13(TR_HDR_m13, type, 13);
LAYOUT_FIELD_m13(TR_HDR_m13, subtype, 14);
LAYOUT_FIELD_m13(TR_HDR_m13, version, 15);
LAYOUT_FIELD_m13(TR_HDR_m13, combined_check, 12);
LAYOUT_FIELD_m13(TR_HDR_m13, transmission_bytes, 16);
LAYOUT_FIELD_m13(TR_HDR_m13, offset, 24);
LAYOUT_FIELD_m13(TR_HDR_m13, transmission_number, 32);

typedef tern	(*TR_CREDENTIAL_VERIFIER_m13)(const ui1 *credential, si8 credential_bytes, const ui1 *signer_public_key, const ui1 *signer_mldsa_public_key, void *verifier_data);  // peer credential: TRUE_m13 it vouches for the hybrid key that signed the peer's half

typedef struct {
	union {
		ui1		*buffer; // used internally, first portion is the transmission header
		TR_HDR_m13	*header;
	};
	si8	buffer_bytes; // bytes available for data (actual allocation also includes room for header)
	ui1	*data; // buffer + TR_HDR_BYTES_m13
	ui1	mode; // TR_MODE_SEND_m13, TR_MODE_RECV_m13, TR_MODE_NONE_m13 (needed to properly close TCP sockets)
	si4	sock_fd;
	si4	sock_family; // AF_INET or AF_INET6 of the current socket (runtime only, not persisted); 0 (AF_UNSPEC) == none yet
	si1	dest_addr[INET6_ADDRSTRLEN]; // INET6_ADDRSTRLEN == 46 (this can be an IP address string or or a domain name [< 46 characters])
	ui2	dest_port;
	si1	iface_addr[INET6_ADDRSTRLEN]; // zero-length string for any default internet interface
	ui2	iface_port;
	sf4	timeout; // seconds
	ui2	mss; // maximum segment size (max bytes of data per packet [*** does not include header ***]) (typically multiple of 16, must be at least multiple of 8 for library)
	tern	no_reopen; // TRUE: send FAILS on a closed socket (no silent reconnect); session-stateful protocols must set it
	si8	max_transmission_bytes; // largest transmission accepted (0: library default); a public-port SERVER should set its biggest message
	ui2	recv_flags; // flags the last transmission arrived with (0: none); encrypted-only servers check TR_FLAGS_ENCRYPT_m13
	si8	result;  // last TR_ call's outcome (TR_E_*_m13; TR_E_NONE_m13 = ok); kept here, never set as errors; memory only
	si4	result_errno;  // the system's error number behind it (0: none)
	si4	result_net;  // NET_ outcome behind it (NET_RESULT_*_m13; NET_RESULT_NONE_m13: none)
	ui8	send_number;  // the last transmission number sent (0: none yet); a new socket or connection starts again from 1
	ui8	recv_number;  // last transmission number received whole (0: none); a packet at or below it is stale & dropped
	tern	session;  // TRUE_m13: connection has keys (exchange or one-shot): all traffic encrypted & authenticated
	ui1	send_key[TR_KEY_BYTES_m13];  // session keys: AES-256 & HMAC-SHA-256, each direction (erased by TR_free_transmission_info_m13())
	ui1	send_mac_key[TR_KEY_BYTES_m13];
	ui1	recv_key[TR_KEY_BYTES_m13];
	ui1	recv_mac_key[TR_KEY_BYTES_m13];
	tern	sign_exchange;  // TRUE_m13: this side's exchange half is signed with the process's signing key (HSIG_set_signing_key_m13())
	tern	require_peer_signature;  // LOCAL: TRUE_m13: exchange fails (TR_E_AUTH_m13) unless peer's half is signed by a locally trusted key
	tern	peer_verified;  // after an exchange: TRUE_m13 peer's half signed by a trusted key (peer_signing_key)
	ui1	peer_signing_key[EDDSA_PUBLIC_KEY_BYTES_m13];  // (the peer's hybrid key: this & the ML-DSA-65 half)
	ui1	peer_signing_mldsa_key[MLDSA_PUBLIC_KEY_BYTES_m13];
	tern	exchange_initiator;  // TRUE_m13: this side starts the exchange (TR_connect_m13()); FALSE_m13: answers (TR_accept_m13())
	const ui1	*credential;  // sent with this side's half (NULL: none); caller's bytes, kept through the exchange
	si8	credential_bytes;  // (at most TR_CREDENTIAL_MAX_BYTES_m13)
	TR_CREDENTIAL_VERIFIER_m13	credential_verifier;  // LOCAL: if set, peer verified only if signed & this accepts its credential (NULL: trusted list)
	void	*verifier_data;  // passed to credential_verifier (the caller's)
	tern	peer_static_key_set;  // one-shot SENDER: the receiver's known static keys (TR_set_static_keys_m13())
	ui1	peer_static_key[XEC_KEY_BYTES_m13];
	ui1	peer_static_kem_key[MLKEM_PUBLIC_KEY_BYTES_m13];
	tern	static_private_key_set;  // one-shot RECEIVER: this side's static keys (TR_set_static_keys_m13(); erased on free)
	ui1	static_private_key[XEC_KEY_BYTES_m13];
	ui1	static_kem_secret_key[MLKEM_SECRET_KEY_BYTES_m13];
} TR_INFO_m13;

typedef struct {
	si8	*ranges;  // the data received so far: [start, end) pairs, in order, apart (not touching)
	si8	n_ranges;
	si8	max_ranges;  // allocated
} TR_RECV_MAP_m13;  // UDP reassembly: which parts of a transmission are in

struct TR_ONE_SHOT_CACHE_m13 {  // one-shot nonces seen (GLOBALS_m13.TR_one_shot_cache; TR_one_shot_fresh_m13())
	pthread_mutex_t_m13	mutex;
	ui1			nonces[TR_ONE_SHOT_SEEN_m13][TR_ONE_SHOT_ID_BYTES_m13];
	si8			times[TR_ONE_SHOT_SEEN_m13];  // (0: a free entry)
};

typedef struct {
	si8	time;  // uutc
	si8	message_bytes; // the text & its terminal zero, NOT header bytes
} TR_MESSAGE_HDR_m13; // text follows (any length: stream cipher) - see TR_build_message_m13()


// Function Prototypes
tern		TR_accept_m13(TR_INFO_m13 *listen_trans_info, TR_INFO_m13 *client_trans_info);  // accept one connection into client_trans_info (v4-mapped peers normalized); blocking, EINTR retried
tern		TR_add_trusted_peer_key_m13(const ui1 *ed25519_public_key, const ui1 *mldsa_public_key);  // add a hybrid public key (32 & 1952 bytes) exchange peers may sign with; process-wide; NULL, NULL clears
TR_INFO_m13	*TR_alloc_trans_info_m13(si8 buffer_bytes, ui4 ID_code, ui2 header_flags, sf4 timeout);
tern		TR_bind_m13(TR_INFO_m13 *trans_info, si1 *iface_addr, ui2 iface_port);
tern		TR_build_message_m13(TR_MESSAGE_HDR_m13 *msg, const si1 *message_text);
tern		TR_close_transmission_m13(TR_INFO_m13 *trans_info);
tern		TR_connect_m13(TR_INFO_m13 *trans_info, const si1 *dest_addr, ui2 dest_port);  // literal or name (resolver order, up to TR_CONNECT_MAX_ADDRESSES_m13); FALSE_m13: outcome or error
tern		TR_connect_to_server_m13(TR_INFO_m13 *trans_info, const si1 *dest_addr, ui2 dest_port);  // as TR_connect_m13() (the socket is not bound first: connect() takes the routed source)
tern		TR_create_socket_m13(TR_INFO_m13 *trans_info); // uses trans_info->sock_family (defaults to AF_INET if unset)
tern		TR_ensure_socket_family_m13(TR_INFO_m13 *trans_info, si4 af); // (re)create the socket if it is missing or of the wrong family
tern		TR_free_transmission_info_m13(TR_INFO_m13 **trans_info_ptr);
tern		TR_key_exchange_m13(TR_INFO_m13 *trans_info);  // both sides, once connected; TRUE_m13: keys set; FALSE_m13: outcome (trans_info->result) or error
tern		TR_listen_m13(TR_INFO_m13 *trans_info, si1 *iface_addr, ui2 iface_port, si4 backlog);  // TR_IFACE_ANY_m13: dual-stack wildcard (v4 fallback w/o v6); literal/iface name: that family
tern		TR_make_sockaddr_m13(void *sockaddr_storage_ptr, ui4 *sa_len, si4 af, const si1 *addr_str, ui2 port); // fill a sockaddr_in/in6 for either family (NULL/empty addr_str => wildcard)
tern		TR_peek_header_m13(TR_INFO_m13 *trans_info, TR_HDR_m13 *header);  // peek next packet's common header, left unread; TRUE_m13 peeked (rest zeroed); FALSE_m13 outcome/error
tern		TR_realloc_trans_info_m13(TR_INFO_m13 *trans_info, si8 buffer_bytes, TR_HDR_m13 **caller_header);
si8		TR_recv_raw_m13(TR_INFO_m13 *trans_info, void *buffer, si8 n_bytes, si8 *bytes_received);  // exactly n_bytes, no TR header (TCP only), one deadline; n_bytes, TR_E_SOCK_* (no error set), FALSE_m13
si8		TR_recv_transmission_m13(TR_INFO_m13 *trans_info, TR_HDR_m13 **caller_header); // receive may reallocate, pass caller header to have function set local variable, otherwise pass NULL, can do manually; the data past what it returns is left as it was
tern		TR_send_message_m13(TR_INFO_m13 *trans_info, ui1 type, tern encrypt, const si1 *fmt, ...);
si8		TR_send_raw_m13(TR_INFO_m13 *trans_info, const void *buffer, si8 n_bytes, si8 *bytes_sent);  // all n_bytes, no TR header (TCP only), one deadline; n_bytes, TR_E_SOCK_* (no error set), FALSE_m13
si8		TR_send_transmission_m13(TR_INFO_m13 *trans_info);  // leaves data past what it sends as it was; an encrypted send's trailer grows the buffer if short
tern		TR_set_socket_blocking_m13(TR_INFO_m13 *trans_info, tern set);  // set: TRUE_m13 blocking, FALSE_m13 not, UNKNOWN_m13 query; returns state (UNKNOWN_m13 failed)
tern		TR_set_socket_broadcast_m13(TR_INFO_m13 *trans_info, tern set);  // SO_BROADCAST; set TRUE_m13/FALSE_m13, UNKNOWN_m13 query; returns state (UNKNOWN_m13 failed)
tern		TR_set_socket_no_delay_m13(TR_INFO_m13 *trans_info, tern set);  // TCP_NODELAY (TCP only); set TRUE_m13/FALSE_m13, UNKNOWN_m13 query; returns state (UNKNOWN_m13 failed)
tern		TR_set_socket_reuse_address_m13(TR_INFO_m13 *trans_info, tern set);  // SO_REUSEADDR (Windows: EXCLUSIVEADDRUSE); set TRUE_m13/FALSE_m13, UNKNOWN_m13 query; same return
tern		TR_set_socket_reuse_port_m13(TR_INFO_m13 *trans_info, tern set);  // SO_REUSEPORT; set TRUE_m13/FALSE_m13, UNKNOWN_m13 query; UNKNOWN_m13 failed or unsupported
tern		TR_set_socket_timeout_m13(TR_INFO_m13 *trans_info);
tern		TR_set_static_keys_m13(TR_INFO_m13 *trans_info, const ui1 *peer_public_key, const ui1 *peer_kem_public_key, const ui1 *own_private_key, const ui1 *own_kem_secret_key);  // one-shot: receiver's static public keys (sender) &/or own private/secret keys (receiver); each pair, or NULL, NULL
tern		TR_show_message_m13(TR_HDR_m13 *header);
tern		TR_show_transmission_m13(TR_INFO_m13 *trans_info);
si1		*TR_strerror_m13(si4 err_num);

// Prototypes (library internal)
tern	TR_bool_socket_option_m13(TR_INFO_m13 *trans_info, si4 level, si4 option, tern set, const si1 *option_name);
si4	TR_connect_attempt_m13(si4 sock_fd, struct sockaddr_storage *sock_addr, ui4 sa_len, si4 timeout_ms);
tern	TR_equal_m13(const ui1 *a, const ui1 *b, si8 n_bytes);
si8	TR_exchange_half_check_m13(const ui1 *half, si8 bytes, ui1 role);
si8	TR_exchange_message_m13(ui1 *message, ui4 ID_code, const ui1 *m1_hash, const ui1 *half, si8 signed_bytes);
si8	TR_exchange_recv_m13(TR_INFO_m13 *x, ui1 subtype, ui1 *out);
si8	TR_exchange_send_m13(TR_INFO_m13 *x, ui1 subtype, const ui1 *bytes, si8 n_bytes);
tern	TR_exchange_sign_m13(ui1 *half, si8 signed_bytes, ui4 ID_code, const ui1 *m1_hash, ui1 *message);
tern	TR_exchange_verified_m13(TR_INFO_m13 *trans_info, const ui1 *half, si8 signed_bytes, ui4 ID_code, const ui1 *m1_hash, ui1 *message);
void	TR_hmac_m13(const ui1 *key, const ui1 *part_1, si8 bytes_1, const ui1 *part_2, si8 bytes_2, ui1 *mac);
tern	TR_hybrid_verify_m13(const ui1 *signature, const ui1 *message, si8 message_bytes, const ui1 *ed25519, const ui1 *mldsa65);
void	TR_mac_m13(const ui1 *mac_key, const TR_HDR_m13 *header, const ui1 *data, si8 data_bytes, ui1 *mac);
#if defined(WINDOWS_m13)
tern	TR_nb_get_m13(si4 sock_fd);
void	TR_nb_set_m13(si4 sock_fd, tern non_blocking);
#endif
tern	TR_one_shot_fresh_m13(const ui1 *nonce, si8 sent_uutc);
si8	TR_one_shot_open_m13(TR_INFO_m13 *trans_info, ui4 ID_code, const ui1 *preamble, ui1 keys[4][TR_KEY_BYTES_m13]);
si8	TR_one_shot_seal_m13(TR_INFO_m13 *trans_info, ui4 ID_code, ui1 *preamble, ui1 keys[4][TR_KEY_BYTES_m13]);
tern	TR_one_shot_signer_m13(TR_INFO_m13 *trans_info, ui4 ID_code, const ui1 *preamble);
tern	TR_peer_key_trusted_m13(const ui1 *ed25519, const ui1 *mldsa65);
si8	TR_raw_deadline_m13(TR_INFO_m13 *trans_info);
si8	TR_raw_error_m13(si4 *sys_errno);
si8	TR_raw_get_send_timeout_m13(si4 sock_fd);
tern	TR_raw_gone_m13(si4 sys_errno);
si8	TR_raw_send_buffer_bytes_m13(si4 sock_fd);
si4	TR_raw_set_send_timeout_m13(si4 sock_fd, si8 usecs);
si8	TR_raw_wait_m13(si4 sock_fd, si2 events, si8 deadline, si4 *sys_errno);
si8	TR_recv_ack_m13(si4 sock_fd, ui4 ID_code, ui8 number, si8 wait_deadline, si8 *ranges, si8 *n_ranges, si4 *sys_errno, const ui1 *mac_key);
si8	TR_recv_exact_m13(si4 sock_fd, void *buffer, si8 n_bytes, si8 deadline, si8 *got, si4 *sys_errno);
tern	TR_recv_map_add_m13(TR_RECV_MAP_m13 *map, si8 start, si8 end);
si4	TR_recv_map_covers_m13(TR_RECV_MAP_m13 *map, si8 start, si8 end);
si8	TR_recv_map_missing_m13(TR_RECV_MAP_m13 *map, si8 total_bytes, si8 *pairs, si8 max_pairs);
si4	TR_resolve_m13(TR_INFO_m13 *trans_info, const si1 *dest_addr, NET_ADDR_m13 *addrs, si4 max_addrs);
void	TR_result_m13(TR_INFO_m13 *trans_info, si8 result, si4 sys_errno, si4 net_result);
tern	TR_send_ack_m13(si4 sock_fd, ui4 ID_code, ui8 number, ui1 type, const si8 *pairs, si8 n_pairs, const ui1 *mac_key);
si8	TR_send_packet_m13(si4 sock_fd, const ui1 *packet, si8 n_bytes, tern udp, si8 deadline, tern bounded, si4 *sys_errno);
si8	TR_send_packets_m13(TR_INFO_m13 *trans_info, ui8 number, si8 start, si8 end, si8 deadline, tern bounded, si4 *sys_errno);
void	TR_session_end_m13(TR_INFO_m13 *trans_info);
void	TR_session_keys_m13(ui1 keys[4][TR_KEY_BYTES_m13], ui1 confirm[2][TR_KEY_BYTES_m13], const ui1 *secret, const ui1 *th, tern initiator);
void	TR_session_set_m13(TR_INFO_m13 *trans_info, ui1 keys[4][TR_KEY_BYTES_m13]);
si4	TR_sock_errno_m13(void);



//**********************************************************************************//
//********************************  Time Zone Data  ********************************//
//**********************************************************************************//

// Notes:
//
// Western Sahara:
// DST is on most of the year and off during Ramadan, whose dates change annually in a way that is not accomodated by this schema.
// As Ramadan only lasts a month, and can occur at virtually any time of year, this table treats it as if it's Daylight Time
// is it's Standard Time, and it does not observe DST. So, the displayed time will be off by +1 hours during Ramadan each year.
//
// If it were to have a proper entry, it would look something like:
// { "WESTERN SAHARA", "EH", "ESH", "", "", "WESTERN EUROPEAN TIME", "WET", 0, "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 0x3c0002041f00ff01, 0xc40003031300ffff, -1 }
//
// But it is represented here as:
// { "WESTERN SAHARA", "EH", "ESH", "", "", "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 3600, "", "", 0x0, 0x0, -1 }

#define TZ_TABLE_ENTRIES_m13 399
#define TZ_TABLE_m13 { \
	{ "AFGHANISTAN", "AF", "AFG", "", "", "AFGHANISTAN TIME", "AFT", 16200, "", "", 0x0, 0x0, -1 }, \
	{ "AKROTIRI", "", "", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "ALAND ISLANDS", "AX", "ALA", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "ALBANIA", "AL", "ALB", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "ALGERIA", "DZ", "DZA", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "AMERICAN SAMOA", "US", "ASM", "", "", "SAMOA STANDARD TIME", "SST", -39600, "", "", 0x0, 0x0, -1 }, \
	{ "ANDORRA", "AD", "AND", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "ANGOLA", "AO", "AGO", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "ANGUILLA", "AI", "AIA", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "ANTIGUA", "AG", "ATG", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "ARGENTINA", "AR", "ARG", "", "", "ARGENTINA TIME", "ART", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "ARMENIA", "AM", "ARM", "", "", "ARMENIA TIME", "AMT", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "ARUBA", "AW", "ABW", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "ASCENSION", "SH", "SHN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "WESTERN AUSTRALIA", "WA", "AUSTRALIAN WESTERN STANDARD TIME", "AWST", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "WESTERN AUSTRALIA", "WA", "AUSTRALIAN CENTRAL WESTERN STANDARD TIME", "ACWST", 31500, "", "", 0x0, 0x0, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "SOUTH AUSTRALIA", "SA", "AUSTRALIAN CENTRAL STANDARD TIME", "ACST", 34200, "AUSTRALIAN CENTRAL DAYLIGHT TIME", "ACDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "NORTHERN TERRITORY", "NT", "AUSTRALIAN CENTRAL STANDARD TIME", "ACST", 34200, "", "", 0x0, 0x0, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "AUSTRALIAN CAPITAL TERRITORY", "ACT", "AUSTRALIAN EASTERN STANDARD TIME", "AEST", 36000, "AUSTRALIAN EASTERN DAYLIGHT TIME", "AEDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "TASMANIA", "TAS", "AUSTRALIAN EASTERN STANDARD TIME", "AEST", 36000, "AUSTRALIAN EASTERN DAYLIGHT TIME", "AEDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "VICTORIA", "VIC", "AUSTRALIAN EASTERN STANDARD TIME", "AEST", 36000, "AUSTRALIAN EASTERN DAYLIGHT TIME", "AEDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "NEW SOUTH WALES", "NSW", "AUSTRALIAN EASTERN STANDARD TIME", "AEST", 36000, "AUSTRALIAN EASTERN DAYLIGHT TIME", "AEDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "QUEENSLAND", "QLD", "AUSTRALIAN EASTERN STANDARD TIME", "AEST", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "AUSTRALIA", "AU", "AUS", "LORD HOWE ISLAND", "", "LORD HOWE STANDARD TIME", "LHST", 37800, "LORD HOWE DAYLIGHT TIME (+30 MIN)", "LHDT", 0x1E00020900010001, 0xE2000203000100FF, -1 }, \
	{ "AUSTRIA", "AT", "AUT", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "AZERBAIJAN", "AZ", "AZE", "", "", "AZERBAIJAN TIME", "AZT", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "BAHAMAS", "BS", "BHS", "", "", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "BAHRAIN", "BH", "BHR", "", "", "ARABIAN STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "BANGLADESH", "BD", "BGD", "", "", "BANGLADESH STANDARD TIME", "BST", 21600, "", "", 0x0, 0x0, -1 }, \
	{ "BARBADOS", "BB", "BRB", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BARBUDA", "AG", "ATG", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BELARUS", "BY", "BLR", "", "", "MOSCOW STANDARD TIME", "MSK", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "BELGIUM", "BE", "BEL", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "BELIZE", "BZ", "BLZ", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "", "", 0x0, 0x0, -1 }, \
	{ "BENIN", "BJ", "BEN", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "BERMUDA", "BM", "BMU", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "BHUTAN", "BT", "BTN", "", "", "BHUTAN TIME", "BTT", 21600, "", "", 0x0, 0x0, -1 }, \
	{ "BOLIVIA", "BO", "BOL", "", "", "BOLIVIA TIME", "BOT", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BONAIRE", "BQ", "BES", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BOSNIA", "BA", "BIH", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "BOTSWANA", "BW", "BWA", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "BOUVET ISLAND", "BV", "BVT", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "BRAZIL", "BR", "BRA", "", "", "ACRE TIME", "ACT", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "BRAZIL", "BR", "BRA", "", "", "AMAZON TIME", "AMT", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BRAZIL", "BR", "BRA", "", "", "BRASILIA TIME", "BRT", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "BRAZIL", "BR", "BRA", "", "", "FERNANDO DE NORONHA TIME", "FNT", -7200, "", "", 0x0, 0x0, -1 }, \
	{ "BRITISH VIRGIN ISLANDS", "VG", "VGB", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "BRUNEI", "BN", "BRN", "", "", "BRUNEI TIME", "BNT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "BULGARIA", "BG", "BGR", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "BURKINA FASO", "BF", "BFA", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "BURUNDI", "BI", "BDI", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "CAMBODIA", "KH", "KHM", "", "", "INDOCHINA TIME", "ICT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "CAMEROON", "CM", "CMR", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "CANADA", "CA", "CAN", "NEWFOUNDLAND", "NL", "NEWFOUNDLAND STANDARD TIME", "NST", -12600, "NEWFOUNDLAND DAYLIGHT TIME", "NDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "LABRADOR", "NL", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "NEW BRUNSWICK", "NB", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "NOVA SCOTIA", "NS", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "PRINCE EDWARD ISLAND", "PE", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "ONTARIO", "ON", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "QUEBEC", "QC", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "MANITOBA", "MB", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "SASKATCHEWAN", "SK", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "NUNAVUT", "NU", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "ALBERTA", "AB", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "NORTHWEST TERRITORIES ", "NT", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "BRITISH COLUMBIA", "BC", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CANADA", "CA", "CAN", "YUKON", "YT", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "CAPE VERDE", "CV", "CPV", "", "", "CAPE VERDE TIME", "CVT", -3600, "", "", 0x0, 0x0, -1 }, \
	{ "CAYMAN ISLANDS", "KY", "CYM", "", "", "EASTERN STANDARD TIME", "EST", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "CENTRAL AFRICAN REPUBLIC", "CF", "CAF", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "CHAD", "TD", "TCD", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "CHILE", "CL", "CHL", "", "", "CHILE STANDARD TIME", "CLT", -14400, "CHILE SUMMER TIME", "CLST", 0x3C00000800010001, 0xC4000003000100FF, -1 }, \
	{ "CHILE", "CL", "CHL", "EASTER ISLAND", "", "EASTER ISLAND STANDARD TIME", "EAST", -21600, "EASTER ISLAND SUMMER TIME", "EASST", 0x3C00000800010001, 0xC4000003000100FF, -1 }, \
	{ "CHINA", "CN", "CHN", "", "", "CHINA STANDARD TIME", "CST", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "CHRISTMAS ISLAND (AU)", "CX", "CXR", "", "", "CHRISTMAS ISLAND TIME", "CXT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "COCOS ISLANDS (AU)", "CC", "CCK", "", "", "COCOS ISLAND TIME", "CCT", 23400, "", "", 0x0, 0x0, -1 }, \
	{ "COLOMBIA", "CO", "COL", "", "", "COLOMBIA TIME", "COT", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "COMOROS", "KM", "COM", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "COOK ISLANDS", "CK", "COK", "", "", "COOK ISLAND TIME", "CKT", -36000, "", "", 0x0, 0x0, -1 }, \
	{ "COSTA RICA", "CR", "CRI", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "", "", 0x0, 0x0, -1 }, \
	{ "CROATIA", "HR", "HRV", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000600F, -1 }, \
	{ "CUBA", "CU", "CUB", "", "", "CUBA STANDARD TIME", "CST", -18000, "CUBA DAYLIGHT TIME", "CDT", 0x3C00000200020001, 0xC400010A000100FF, -1 }, \
	{ "CURACAO", "CW", "CUW", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "CYPRUS", "CY", "CYP", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "CZECH REPUBLIC", "CZ", "CZE", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "DEMOCRATIC REPUBLIC OF THE CONGO", "CD", "COD", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "DEMOCRATIC REPUBLIC OF THE CONGO", "CD", "COD", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "DENMARK", "DK", "DNK", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "DHEKELIA", "", "", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "DJIBOUTI", "DJ", "DJI", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "DOMINICA", "DM", "DMA", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "DOMINICAN REPUBLIC", "DO", "DOM", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "EAST TIMOR", "TL", "TLS", "", "", "EAST TIMOR TIME", "TLT", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "ECUADOR", "EC", "ECU", "", "", "ECUADOR TIME", "ECT", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "EGYPT", "EG", "EGY", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "EL SALVADOR", "SV", "SLV", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "", "", 0x0, 0x0, -1 }, \
	{ "EQUATORIAL GUINEA", "GQ", "GNQ", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "ERITREA", "ER", "ERI", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "ESTONIA", "EE", "EST", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "ESWATINI", "SZ", "SWZ", "", "", "SOUTH AFRICA STANDARD TIME", "SAST", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "ETHIOPIA", "ET", "ETH", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "FALKLAND ISLANDS", "FK", "FLK", "", "", "FALKLAND ISLANDS SUMMER TIME", "FKST", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "FAROE ISLANDS", "FO", "FRO", "", "", "WESTERN EUROPEAN TIME", "WET", 0, "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "FIJI", "FJ", "FJI", "", "", "FIJI TIME", "FJT", 43200, "FIJI DAYLIGHT TIME", "FJDT", 0x3C00020A00010001, 0xC4000300000300FF, -1 }, \
	{ "FINLAND", "FI", "FIN", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "FRANCE", "FR", "FRA", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "FRENCH GUIANA", "GF", "GUF", "", "", "FRENCH GUIANA TIME", "GFT", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "FRENCH POLYNESIA", "PF", "PYF", "TAHITI", "", "TAHITI TIME", "TAHT", -36000, "", "", 0x0, 0x0, -1 }, \
	{ "FRENCH POLYNESIA", "PF", "PYF", "MARQUESAS", "", "MARQUESAS TIME", "MART", -34200, "", "", 0x0, 0x0, -1 }, \
	{ "FRENCH POLYNESIA", "PF", "PYF", "GAMBIER", "", "GAMBIER TIME", "GAMT", -32400, "", "", 0x0, 0x0, -1 }, \
	{ "FRENCH SOUTHERN TERRITORIES", "TF", "ATF", "", "", "FRENCH SOUTHERN AND ANTARCTIC TIME", "TFT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "FUTUNA", "WF", "WLF", "", "", "WALLIS AND FUTUNA TIME", "WFT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "GABON", "GA", "GAB", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "GAMBIA", "GM", "GMB", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "GEORGIA", "GE", "GEO", "", "", "GEORGIA STANDARD TIME", "GET", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "GEORGIA", "GE", "GEO", "", "", "MOSCOW STANDARD TIME", "MSK", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "GERMANY", "DE", "DEU", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "GHANA", "GH", "GHA", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "GIBRALTAR", "GI", "GIB", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "GREECE", "GR", "GRC", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "GREENLAND", "GL", "GRL", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "GREENLAND", "GL", "GRL", "", "", "EASTERN GREENLAND TIME", "EGT", -3600, "EASTERN GREENLAND SUMMER TIME", "EGST", 0x3C00FE0200050001, 0xC400FF09000500FF, -1 }, \
	{ "GREENLAND", "GL", "GRL", "", "", "WESTERN GREENLAND TIME", "WGT", -10800, "WESTERN GREENLAND SUMMER TIME", "WGST", 0x3C00FE0200050001, 0xC400FF09000500FF, -1 }, \
	{ "GREENLAND", "GL", "GRL", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "ATLANTIC DAYLIGHT TIME", "ADT", 0x3C00FE0200050001, 0xC400FF09000500FF, -1 }, \
	{ "GRENADA", "GD", "GRD", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "GRENADINES", "VC", "VCT", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "GUADELOUPE", "GP", "GLP", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "GUAM", "GU", "GUM", "", "", "CHAMORRO STANDARD TIME", "CHST", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "GUATEMALA", "GT", "GTM", "", "", "FRENCH GUIANA TIME", "GFT", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "GUERNSEY", "GG", "GGY", "", "", "GREENWICH MEAN TIME", "GMT", 0, "BRITISH SUMMER TIME", "BST", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "GUINEA", "GN", "GIN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "GUINEA-BISSAU", "GW", "GNB", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "GUYANA", "GY", "GUY", "", "", "GUYANA TIME", "GYT", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "HAITI", "HT", "HTI", "", "", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "HEARD ISLANDS", "HM", "HMD", "", "", "FRENCH SOUTHERN AND ANTARCTIC TIME", "TFT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "HERZEGOVINA", "BA", "BIH", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "HOLY SEE", "VA", "VAT", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "HONDURAS", "HN", "HND", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "", "", 0x0, 0x0, -1 }, \
	{ "HONG KONG", "HK", "HKG", "", "", "HONG KONG TIME", "HKT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "HUNGARY", "HU", "HUN", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "ICELAND", "IS", "ISL", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "INDIA", "IN", "IND", "", "", "INDIA TIME ZONE", "IST", 19800, "", "", 0x0, 0x0, -1 }, \
	{ "INDONESIA", "ID", "IDN", "", "", "WESTERN INDONESIAN TIME", "WIB", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "INDONESIA", "ID", "IDN", "", "", "CENTRAL INDONESIAN TIME", "WITA", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "INDONESIA", "ID", "IDN", "", "", "EASTERN INDONESIAN TIME", "WIT", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "IRAN", "IR", "IRN", "", "", "IRAN STANDARD TIME", "IRST", 12600, "IRAN DAYLIGHT TIME", "IRDT", 0x3C0000021600FF01, 0xC40000081600FFFF, -1 }, \
	{ "IRAQ", "IQ", "IRQ", "", "", "ARABIA STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "IRELAND", "IE", "IRL", "", "", "GREENWICH MEAN TIME", "GMT", 0, "IRISH STANDARD TIME", "IST", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "ISLE OF MAN", "IM", "IMN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "BRITISH SUMMER TIME", "BST", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "ISRAEL", "IL", "ISR", "", "", "ISRAEL STANDARD TIME", "IST", 7200, "ISRAEL DAYLIGHT TIME", "IDT", 0x3C00D20200050001, 0xC4000209000500FF, -1 }, \
	{ "ITALY", "IT", "ITA", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "IVORY COAST", "CI", "CIV", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "JAMAICA", "JM", "JAM", "", "", "EASTERN STANDARD TIME", "EST", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "JAN MAYEN", "SJ", "SJM", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "JAPAN", "JP", "JPN", "", "", "JAPAN STANDARD TIME", "JST", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "JERSEY", "JE", "JEY", "", "", "GREENWICH MEAN TIME", "GMT", 0, "BRITISH SUMMER TIME", "BST", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "JORDAN", "JO", "JOR", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00000200050501, 0xC4000109000505FF, -1 }, \
	{ "KAZAKHSTAN", "KZ", "KAZ", "", "", "ORAL TIME", "ORAT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "KAZAKHSTAN", "KZ", "KAZ", "", "", "ALMA-ATA TIME", "ALMT", 21600, "", "", 0x0, 0x0, -1 }, \
	{ "KEELING ISLANDS", "CC", "CCK", "", "", "COCOS ISLANDS TIME", "CCT", 23400, "", "", 0x0, 0x0, -1 }, \
	{ "KENYA", "KE", "KEN", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "KIRIBATI", "KI", "KIR", "", "", "GILBERT ISLAND TIME", "GILT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "KIRIBATI", "KI", "KIR", "", "", "PHOENIX ISLAND TIME", "PHOT", 46800, "", "", 0x0, 0x0, -1 }, \
	{ "KIRIBATI", "KI", "KIR", "", "", "LINE ISLANDS TIME", "LINT", 50400, "", "", 0x0, 0x0, -1 }, \
	{ "KOSOVO", "XK", "XKX", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "KUWAIT", "KW", "KWT", "", "", "ARABIA STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "KYRGYZSTAN", "KG", "KGZ", "", "", "KYRGYZSTAN TIME", "KGT", 21600, "", "", 0x0, 0x0, -1 }, \
	{ "LAOS", "LA", "LAO", "", "", "INDOCHINA TIME", "ICT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "LATVIA", "LV", "LVA", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "LEBANON", "LB", "LBN", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00000200050001, 0xC4000009000500FF, -1 }, \
	{ "LESOTHO", "LS", "LSO", "", "", "SOUTH AFRICA STANDARD TIME", "SAST", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "LIBERIA", "LR", "LBR", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "LIBYA", "LY", "LBY", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "LIECHTENSTEIN", "LI", "LIE", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "LITHUANIA", "LT", "LTU", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "LUXEMBOURG", "LU", "LUX", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "MACAU", "MO", "MAC", "", "", "CHINA STANDARD TIME", "CST", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "MADAGASCAR", "MG", "MDG", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "MALAWI", "MW", "MWI", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "MALAYSIA", "MY", "MYS", "", "", "MALAYSIA TIME", "MYT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "MALDIVES", "MV", "MDV", "", "", "MALDIVES TIME", "MVT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "MALI", "ML", "MLI", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "MALTA", "MT", "MLT", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "MARSHALL ISLANDS", "MH", "MHL", "", "", "MARSHALL ISLANDS TIME", "MHT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "MARTINIQUE", "MQ", "MTQ", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "MAURITANIA", "MR", "MRT", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "MAURITIUS", "MU", "MUS", "", "", "MAURITIUS TIME", "MUT", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "MAYOTTE", "YT", "MYT", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "MCDONALD ISLANDS", "US", "USA", "", "", "ALASKA STANDARD TIME", "AKST", 32400, "ALASKA DAYLIGHT TIME", "AKDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "MCDONALD ISLANDS", "HM", "HMD", "", "", "FRENCH SOUTHERN AND ANTARCTIC TIME", "TFT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "MEXICO", "MX", "MEX", "", "", "EASTERN STANDARD TIME", "EST", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "MEXICO", "MX", "MEX", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020300010001, 0xC4000209000500FF, -1 }, \
	{ "MEXICO", "MX", "MEX", "", "", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020300010001, 0xC4000209000500FF, -1 }, \
	{ "MEXICO", "MX", "MEX", "", "", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020300010001, 0xC4000209000500FF, -1 }, \
	{ "MICRONESIA", "FM", "FSM", "", "", "CHUUK TIME", "CHUT", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "MICRONESIA", "FM", "FSM", "", "", "POHNPEI STANDARD TIME", "PONT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "MICRONESIA", "FM", "FSM", "", "", "KOSRAE TIME", "KOST", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "MIDWAY", "UM", "UMI", "", "", "SAMOA STANDARD TIME", "SST", -39600, "", "", 0x0, 0x0, -1 }, \
	{ "MIQUELON", "PM", "SPM", "", "", "PIERRE & MIQUELON STANDARD TIME", "PMST", -10800, "PIERRE & MIQUELON DAYLIGHT TIME", "PMDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "MOLDOVA", "MD", "MDA", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "MONACO", "MC", "MCO", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "MONGOLIA", "MN", "MNG", "", "", "HOVD TIME", "HOVT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "MONGOLIA", "MN", "MNG", "", "", "ULAANBAATAR TIME", "ULAT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "MONGOLIA", "MN", "MNG", "", "", "CHOIBALSAN TIME", "CHOT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "MONTENEGRO", "ME", "MNE", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "MONTSERRAT", "MS", "MSR", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "MOROCCO", "MA", "MAR", "", "", "WESTERN EUROPEAN TIME", "WET", 0, "", "", 0x0, 0x0, -1 }, \
	{ "MOZAMBIQUE", "MZ", "MOZ", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "MYANMAR", "MM", "MMR", "", "", "MYANMAR TIME", "MMT", 23400, "", "", 0x0, 0x0, -1 }, \
	{ "NAMIBIA", "NA", "NAM", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "NAURU", "NR", "NRU", "", "", "NAURU TIME", "NRT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "NEPAL", "NP", "NPL", "", "", "NEPAL TIME", "NPT", 20700, "", "", 0x0, 0x0, -1 }, \
	{ "NETHERLANDS", "NL", "NLD", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "NETHERLANDS ANTILLES", "AN", "ANT", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "NEVIS", "KN", "KNA", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "NEW CALEDONIA", "NC", "NCL", "", "", "NEW CALEDONIA TIME", "NCT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "NEW ZEALAND", "NZ", "NZL", "", "", "NEW ZEALAND STANDARD TIME", "NZST", 43200, "NEW ZEALAND DAYLIGHT TIME", "NZDT", 0x3C00020800050001, 0xC4000303000100FF, -1 }, \
	{ "NEW ZEALAND", "NZ", "NZL", "CHATHAM ISLAND", "", "CHATHAM ISLAND STANDARD TIME", "CHAST", 45900, "CHATHAM ISLAND DAYLIGHT TIME", "CHADT", 0x3C00020800050001, 0xC4000303000100FF, -1 }, \
	{ "NICARAGUA", "NI", "NIC", "", "", "CENTRAL STANDARD TIME", "CST", -21600, "", "", 0x0, 0x0, -1 }, \
	{ "NIGER", "NE", "NER", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "NIGERIA", "NG", "NGA", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "NIUE", "NU", "NIU", "", "", "NIUE TIME", "NUT", -39600, "", "", 0x0, 0x0, -1 }, \
	{ "NORFOLK ISLAND", "NF", "NFK", "", "", "NORFOLK TIME", "NFT", 39600, "NORFOLK DAYLIGHT TIME", "NFDT", 0x3C00020900010001, 0xC4000303000100FF, -1 }, \
	{ "NORTH KOREA", "KP", "PRK", "", "", "KOREA STANDARD TIME", "KST", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "NORTH MACEDONIA", "MK", "MKD", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "NORTHERN MARIANA ISLANDS", "MP", "MNP", "", "", "CHAMORRO STANDARD TIME", "CHST", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "NORWAY", "NO", "NOR", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "OMAN", "OM", "OMN", "", "", "GULF STANDARD TIME", "GST", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "PAKISTAN", "PK", "PAK", "", "", "PAKISTAN STANDARD TIME", "PKT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "PALAU", "PW", "PLW", "", "", "PALAU TIME", "PWT", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "PALESTINE", "PS", "PSE", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00D20200050001, 0xC4000209000500FF, -1 }, \
	{ "PANAMA", "PA", "PAN", "", "", "EASTERN STANDARD TIME", "EST", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "PAPUA NEW GUINEA", "PG", "PNG", "", "", "PAPUA NEW GUINEA TIME", "PGT", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "PAPUA NEW GUINEA", "PG", "PNG", "BOUGAINVILLE", "", "BOUGAINVILLE STANDARD TIME", "BST", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "PARAGUAY", "PY", "PRY", "", "", "PARAGUAY TIME", "PYT", -14400, "PARAGUAY SUMMER TIME", "PYST", 0x3C00000900010001, 0xC4000002000400FF, -1 }, \
	{ "PERU", "PE", "PER", "", "", "PERU TIME", "PET", -18000, "", "", 0x0, 0x0, -1 }, \
	{ "PHILIPPINES", "PH", "PHL", "", "", "PHILIPPINE TIME", "PHT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "PITCAIRN ISLANDS", "PN", "PCN", "", "", "PITCAIRN STANDARD TIME", "PST", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "POLAND", "PL", "POL", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "PORTUGAL", "PT", "PRT", "", "", "WESTERN EUROPEAN TIME", "WET", 0, "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "PORTUGAL", "PT", "PRT", "", "", "AZORES TIME", "AZOT", 3600, "AZORES SUMMER TIME", "AZOST", 0x3C00000200050001, 0xC4000109000500FF, -1 }, \
	{ "PRINCIPE", "ST", "STP", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "PUERTO RICO", "PR", "PRI", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "QATAR", "QA", "QAT", "", "", "ARABIA STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "REPUBLIC OF THE CONGO", "CG", "COG", "", "", "WEST AFRICA TIME", "WAT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "REUNION", "RE", "REU", "", "", "REUNION TIME", "RET", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "ROMANIA", "RO", "ROU", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "RUSSIA", "RU", "RUS", "KALININGRAD", "", "EASTERN EUROPEAN TIME", "EET", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "MOSCOW", "", "MOSCOW STANDARD TIME", "MSK", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "SAMARA", "", "SAMARA TIME", "SAMT", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "YEKATERINBURG", "", "YEKATERINBURG TIME", "YEKT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "OMSK", "", "OMSK STANDARD TIME", "OMST", 21600, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "KRASNOYARSK", "", "KRASNOYARSK TIME", "KRAT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "NOVOSIBIRSK", "", "NOVOSIBIRSK TIME", "NOVT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "IRKUTSK", "", "IRKUTSK TIME", "IRKT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "YAKUTSK", "", "YAKUTSK TIME", "YAKT", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "VLADIVOSTOK", "", "VLADIVOSTOK TIME", "VLAT", 36000, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "MAGADAN", "", "MAGADAN TIME", "MAGT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "SAKHALIN", "", "SAKHALIN TIME", "SAKT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "SREDNEKOLYMSK", "", "SREDNEKOLYMSK TIME", "SRED", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "ANADYR", "", "ANADYR TIME", "ANAT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "RUSSIA", "RU", "RUS", "KAMCHATKA", "", "KAMCHATKA TIME", "PETT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "RWANDA", "RW", "RWA", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "SABA", "BQ", "BES", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT BARTHELEMY", "BL", "BLM", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT HELENA", "SH", "SHN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT KITTS", "KN", "KNA", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT LUCIA", "LC", "LCA", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT MARTIN", "MF", "MAF", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAINT PIERRE", "PM", "SPM", "", "", "PIERRE & MIQUELON STANDARD TIME", "PMST", -10800, "PIERRE & MIQUELON DAYLIGHT TIME", "PMDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "SAINT VINCENT", "VC", "VCT", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SAMOA", "WS", "WSM", "", "", "WEST SAMOA TIME", "WST", 46800, "WEST SAMOA TIME", "WST", 0x3C00030800050001, 0xC4000403000100FF, -1 }, \
	{ "SAN MARINO", "SM", "SMR", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SAO TOME", "ST", "STP", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "SAUDI ARABIA", "SA", "SAU", "", "", "ARABIA STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "SENEGAL", "SN", "SEN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "SERBIA", "RS", "SRB", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SEYCHELLES", "SC", "SYC", "", "", "SEYCHELLES TIME", "SCT", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "SIERRA LEONE", "SL", "SLE", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "SINGAPORE", "SG", "SGP", "", "", "SINGAPORE TIME", "SGT", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "SINT EUSTATIUS", "BQ", "BES", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SINT MAARTEN", "SX", "SXM", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "SLOVAKIA", "SK", "SVK", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SLOVENIA", "SI", "SVN", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SOLOMON ISLANDS", "SB", "SLB", "", "", "SOLOMON ISLANDS TIME", "SBT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "SOMALIA", "SO", "SOM", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH AFRICA", "ZA", "ZAF", "", "", "SOUTH AFRICA STANDARD TIME", "SAST", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH AFRICA", "ZA", "ZAF", "MARION ISLAND", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH GEORGIA ISLAND", "GS", "SGS", "", "", "SOUTH GEORGIA TIME", "GST", -7200, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH KOREA", "KR", "KOR", "", "", "KOREA STANDARD TIME", "KST", 32400, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH SANDWICH ISLANDS", "GS", "SGS", "", "", "SOUTH GEORGIA TIME", "GST", -7200, "", "", 0x0, 0x0, -1 }, \
	{ "SOUTH SUDAN", "SS", "SSD", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "SPAIN", "ES", "ESP", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SPAIN", "ES", "ESP", "", "", "WESTERN EUROPEAN TIME", "WET", 0, "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SRI LANKA", "LK", "LKA", "", "", "INDIA STANDARD TIME", "IST", 19800, "", "", 0x0, 0x0, -1 }, \
	{ "SUDAN", "SD", "SDN", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "SURINAME", "SR", "SUR", "", "", "SURINAME TIME", "SRT", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "SVALBARD", "SJ", "SJM", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SWAZILAND", "SZ", "SWZ", "", "", "SOUTH AFRICA STANDARD TIME", "SAST", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "SWEDEN", "SE", "SWE", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SWITZERLAND", "CH", "CHE", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "SYRIA", "SY", "SYR", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00000200050501, 0xC4000009000505FF, -1 }, \
	{ "TAIWAN", "TW", "TWN", "", "", "CHINA STANDARD TIME", "CST", 28800, "", "", 0x0, 0x0, -1 }, \
	{ "TAJIKISTAN", "TJ", "TJK", "", "", "TAJIKISTAN TIME", "TJT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "TANZANIA", "TZ", "TZA", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "THAILAND", "TH", "THA", "", "", "INDOCHINA TIME", "ICT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "TOBAGO", "TT", "TTO", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "TOGO", "TG", "TGO", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "TOKELAU", "TK", "TKL", "", "", "TOKELAU TIME", "TKT", 46800, "", "", 0x0, 0x0, -1 }, \
	{ "TONGA", "TO", "TON", "", "", "TONGA TIME", "TOT", 46800, "", "", 0x0, 0x0, -1 }, \
	{ "TRINIDAD", "TT", "TTO", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "TRISTAN DA CUNHA", "SH", "SHN", "", "", "GREENWICH MEAN TIME", "GMT", 0, "", "", 0x0, 0x0, -1 }, \
	{ "TUNISIA", "TN", "TUN", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "TURKEY", "TR", "TUR", "", "", "TURKEY TIME", "TRT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "TURKMENISTAN", "TM", "TKM", "", "", "TURKMENISTAN TIME", "TMT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "TURKS AND CAICOS", "TC", "TCA", "", "", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "TUVALU", "TV", "TUV", "", "", "TUVALU TIME", "TVT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "UGANDA", "UG", "UGA", "", "", "EASTERN AFRICA TIME", "EAT", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "UKRAINE", "UA", "UKR", "", "", "EASTERN EUROPEAN TIME", "EET", 7200, "EASTERN EUROPEAN DAYLIGHT TIME", "EEDT", 0x3C00030200050001, 0xC4000409000500FF, -1 }, \
	{ "UKRAINE", "UA", "UKR", "", "", "MOSCOW STANDARD TIME", "MSK", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "UNITED ARAB EMIRATES", "AE", "ARE", "", "", "GULF STANDARD TIME", "GST", 14400, "", "", 0x0, 0x0, -1 }, \
	{ "UNITED KINGDOM", "GB", "GBR", "", "", "GREENWICH MEAN TIME", "GMT", 0, "BRITISH SUMMER TIME", "BST", 0x3C00010200050001, 0xC4000209000500FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ALABAMA", "AL", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ALASKA", "AK", "ALASKA STANDARD TIME", "AKST", -32400, "ALASKA DAYLIGHT TIME", "AKDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ALASKA", "AK", "HAWAII-ALEUTIAN STANDARD TIME", "HST", -36000, "HAWAII-ALEUTIAN DAYLIGHT TIME", "HDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ARIZONA", "AZ", "MOUNTAIN STANDARD TIME", "MST", -25200, "", "", 0x0, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ARKANSAS", "AR", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "CALIFORNIA", "CA", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "COLORADO", "CO", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "CONNECTICUT", "CT", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "DELAWARE", "DE", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "DISTRICT OF COLUMBIA", "DC", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "FLORIDA", "FL", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "FLORIDA", "FL", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "GEORGIA", "GA", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "HAWAII", "HI", "HAWAII-ALEUTIAN STANDARD TIME", "HST", -36000, "", "", 0x0, 0x0, -1 }, \
	{ "UNITED STATES", "US", "USA", "IDAHO", "ID", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "IDAHO", "ID", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "ILLINOIS", "IL", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "INDIANA", "IN", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "INDIANA", "IN", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "IOWA", "IA", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "KANSAS", "KS", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "KANSAS", "KS", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "KENTUCKY", "KY", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "KENTUCKY", "KY", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "LOUISIANA", "LA", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MAINE", "ME", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MARYLAND", "MD", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MASSACHUSETTS", "MA", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MICHIGAN", "MI", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MICHIGAN", "MI", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MINNESOTA", "MN", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MISSISSIPPI", "MS", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MISSOURI", "MO", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "MONTANA", "MT", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEBRASKA", "NE", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEBRASKA", "NE", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEVADA", "NV", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEVADA", "NV", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEW HAMPSHIRE", "NH", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEW JERSEY", "NJ", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEW MEXICO", "NM", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NEW YORK", "NY", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NORTH CAROLINA", "NC", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NORTH DAKOTA", "ND", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "NORTH DAKOTA", "ND", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "OHIO", "OH", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "OKLAHOMA", "OK", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "OREGON", "OR", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "OREGON", "OR", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "PENNSYLVANIA", "PA", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "RHODE ISLAND", "RI", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "SOUTH CAROLINA", "SC", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "SOUTH DAKOTA", "SD", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "SOUTH DAKOTA", "SD", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "TENNESSEE", "TN", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "TENNESSEE", "TN", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "TEXAS", "TX", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "TEXAS", "TX", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "UTAH", "UT", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "VERMONT", "VT", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "VIRGINIA", "VA", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "WASHINGTON", "WA", "PACIFIC STANDARD TIME", "PST", -28800, "PACIFIC DAYLIGHT TIME", "PDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "WEST VIRGINIA", "WV", "EASTERN STANDARD TIME", "EST", -18000, "EASTERN DAYLIGHT TIME", "EDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "WISCONSIN", "WI", "CENTRAL STANDARD TIME", "CST", -21600, "CENTRAL DAYLIGHT TIME", "CDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES", "US", "USA", "WYOMING", "WY", "MOUNTAIN STANDARD TIME", "MST", -25200, "MOUNTAIN DAYLIGHT TIME", "MDT", 0x3C00020200020001, 0xC400020A000100FF, -1 }, \
	{ "UNITED STATES VIRGIN ISLANDS", "VI", "VIR", "", "", "ATLANTIC STANDARD TIME", "AST", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "URUGUAY", "UY", "URY", "", "", "URUGUAY TIME", "UYT", -10800, "", "", 0x0, 0x0, -1 }, \
	{ "UZBEKISTAN", "UZ", "UZB", "", "", "UZBEKISTAN TIME", "UZT", 18000, "", "", 0x0, 0x0, -1 }, \
	{ "VANUATU", "VU", "VUT", "", "", "VANUATU TIME", "VUT", 39600, "", "", 0x0, 0x0, -1 }, \
	{ "VATICAN CITY", "VA", "VAT", "", "", "CENTRAL EUROPEAN TIME", "CET", 3600, "CENTRAL EUROPEAN DAYLIGHT TIME", "CEDT", 0x3C00020200050001, 0xC4000309000500FF, -1 }, \
	{ "VENEZUELA", "VE", "VEN", "", "", "VENEZUELAN STANDARD TIME", "VET", -14400, "", "", 0x0, 0x0, -1 }, \
	{ "VIETNAM", "VN", "VNM", "", "", "INDOCHINA TIME", "ICT", 25200, "", "", 0x0, 0x0, -1 }, \
	{ "WALLIS", "WF", "WLF", "", "", "WALLIS AND FUTUNA TIME", "WFT", 43200, "", "", 0x0, 0x0, -1 }, \
	{ "WESTERN SAHARA", "EH", "ESH", "", "", "WESTERN EUROPEAN DAYLIGHT TIME", "WEDT", 3600, "", "", 0x0, 0x0, -1 }, \
	{ "YEMEN", "YE", "YEM", "", "", "ARABIA STANDARD TIME", "AST", 10800, "", "", 0x0, 0x0, -1 }, \
	{ "ZAMBIA", "ZM", "ZMB", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 }, \
	{ "ZIMBABWE", "ZW", "ZWE", "", "", "CENTRAL AFRICA TIME", "CAT", 7200, "", "", 0x0, 0x0, -1 } \
}

#define TZ_COUNTRY_ALIASES_ENTRIES_m13 16
#define TZ_COUNTRY_ALIASES_TABLE_m13 { \
	{ "CHINA", "PEOPLE'S REPUBIC OF CHINA" }, \
	{ "CHINA", "PEOPLES REPUBIC OF CHINA" }, \
	{ "CZECH REPUBLIC", "CZECHIA" }, \
	{ "RUSSIA", "RUSSIAN FEDERATION" }, \
	{ "TURKS AND CAICOS", "TURKS & CAICOS" }, \
	{ "TURKS AND CAICOS", "TURKS" }, \
	{ "TURKS AND CAICOS", "CAICOS" }, \
	{ "UNITED KINGDOM", "UNITED KINGDOM OF GREAT BRITAIN & NORTHERN IRELAND" }, \
	{ "UNITED KINGDOM", "UNITED KINGDOM OF GREAT BRITAIN AND NORTHERN IRELAND" }, \
	{ "UNITED KINGDOM", "BRITAIN" }, \
	{ "UNITED KINGDOM", "ENGLAND" }, \
	{ "UNITED KINGDOM", "GREAT BRITAIN" }, \
	{ "UNITED KINGDOM", "NORTHERN IRELAND" }, \
	{ "UNITED KINGDOM", "SCOTLAND" }, \
	{ "UNITED KINGDOM", "WALES" }, \
	{ "UNITED STATES", "UNITED STATES OF AMERICA" } \
}

#define TZ_COUNTRY_ACRONYM_ALIASES_ENTRIES_m13 1
#define TZ_COUNTRY_ACRONYM_ALIASES_TABLE_m13 { \
	{ "GB", "UK" } \
}



//**********************************************************************************//
//***************************  DATABASE (DB) FUNCTIONS  ****************************//
//**********************************************************************************//

// Currently only PostGres databases are supported.

#ifdef DATABASE_m13

// Defines
#define DB_EXPECTED_ROWS_NO_ENTRY_m13	((si4) -1)

// Prototypes
tern		DB_check_result_m13(PGresult *result);
PGresult	*DB_execute_command_m13(PGconn *conn, const si1 *command, si4 *rows, si4 expected_rows);

#endif // DATABASE_m13



//**********************************************************************************//
//**********************  MED VERSIONS OF STANDARD FUNCTIONS  **********************//
//**********************************************************************************//

// calling interfaces generally POSIX's; extras via special values or varargs; FILE * params are void *.
// RETURN WIDTHS = LP64 glibc's (lengths si8, never off_t). DEVIATIONS: pid_t_m13 (ui8) ids; fread/fwrite_m13() si8;
// cp/md/mkdir/mv/rm/touch_m13() tern (test == TRUE_m13); stat family, mprotect_m13(), system_m13(): 0 or errno VALUE

#if defined MACOS_m13 || defined LINUX_m13
	typedef	struct stat		struct_stat_m13;
	typedef	struct statfs		struct_statfs_m13;  // no Windows equivalent: statfs_m13()/fstatfs_m13() are POSIX-only
#endif // MACOS_m13 || LINUX_m13
#ifdef WINDOWS_m13
	typedef	struct _stat64		struct_stat_m13;
#endif // WINDOWS_m13


si4		asprintf_m13(si1 **target, const si1 *fmt, ...) FMT_ATTR_m13(2, 3);
ui8		calloc_size_m13(void *address, ui8 el_size); // memory allocation size in number of elements
tern		cp_m13(const si1 *arg1, const si1 *arg2, ...);  // "cp_m13(src, tgt)" or "cp_m13(\"-R\", src, tgt)" (option LEADS); "-c" confirmed copy; cloud://, gs://, s3://
si4		errno_m13(void);  // returns platform independent value of errno
void		errno_reset_m13(void); // zero errno before calling functions that may set it
void		exit_exec_m13(const si1 *function, const si4 line, si4 status);  // called with exit_m13(si4 status) prototype (preproceesor adds function & line)
si4		fclose_m13(void *fp, tern fp_ptr);  // a FILE * or FILE_m13 *, or the address of either pointer (NULLed when what it points to is freed): the macro (end of header) sets fp_ptr from the argument's type
si4		fflush_m13(void *fp);  // FLUSH & SYNC WHERE THE FILE SYSTEM NEEDS IT: network fs also fsync()s; FUSE bucket: flush only; returns 0/EOF
si4		fileno_m13(void *fp);
tern		fisopen_m13(void *fp); // returns whether file is open
si8		flen_m13(void *fp); // returns length of file
si4		flock_m13(void *fp, si4 operation, ...); // varargs(FLOCK_TIMEOUT_m13 set): const si1 *nap_str; varargs(fp == FILE *): file_path, nap_str (may be NULL)
FILE_m13	*fopen_accum_m13(PRTY_ACCUM_m13 *acc, const si1 *path, const si1 *mode);
tern		FILE_set_bytes_accum_m13(void *fp, _Atomic si8 *accum, tern count_existing);  // this handle feeds accum (its length's changes); NULL detaches; count_existing adds the length now
void		*fopen_m13(const si1 *path, const si1 *mode, FILE_m13 *slot, ui2 permissions); // posix fopen(): a FILE * (+ 'n' no-truncate, 'c' clobber, C11 'x' exclusive create, 'd' DELETE shared (Windows); write modes create the dir); 'f': a FILE_m13 * ('m' MED file), in slot if given, else allocated; permissions: a created file's, an integer (0640) or a string ("640", "rw-r-----") (FILE_PERM_NONE_m13 or "": FILE_PERM_DEFAULT_m13; the umask narrows them); refused (E_FOPEN_m13): an empty mode, a slot or 'm' without 'f', a MED file written without 'f', permissions beyond rwx (no setuid, setgid or sticky) or not understood. Called with 2, 3 (slot or permissions) or 4 arguments (macro: end of header)
si4		fprintf_m13(void *fp, const si1 *fmt, ...) FMT_ATTR_m13(2, 3);
si4		fputc_m13(si4 c, void *fp);
// RETURN CONTRACT fread_m13()/fwrite_m13(): DELIBERATE POSIX DEVIATION: si8 (negative sentinels). >0 done; 0 none;
// short: partial, NOT reverted (bytes REMAIN). Failure = "return != n_elements"; the error code says WHY, not WHETHER.
//  -2 FLOCK_LOCKED_m13; -3 WRITE_SUCCEEDED_PARITY_FAILED_m13 no longer returned (parity marked stale)
#define WRITE_SUCCEEDED_PARITY_FAILED_m13	((si8) -3)

si8		fread_m13(void *ptr, si8 el_size, ui8 n_elements, void *fp, ...); // (el_size negative): non_blocking read
tern		heap_allocated_m13(void *address); // was this address handed out by malloc? NOT "may I free it": that is OWNERSHIP ('freeable' flag); last resort
void		*freopen_m13(const si1 *path, const si1 *mode, void *fp); // fp NULL: NEW FILE_m13 (caller fclose_m13()s). NULL before reopen: handle as it was; after: CLOSED
si4		fscanf_m13(void *fp, const si1 *fmt, ...);
si4		fseek_m13(void *fp, si8 offset, si4 whence);
si4		fstat_m13(si4 fd, struct_stat_m13 *sb);  // returns 0 on success, the SYSTEM ERRNO on error (family convention - G_exists_m13() needs ENOENT)
si4		fstat_fp_m13(void *fp, struct_stat_m13 *sb); // fstat() called with file pointer
#if defined MACOS_m13 || defined LINUX_m13
si4		fstatfs_m13(si4 fd, struct_statfs_m13 *sb); // POSIX-only; 0 or the SYSTEM ERRNO (G_exists_m13() needs ENOENT)
#endif
si8		ftell_m13(void *fp);
si4		ftruncate_m13(void *fp, si8 len);  // len is si8 (off_t is 32 bits on Windows): never cast a length to (off_t)
si8		fwrite_m13(void *ptr, si8 el_size, ui8 n_elements, void *fp, ...);   // (el_size negative): non-blocking write; varargs(fp == NULL): FILE *fp (as void *), si1 *path
si1		*getcwd_m13(si1 *buf, ui8 size);
si4		getpid_m13(void);  // si4, Linux's pid_t (process ids fit in 31 bits on all three OSs)
pid_t_m13	gettid_m13(void);  // pid_t_m13 (ui8), NOT Linux's 32-bit pid_t: macOS thread ids are 64-bit (see RETURN WIDTHS)
struct tm	*gmtime_r_m13(const time_t *timep, struct tm *result);  // posix gmtime_r(), any 64-bit time_t (Windows' own fails outside 1969-12-31 12:00 .. 3001)
// inverse semaphore functions [semaphores (with optional ownership) that unlock when count == 0]
tern		isem_chown_m13(isem_t_m13 *isem, pid_t_m13 tid); // ownership not required  [special tid values: ISEM_SELF_m13, ISEM_NO_OWNER_m13]
tern		isem_dec_m13(isem_t_m13 *sem); // ownership not required
tern		isem_destroy_m13(isem_t_m13 *isem); // ownership not required
ui4		isem_getcnt_m13(isem_t_m13 *isem); // ownership not required
tern		isem_inc_m13(isem_t_m13 *sem); // ownership or no owner required, or block
isem_t_m13	*isem_init_m13(isem_t_m13 *isem, ui4 init_val, const si1 *nap_str, const si1 *name, pid_t_m13 owner, tern free_on_destroy);
tern		isem_own_m13(isem_t_m13 *isem); // ownership or no owner required, or block
tern		isem_own_drained_m13(isem_t_m13 *isem, ui4 own_cnt); // owns first (blocks new increments), then blocks until count <= own_cnt (the caller's own share; usually 0)
tern		isem_setcnt_m13(isem_t_m13 *isem, ui4 count); // ownership or no owner required, or block
void		isem_show_m13(isem_t_m13 *isem); // ownership not required
tern		isem_tryinc_m13(isem_t_m13 *sem); // ownershipp or no owner required, or fail
tern		isem_tryown_m13(isem_t_m13 *isem); // no ownership required, or fail
tern		isem_tryown_drained_m13(isem_t_m13 *isem, ui4 own_cnt); // owns only if unowned or owner & count <= own_cnt, or fails leaving the isem as found
tern		isem_trysetcnt_m13(isem_t_m13 *isem, ui4 count); // ownership or no owner required, or fail
tern		isem_trywait_m13(isem_t_m13 *sem); // ownership or no owner required, or fail
tern		isem_trywait_noinc_m13(isem_t_m13 *isem); // ownership or no owner required, or fail
tern		isem_wait_m13(isem_t_m13 *sem); // ownership or no owner required, or block
tern		isem_wait_noinc_m13(isem_t_m13 *isem); // ownership or no owner required, or block
ui8		malloc_size_m13(void *address);
tern		md_m13(const si1 *dir); // synonym for mkdir(): mkdir -p analogue; TRUE_m13 on success (RETURN WIDTHS)
void		*memalign_m13(void *addr, si8 n_bytes, si4 alignment);  // (alignment == -1): page align; n_bytes = live extent at addr (REQUIRED - see the note at the definition)
void		*memset_m13(void *ptr, si4 val, si8 n_members, ...);  // vargargs(n_members < 0): const void *el_val (val == el_size)
tern		mkdir_m13(const si1 *dir); // make directory (mkdir -p analogue): TRUE_m13 on success (RETURN WIDTHS)
void		*memcpy_m13(void *target, const void *source, ui8 n_bytes);
void		*memmove_m13(void *target, const void *source, ui8 n_bytes);  // uses memcpy() if regions do not overlap
si4		mlock_m13(void *addr, si8 len);  // system-like return: 0 success, -1 failure, as mlock(2); (len < 0): len = -len, lock regardless of page alignment
si4		mprotect_m13(void *address, ui8 len, si4 protection);  // 0, or the errno VALUE - not -1 & errno (a documented deviation: RETURN WIDTHS, above)
si1		mreadable_m13(void *addr, ui8 len, tern full_range);  // checks if memory is readable, & returns alignment
si4		munlock_m13(void *addr, ui8 len);  // system-like return: 0 success, -1 failure, as munlock(2)
si1		mwritable_m13(void *addr, ui8 len, tern full_range);  // checks if memory is writable, & returns alignment
tern		mv_m13(const si1 *arg1, const si1 *arg2, ...);  // move/rename; "-c" first = confirmed (as cp_m13()); same-fs rename atomic; no "-R"; cloud as cp_m13()
si4		nanosleep_m13(struct timespec *tv);  // 0, or -1 & errno (EINVAL: a negative time) - see its body for the one-argument form
void		nap_m13(const si1 *nap_str);  // sleep with duration set by string
struct timespec	*nap_timespec_m13(const si1 *nap_str, struct timespec *nap);
si4		printf_m13(const si1 *fmt, ...) FMT_ATTR_m13(1, 2);
si4		pthread_create_m13(pthread_t_m13 *thread, pthread_attr_t_m13 *attributes, pthread_fn_m13 start_routine, void *arg); // new thread inherits spawner's current behavior (snapshot) as its base stack entry
pthread_rval_m13 pthread_trampoline_m13(void *arg);
si4		pthread_equal_m13(pthread_t_m13 thread_1, pthread_t_m13 thread_2);  // returns exactly 1 if same thread, 0 if not (POSIX guarantees only non-zero; narrowed so all platforms agree)
void		pthread_exit_m13(void *ptr);
si1		*pthread_getname_m13(pthread_t_m13 thread, si1 *thread_name, ui8 name_len);  // returns thread_name (NULL on failure), not pthread_getname_np()'s errno (RETURN WIDTHS)
si1		*pthread_getname_id_m13(pid_t_m13 _id, si1 *thread_name, ui8 name_len);  // get thread name by thread id
si4		pthread_join_m13(pthread_t_m13 thread, void **value_ptr);
si4		pthread_kill_m13(pthread_t_m13 thread, si4 signal);
si4		pthread_cond_broadcast_m13(pthread_cond_t_m13 *cond_p); // POSIX mirror: 0, or an errno
si4		pthread_cond_destroy_m13(pthread_cond_t_m13 *cond_p);
si4		pthread_cond_init_m13(pthread_cond_t_m13 *cond_p); // Linux: on CLOCK_MONOTONIC (library chooses the clock; no attributes)
si4		pthread_cond_reltimedwait_m13(pthread_cond_t_m13 *cond_p, pthread_mutex_t_m13 *mutex_p, si8 usecs); // wait at most usecs, RELATIVE, on a clock that never steps; 0, ETIMEDOUT or errno
si4		pthread_cond_signal_m13(pthread_cond_t_m13 *cond_p);
si4		pthread_cond_wait_m13(pthread_cond_t_m13 *cond_p, pthread_mutex_t_m13 *mutex_p);
si4		pthread_mutex_destroy_m13(pthread_mutex_t_m13 *mutex_p);
si4		pthread_mutex_init_m13(pthread_mutex_t_m13 *mutex_p, pthread_mutexattr_t_m13 *attr_p);
si4		pthread_mutex_lock_m13(pthread_mutex_t_m13 *mutex_p);
si4		pthread_mutex_trylock_m13(pthread_mutex_t_m13 *mutex_p);
si4		pthread_mutex_unlock_m13(pthread_mutex_t_m13 *mutex_p);
pthread_t_m13	pthread_self_m13(void);
si4		putc_m13(si4 c, void *fp);
si4		putch_m13(si4 c);
si4		putchar_m13(si4 c);
ui4		rand32_m13(void); // 32-bit random number using system generator
ui4		rand32_med_m13(void); // 32-bit random number using medlib generator (replicable sequences across platforms)
ui4		rand32_med_wz_m13(volatile ui4 *w, volatile ui4 *z); // faster, less convenient, version of rand32_med_m13()
ui8		rand64_m13(void); // 64-bit random number using system random number generator
ui8		rand64_med_m13(void); // 64-bit random number using medlib generator (replicable sequences across platforms)
ui8		rand64_med_wz_m13(volatile ui4 *w, volatile ui4 *z); // faster, less convenient, version of rand64_med_m13()
si8		random_m13(void); // 31-bit random number from the system generator; si8, value in [0, 2^31 - 1]
tern		rm_m13(const si1 *arg1, ...);  // remove (rm/rmdir): "-R" first = recursive (needed for a non-empty dir); cloud paths via G_cloud_service_m13()
si4		scanf_m13(const si1 *fmt, ...);
si4		sem_close_m13(sem_t_m13 *sem);  // sem_*_m13(): straight POSIX mirror (POSIX arguments & returns)
si4		sem_destroy_m13(sem_t_m13 *sem);
si4		sem_getvalue_m13(sem_t_m13 *sem, si4 *value);  // macOS: -1 & ENOSYS (as its own)
si4		sem_init_m13(sem_t_m13 *sem, si4 pshared, ui4 value);  // macOS & Windows: pshared != 0 -> -1 & ENOSYS
sem_t_m13	*sem_open_m13(const si1 *name, si4 oflag, ...);  // varargs(oflag & O_CREAT): mode_t mode (as ui4), ui4 value; SEM_FAILED_m13 & errno on failure
si4		sem_post_m13(sem_t_m13 *sem);
si4		sem_timedwait_m13(sem_t_m13 *sem, const struct timespec *abs_timeout);  // ETIMEDOUT at the absolute (CLOCK_REALTIME) time
si4		sem_trywait_m13(sem_t_m13 *sem);
si4		sem_unlink_m13(const si1 *name);
si4		sem_wait_m13(sem_t_m13 *sem);
si4		snprintf_m13(si1 *target, si4 target_field_bytes, const si1 *fmt, ...) FMT_ATTR_m13(3, 4);
si4		sprintf_m13(si1 *target, const si1 *fmt, ...) FMT_ATTR_m13(2, 3);
void		srand_med_m13(ui4 seed); // seed medlib random number generator
void		srand_med_wz_m13(ui4 seed, volatile ui4 *w, volatile ui4 *z); // faster, less convenient, version of srand_med_m13()
void		srandom_m13(ui4 seed); // seed system random number generator
si4		sscanf_m13(si1 *target, const si1 *fmt, ...);
si4		stat_m13(const si1 *path, struct_stat_m13 *sb);  // returns 0 on success, the SYSTEM ERRNO on error (family convention - G_exists_m13() needs ENOENT)
#if defined MACOS_m13 || defined LINUX_m13
si4		statfs_m13(const si1 *path, struct_statfs_m13 *sb); // POSIX-only; 0 or the SYSTEM ERRNO (G_exists_m13() needs ENOENT)
#endif
si8		strcat_m13(void *target, const void *source); // std strings or pstrs; pstr target grown as needed & must be a valid initialized pstr
ui8		strchar_m13(const void *string); // strlen() that returns number of characters in string regardless of multibyte characters; O(1) for pstrs
si4		strcmp_m13(const void *string_1, const void *string_2); // args are standard strings or pstrs (disambiguated by tag)
si8		strcpy_m13(void *target, const void *source); // std strings or pstrs; pstr target grown as needed & must be a valid initialized pstr
ui8		strlen_m13(const void *source); // arg is standard string or pstr (disambiguated by tag); O(1) for pstrs
si8		strncat_m13(void *target, const void *source, ui8 n_chars); // std strings or pstrs; pstr target grown as needed & must be a valid initialized pstr
			// STANDARD target: room for EXISTING content + n_chars + terminal zero (short result zero filled to n_chars)
si4		strncmp_m13(const void *string_1, const void *string_2, ui8 n_chars); // args are standard strings or pstrs (disambiguated by tag)
si8		strncpy_m13(void *target, const void *source, ui8 n_chars); // std strings or pstrs; pstr target grown as needed & must be a valid initialized pstr
si4		system_m13(const si1 *command, ...); // varargs(command = NULL): command, tern (as si4) null_std_streams, ui4 behavior; returns 0, errno or exit status
si4		system_pipe_m13(si1 **buffer_ptr, si8 buf_len, const si1 *command, ui4 flags, ...); // varargs(SP_BEHAVIOR_PASSED_m13 flag set): ui4 behavior)
												    // varargs(SP_SEPARATE_STREAMS_m13 flag set): si1 **e_buffer_ptr, si8 e_buf_len
												    // note: if both passed, behavior is first argument
void		tempclean_m13(void);
FILE_m13	*tempfile_m13(void);
si1		*tempnam_m13(si1 *path);
tern		touch_m13(const si1 *path);  // a shell analogue (touch), not a mirror: TRUE_m13 on success, not 0 (RETURN WIDTHS, above)
si4		truncate_m13(const si1 *path, si8 len);  // len is si8, not off_t (32 bits on Windows)
si4		vasprintf_m13(si1 **target, const si1 *fmt, va_list args);
si4		vfprintf_m13(void *fp, const si1 *fmt, va_list args);
si4		vprintf_m13(const si1 *fmt, va_list args);
si4		vsnprintf_m13(si1 *target, si4 target_field_bytes, const si1 *fmt, va_list args);
si4		vsprintf_m13(si1 *target, const si1 *fmt, va_list args);

// standard (& related) functions with AT_DEBUG_m13 versions
#ifndef AT_DEBUG_m13 // use these protoypes in all cases, defines will convert if needed
void	*aligned_alloc_m13(si8 alignment, si8 n_bytes);  // (alignment == -1): alignment = system page size; (n_bytes < 0): n_bytes = -n_bytes, all pages touched before return
tern	aligned_free_m13(void *ptr);  // must use this in Windows if pointer obtained from aligned_alloc_m13()
void	*calloc_m13(ui8 n_members, si8 el_size); // (el_size negative): level headers flag
void	**calloc_2D_m13(ui8 dim1, ui8 dim2, si8 el_size); // (el_size negative): level header flag
tern	free_m13(void *ptr);
void	free_2D_m13(void **ptr, ui8 dim1);
void	*malloc_m13(si8 n_bytes); // (n_bytes negative): level header flag
void	**malloc_2D_m13(ui8 dim1, si8 dim2_bytes); // (dim2_bytes negative): level headers flag
void	*realloc_m13(void *ptr, si8 n_bytes); // (n_bytes negative): level header flag
void	*recalloc_m13(void *ptr, ui8 curr_members, ui8 new_members, si8 el_size); // (el_size negative): level header flag
#endif // AT_DEBUG_m13

#define exit_m13(arg)			exit_exec_m13(__FUNCTION__, __LINE__, arg) // call with "G_pop_function_m13(void)" prototype

// "loop"s below deal with terminal semicolon (optimized out on compile)
#ifdef FT_DEBUG_m13
	#define return_m13(rval)		do { G_pop_function_m13(); return(rval); } while(0)
	#define return_void_m13			do { G_pop_function_m13(); return; } while(0)
	#define thread_return_m13(rval)		do { G_pop_function_m13(); G_thread_exit_m13(); return(rval); } while(0) // clears behavior stack & function stack, if it exists
	#define thread_return_null_m13		do { G_pop_function_m13(); G_thread_exit_m13(); return((pthread_rval_m13) 0); } while(0) // clears behavior stack & function stack, if it exists
#else
	#define return_m13(rval)		return(rval)
	#define return_void_m13			return
	#define thread_return_m13(rval)		do { G_thread_exit_m13(); return(rval); } while(0) // clears behavior stack & function stack, if it exists
	#define thread_return_null_m13		do { G_thread_exit_m13(); return((pthread_rval_m13) 0); } while(0) // clears behavior stack & function stack, if it exists
#endif // FT_DEBUG_m13

// CONFIRMED WRITES (rules at FILE_CONFIRM_STATUS_m13): fwrite_m13() keeps each landed span under the file mutex;
// a confirm syncs outside it & releases what it covered; after a failed sync every kept span is rewritten
typedef struct {
	si8	offset;
	si8	len;
	si8	uutc;	// when it was written (the cap's age)
} FILE_CONFIRM_SPAN_m13;

typedef struct FILE_CONFIRM_m13 {
	pthread_mutex_t_m13		mutex;		// a write & its span; a rewrite
	FILE_m13			*file;
	ui1				*buf;		// the spans in write order: each a FILE_CONFIRM_SPAN_m13 & its bytes, 8-byte aligned
	si8				used, size, n_spans;
	tern				sweeping;	// a confirm has it (FILE_confirm_mutex_m13)
	struct FILE_CONFIRM_m13		*next, *prev;	// the files confirmed on write (FILE_confirm_mutex_m13)
	si4				held;		// the holding thread's writes of the file under way (nested: its parity commit's)
	struct FILE_CONFIRM_m13		*held_next;	// the next confirm that thread holds
} FILE_CONFIRM_m13;

// Prototypes (library internal)
void	FILE_confirm_drop_m13(FILE_CONFIRM_m13 *fc, si8 n);
tern	FILE_confirm_keep_m13(FILE_CONFIRM_m13 *fc, const ui1 *bytes, si8 offset, si8 len, si8 now);
tern	FILE_confirm_mine_m13(FILE_CONFIRM_m13 *fc);
tern	FILE_confirm_pwrite_m13(FILE_CONFIRM_m13 *fc, const ui1 *bytes, si8 len, si8 offset);
tern	FILE_confirm_room_m13(FILE_CONFIRM_m13 *fc, si8 need);
tern	FILE_confirm_spans_m13(FILE_CONFIRM_m13 *fc);
si4	FILE_confirm_sync_m13(FILE_CONFIRM_m13 *fc, tern held);
void	FILE_confirm_test_zero_m13(FILE_CONFIRM_m13 *fc, tern held);
void	FILE_confirm_trip_m13(FILE_CONFIRM_m13 *fc, si8 age_usecs);

// Prototypes (library internal)
FILE_CONFIRM_m13	*FILE_confirm_write_begin_m13(FILE_m13 *fp);
void	FILE_confirm_write_end_m13(FILE_CONFIRM_m13 *fc, const ui1 *bytes, si8 offset, si8 len);
#ifdef FS_DEBUG_m13
void	FS_trace_m13(const si1 *op, const si1 *p1, const si1 *p2);
#endif
void srand_fork_thread_m13(void);
ui4 srand_seed_m13(void);

// Prototypes (library internal)
si4	cloud_service_of_path_m13(const si1 *path);
#if (defined MACOS_m13 || defined LINUX_m13)
tern	cloud_tool_m13(si1 *prefix);
const si1	*cloud_resolve_url_m13(const si1 *path, si1 *out);
tern	cloud_b64_crc32c_m13(const si1 *b64, ui4 *crc_out);
tern	cloud_object_crc32c_m13(const si1 *url, ui4 *crc_out);
tern	cloud_local_file_crc32c_m13(const si1 *path, ui4 *crc_out, tern drop_cache_first);
tern	cloud_rm_m13(const si1 *url, tern recursive);
tern	cloud_cp_file_m13(const si1 *src, const si1 *tgt, tern verify);
tern	cloud_cp_walk_up_m13(const si1 *src_dir, const si1 *tgt_url, tern verify);
tern	cloud_cp_walk_down_verify_m13(const si1 *local_dir, const si1 *src_url);
tern	cloud_cp_m13(const si1 *src, const si1 *tgt, tern recursive, tern verify);
#endif
void	cp_mark_replaced_m13(const si1 *src_dir, const si1 *tgt_dir);
void	FILE_bytes_note_m13(FILE_m13 *m13_fp);
tern	isem_block_m13(isem_t_m13 *isem, pid_t_m13 tid, ui4 own_cnt, si8 *warn_time);
void	isem_lazy_init_m13(isem_t_m13 *isem, const si1 *caller);
tern	isem_thread_exists_m13(pid_t_m13 tid);
tern	isem_trynap_m13(isem_t_m13 *isem, si8 *deadline);
tern	isem_warn_m13(isem_t_m13 *isem, pid_t_m13 tid, ui4 own_cnt);
#if defined(LINUX_m13)
tern	LX_readable_m13(const void *addr, ui8 len);
tern	LX_glibc_live_chunk_m13(void *address);
#endif
tern	rm_path_m13(const si1 *path, tern recursive);
#if (defined MACOS_m13 || defined LINUX_m13)
si4	rm_recursive_m13(const si1 *path);
#endif
si4	sem_fail_m13(const si1 *function, si4 err);
#if defined(WINDOWS_m13)
si4	sem_win_wait_m13(sem_t_m13 *sem, DWORD ms, const si1 *function);
#endif
#if (defined MACOS_m13 || defined LINUX_m13) && (defined MACOS_m13 || defined LINUX_m13)
si1	*shell_escape_globs_m13(const si1 *path, si1 *esc);
#endif
#if (defined MACOS_m13 || defined LINUX_m13)
si4	cp_recursive_m13(const si1 *src, const si1 *dst, tern verify);
#endif
#if defined(WINDOWS_m13)
tern	SP_drain_pipe_m13(HANDLE pipe_h, si1 **buf_p, si8 *buf_len_p, si8 *bytes_in_p, tern realloc_ok, si4 size_inc, tern *progress_p, tern *no_memory_p, tern *dropped_p);
#endif



//**********************************************************************************//
//*******************************  Password Tables  ********************************//
//**********************************************************************************//

// GENERATED by dev/gen_pw_tables.py -- edit the generator, not this block.

// breach-corpus passwords, most common first
#define PW_PASSWORDS_ENTRIES_m13	106
#define PW_PASSWORDS_m13 { \
	"123456","password","123456789","12345678","12345","qwerty","1234567","111111","1234567890","123123","abc123","1234", \
	"password1","iloveyou","000000","qwerty123","zaq12wsx","dragon","sunshine","princess","letmein","654321","monkey", \
	"27653","1qaz2wsx","123321","qwertyuiop","superman","asdfghjkl","trustno1","shadow","master","hello","freedom", \
	"whatever","qazwsx","michael","football","baseball","welcome","jesus","ninja","mustang","password123","admin", \
	"login","root","guest","test","user","secret","pass","access","flower","hottie","loveme","zaq1zaq1","hello123", \
	"charlie","donald","batman","soccer","harley","ranger","buster","thomas","robert","jordan","hunter","michelle", \
	"daniel","starwars","klaster","112233","george","computer","jessica","pepper","1111","zxcvbn","555555","11111111", \
	"131313","777777","pass1234","maggie","159753","aaaaaa","ginger","joshua","cheese","amanda","summer","love","ashley", \
	"nicole","chelsea","biteme","matthew","yankees","987654321","dallas","austin","thunder","taylor","matrix" }

// common English words, roughly frequency ordered
#define PW_WORDS_ENTRIES_m13	2539
#define PW_WORDS_m13 { \
	"the","and","that","have","for","not","with","you","this","but","his","from","they","say","her","she","will","one", \
	"all","would","there","their","what","out","about","who","get","which","when","make","can","like","time","just", \
	"him","know","take","people","into","year","your","good","some","could","them","see","other","than","then","now", \
	"look","only","come","its","over","think","also","back","after","use","two","how","our","work","first","well","way", \
	"even","new","want","because","any","these","give","day","most","man","find","here","thing","tell","very","still", \
	"should","through","much","where","before","too","same","right","down","life","around","another","old","great","big", \
	"high","different","small","large","next","early","young","important","few","public","bad","able","need","feel", \
	"three","state","never","become","between","really","something","family","own","leave","put","while","mean","keep", \
	"student","seem","however","talk","turn","start","might","show","hear","play","run","move","live","believe","hold", \
	"bring","happen","write","provide","sit","stand","lose","pay","meet","include","continue","set","learn","change", \
	"lead","understand","watch","follow","stop","create","speak","read","allow","add","spend","grow","open","walk","win", \
	"offer","remember","love","consider","appear","buy","wait","serve","die","send","expect","build","stay","fall","cut", \
	"reach","kill","remain","suggest","raise","pass","sell","require","report","decide","pull","house","home","water", \
	"world","school","room","mother","area","money","story","fact","month","lot","study","book","eye","job","word", \
	"business","issue","side","kind","head","far","black","long","little","happy","friend","baby","summer","winter", \
	"spring","autumn","january","february","march","april","may","june","july","august","september","october","november", \
	"december","monday","tuesday","wednesday","thursday","friday","saturday","sunday","music","movie","phone","computer", \
	"internet","email","password","login","account","online","game","player","team","sport","soccer","football", \
	"baseball","basketball","tennis","hockey","golf","swim","bike","car","truck","train","plane","boat","apartment", \
	"garden","kitchen","bedroom","office","college","university","teacher","doctor","nurse","hospital","patient", \
	"medicine","health","brain","heart","blood","bone","muscle","nerve","seizure","neurology","cardiology","surgery", \
	"clinic","research","science","data","analysis","result","method","system","network","server","database","file", \
	"folder","document","project","company","market","customer","service","product","price","dollar","bank","credit", \
	"card","cash","payment","order","shipping","delivery","red","blue","green","yellow","orange","purple","white", \
	"brown","gray","pink","silver","gold","north","south","east","west","city","town","country","america","canada", \
	"mexico","england","france","germany","spain","italy","china","japan","india","brazil","russia","australia","africa", \
	"europe","asia","dog","cat","bird","fish","horse","cow","pig","sheep","chicken","duck","rabbit","mouse","bear", \
	"lion","tiger","elephant","apple","banana","grape","lemon","peach","cherry","berry","melon","tomato","potato", \
	"carrot","onion","bread","cheese","milk","coffee","juice","beer","wine","pizza","burger","salad","soup","rice", \
	"pasta","correct","battery","staple","wrong","true","false","yes","maybe","always","often","above","below","under", \
	"inside","outside","near","away","front","top","bottom","left","middle","center","begin","end","finish","return", \
	"arrive","enter","exit","close","lock","unlock","push","carry","drop","lift","throw","catch","kick","hit","break", \
	"fix","destroy","repair","clean","dirty","wash","dry","cook","eat","drink","sleep","wake","dream","rest","teach", \
	"draw","paint","sing","dance","listen","shout","whisper","laugh","cry","smile","frown","angry","sad","glad","afraid", \
	"brave","strong","weak","fast","slow","quick","easy","hard","simple","difficult","heavy","light","dark","bright", \
	"loud","quiet","warm","cold","hot","cool","wet","fresh","ancient","modern","late","soon","later","during","until", \
	"since","sometimes","rarely","usually","seldom","daily","weekly","monthly","yearly","today","tomorrow","yesterday", \
	"morning","afternoon","evening","night","noon","midnight","hour","minute","second","week","decade","century", \
	"season","weather","rain","snow","wind","storm","cloud","sun","moon","star","sky","earth","ground","land","sea", \
	"ocean","river","lake","mountain","hill","valley","forest","tree","flower","grass","leaf","root","branch","seed", \
	"fruit","vegetable","meat","egg","salt","sugar","spice","oil","butter","flour","dough","cake","pie","cookie","candy", \
	"chocolate","table","chair","desk","bed","sofa","lamp","door","window","wall","floor","ceiling","roof","stair", \
	"gate","fence","yard","garage","street","road","path","bridge","tunnel","building","tower","castle","church", \
	"temple","museum","library","store","shop","hotel","restaurant","cafe","theater","cinema","park","beach","island", \
	"desert","jungle","farm","field","barn","paper","pen","pencil","page","chapter","poem","song","note","sound","voice", \
	"noise","silence","number","letter","sentence","line","list","chart","graph","picture","photo","image","video", \
	"film","color","shape","circle","square","triangle","round","flat","sharp","smooth","rough","thick","thin","wide", \
	"narrow","deep","shallow","short","tall","low","tiny","huge","giant","parent","father","son","daughter","brother", \
	"sister","uncle","aunt","cousin","nephew","niece","grandfather","grandmother","husband","wife","child","neighbor", \
	"stranger","person","group","crowd","king","queen","prince","princess","knight","soldier","captain","general", \
	"president","leader","boss","worker","farmer","driver","pilot","sailor","police","fire","chef","waiter","clerk", \
	"lawyer","judge","scientist","engineer","artist","writer","face","ear","nose","mouth","tooth","tongue","lip","chin", \
	"neck","shoulder","arm","elbow","hand","finger","thumb","chest","stomach","leg","knee","foot","toe","skin","hair", \
	"nail","lung","liver","kidney","lucky","funny","silly","crazy","smart","clever","wise","foolish","nice","rude", \
	"polite","honest","question","answer","problem","solution","reason","cause","effect","difference","example","power", \
	"energy","force","speed","heat","wave","space","matter","atom","cell","gene","metal","wood","stone","glass", \
	"plastic","cloth","leather","rubber","steel","iron","copper","across","along","beside","third","fourth","fifth", \
	"last","previous","final","single","double","triple","half","quarter","zero","four","five","six","seven","eight", \
	"nine","ten","eleven","twelve","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety","hundred", \
	"thousand","million","billion","violet","golden","dragon","eagle","wolf","shark","falcon","phoenix","cobra","viper", \
	"hawk","raven","fox","panther","secure","safety","private","secret","hidden","locked","key","code","cipher","crypt", \
	"guard","sample","record","signal","channel","filter","value","point","range","limit","level","scale","unit", \
	"hippocampus","amygdala","cortex","cortical","thalamus","cerebellum","cerebral","temporal","frontal","parietal", \
	"occipital","lobe","gyrus","sulcus","neuron","neuronal","synapse","axon","dendrite","myelin","glia","astrocyte", \
	"epilepsy","epileptic","ictal","interictal","postictal","aura","convulsion","spike","complex","spindle","rhythm", \
	"alpha","beta","gamma","delta","theta","oscillation","frequency","amplitude","voltage","microvolt","electrode", \
	"contact","montage","bipolar","referential","reference","impedance","artifact","notch","sampling","recording", \
	"acquisition","monitor","telemetry","ambulatory","implant","depth","grid","strip","stereo","eeg","ecog","seeg","emg", \
	"ecg","ekg","eog","mri","ctscan","pet","spect","fmri","imaging","scan","slice","volume","subject","session", \
	"segment","annotation","event","marker","onset","offset","duration","latency","diagnosis","prognosis","treatment", \
	"therapy","medication","dose","focus","lateralization","localization","resection","ablation","stimulation", \
	"neurostimulator","pacemaker","clinical","protocol","consent","deidentified","anonymous","encrypted","archive", \
	"backup","rem","nrem","stage","staging","hypnogram","arousal","apnea","snore","respiration","oxygen","saturation", \
	"rate","pulse","pressure","temperature","vital","sign","alarm","threshold","baseline","neurologist","epileptologist", \
	"technologist","technician","physician","resident","fellow","ward","admission","discharge","summary","ability", \
	"absence","accept","accident","accurate","achieve","acid","act","active","actual","addition","address","admire", \
	"admit","adult","advance","advice","affect","afford","again","against","age","agency","agent","agree","ahead","aid", \
	"aim","air","aircraft","album","alcohol","alive","almost","alone","already","although","amazing","among","amount", \
	"analyze","anger","animal","announce","annual","anxiety","anybody","anyone","anything","anyway","anywhere","apart", \
	"apologize","appeal","apply","appoint","approach","approve","architect","argue","arise","army","arrange","arrest", \
	"art","article","ashamed","aside","ask","asleep","aspect","assist","assume","attach","attack","attempt","attend", \
	"attention","attitude","attract","audience","author","available","average","avoid","awake","award","aware","awful", \
	"background","backward","bacteria","badly","bag","balance","ball","band","bar","barrier","base","basic","basis", \
	"basket","bath","battle","bean","beard","beat","beautiful","beauty","behalf","behave","behind","belief","bell", \
	"belong","belt","bench","bend","beneath","benefit","best","bet","better","beyond","bicycle","bill","bind","birth", \
	"birthday","bit","bite","bitter","blade","blame","blank","blanket","bleed","bless","blind","block","blow","board", \
	"body","boil","bomb","boot","border","boring","born","borrow","both","bother","bottle","bounce","bound","bowl","box", \
	"boy","brand","breakfast","breast","breath","breathe","breed","brick","brief","broad","broken","brush","bubble", \
	"bucket","budget","bullet","bunch","burden","burn","burst","bury","bus","bush","busy","button","cabin","cable", \
	"calculate","calendar","call","calm","camera","camp","campaign","canal","cancel","cancer","candidate","candle", \
	"capable","capital","capture","carbon","care","career","careful","cart","case","cast","casual","category","cattle", \
	"caution","cave","cease","celebrate","cement","ceremony","certain","chain","challenge","chamber","champion","chance", \
	"character","charge","charity","charm","chase","cheap","cheat","check","cheek","cheer","chemical","chief", \
	"childhood","chill","choice","choose","chop","circuit","circumstance","citizen","civil","claim","class","classic", \
	"clear","click","client","climate","climb","clock","club","coach","coal","coast","coat","coin","collapse","collar", \
	"collect","colony","column","combine","comfort","command","comment","commit","common","communicate","community", \
	"compare","compete","complain","complete","concept","concern","conclude","concrete","condition","conduct","confirm", \
	"conflict","confuse","connect","consist","constant","construct","consult","consume","contain","content","contest", \
	"context","contract","contrast","contribute","control","convince","copy","core","corn","corner","cost","cotton", \
	"couch","cough","council","count","county","couple","courage","course","court","cover","crack","craft","crash", \
	"cream","creature","crew","crime","crisis","critic","crop","cross","crown","crucial","cruel","crush","crystal", \
	"culture","cup","cure","curious","current","curtain","curve","custom","cycle","damage","danger","dare","date","dawn", \
	"dead","deal","dear","death","debate","debt","deck","declare","decline","decorate","decrease","deer","defeat", \
	"defend","define","degree","delay","deliver","demand","democracy","demonstrate","deny","depart","depend","deposit", \
	"derive","describe","deserve","design","desire","despite","detail","detect","determine","develop","device","devote", \
	"diamond","diary","dictionary","diet","differ","dig","dinner","direct","dirt","disagree","disappear","disaster", \
	"discipline","discover","discuss","disease","dish","dismiss","display","distance","distinct","distribute","district", \
	"disturb","divide","divorce","domestic","dominate","donate","dot","doubt","dozen","draft","drag","drama","dress", \
	"drive","drug","drum","due","dull","dump","dust","duty","each","eager","earn","ease","economy","edge","edit", \
	"educate","effort","either","elderly","elect","electric","elegant","element","elevator","else","emerge","emergency", \
	"emotion","emphasis","employ","empty","enable","encourage","enemy","engage","engine","enhance","enjoy","enormous", \
	"enough","entire","entry","envelope","environment","equal","equip","era","error","escape","especially","essay", \
	"essential","establish","estate","estimate","ever","every","evidence","evil","exact","examine","exceed","excellent", \
	"except","exchange","excite","exclude","excuse","execute","exercise","exhibit","exist","expand","expense", \
	"experience","experiment","expert","explain","explore","export","expose","express","extend","extent","external", \
	"extra","extreme","fabric","factor","factory","fade","fail","faint","fair","faith","fame","familiar","famous","fan", \
	"fancy","fantasy","fashion","fat","fate","fault","favor","fear","feather","feature","federal","fee","feed","female", \
	"festival","fetch","fever","fiber","fiction","fight","figure","fill","finance","fine","firm","fit","flag","flame", \
	"flash","flavor","flee","flesh","flight","float","flood","flow","fluid","fly","fold","food","fool","foreign", \
	"forget","forgive","fork","form","formal","former","fortune","forward","found","frame","free","freeze","frequent", \
	"frighten","fuel","full","fun","function","fund","funeral","fur","furniture","further","future","gain","gallery", \
	"gang","gap","garbage","gas","gather","gear","gender","generate","gentle","genuine","gesture","ghost","gift","girl", \
	"global","glove","glue","goal","goat","god","goods","govern","grab","grade","grain","grand","grant","grave","greet", \
	"grey","grief","grin","grip","grocery","guess","guest","guide","guilty","gun","guy","habit","hall","handle","hang", \
	"harbor","harm","hat","hate","heal","heaven","heel","height","hell","hello","help","hence","hero","hesitate","hide", \
	"hint","hip","hire","history","hobby","hole","holiday","hollow","holy","honey","honor","hook","hope","horizon", \
	"horn","horror","host","household","housing","human","humble","humor","hunger","hunt","hurry","hurt","ice","idea", \
	"ideal","identify","idle","ignore","ill","illegal","imagine","immediate","impact","imply","import","impose", \
	"impress","improve","impulse","income","increase","indeed","independent","index","indicate","individual","indoor", \
	"industry","infant","infect","inflation","influence","inform","initial","injure","inner","innocent","input", \
	"inquiry","insect","insight","insist","inspire","install","instance","instead","institute","instruct","instrument", \
	"insurance","intend","intense","interest","interior","internal","international","interpret","interview","introduce", \
	"invent","invest","investigate","invite","involve","item","jacket","jail","jam","jar","jaw","jazz","jealous","jeans", \
	"jet","jewel","join","joint","joke","journal","journey","joy","jump","junior","jury","justice","justify","keen", \
	"kid","kiss","knife","knock","knowledge","lab","label","labor","lack","ladder","lady","language","lap","launch", \
	"law","lawn","lay","layer","lazy","league","lean","leap","least","lecture","legal","legend","lend","length","lens", \
	"less","lesson","let","liberal","license","lie","limb","link","liquid","literature","load","loan","local","locate", \
	"log","logic","lonely","loop","loose","lord","loss","loyal","luck","lunch","luxury","machine","mad","magazine", \
	"magic","mail","main","maintain","major","male","mall","manage","manner","manual","many","map","margin","mark", \
	"marriage","mask","mass","master","match","material","math","mature","maximum","mayor","meal","measure","media", \
	"medical","medium","melt","member","memory","mental","mention","menu","mercy","mere","merit","message","mild","mile", \
	"military","mind","mine","minimum","minister","minor","mirror","miss","mission","mistake","mix","mobile","mode", \
	"model","moderate","modest","modify","moment","monkey","mood","moral","more","mortgage","motion","motor","mud", \
	"multiple","murder","must","mutual","mystery","naked","name","nation","native","natural","nature","navy","neat", \
	"necessary","negative","neglect","negotiate","neither","nest","net","neutral","news","nobody","nod","none","nor", \
	"normal","nothing","notice","notion","novel","nowhere","nuclear","nut","object","observe","obtain","obvious", \
	"occasion","occupy","occur","odd","off","offend","officer","official","okay","olive","omit","once","onto","operate", \
	"opinion","opponent","opportunity","oppose","option","ordinary","organ","organize","origin","otherwise","ought", \
	"outcome","outdoor","outer","output","oven","overall","overcome","owe","owner","pace","pack","package","pain","pair", \
	"palace","pale","palm","pan","panel","panic","parade","part","participate","particular","partner","party","passage", \
	"passenger","passion","past","pattern","pause","peace","peak","penalty","pepper","per","percent","perfect","perform", \
	"perhaps","period","permanent","permit","personal","persuade","phase","phrase","physical","piano","pick","piece", \
	"pile","pill","pin","pipe","pitch","pity","place","plain","plan","plant","plate","platform","pleasant","please", \
	"pleasure","plenty","plot","plug","plus","pocket","poet","poison","pole","policy","polish","political","poll","pool", \
	"poor","pop","popular","population","port","portion","portrait","pose","position","positive","possess","possible", \
	"post","pot","potential","pound","pour","poverty","powder","practical","practice","praise","pray","precise", \
	"predict","prefer","pregnant","premium","prepare","present","preserve","press","pretend","pretty","prevent","pride", \
	"priest","primary","prime","principle","print","prior","prison","prize","probably","proceed","process","produce", \
	"profession","profile","profit","program","progress","promise","promote","prompt","proof","proper","property", \
	"proportion","propose","protect","proud","prove","publish","pump","punch","punish","purchase","pure","purpose", \
	"pursue","puzzle","qualify","quality","quantity","quit","quite","quote","race","radio","rail","rank","rapid","rare", \
	"rather","ratio","raw","react","ready","real","realize","recall","receive","recent","recipe","recognize","recommend", \
	"recover","reduce","refer","reflect","reform","refuse","regard","region","regret","regular","reject","relate", \
	"relax","release","relevant","relief","religion","rely","remark","remind","remote","remove","rent","repeat", \
	"replace","reply","represent","request","rescue","reserve","resist","resolve","resource","respect","respond", \
	"restore","retain","retire","reveal","revenue","reverse","review","revolution","reward","rich","rid","ride","ridge", \
	"rifle","ring","riot","rise","risk","roast","rob","rock","role","roll","rope","rose","route","routine","row","royal", \
	"rub","ruin","rule","rural","rush","sacred","safe","sail","salary","sale","sand","satisfy","sauce","save","scare", \
	"scatter","scene","schedule","scheme","score","scratch","scream","screen","script","seal","search","seat","section", \
	"sector","seek","seize","select","self","senior","sense","separate","series","serious","settle","several","severe", \
	"sew","shade","shadow","shake","shall","shame","share","shave","shed","sheet","shelf","shell","shelter","shield", \
	"shift","shine","ship","shirt","shock","shoe","shoot","shore","shot","shower","shrink","shut","sick","sight","silk", \
	"similar","sin","sink","sir","site","situation","size","skill","skirt","slave","slide","slight","slip","smell", \
	"smoke","snake","soap","social","society","sock","soft","soil","solid","solve","sorry","sort","soul","source", \
	"spare","special","species","specific","speech","spell","sphere","spin","spirit","split","spoil","spot","spread", \
	"spy","squeeze","stable","staff","stake","standard","stare","station","steady","steal","steam","steep","step", \
	"stick","stiff","stir","stock","straight","strange","strategy","stream","strength","stress","stretch","strike", \
	"string","stroke","structure","struggle","studio","stuff","stupid","style","submit","substance","succeed","success", \
	"such","sudden","suffer","suit","super","supply","support","suppose","sure","surface","surprise","surround","survey", \
	"survive","suspect","sustain","swallow","swear","sweat","sweep","sweet","swing","switch","sword","symbol","sympathy", \
	"tail","tale","talent","tank","tape","target","task","taste","tax","tea","tear","technical","technique","technology", \
	"teeth","telephone","temporary","tempt","tend","tension","tent","term","terrible","territory","terror","test","text", \
	"thank","theme","theory","thirst","thorough","those","though","thought","thread","threat","throat","thunder","thus", \
	"ticket","tide","tie","tight","tip","tire","title","together","toilet","tone","tonight","tool","topic","total", \
	"touch","tough","tour","toward","toy","trace","track","trade","tradition","traffic","transfer","transform", \
	"translate","transport","trap","travel","treat","trend","trial","tribe","trick","trip","troop","trouble","trust", \
	"truth","try","tube","tune","twice","twin","twist","type","typical","ugly","ultimate","umbrella","unable","undergo", \
	"unfair","uniform","union","unique","unite","universe","unknown","unless","unlike","unusual","upon","upper","upset", \
	"urban","urge","urgent","useful","usual","utility","vacation","valid","van","variety","various","vast","vehicle", \
	"venture","version","vertical","vessel","veteran","via","victim","victory","view","village","violate","violence", \
	"virtue","virus","visible","vision","visit","visual","vote","voyage","wage","wander","war","warn","waste","wealth", \
	"weapon","wear","web","wedding","weigh","welcome","welfare","wheat","wheel","whether","whole","whom","whose","why", \
	"widow","width","wild","wing","wipe","wire","wish","witness","woman","wonder","wool","worry","worse","worship", \
	"worth","wound","wrap","yet","yield","youth","zone" }

// common given names & surnames
#define PW_NAMES_ENTRIES_m13	169
#define PW_NAMES_m13 { \
	"james","robert","john","michael","david","william","richard","joseph","thomas","charles","christopher","daniel", \
	"matthew","anthony","mark","donald","steven","paul","andrew","joshua","kenneth","kevin","brian","george","timothy", \
	"ronald","jason","edward","jeffrey","ryan","jacob","gary","nicholas","eric","jonathan","stephen","larry","justin", \
	"scott","brandon","benjamin","samuel","gregory","frank","alexander","raymond","patrick","jack","dennis","jerry", \
	"tyler","aaron","jose","adam","nathan","henry","zachary","douglas","peter","kyle","noah","ethan","jeremy","walter", \
	"christian","keith","roger","terry","mary","patricia","jennifer","linda","elizabeth","barbara","susan","jessica", \
	"sarah","karen","nancy","lisa","margaret","betty","sandra","ashley","dorothy","kimberly","emily","donna","michelle", \
	"carol","amanda","melissa","deborah","stephanie","rebecca","laura","sharon","cynthia","kathleen","amy","shirley", \
	"angela","helen","anna","brenda","pamela","nicole","samantha","katherine","christine","debra","rachel","carolyn", \
	"janet","catherine","maria","heather","diane","ruth","julie","olivia","smith","johnson","williams","brown","jones", \
	"garcia","miller","davis","rodriguez","martinez","hernandez","lopez","gonzalez","wilson","anderson","taylor","moore", \
	"jackson","martin","lee","perez","thompson","white","harris","sanchez","clark","ramirez","lewis","robinson","walker", \
	"young","allen","king","wright","torres","nguyen","hill","flores","green","adams","nelson","baker","hall","rivera", \
	"campbell","mitchell","carter","roberts" }



//**********************************************************************************//
//*********************************  MED Records  **********************************//
//**********************************************************************************//


//**********************************************************************************//
//*******************************  MED Check (MCHK)  *******************************//
//**********************************************************************************//

// MED verification: a READ-ONLY walk of a MED path (session, channel, segment or file) returning a FINDINGS LIST;
// check_MED prints it, repair_MED repairs from it & re-runs it. A failing call becomes a finding (never aborts);
// an unexaminable path is an ERROR finding, never an empty list. Finding codes are STABLE (never renumbered).

// Constants
#define MCHK_MESSAGE_BYTES_m13			256
#define MCHK_REPORT_INITIAL_FINDINGS_m13	64 // findings array grows by doubling
#define MCHK_REPEAT_CAP_m13			8 // per file, per code: findings beyond this are summed into one "and N more" line
#define MCHK_PARITY_XOR_BLOCK_BYTES_m13	((si8) 1 << 20) // the parity xor recompute reads the parity & its members in blocks of this
#define MCHK_TS_HEADER_READ_BYTES_m13		((si8) 1 << 16) // a block header (fixed + variable + model regions) is read in one piece up to this
#define MCHK_RATE_TOLERANCE_m13			((sf8) 0.001) // relative: block timing vs the metadata's sampling frequency

// coverage flags (report->flags = requested, report->checked = performed)
#define MCHK_FL_STRUCTURE_m13		((ui8) 1 << 0) // directory & file layout: names, numbering (& segments not on this volume), expected file sets, empty & short files
#define MCHK_FL_HEADERS_m13		((ui8) 1 << 1) // universal headers: type vs extension, version, UID agreement across tiers, times, entry counts & sizes, encryption map
#define MCHK_FL_TS_INDEX_m13		((ui8) 1 << 2) // time series index vs data: offsets land on blocks, order, contiguity, terminal entry
#define MCHK_FL_TS_BLOCKS_m13		((ui8) 1 << 3) // block headers: UID, byte chaining, regions inside the block, algorithm, encryption flag vs header, span
#define MCHK_FL_TS_META_m13		((ui8) 1 << 4) // metadata section 2 counts & maxima vs the data walk
#define MCHK_FL_RECORDS_m13		((ui8) 1 << 5) // record index vs data, record headers, order, Sgmt records vs actual segments
#define MCHK_FL_VIDEO_m13		((ui8) 1 << 6) // video index vs files, frame & file numbering, video metadata counts
#define MCHK_FL_CROSS_m13		((ui8) 1 << 7) // session / channel / segment tiers agree (times, sampling frequencies, Sgmt tiers)
#define MCHK_FL_CRC_m13			((ui8) 1 << 8) // EXPENSIVE: header, body & block / record CRCs (reads every byte)
#define MCHK_FL_DECODE_m13		((ui8) 1 << 9) // EXPENSIVE: decode every block from a plaintext copy: robustness only (CRCs are the integrity check)
#define MCHK_FL_CSIG_m13		((ui8) 1 << 10) // EXPENSIVE: CSig attestation digests recomputed
#define MCHK_FL_PARITY_m13		((ui8) 1 << 11) // EXPENSIVE: pcrc trailers (per-block CRCs appended to a file) verified where present
#define MCHK_FL_PARITY_FILES_m13	((ui8) 1 << 12) // EXPENSIVE: session walk checks parity FILES (pcrc, manifest, members); xor not recomputed (PRTY_verify_m13())
#define MCHK_FL_PARITY_XOR_m13		((ui8) 1 << 13) // EXPENSIVE: parity xor recomputed (reads every member; needs PARITY_FILES_m13); not in ALL (doubles a check)
#define MCHK_FL_QUICK_m13		( MCHK_FL_STRUCTURE_m13 | MCHK_FL_HEADERS_m13 | MCHK_FL_TS_INDEX_m13 | MCHK_FL_TS_BLOCKS_m13 | MCHK_FL_TS_META_m13 | MCHK_FL_RECORDS_m13 | MCHK_FL_VIDEO_m13 | MCHK_FL_CROSS_m13 )
#define MCHK_FL_ALL_m13			( MCHK_FL_QUICK_m13 | MCHK_FL_CRC_m13 | MCHK_FL_DECODE_m13 | MCHK_FL_CSIG_m13 | MCHK_FL_PARITY_m13 | MCHK_FL_PARITY_FILES_m13 )  // everything

// severities (0 = resolve from the finding's table default)
#define MCHK_SEV_DEFAULT_m13		((si1) 0)
#define MCHK_JITTER_AFTER_m13		((sf8) 2.0) // first sample may lag T by this many periods beyond its grid (1.8 seen on a real 40 kHz stream)
#define MCHK_JITTER_FRACTION_m13	((sf8) 0.25) // first sample's grid jitter allowance, fraction of a period (measured: rig servo ~2 us at 32 kHz)
#define MCHK_PERIOD_UNKNOWN_m13		((sf8) -1.0) // sample period unknown (section 2 unreadable, no contiguous blocks): boundary WINDOW judges lower bound only
#define MCHK_SEV_INFO_m13		((si1) 1) // not a defect: something not checked, or normal variation worth a line
#define MCHK_SEV_WARNING_m13		((si1) 2) // suspicious or non-canonical, but the data reads
#define MCHK_SEV_ERROR_m13		((si1) 3) // data unreadable, or at risk of being read wrongly

// finding codes: STABLE - never renumbered or reused (repair_MED keys on them). Groups: 0xx general, 1xx structure,
// 2xx universal headers, 3xx time series, 4xx records, 5xx video, 6xx cross-tier, 7xx pcrc / parity.
#define MCHK_F_NONE_m13				0
#define MCHK_F_NOT_CHECKED_m13			1   // INFO: a check was skipped (no password, feature not requested, or DAMAGED parity member; see 703)
#define MCHK_F_INTERNAL_m13			2   // ERROR: a library call failed inside a check (message carries the library error)
#define MCHK_F_OPEN_FAILED_m13			3   // ERROR: the path could not be opened / read
#define MCHK_F_PATH_NOT_MED_m13			100 // ERROR: not a recognizable MED path (no MED type from extension or contents)
#define MCHK_F_PATH_MISSING_m13			101 // ERROR: the path does not exist
#define MCHK_F_NAME_MISMATCH_m13		102 // ERROR: a component is not named for its parent (channel dir vs its files, segment dir vs its files)
#define MCHK_F_SEGMENT_NUMBERING_m13		103 // ERROR: segment below the highest absent with no Sgmt record naming it, or duplicated; video not 1..N
#define MCHK_F_FILE_MISSING_m13			104 // ERROR: an expected member is absent (data without index, index without metadata, ...)
#define MCHK_F_FILE_UNEXPECTED_m13		105 // INFO: a file the layout does not account for
#define MCHK_F_FILE_EMPTY_m13			106 // ERROR: zero length
#define MCHK_F_FILE_SHORT_m13			107 // ERROR: shorter than a universal header
#define MCHK_F_CHANNEL_SET_VARIES_m13		108 // INFO: not every channel appears in every segment (normal for sparse sets)
#define MCHK_F_SEGMENT_NOT_ON_VOLUME_m13	109 // INFO: segment below the highest has no directory but a Sgmt names it (rolled off); WARNING if unconfirmable
#define MCHK_F_UH_TYPE_CODE_m13			200 // ERROR: universal header type code disagrees with the file's extension
#define MCHK_F_UH_VERSION_m13			201 // ERROR: MED version not readable by this library
#define MCHK_F_UH_HEADER_CRC_m13		202 // ERROR: header CRC invalid
#define MCHK_F_UH_BODY_CRC_m13			203 // ERROR: body CRC invalid (MCHK_FL_CRC_m13)
#define MCHK_F_UH_CRC_NOT_RECORDED_m13		204 // WARNING: a CRC field holds CRC_NO_ENTRY_m13 - nothing to validate against
#define MCHK_F_UH_SESSION_UID_m13		205 // ERROR: session UID differs from the session's
#define MCHK_F_UH_CHANNEL_UID_m13		206 // ERROR: channel UID differs from the channel's
#define MCHK_F_UH_SEGMENT_UID_m13		207 // ERROR: segment UID differs from the segment's
#define MCHK_F_UH_TIMES_m13			208 // ERROR: times unordered, or a required time is NO_ENTRY, or outside the enclosing tier
#define MCHK_F_UH_ENTRIES_m13			209 // ERROR: number_of_entries disagrees with the file's contents
#define MCHK_F_UH_MAX_ENTRY_SIZE_m13		210 // ERROR: maximum_entry_size is smaller than an entry in the file
#define MCHK_F_UH_ENCRYPTION_MAP_m13		211 // ERROR: encryption map invalid for the file's type
#define MCHK_F_UH_NOT_SETTLED_m13		212 // WARNING: the header was never settled (counts / end times NO_ENTRY): an interrupted writer
#define MCHK_F_UH_NAMES_m13			213 // WARNING: session / channel names or segment number in the header disagree with the path (readers use the path)
#define MCHK_F_UH_VERSION_MIXED_m13		214 // ERROR: MED 1.0 & 1.1 files in one tree (unfinished update or foreign files); one finding on a session
#define MCHK_F_UH_ONE_KEY_BOX_m13		217 // ERROR: a one-key (X25519-only) recovery anchor or grant slot - not MED (MED's are hybrid): readers refuse it
#define MCHK_F_UH_GRANT_BLOCK_m13		216 // ERROR: a hybrid grant slot & its section-1 grant block disagree - a slot with no ciphertext, a ciphertext with no slot, or other key ids: a grant operation that did not finish, or files brought in from another copy
#define MCHK_F_UH_CRYPTO_MIXED_m13		215 // ERROR: files of one tree carry differing password / key data (unfinished change or foreign files)
#define MCHK_F_TS_INDEX_OFFSET_ORDER_m13	300 // ERROR: index file offsets not increasing
#define MCHK_F_TS_INDEX_NO_BLOCK_m13		301 // ERROR: no block header at an index entry's offset
#define MCHK_F_TS_INDEX_TIME_ORDER_m13		302 // ERROR: index start times not increasing
#define MCHK_F_TS_INDEX_SAMPLE_ORDER_m13	303 // ERROR: index sample numbers not increasing, or a delta disagrees with the block's sample count
#define MCHK_F_TS_INDEX_TERMINAL_m13		304 // ERROR: terminal index entry missing or not at the data file's end / sample count
#define MCHK_F_TS_INDEX_DISCONTINUITY_m13	305 // WARNING: index discontinuity marks disagree with the block flags
#define MCHK_F_TS_INDEX_BYTES_m13		306 // ERROR: the index file body is not a whole number of entries
#define MCHK_F_TS_INDEX_MISMATCH_m13		307 // ERROR: an index entry disagrees with its block (start time), or the entry & block counts differ
#define MCHK_F_TS_BLOCK_UID_m13			310 // ERROR: block start UID wrong
#define MCHK_F_TS_BLOCK_CRC_m13			311 // ERROR: block CRC invalid (MCHK_FL_CRC_m13)
#define MCHK_F_TS_BLOCK_BYTES_m13		312 // ERROR: total_block_bytes chains past the file end, or is not 8-byte aligned, or too small
#define MCHK_F_TS_BLOCK_HEADER_m13		313 // ERROR: header regions do not fit inside the block
#define MCHK_F_TS_BLOCK_ALGORITHM_m13		314 // ERROR: no / several / unknown algorithm bits
#define MCHK_F_TS_BLOCK_ENCRYPTION_m13		315 // ERROR: the ENCRYPTED flag disagrees with the header's time series encryption level
#define MCHK_F_TS_BLOCK_SPAN_m13		316 // ERROR: the encryption span cannot be sized from the block (malformed sub-block sizes)
#define MCHK_F_TS_BLOCK_DECODE_m13		317 // ERROR: the block does not decode, or yields the wrong sample count (MCHK_FL_DECODE_m13)
#define MCHK_F_TS_BLOCK_SAMPLES_m13		318 // ERROR: number_of_samples is 0 or exceeds the metadata maximum
#define MCHK_F_TS_TRAILING_BYTES_m13		319 // WARNING: bytes after the last indexed block
#define MCHK_F_TS_BLOCK_TIME_ORDER_m13		320 // ERROR: block start times not increasing
#define MCHK_F_TS_BLOCK_ALGORITHM_NEWER_m13	321 // WARNING: blocks written by newer MED software (an algorithm this library does not have): not decoded, never repaired
#define MCHK_F_TS_META_N_BLOCKS_m13		330 // ERROR: metadata number_of_blocks disagrees with the walk
#define MCHK_F_TS_META_N_SAMPLES_m13		331 // ERROR: metadata number_of_samples disagrees with the walk
#define MCHK_F_TS_META_MAX_BLOCK_BYTES_m13	332 // ERROR: metadata maximum_block_bytes smaller than a block
#define MCHK_F_TS_META_MAX_BLOCK_SAMPLES_m13	333 // ERROR: metadata maximum_block_samples smaller than a block's
#define MCHK_F_TS_META_MAX_KEYSAMPLE_BYTES_m13	334 // ERROR: metadata maximum_block_keysample_bytes smaller than a block's (readers size buffers from it)
#define MCHK_F_TS_META_CONTIGUOUS_m13		335 // WARNING: metadata maximum_contiguous_* disagree with the walk
#define MCHK_F_TS_META_DISCONTINUITIES_m13	336 // WARNING: metadata number_of_discontinuities disagrees with the walk
#define MCHK_F_TS_META_START_SAMPLE_m13		337 // ERROR: session / segment start sample numbers disagree with the index
#define MCHK_F_TS_META_SAMPLING_FREQUENCY_m13	338 // ERROR: sampling frequency absent, zero or not finite
#define MCHK_F_TS_META_BLOCK_DURATION_m13	339 // WARNING: maximum_block_duration disagrees with maximum_block_samples / sampling_frequency
#define MCHK_F_TS_META_RATE_m13			340 // WARNING: the block timing implies a sampling frequency that disagrees with the metadata's
#define MCHK_F_TIME_BASE_m13			342 // WARNING (spec A29): a time base other than uUTC (metadata section 2's factor & units): its times are not dates or clock times
#define MCHK_F_TIME_BASE_MIXED_m13		343 // ERROR (spec A29): a session's channels & videos do not share one time base pair - malformed (the library refuses to open it)
#define MCHK_F_CONTENT_PROFILE_m13		344 // ERROR (spec section 8): a segment's observed content profile claims records or levels its records do not hold, its verdicts do not follow from its entries, or its head is malformed; WARNING: records it does not list (written after the segment settled, or the profile changed); INFO: none (written before it existed)
#define MCHK_F_TS_BLOCK_TWEAK_SPAN_m13		345 // ERROR: a data file's block start times span 2^56 time-base units or more - their encryption tweaks (the low 56 bits) can repeat
#define MCHK_F_TS_META_NOISE_SUMMARY_m13	341 // WARNING: the segment noise-score summary disagrees with the blocks' scores
#define MCHK_F_REC_INDEX_OFFSET_ORDER_m13	400 // ERROR: record index offsets not increasing
#define MCHK_F_REC_INDEX_NO_RECORD_m13		401 // ERROR: no record header at an index entry's offset
#define MCHK_F_REC_INDEX_TERMINAL_m13		402 // ERROR: terminal record index entry missing or not at the data file's end
#define MCHK_F_REC_INDEX_MISMATCH_m13		403 // ERROR: index entry (type, version, time, encryption) disagrees with the record header
#define MCHK_F_REC_TYPE_UNKNOWN_m13		404 // WARNING: record type not known to this library (readable as bytes only)
#define MCHK_F_REC_VERSION_m13			405 // WARNING: record version not known to this library
#define MCHK_F_REC_BYTES_m13			406 // ERROR: record bytes chain past the file end, or are not 16-byte aligned, or too small
#define MCHK_F_REC_CRC_m13			407 // ERROR: record CRC invalid (MCHK_FL_CRC_m13)
#define MCHK_F_REC_ENCRYPTION_m13		408 // ERROR: record encryption level inconsistent with the file's header
#define MCHK_F_REC_ORDER_m13			409 // ERROR: records out of the canonical order (start time, ties by file offset) in a file whose header claims ordered
#define MCHK_F_REC_INDEX_BYTES_m13		410 // ERROR: the record index file body is not a whole number of entries
#define MCHK_F_REC_INDEX_COUNT_m13		411 // ERROR: the index's entry count disagrees with the records in the data file
#define MCHK_F_REC_SGMT_MISSING_m13		420 // ERROR: a segment has no Sgmt record at this tier
#define MCHK_F_REC_SGMT_MISMATCH_m13		421 // ERROR: a Sgmt record's times / sample numbers / UIDs disagree with the segment
#define MCHK_F_REC_SGMT_TIERS_m13		422 // ERROR: Sgmt records at different tiers disagree
#define MCHK_F_REC_SGMT_OPEN_m13		423 // ERROR: a Sgmt record in a settled records file was never settled (its end fields are the reserve's NO_ENTRY sentinels)
#define MCHK_F_REC_CSIG_INVALID_m13		430 // ERROR: file no longer matches its newest attestation (damage far more often than tampering)
#define MCHK_F_REC_CSIG_NOT_VERIFIED_m13	431 // INFO: an attestation uses a digest algorithm this library cannot verify (attestations simply not requested are counted in the report, not reported per file)
#define MCHK_F_REC_CSIG_TARGET_m13		432 // WARNING: an attestation names a file UID no file in the channel carries (the target was renamed, re-keyed or removed)
#define MCHK_F_REC_CSIG_SIGNATURE_m13		433 // ERROR: signed attestation whose signature fails under its handle's trusted key (damaged, or forged)
#define MCHK_F_REC_CSIG_SIGNER_UNKNOWN_m13	434 // INFO when the verifier was given no trust set ("signer not checked"); WARNING when it was given one & no key in it verifies the signature
#define MCHK_F_REC_CSIG_UID_MISMATCH_m13	435 // ERROR: a signed session / channel / segment UID, type code or segment number differs from the target's
#define MCHK_F_REC_CSIG_SEQUENCE_m13		436 // sequence per RECORDS FILE: a DUPLICATE is an ERROR, a GAP a WARNING (attestation lost or removed)
#define MCHK_F_REC_CSIG_TIME_m13		437 // ERROR: a signed attest_time that is not the record header's start_time
#define MCHK_F_REC_CSIG_IDENTITY_m13		438 // ERROR: signed file's identity differs from its trusted attestation's & none carries the new one
#define MCHK_F_REC_CSIG_UNSIGNED_AFTER_m13	439 // WARNING: an UNSIGNED (or untrusted) attestation newer than a trusted signed one over the same file
#define MCHK_F_REC_NOTE_SEAL_m13		440 // ERROR: a version 1.2 (signed) Note does not match its seal - altered after it was written, or damaged; or its body is too short / its text unterminated, so the seal cannot be checked
#define MCHK_F_REC_CSIG_UNATTESTED_m13		441 // ERROR: in a channel with trusted signed attestations, a present attestable file has none
#define MCHK_F_REC_CSIG_SEAL_m13		442 // ERROR: a seal whose link fails (records changed, added, removed, moved), names another file or is malformed
#define MCHK_F_REC_CSIG_MALFORMED_m13		443 // ERROR: a v1.1 attestation breaking its fixed rules (algorithm 0, key length, sequence 0, type 0); never skipped
#define MCHK_F_REC_PERM_SIGNATURE_m13		445 // ERROR: a data-use (Perm) record no trusted key verifies (damaged, or forged) - nothing is permitted
#define MCHK_F_REC_PERM_CHAIN_m13		446 // ERROR: the Perm chain is broken (a gap, a duplicate, a previous-record digest that does not match, another session's record) - nothing is permitted
#define MCHK_F_REC_PERM_MALFORMED_m13		447 // ERROR: a Perm record or entry that breaks the format's rules - nothing is permitted
#define MCHK_F_REC_PERM_UNKNOWN_m13		448 // WARNING: a Perm version or signature algorithm this library does not recognise (nothing is permitted); INFO: an entry code it does not table (that entry grants nothing)
#define MCHK_F_REC_PERM_SIGNER_m13		449 // WARNING: Perm signers not checked (no trust set) or signed outside the key's valid time - nothing is permitted; INFO: the signed time not checkable here
#define MCHK_F_REC_PERM_SET_m13			450 // INFO: the governing data-use record (sequence, signer, entries, contact, custodian-created, source policy) - only when Perm records exist
#define MCHK_F_REC_SEAL_STATE_m13		451 // INFO: the seals' summary, or signers not checked (no trust set); WARNING: records after the newest seal in a settled file, or seals no trusted key verifies
#define MCHK_F_REC_CLOS_m13			452 // ERROR: close record malformed, foreign, out of chain or bad signature; listed records file lacks its seal
#define MCHK_F_REC_NSIG_m13			453 // ERROR: a note signature too short, naming a signed note not here as signed (changed & re-sealed, or removed), or failing under the trusted key its handle names. WARNING: an algorithm not verified; not trusted; a signed note without one in a file whose notes carry them. INFO: encrypted (needs the password); signers not checked; the summary
#define MCHK_F_REC_PSTI_MALFORMED_m13		444 // ERROR: a PSti record whose number of channels disagrees with its source code (or is negative), or that names output lines with output type NONE (a body too short for its channel list is MCHK_F_REC_BYTES_m13)
#define MCHK_F_VID_INDEX_ORDER_m13		500 // ERROR: video index entries not increasing (time / frame number / file number)
#define MCHK_F_VID_FILE_MISSING_m13		501 // ERROR: a video file the index names is absent
#define MCHK_F_VID_FILE_UNEXPECTED_m13		502 // WARNING: a video file no index entry names
#define MCHK_F_VID_FRAME_NUMBERS_m13		503 // ERROR: frame numbers inconsistent with the metadata / index
#define MCHK_F_VID_META_COUNTS_m13		504 // ERROR: video metadata frame / file counts disagree with the index
#define MCHK_F_VID_UH_m13			505 // ERROR: a video data file's universal header (footer) is missing or invalid
#define MCHK_F_VID_CRC_m13			506 // ERROR: video data CRC invalid (MCHK_FL_CRC_m13)
#define MCHK_F_VID_INDEX_TERMINAL_m13		507 // ERROR: terminal video index entry missing, or not the last file's length / frame count / end + 1 / virtual next file
#define MCHK_F_VID_INDEX_MISMATCH_m13		508 // ERROR: a video index entry lies outside its file (offset past the container, time outside the file's span)
// first check that opens a video container (ISO-BMFF only; AVI has no such record, Natus adoptions silent)
#define MCHK_F_VID_CODEC_CONFIG_m13		509 // ERROR: a parameter set a frame references is absent from the decoder configuration (avcC / hvcC)
#define MCHK_F_VID_CONFIG_HEADER_m13		510 // WARNING: the decoder configuration's profile / compatibility / level are not valid for every parameter set it carries
#define MCHK_F_VID_CONFIG_METADATA_m13		511 // WARNING: a video file's decoder configuration differs from the one stored in the segment's metadata
#define MCHK_F_VID_FILE_SPAN_m13		512 // ERROR: video file's footer span lies outside its segment's (.vidx) span; terminal frames past end trimmed
#define MCHK_F_VID_FILE_OVERLAP_m13		513 // ERROR: two video files of a segment overlap in time - a file begins before the one before it ends
#define MCHK_F_CROSS_SESSION_TIMES_m13		600 // ERROR: session-level times do not span the segments
#define MCHK_F_CROSS_CHANNEL_TIMES_m13		601 // ERROR: channel-level times do not span the channel's segments
#define MCHK_F_CROSS_SEGMENT_TIMES_m13		602 // ERROR: segment-level times do not match the segment's data
#define MCHK_F_CROSS_SAMPLING_FREQUENCY_m13	603 // ERROR: a channel's sampling frequency varies across segments
#define MCHK_F_CROSS_SEGMENT_TIMES_VARY_m13	604 // WARNING: segments of the same number have different times in different channels
#define MCHK_F_PCRC_INVALID_m13			700 // ERROR: block fails its pcrc CRC (a video container's only integrity), or the trailer itself is corrupt
#define MCHK_F_PARITY_PCRC_m13			701 // ERROR: a PARITY file's own pcrc trailer absent/corrupt or a block fails: do not repair from it; rebuild
#define MCHK_F_PARITY_MANIFEST_m13		702 // ERROR: parity manifest unparseable; INFO if absent (legacy parity: MISSING protection, not damage)
#define MCHK_F_PARITY_MEMBERS_m13		703 // ERROR: manifest differs from the members found now: parity STALE, repair refuses; DAMAGED member left out
#define MCHK_F_VID_NO_INTEGRITY_m13		704 // INFO: video data file has NO integrity data (no pcrc trailer, no body CRC): missing protection
#define MCHK_F_PARITY_STATE_m13			705 // ERROR: parity file marked STALE or state undefined: repair refuses it, rebuild; INFO: not marked (older)
#define MCHK_F_PARITY_XOR_m13			706 // ERROR: parity is not the xor of its members (first differing byte & count): do not repair from it; rebuild

// Typedefs & Structures
typedef struct {  // one row of the finding table (medlib_m13.c): what a code means by default
	ui4		code;
	const si1	*name;
	si1		severity;
	tern		repairable;
} MCHK_FINDING_INFO_m13;

typedef struct {
	ui4	code; // MCHK_F_*
	si1	severity; // MCHK_SEV_*
	tern	repairable; // TRUE_m13: repair_MED knows a repair for this code
	si1	path[PATH_BYTES_m13]; // file or directory
	si8	offset; // byte offset in the file, -1 if not applicable
	si8	index; // block / entry / record / segment index, -1 if not applicable
	si8	expected; // for numeric mismatches (0 when not applicable - see message)
	si8	observed;
	si1	message[MCHK_MESSAGE_BYTES_m13];
} MCHK_FINDING_m13;

typedef struct {  // per-file repeat cap on a finding code (library-internal)
	ui4	code;
	si8	n; // findings of this code on this file so far (the first MCHK_REPEAT_CAP_m13 are recorded, the rest counted)
} MCHK_REPEAT_m13;

// record tiers (which stream a record pair is - the Sgmt & cross-tier rules differ by tier)
#define MCHK_TIER_SESSION_m13		1 // <sess>.medd/<sess>.rdat
#define MCHK_TIER_SSR_m13		2 // <sess>.recd/<sess>_sNNNN.rdat
#define MCHK_TIER_CHANNEL_m13		3 // <chan>.ticd/<chan>.rdat
#define MCHK_TIER_SEGMENT_m13		4 // <chan>_sNNNN.tisd/<chan>_sNNNN.rdat

// what a Sgmt record beyond the highest segment present is (MCHK_sgmt_beyond_m13)
#define MCHK_SGMT_ELSEWHERE_m13		0 // settled, in a cleanly closed pair, after the segments here: a segment not on this volume (INFO; repair keeps it)
#define MCHK_SGMT_PHANTOM_m13		1 // crash evidence - its pair not cleanly closed, or never settled: an interrupted or repeated roll (ERROR; repair drops a pure tail)
#define MCHK_SGMT_OVERLAPS_m13		2 // settled & clean, but starting at or before the last segment here ends: a corrupt record, not a segment elsewhere (ERROR; repair keeps it - a person must look)

typedef struct {  // a segment's facts as the data walk found them (library-internal): the record & cross-tier checks compare against these
	si4	seg_num;
	tern	settled; // the index carries a terminal entry
	tern	first_discont; // the index's first entry is a flagged discontinuity (the segment's data begins after its boundary)
	si8	start_time, end_time; // the index's first entry & the terminal entry's time - 1 (TIME_NO_ENTRY_m13: not established)
	si8	start_idx, end_idx; // session-relative sample numbers (metadata session_start_sample_number; end = start + samples - 1; SAMPLE_NUMBER_NO_ENTRY_m13: unknown)
	si8	n_samps;
	ui8	seg_UID;
	sf8	rate; // metadata sampling frequency (RATE_NO_ENTRY_m13 when unreadable)
	sf8	period; // sample period (us) for boundary WINDOWS: 1e6 / rate, else block-timing estimate, else UNKNOWN; never 0.0
	si8	uh_start, uh_end; // the segment's header times: its files' consensus (MCHK_segment_headers_agree_m13)
} MCHK_SEG_FACTS_m13;

typedef struct {  // a Sgmt record as read from a record stream (library-internal)
	si4	tier; // MCHK_TIER_*
	si4	seg_num;
	ui1	version_minor;
	si8	start_time, end_time, start_idx, end_idx;
	sf8	rate;
	ui8	seg_UID; // v1.0 only (UID_NO_ENTRY_m13 for v1.1)
	si8	offset; // in the data file
	tern	file_settled; // record pair holding it was cleanly closed; its absence is crash evidence (MCHK_sgmt_is_phantom_m13)
	si1	path[PATH_BYTES_m13];
} MCHK_SGMT_m13;

#define MCHK_CSIG_BODY_MAX_BYTES_m13	3629 // == REC_CSig_v11_BODY_BYTES_m13 (the hybrid's; medrec_m13.h is included after this section; asserted in medlib_m13.c)
typedef struct {  // a CSig record read from a record stream, pending verification (library-internal)
	ui8	target_file_UID;
	ui4	digest_algorithm; // REC_CSig_DIGEST_NONE_m13 when not one this library computes
	ui4	signature_algorithm; // 0: unsigned (version 1.0)
	ui1	occasion, version_minor, flags, malformed, seal; // seal: a SEAL (its own checks; counted in the sequence); malformed: a version 1.1 record that failed its fixed rules at collection (443) - kept out of the trust logic
	ui1	digest[DGST_BYTES_m13];
	si8	offset;
	si8	rec_time; // the record header's start time: of several UNSIGNED attestations for one target the newest is the claim; signed ones rank by sequence
	si8	attest_time; // version 1.1 (signed) fields follow
	ui8	sequence;
	ui8	session_UID, channel_UID, segment_UID;
	ui4	target_type_code;
	si4	segment_number;
	ui1	identity_digest[32];
	ui1	key_handle[16];
	si8	data_bytes;
	ui4	digest_head_bytes;
	tern	signature_ok; // TRUE_m13 verified under trusted key key_idx; FALSE_m13 no trusted key verifies it (or the one its handle names fails); UNKNOWN_m13 not checked (no trust set, or an algorithm not verified here)
	si4	key_idx; // index into the trust set, or -1
	si8	body_bytes; // bytes of body[] filled
	ui1	body[MCHK_CSIG_BODY_MAX_BYTES_m13]; // the record body as stored (the signed message & the signature are taken from it)
	si1	path[PATH_BYTES_m13];
} MCHK_CSIG_m13;

typedef struct {  // a file the walk visited, by UID (CSig targets are named by UID) (library-internal)
	ui8	file_UID;
	ui4	type_code;
	si1	path[PATH_BYTES_m13];
} MCHK_FILE_m13;

typedef struct {  // the time base a walk has seen (library-internal)
	tern	seen, warned, mixed_said;
	sf8	factor;
	si1	units[TS_METADATA_TIME_BASE_UNITS_DESCRIPTION_BYTES_m13];
	si1	path[PATH_BYTES_m13]; // the first metadata file that stated it
} MCHK_TIME_BASE_m13;

typedef struct {  // everything a channel walk learns (library-internal); the session keeps every channel's for its own tier's checks
	si1			name[NAME_BYTES_m13];
	tern			video;
	MCHK_SEG_FACTS_m13	*segs; si4 n_segs, segs_alloc;
	MCHK_SGMT_m13		*sgmts; si4 n_sgmts, sgmts_alloc; // the channel & segment record streams' Sgmt records
	MCHK_CSIG_m13		*csigs; si4 n_csigs, csigs_alloc; // the channel record stream's attestations
	MCHK_FILE_m13		*files; si4 n_files, files_alloc; // every file walked below the channel, by UID
	si8			rec_uh_start, rec_uh_end; // the channel record files' UH times (TIME_NO_ENTRY_m13: no record files)
	si4			*seg_nums, n_seg_nums; // segment DIRECTORIES present on this volume, sorted (an unreadable present segment has no facts)
	si4			*absent, n_absent; // numbers below the highest present with no directory that a Sgmt record names (rolled off; INFO)
	si4			*unconfirmed, n_unconfirmed; // numbers below the highest present with no directory the Sgmt records cannot confirm (WARNING)
	tern			sgmts_known; // channel's Sgmt set: TRUE whole chain decoded; FALSE no stream; UNKNOWN not collected, unreadable or broken
	tern			no_segments; // no segment directory & no Sgmt stream here: session tier decides (Sgmts name them = rolled off; else MISSING)
	si8			n_newer_blocks; // blocks written by newer MED software (CMP_newer_algorithm_m13())
	MCHK_TIME_BASE_m13	time_base; // its metadata's time base (a channel walked alone)
} MCHK_CHAN_FACTS_m13;

typedef struct {  // a records data file below the session tier & its seals (library-internal): the session's close records name these by UID
	ui8	file_UID, channel_UID;
	si8	n_records;
	si4	n_seals;
	ui1	*roots; // n_seals x 32: each seal's stated root
	ui8	*counts; // each seal's stated count
	si1	path[PATH_BYTES_m13];
	tern	provenance; // an unsigned repaired copy: the chain it replaced (its session close record's listing of that chain is not an error)
	ui1	provenance_root[32];
	ui8	provenance_count;
	ui1	*refs; // n_seals x 32: a REPAIR / REKEY seal's reference (the final root of the chain it replaced), else zero
	ui1	*ref_state; // n_seals: 1 its signer trusted, 2 not checked (no trust set), 0 the reference vouches for nothing
} MCHK_SEALED_m13;

typedef struct {  // a checked signed note (Note 1.2) or a note signature (NSig) from a record stream (library-internal): paired after the walk
	si8	start_time, offset, index;
	ui1	digest[32]; // a note's seal
	si1	signator[64], role[32]; // a note's fields as stored
	ui1	*body; si8 body_bytes; // an NSig's body, decrypted (owned)
} MCHK_NOTE_SIG_m13;
typedef struct {  // one entry of an accepted session close record (library-internal)
	ui8	file_UID, channel_UID, count, close_sequence;
	ui1	root[32];
} MCHK_CLOS_ENTRY_m13;
typedef struct {  // everything a session walk learns (library-internal)
	MCHK_CHAN_FACTS_m13	**chans; si4 n_chans, chans_alloc;
	MCHK_SGMT_m13		*sgmts; si4 n_sgmts, sgmts_alloc; // the session & segmented-session record streams' Sgmt records
	si8			rec_uh_start, rec_uh_end; // the session record files' UH times
	tern			sgmts_known; // the session record stream's (<sess>.rdat) Sgmt set, as in MCHK_CHAN_FACTS_m13
	si8			n_MED_10, n_MED_11; // files walked at each MED version (both non-zero: MCHK_F_UH_VERSION_MIXED_m13, once, on the session)
	si1			MED_10_path[PATH_BYTES_m13], MED_11_path[PATH_BYTES_m13]; // the first file seen at each version (the finding names one of the fewer)
	si8			n_crypto_files, n_crypto_differ; // MED 1.1 files whose password / key data was compared, & those differing from the first
	ui4			crypto_id; // the first file's (MCHK_crypto_id_m13()), valid when n_crypto_files > 0
	si1			crypto_first_path[PATH_BYTES_m13], crypto_differ_path[PATH_BYTES_m13]; // the first file compared, & the first that differs
	MCHK_SEALED_m13		*sealed; si4 n_sealed, sealed_alloc; // every records data file below the session, & its seals
	MCHK_CLOS_ENTRY_m13	*clos; si8 n_clos, clos_alloc; // the entries of the accepted close records
	si4			n_close_records, n_seal_files, n_seals; // close records accepted; records files below the session that carry seals, & their seals
	ui8			newest_close; // the newest accepted close record's sequence
	MCHK_TIME_BASE_m13	time_base; // its channels' & videos' time base
} MCHK_SESS_FACTS_m13;

typedef struct {  // walk context: what the enclosing tiers established (library-internal; public entry points derive it from the path)
	si1	session_name[NAME_BYTES_m13]; // from the path; "" when the walk began below the session
	si1	channel_name[NAME_BYTES_m13]; // "" above the channel tier
	si4	segment_number; // SEGMENT_NUMBER_NO_ENTRY_m13 above the segment tier
	ui4	channel_type_code; // TS_CHAN_TYPE_CODE_m13 / VID_CHAN_TYPE_CODE_m13 / NO_TYPE_CODE_m13
	ui8	session_UID, channel_UID, segment_UID; // references: UID_NO_ENTRY_m13 until the first file at the tier sets them
	si8	session_start_time; // reference: TIME_NO_ENTRY_m13 until set
	ui1	MED_version_major, MED_version_minor; // reference: MED_VERSION_NO_ENTRY_m13 until set
	ui4	crypto_id; tern crypto_id_set; // reference: first MED 1.1 file's password / key data (MCHK_crypto_id_m13()); crypto_id_set TRUE once set
	si8	n_segments, max_segment_number; // set by a channel walk for the session's comparison; n_segments = RECORDED count (present + rolled off)
	PASSWORD_DATA_m13	*pwd; // processed password data (NULL: none - encrypted content is skipped & noted)
	MCHK_CHAN_FACTS_m13	*chan; // the enclosing channel's facts (NULL: the walk began below the channel, or above it & is not inside a channel yet)
	MCHK_SESS_FACTS_m13	*sess; // the enclosing session's facts (NULL: the walk began below the session)
	si4			tier; // MCHK_TIER_* of the record pair being walked (record-pair walks only)
} MCHK_CONTEXT_m13;

typedef struct {
	MCHK_FINDING_m13	*findings;
	si8			n_findings;
	si8			allocated_findings;
	si8			n_errors, n_warnings, n_infos;
	ui8			flags; // MCHK_FL_* requested
	ui8			checked; // MCHK_FL_* actually performed (a check that could not run stays clear here & is a finding)
	ui4			path_type_code; // MED type of the root path (SESS_TYPE_CODE_m13, TS_CHAN_TYPE_CODE_m13, ...)
	si1			path[PATH_BYTES_m13]; // the root
	si8			n_files, n_blocks, n_records, n_frames; // scanned
	si8			n_attestations, n_attestations_verified; // CSig records met / recomputed & compared (MCHK_FL_CSIG_m13)
	tern			password_processed; // decrypting checks were possible
	si8			n_parity_files; // parity files checked (session walk with MCHK_FL_PARITY_FILES_m13; the bit in checked says the pass ran)
	si8			n_signatures_trusted; // signed attestations whose signer is trusted & whose file matches them (n_attestations_verified counts every digest recomputed)
} MCHK_REPORT_m13;

// Function Prototypes
tern			MCHK_add_finding_m13(MCHK_REPORT_m13 *report, ui4 code, si1 severity, const si1 *path, si8 offset, si8 index, si8 expected, si8 observed, const si1 *fmt, ...) FMT_ATTR_m13(9, 10); // severity MCHK_SEV_DEFAULT_m13 resolves from the code's table entry; path NULL => report->path
tern			MCHK_vadd_finding_m13(MCHK_REPORT_m13 *report, ui4 code, si1 severity, const si1 *path, si8 offset, si8 index, si8 expected, si8 observed, const si1 *fmt, va_list args); // as MCHK_add_finding_m13(), va_list form
tern			MCHK_check_m13(const si1 *path, ui8 flags, const si1 *password, MCHK_REPORT_m13 *report); // dispatches on the path's MED type; FALSE_m13 only when the walk itself could not run (the error is set); findings are the result
tern			MCHK_check_channel_m13(const si1 *path, ui8 flags, MCHK_REPORT_m13 *report);
tern			MCHK_check_file_m13(const si1 *path, ui8 flags, MCHK_REPORT_m13 *report);
tern			MCHK_check_segment_m13(const si1 *path, ui8 flags, MCHK_REPORT_m13 *report);
tern			MCHK_check_session_m13(const si1 *path, ui8 flags, MCHK_REPORT_m13 *report);
si1			*MCHK_coverage_line_m13(MCHK_REPORT_m13 *report, si1 *line, si8 line_bytes); // the "checked: ..." line MCHK_show_report_m13() prints, into line (line_bytes); returns line (NULL: no buffer)
const si1		*MCHK_finding_name_m13(ui4 code); // "MCHK_F_UH_HEADER_CRC" etc; "?" for an unknown code
tern			MCHK_free_report_m13(MCHK_REPORT_m13 *report, tern free_structure);
MCHK_REPORT_m13		*MCHK_init_report_m13(MCHK_REPORT_m13 *report, const si1 *path, ui8 flags); // NULL => allocate
tern			MCHK_finding_repairable_m13(ui4 code);
si1			MCHK_finding_severity_m13(ui4 code); // table default
const si1		*MCHK_severity_name_m13(si1 severity);
void			MCHK_show_report_m13(MCHK_REPORT_m13 *report, si1 minimum_severity); // findings at or above the severity, then the coverage & counts

#define MCHK_FINDING_TABLE_ENTRIES_m13	((si4) (sizeof(MCHK_finding_table_m13) / sizeof(MCHK_finding_table_m13[0])))

// does a video file's stored decoder configuration (avcC / hvcC) describe its own samples? (1) every PPS a slice
// names is present with its SPS (VPS for H.265); (2) profile / level valid for every set; (3) equals the metadata's
// reads moov plus a BOUNDED media sample (sync samples & two frames after, capped); silent on AVI
#define MCHK_VID_CFG_MAX_SETS_m13	32
#define MCHK_VID_CFG_MAX_BYTES_m13	((si8) 8 * 1024 * 1024)	// the media budget: beyond this the scan stops & says so

typedef struct {
	si4	id;
	si4	refers_to;	// PPS only: the SPS id it names
	ui4	bytes;
	const ui1 *nal;
} MCHK_VID_PS_m13;

// an RBSP bit reader over one NAL (emulation-prevention bytes removed), and the few Exp-Golomb fields we need
typedef struct { ui1 rb[512]; ui4 n, bp; } MCHK_VID_BITS_m13;

// Prototypes (library internal)
MCHK_CHAN_FACTS_m13	*MCHK_alloc_chan_facts_m13(const si1 *name, tern video);
tern	(MCHK_capped_finding_m13)(MCHK_REPORT_m13 *report, MCHK_REPEAT_m13 *reps, si4 n_reps, ui4 code, si1 severity, const si1 *path, si8 offset, si8 index, si8 expected, si8 observed, const si1 *fmt, ...);
#ifdef FMT_WIDEN_m13  // (see medlib_m13.h: "m13 printf / scanf family - long arguments on Windows") the file-static member of the family
#define MCHK_capped_finding_m13(report, reps, n_reps, code, severity, path, offset, index, expected, observed, ...)	(MCHK_capped_finding_m13)(report, reps, n_reps, code, severity, path, offset, index, expected, observed, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#endif
si8	MCHK_chan_last_end_m13(MCHK_CHAN_FACTS_m13 *cf, si4 seg_num);
void	MCHK_check_channel_tiers_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *chan_path, ui8 flags);
void	MCHK_check_close_entries_m13(MCHK_REPORT_m13 *report, MCHK_SESS_FACTS_m13 *sf, const si1 *path);
void	MCHK_check_closes_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *rd_path, REC_HDR_m13 **closes, si4 n_closes, ui8 session_UID);
void	MCHK_check_csigs_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, ui8 flags);
void	MCHK_check_grant_blocks_m13(MCHK_REPORT_m13 *report, const si1 *path, const UH_m13 *uh);
tern	MCHK_check_kind_m13(const si1 *path, ui8 flags, MCHK_REPORT_m13 *report, const si1 *kind, tern (*is_kind)(ui4));
void	MCHK_check_note_sigs_m13(MCHK_REPORT_m13 *report, const si1 *rd_path, ui8 session_UID, MCHK_NOTE_SIG_m13 *notes, si4 n_notes, MCHK_NOTE_SIG_m13 *nsigs, si4 n_nsigs, si4 n_unreadable);
void	MCHK_check_parity_file_m13(MCHK_REPORT_m13 *report, const si1 *path, ui8 flags, si1 **damaged, si8 n_damaged);
void	MCHK_check_parity_xor_m13(MCHK_REPORT_m13 *report, const si1 *path, si8 data_end, si1 **member_paths, si4 n_paths);
void	MCHK_check_perms_m13(MCHK_REPORT_m13 *report, const si1 *rd_path, REC_HDR_m13 * const *perms, si4 n_perms, ui8 session_UID);
void	MCHK_check_profile_m13(MCHK_REPORT_m13 *report, const si1 *met_path, const UH_m13 *uh, const ui1 *met);
void	MCHK_check_seals_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *rd_path, const ui1 *rd, si8 rd_len, tern settled);
void	MCHK_check_segment_gaps_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *chan_path, const si4 *seg_nums, si4 n_segs, ui8 flags);
void	MCHK_check_session_tiers_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *sess_path, ui8 flags);
void	MCHK_check_sgmt_m13(MCHK_REPORT_m13 *report, MCHK_SGMT_m13 *sg, si8 start_time, si8 end_time, si8 start_idx, si8 end_idx, sf8 rate, tern contain, sf8 period, tern data_after_gap);
tern	MCHK_check_uh_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *path, ui4 type_code, si8 file_len, UH_m13 *uh);
si4	MCHK_clos_seq_cmp_m13(const void *a, const void *b);
si4	MCHK_compare_paths_m13(const void *a, const void *b);
ui4	MCHK_crypto_id_m13(const UH_m13 *uh);
tern	MCHK_csig_attestable_m13(ui4 type_code);
si4	MCHK_csig_seq_cmp_m13(const void *a, const void *b);
si8	MCHK_file_length_m13(MCHK_REPORT_m13 *report, const si1 *path, ui8 flags);
void	MCHK_flush_repeats_m13(MCHK_REPORT_m13 *report, MCHK_REPEAT_m13 *reps, si4 n_reps, const si1 *path);
void	MCHK_free_chan_facts_m13(MCHK_CHAN_FACTS_m13 *cf);
void	MCHK_free_decode_shell_m13(FPS_m13 *fps);
void	MCHK_init_context_m13(MCHK_CONTEXT_m13 *ctx, const si1 *path, ui4 type_code);
tern	MCHK_is_channel_m13(ui4 t);
tern	MCHK_is_file_m13(ui4 t);
tern	MCHK_is_segment_m13(ui4 t);
tern	MCHK_is_session_m13(ui4 t);
tern	MCHK_library_error_m13(MCHK_REPORT_m13 *report, const si1 *path, si8 offset, si8 index, const si1 *what);
tern	MCHK_member_uh_m13(const si1 *path, UH_m13 *uh);
void	MCHK_newer_finding_m13(MCHK_REPORT_m13 *report, const si1 *path, si8 n_blocks, si4 n_chans);
void	MCHK_not_repairable_m13(MCHK_REPORT_m13 *report, ui4 code);
void	MCHK_note_file_m13(MCHK_CONTEXT_m13 *ctx, const si1 *path, ui4 type_code, UH_m13 *uh);
void	MCHK_note_sig_add_m13(MCHK_NOTE_SIG_m13 **list, si4 *n, si4 *alloc, si8 start_time, si8 offset, si8 index, const ui1 *note_body, ui1 *body, si8 body_bytes);
void	MCHK_note_time_base_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *met_path, sf8 factor, const si1 *units_field);
tern	MCHK_path_listed_m13(si1 **paths, si8 n_paths, const si1 *path);
tern	MCHK_read_uh_m13(MCHK_REPORT_m13 *report, const si1 *path, ui4 type_code, si8 file_len, UH_m13 *uh);
void	MCHK_release_chan_files_m13(MCHK_CHAN_FACTS_m13 *cf);
tern	MCHK_seal_signer_m13(si4 kind, const void *obj, si8 body_bytes, ui8 session_UID, const ui1 *handle, const HSIG_PUBLIC_KEY_m13 *keys, si4 n_keys, si4 *key_idx);
void	MCHK_segment_headers_agree_m13(MCHK_REPORT_m13 *report, si4 seg_num, const si1 **paths, const si8 *starts, const si8 *ends, si4 n, tern settled, tern report_it, si8 *start, si8 *end);
si4	MCHK_segment_number_m13(const si1 *name, si1 *base);
void	MCHK_session_segment_span_m13(MCHK_SESS_FACTS_m13 *sfs, si4 seg_num, si8 *ref_start, si8 *ref_end);
si4	MCHK_sgmt_beyond_m13(MCHK_SGMT_m13 *sg, si8 last_end);
ui4	MCHK_vid_bit_m13(MCHK_VID_BITS_m13 *b);
void	MCHK_vid_bits_m13(MCHK_VID_BITS_m13 *b, const ui1 *nal, ui4 len);
tern	MCHK_vid_check_config_m13(MCHK_REPORT_m13 *report, FILE_m13 *fp, const si1 *path, si4 file_num, si8 container_bytes, const ui1 *meta_cfg, ui4 meta_cfg_bytes, si1 enc_level, ui8 file_UID, PASSWORD_DATA_m13 *pwd, const si1 **why);
ui4	MCHK_vid_ue_m13(MCHK_VID_BITS_m13 *b);
tern	MCHK_walk_channel_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *path, ui8 flags);
tern	MCHK_walk_file_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *path, ui4 type_code, ui8 flags);
void	MCHK_walk_parity_m13(MCHK_REPORT_m13 *report, const si1 *sess_path, ui8 flags);
void	MCHK_walk_record_pair_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *dir, const si1 *name, tern have_data, tern have_index, ui8 flags);
tern	MCHK_walk_records_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *rd_path, const si1 *ri_path, ui8 flags);
tern	MCHK_walk_segment_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *path, ui8 flags);
tern	MCHK_walk_session_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *path, ui8 flags);
tern	MCHK_walk_ts_segment_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *seg_path, const si1 *seg_name, ui8 flags);
tern	MCHK_walk_vid_segment_m13(MCHK_REPORT_m13 *report, MCHK_CONTEXT_m13 *ctx, const si1 *seg_path, const si1 *seg_name, si1 **entries, si4 n_entries, ui8 flags);



//**********************************************************************************//
//*******************************  Write API (WRT)  ********************************//
//**********************************************************************************//

// Write API (WRT_): shallow write API for MED sessions. Tier 1: one-shot arrays -> session; tier 2: streaming
// handle (create / add_channel / write_samples / write_record / close); the handle is the engine, one-shot a veneer.
// WRT_METADATA is the library's own METADATA_m13 as a template; WRT_OPTIONS_m13 holds only what has no MED field.



// Structures

// WHAT this recording is: the library's METADATA_m13 as a TEMPLATE (zero-fillable; per-channel overrides merge
// field-wise on NO_ENTRY). sampling_frequency REQUIRED; acquisition_channel_number NO_ENTRY = add order.
// WRT_metadata_defaults_m13() initializes one. Geotag: ISO 6709, WGS 84; WRT_format_geotag_m13() fills it.

// a record type's encryption level (WRT_OPTIONS_m13.record_levels): enforced; a lower request is refused
#define WRT_REC_LEVELS_m13	8	// record types with a level of their own
typedef struct {
	ui4	type_code;	// REC_*_TYPE_CODE_m13; 0: an unused entry
	si1	level;		// 0, 1 or 2 (its password must be given)
	tern	enforced;	// TRUE: a request below level is refused
} WRT_REC_LEVEL_m13;

// HOW to write -> CPS directives/parameters, filters, security, structure & behavior
typedef struct {
	// compression
	ui8	codec;				// a CPS_DF_*_ALGORITHM_m13 flag; default CPS_DF_PANS_ALGORITHM_m13
	tern	fall_through_to_best;		// default TRUE
	sf8	VDS_threshold;			// codec-specific knobs; NO_ENTRY when unused
	sf8	VDS_LFP_high_fc;		// NO_ENTRY => falls back to high_frequency_filter_setting (RC convention)
	// time (write-time decisions, not MED fields)
	si1	time_mode;			// WRT_TIME_* below
	si8	session_start_time;		// uutc (or CURRENT_TIME_m13) in UUTC mode; first-sample offset in OUTC mode (typically 0)
	si1	session_start_string[64];	// human-readable alternative "YYYY-MM-DD HH:MM:SS[.ffffff]", LOCAL site time; used if session_start_time unset
	// security: passwords are never stored; HINTS & anonymized subject ID are METADATA template fields;
	// encryption LEVELS are UH fields (G_set_encryption_map_m13() at creation) so all four are options
	si1	level_1_password[MAX_PASSWORD_STRING_BYTES_m13];
	si1	level_2_password[MAX_PASSWORD_STRING_BYTES_m13];
	si1	level_3_password[MAX_PASSWORD_STRING_BYTES_m13];
	ui1	lib_generated_mask;		// bit0=L1 bit1=L2 bit2=L3: password MACHINE-GENERATED (KDF floor 2^10, exempt from human policy); 0 = human
	ui1	kdf_exponent[3];		// REQUESTED KDF exponent per level (iterations 2^n); 0 = recommended; enforce_recommended makes it a MINIMUM
	tern	kdf_enforce_recommended;	// default TRUE_m13 (WRT_options_defaults_m13()); anything but FALSE_m13 enforces
	si1	section_2_encryption_level;
	si1	section_3_encryption_level;
	si1	data_encryption_level;
	si1	video_data_encryption_level;	// native container bytes, AES-256-CTR (footer & pcrc excluded); a recorder's default 2 (video identifies subject)
	si4	encode_workers;		// worker-pool size for distributor mode (0 = caller-thread encode; WRT_packets_m13 required when > 0)
	WRT_REC_LEVEL_m13	record_levels[WRT_REC_LEVELS_m13];	// per record TYPE (a request carries its own level: 0 = plaintext); an enforced type refuses a lower request
	tern	apply_recording_time_offset;	// UUTC mode may store TRUE times (FALSE); default TRUE (privacy offset)
	// library-applied processing: filtered bit + deposited/estimated byte 0
	tern	line_noise_filter;		// template LNF on the way in; sets CPS_DF_LINE_NOISE_FILTERED_m13
	si1	worker_affinity[64];		// pool worker cpu set, e.g. "4-15"; EMPTY = all cores set EXPLICITLY
	si1	background_affinity[256];	// cpu set for BULK background jobs (per-roll parity builder); EMPTY = inherit the launcher's mask
	ui8	noise_scores;			// mask of CPS_DF_*_SCORE_m13 directives; 0 = none
	// decimation (per-channel): template sampling_frequency is the CALLER's rate; with decimation_frequency set
	// the library antialiases (unless antialias_filter FALSE_m13) then linearly resamples; RECORDED rate = OUTPUT rate
	// blocks count INPUT samples, so a non-dividing ratio alternates +-1 output sample
	sf8	decimation_frequency;		// output rate; NO_ENTRY = no decimation
	// amplitude quantum: caller samples may be finer than the recorded unit (hardware LSBs below declared units);
	// filter at NATIVE resolution, round afterward (not rounding costs +6 bits/sample, measured on 40 kHz data)
	// value = caller units per recorded unit (Neuralynx 64.0); no hardware assumed; 1.0 = no-op
	sf8	amplitude_quantum;		// caller sample units per recorded unit; 1.0 = no requantization
	tern	antialias_filter;		// default UNKNOWN = automatic: on, except a full-rate VDS channel (VDS antialiases intrinsically)
	tern	view_taps;			// display: per-stage min/max/sum BINS of LNF, AA & OUT outputs (WRT_VIEW_TAP_BIN_USECS_m13), rings sized
					// to the worst view lag + WRT_VIEW_TAP_SLACK_SECS_m13: a viewer reads any stage at any lag
					// default FALSE (converters); acquisition display TRUE (12 bytes per bin per stage per channel)
	tern	stagger_blocks;			// ON (default): WRT_start_writing_m13() calls WRT_spread_block_phases_m13() so blocks do not arrive in lockstep
	tern	write_CSigs;		// at close, attest every settled data/index/metadata file (ts & video) with a CSig record (streamed re-read)
	tern	sign_notes;		// each signed note (Note 1.2) followed by an NSig record when a signing key is registered; needs channel_records
	ui1	CSig_occasion;		// REC_CSig_OCCASION_* for those records (default CLOSE)
	si8	ingest_feed_samples;	// largest single WRT_packets_m13() feed, samples per channel (0 = real-time packets); converters feed whole blocks
	// discontinuities
	si1	discontinuity_mode;		// WRT_DISCONT_* below
	sf8	discontinuity_tolerance;	// in INPUT sample periods; online start_time deviation beyond this = gap (default 1.5). Measured against the
					// channel's data timeline (its newest pair) when it has one: bounds packet-to-packet jitter, not drift;
					// a jittery source needs tolerance >= its peak-to-peak jitter
	sf8	block_duration;			// seconds; XOR with block_samples (other = NO_ENTRY)
	ui4	block_samples;			// INPUT samples (decimated channels too); 0 => block_duration
	si1	segmenting_mode;		// WRT_SEG_* below
	si1	video_roll;			// WRT_VIDEO_ROLL_* below: default WITH_SESSION; a live camera app uses BY_CALLER
	si4	video_roll_bound_secs;		// BY_CALLER: secs past the boundary before the engine rolls a camera; 0 = none; 30
	si8	video_accum_warn_bytes;		// parity accumulator memory above which a warning is raised once; no cap
					// counted by PRTY_accum_warnings_m13() & WRT_VID_STATS_m13.accum_warned; default 2^30 (<= 0: default);
					// read when the live writer creates a camera's accumulator
	tern	per_channel_roll;		// each channel rolls at boundary T on its own output; FALSE: session-wide roll
	sf8	auto_segment_hours;		// AUTO mode rollover interval
	// record structure & file-set toggles (match G_alloc_session_m13's signature)
	tern	session_records;		// session-level record files
	tern	seg_session_records;		// segmented session records (SSR, .recd)
	tern	channel_records;		// channel-level record files
	tern	segment_records;		// segment-level record files
	tern	session_Sgmt_records;		// per-segment Sgmt records at session level; default ON (the efficient search path)
	tern	channel_Sgmt_records;		// same, channel level (metadata is the slower fallback)
	si1	Sgmt_record_encryption_level;	// encrypting Sgmt makes readers without access fall back to metadata; default 0
	si1	parity;				// WRT_PARITY_* below
	si8	preopen_lead_secs;		// pre-open next segment's files this many secs before its boundary; 0 = off
					// so the roll creates nothing (a create is an SMB round trip: 496 channels x 3 files took 4-11 min, overran ring);
					// closing segment's settle + close deferred too; AUTO arms it, else the app calls WRT_preopen_next_segment_m13()
					// needs an open-file limit of MAX_OPEN_FILES_m13(n_chans, 2): two triples per channel
	si4	confirm_secs;			// confirm written files every N secs (FILE_confirm_all_m13()); 0 = at close (10)
	si4	housekeeping_threads;		// the file-work pool for pre-open / settle (default 4; the work is round trips, so the number is the link's
					// knee (SMB3): creates 417 ms on 1 thread, 18.5 on 8, 17.2 on 20; mkdir knees at 4; a recorder passes 8
	tern	close_parity;			// TRUE: terminal parity built in close; FALSE: app builds it (flags BEFORE close)
	si8	packet_time_offset;		// byte offset of the si8 corrected time in each packet (e.g. 8); -1 = none
					// with it POOL mode takes every sample's time from its packet: block starts are stamps, a boundary is the first
					// packet at/after the planned instant & its stamp is the boundary at every tier; only the end past the last is guessed
					// without it the per-feed pair map serves (untimed callers)
	sf8	packet_time_secs;		// how many seconds of packet stamps the engine retains (default 60): must cover the deepest lag between a
					// packet's distribution & its block's emission (rings + lookahead), & any boundary lifted into the past
	si1	exists_behavior;		// WRT_EXISTS_* below
	tern	threaded;			// reserved; v1 ignores
	tern	video_live_write;		// TRUE: live camera files written through a video FPS, no temp file; FALSE: temp file
					// (backend 1: temp file in the session directory); same bytes either way (dev/tests/wrt_live_fps_test.c)
	si4	stagger_class;			// block stagger cost class (an app may pass its channel group); 0: from settings
	sf8	record_lag_s;			// record list lag (s): 0 write at once; > 0 live hold; < 0 offline; set before start
} WRT_OPTIONS_m13;

// time_mode
#define WRT_TIME_UUTC_m13		((si1) 0) // true wall time known: session_start_time is uutc; library generates the RTO
#define WRT_TIME_OUTC_m13		((si1) 1) // no true wall time claimed: session_start_time is a pure offset (zero is typical); no RTO generated
// NOTE (both modes): all ongoing time arguments are oUTC; RTO is added back only for display

// segmenting_mode
#define WRT_SEG_NONE_m13		((si1) 0) // whole session is one segment (default)
#define WRT_SEG_AUTO_m13		((si1) 1) // duration-based rollover (auto_segment_hours)
#define WRT_SEG_MANUAL_m13	((si1) 2) // caller segments via WRT_new_segment_m13()
// who rolls the VIDEO channels
#define WRT_VIDEO_ROLL_WITH_SESSION_m13	((si1) 0) // the time-series roll settles & retargets every video channel at T (converters: all files known)
#define WRT_VIDEO_ROLL_BY_CALLER_m13	((si1) 1) // roll leaves PENDING; caller adopts the straddling file, then WRT_roll_video_channel_m13()

// discontinuity_mode
#define WRT_DISCONT_EXPLICIT_m13	((si1) 0) // only WRT_mark_discontinuity_m13() creates gaps; out-of-tolerance online start_time = ERROR (default)
#define WRT_DISCONT_IMPLICIT_m13	((si1) 1) // out-of-tolerance online start_time AUTO-MARKS a discontinuity

// parity
#define WRT_PARITY_NONE_m13	((si1) 0)
#define WRT_PARITY_ALL_m13	((si1) 1) // all files
#define WRT_PARITY_DATA_m13	((si1) 2) // data files only
#define WRT_PARITY_SEG_DATA_m13	((si1) 3) // segment data & metadata files only; no session / channel record files
// exists_behavior
#define WRT_EXISTS_FAIL_m13	((si1) 0) // default: refuse to touch an existing session
#define WRT_EXISTS_OVERWRITE_m13	((si1) 1)
#define WRT_EXISTS_RENAME_m13	((si1) 2) // the new session takes the time-based name (G_session_name_by_time_m13())
// processing line after the channel description: writer actions no section 2 field records; tokens:
#define WRT_PROC_PREFIX_m13		"proc: "
#define WRT_PROC_SEP_m13		"; "
#define WRT_PROC_LNF_FMT_m13		"LNF template"				// the line noise filter: template subtraction (FILT_line_noise_m13())
#define WRT_PROC_AA_FMT_m13		"AA %s Butterworth n%d zero-phase"	// antialias stage: type & order (FILT_butter_m13(), forward & backward)
#define WRT_PROC_DECIM_FMT_m13		"decim from %.10g Hz"			// the input rate (the recorded rate is the output's)
#define WRT_PROC_VDS_FMT_m13		"VDS lossy u%.6g"			// the VDS threshold (0: lossless - no item)
#define WRT_PROC_VDS_LFP_FMT_m13	"VDS LFP %.10g Hz"			// the VDS LFP cutoff, when not the high frequency filter setting
#define WRT_PROC_ELLIPSIS_m13		"\xE2\x80\xA6"				// the caller's text cut to fit
#define WRT_PROC_DESC_CHARS_m13		255					// the channel description's characters (utf8[255])

// medlib-internal WRT defines; expand only inside medlib_m13.c (types are .c-local)

// per-channel pool_state
// a channel's boundary is one index in ONE domain: INGEST (chain channel) or OUT-RING (direct channel); ask here
// a MACRO so selection is LAZY: each site loads only its own cursor (no worker-owned line on the hot path)
#define WRT_CHAN_BND_PICK_m13(cs, in_val, out_val)	((((cs)->chain_active) == TRUE_m13) ? (in_val) : (out_val))

#define WRT_POOL_PARK_BACKSTOP_USECS_m13	((si8) 100000)	// a parked encode worker re-checks the queue at least this often (a lost signal costs this, never a hang)
#define WRT_POOL_IDLE_m13	((ui1) 0)
#define WRT_POOL_QUEUED_m13	((ui1) 1)
#define WRT_POOL_RUNNING_m13	((ui1) 2)

// ring slack (s, output rate) for armed boundaries: exceed filter lookahead (~2 s) + latency
#define WRT_ARMED_ROLL_SLACK_SECS_m13	((sf8) 3.0)
#define WRT_BLOCK_EPS_m13		((sf8) 1e-9)	// an output sample this close to a block's input end belongs to the next block
#define WRT_TP_LEN_m13			((si8) 1024)	// data-timeline pair ring depth (feeds; minutes of history)
#define WRT_TP_FIT_LEN_m13		((si8) 256)	// mapping fit window (pairs; noise / sqrt(N) - 50 us stamp jitter -> ~3 us)
#define WRT_PRECREATE_MAX_THREADS_m13	8		// ceiling for precreate dirs; measured: 4 threads best on CIFS, so pass 4

// pool boundary ops: work a popped channel runs instead of a visit in a boundary pass
#define WRT_POOL_BOUNDARY_NONE_m13		((ui4) 0)
#define WRT_POOL_BOUNDARY_EMIT_m13		((ui4) 1)	// final partial blocks (segment roll)
#define WRT_POOL_BOUNDARY_FLUSH_EMIT_m13	((ui4) 2)	// full chain flush + final blocks (close)
#define WRT_POOL_BOUNDARY_SEG_FILES_m13		((ui4) 3)	// roll's per-channel file work: settle, retarget, create next
							// measured serial at 512 channels over a NAS: 390 s a roll; round trips, not bytes, so it parallelizes

// housekeeping job kinds & a channel's next-triple state (HOUSEKEEPING section of medlib_m13.c)
#define WRT_HK_PREOPEN_m13	((si4) 1)
#define WRT_HK_SETTLE_m13	((si4) 2)
#define WRT_HK_ATTEST_m13	((si4) 3)	// a settled triple's CSig attestations, deferred once more when rec_mutex was busy (never blocks a thread)
#define WRT_HK_DISCARD_m13	((si4) 4)	// the close: a pre-opened triple never used - closed, files & directory removed
#define WRT_HK_CLOSE_RECS_m13	((si4) 5)	// the close: one channel's record pair settled & closed (terminal index)
#define WRT_HK_PREOPEN_SSR_m13	((si4) 6)	// incoming segment's SSR pair created & launched ahead of the boundary
#define WRT_HK_CONFIRM_m13	((si4) 8)	// confirmed writes: FILE_confirm_all_m13()
#define WRT_HK_SETTLE_SSR_m13	((si4) 7)	// outgoing segment's SSR pair settled, pruned & freed after the roll
#define WRT_REC_TIER_SESSION_m13	((si4) 1)	// held record's stream (routed by TIME in every tier: WRT_hold_record_m13())
#define WRT_REC_TIER_SSR_m13		((si4) 2)
#define WRT_REC_TIER_CHANNEL_m13	((si4) 3)	// (chan_idx says which)
#define WRT_REC_TIER_SEGMENT_m13	((si4) 4)	// per channel-segment records: reserved for that tier (the engine does not write it yet)
#define WRT_REC_LIST_TICK_USECS_m13	((si8) 1000000)	// the record list's thread writes about once a second (woken early by its stop)
#define WRT_REC_REG_ROLL_WAIT_USECS_m13	((si8) 2000000)	// a roll waits this long at most for registered records in flight (then goes on, warned)
#define WRT_REC_REG_CLOSE_WAIT_USECS_m13 ((si8) 5000000)	// the close's wait for them
#define WRT_HK_NEXT_NONE_m13	((si4) 0)
#define WRT_HK_NEXT_POSTED_m13	((si4) 1)	// queued or being created (the boundary waits for it, bounded by one channel's creation)
#define WRT_HK_NEXT_READY_m13	((si4) 2)	// created & launched: the boundary swaps it in
#define WRT_HK_NEXT_CREATING_m13	((si4) 3)	// creating NOW (boundary waits); POSTED & still queued: cancelled, lazy launch
#define WRT_HK_NEXT_FAILED_m13	((si4) -1)	// the boundary creates inline, as before
#define WRT_HK_SETTLE_RING_m13	((si4) 16)	// deferred settles in flight per segment (seg_num % this); parity build waits
#define WRT_ACCUM_MAX_m13		((si4) 96)  // parity accumulators an engine holds at once
#define WRT_VID_ACCUM_WAIT_MS_m13	((si4) 60000)  // ms deadline: release waits on landings still writing; sync fallback never waits

// adopted-video encryption io
#define WRT_VID_ENCRYPT_CHUNK_BYTES_m13	((si8) 1 << 22)  // 4 MiB encryption io chunks (the NAT2MED constant)

// internal per-channel write state accessor
#define WRT_INT_m13(ws)	((WRT_INT_m13 *) (ws)->chan_state_int)

// RC field table (the table itself lives in medlib_m13.c)
#define WRT_RC_MD_m13		((si1) 0)  // row targets the METADATA_m13 template
#define WRT_RC_OPT_m13		((si1) 1)  // row targets WRT_OPTIONS_m13
#define WRT_RC_NO_SENT_m13	((si8) 0x8000000000000000)  // "this integer row has no NO-ENTRY value"
#define WRT_RC_N_FIELDS_m13	((si4) (sizeof(WRT_rc_fields_m13) / sizeof(WRT_rc_fields_m13[0])))
// row builders (bytes from sizeof => cannot drift from the structs)
#define WRT_MDSTR_m13(nm, fld, nts) \
	{.name = nm, .type = "string", .default_str = "NO ENTRY", .notes = nts, .dest = WRT_RC_MD_m13, .kind = WRT_RC_KSTR_m13, \
	.offset = offsetof(METADATA_m13, fld), .bytes = (si4) sizeof(((METADATA_m13 *) 0)->fld), .no_entry_f = (sf8) NAN, .no_entry_i = WRT_RC_NO_SENT_m13}
#define WRT_MDF8_m13(nm, fld, dflt, noent, nts) \
	{.name = nm, .type = "float", .default_str = dflt, .notes = nts, .dest = WRT_RC_MD_m13, .kind = WRT_RC_KSF8_m13, \
	.offset = offsetof(METADATA_m13, fld), .scale = (sf8) 1.0, .no_entry_f = noent, .no_entry_i = WRT_RC_NO_SENT_m13}
#define WRT_OPTSTR_m13(nm, fld, nts) \
	{.name = nm, .type = "string", .default_str = "NO ENTRY", .notes = nts, .dest = WRT_RC_OPT_m13, .kind = WRT_RC_KSTR_m13, \
	.offset = offsetof(WRT_OPTIONS_m13, fld), .bytes = (si4) sizeof(((WRT_OPTIONS_m13 *) 0)->fld), .no_entry_f = (sf8) NAN, .no_entry_i = WRT_RC_NO_SENT_m13}
#define WRT_OPTF8_m13(nm, fld, dflt, noent, scl, nts) \
	{.name = nm, .type = "float", .default_str = dflt, .notes = nts, .dest = WRT_RC_OPT_m13, .kind = WRT_RC_KSF8_m13, \
	.offset = offsetof(WRT_OPTIONS_m13, fld), .scale = scl, .no_entry_f = noent, .no_entry_i = WRT_RC_NO_SENT_m13}
#define WRT_OPTINT_m13(knd, nm, fld, dflt, noent, nts) \
	{.name = nm, .type = "integer", .default_str = dflt, .notes = nts, .dest = WRT_RC_OPT_m13, .kind = knd, \
	.offset = offsetof(WRT_OPTIONS_m13, fld), .no_entry_f = (sf8) NAN, .no_entry_i = noent}
#define WRT_OPTTERN_m13(nm, fld, dflt, nts) \
	{.name = nm, .type = "ternary", .default_str = dflt, .notes = nts, .opts = WRT_yes_no_opts_m13, .n_opts = 2, \
	.dest = WRT_RC_OPT_m13, .kind = WRT_RC_KTERN_m13, .offset = offsetof(WRT_OPTIONS_m13, fld), .no_entry_f = (sf8) NAN, .no_entry_i = WRT_RC_NO_SENT_m13}
#define WRT_OPTMAP_m13(knd, nm, fld, dflt, oarr, varr, nts) \
	{.name = nm, .type = "string", .default_str = dflt, .notes = nts, .opts = oarr, .opt_vals = varr, .only = TRUE_m13, \
	.n_opts = (si4) (sizeof(oarr) / sizeof(oarr[0])), .dest = WRT_RC_OPT_m13, .kind = knd, \
	.offset = offsetof(WRT_OPTIONS_m13, fld), .no_entry_f = (sf8) NAN, .no_entry_i = WRT_RC_NO_SENT_m13}

// Tier 2 handle: internals ARE the MED hierarchy (a real SESS_m13); per-channel write state attaches beside it
// the curated structs are kept only as the defaults template for late add_channel merges
typedef struct {
	SESS_m13		*sess;		// the real hierarchy (single source of truth)
	METADATA_m13		metadata;	// session defaults TEMPLATE (the real library struct; appliers, not storage)
	WRT_OPTIONS_m13	options;
	si4			n_chans;
	si4			n_vid_chans;
	tern			writing_started; // add_channel refused after first write_samples
	pthread_mutex_t_m13	start_mutex;	// first-write latch; control ops (discontinuity/flush/close) need writers quiesced
	si1			path[PATH_BYTES_m13]; // resolved session directory (RENAME exists-behavior may alter the requested path)
	PROC_GLOBS_m13		*pg;		// this write session's proc globals (claimed at create)
	FPS_m13			*proto_fps;	// prototype metadata FPS (template applied), inherited at first write
	void			*chan_state_int;// internal per-channel write state (public struct once the surface settles)
	si1			overwritten_path[PATH_BYTES_m13]; // OVERWRITE's old session set aside here; deleted once writing starts
	tern			pg_claimed;	// pg claimed at create; a refused create / never-started close releases it
	ui8			owner;		// creating process; another process is REFUSED (threads exist only there)
} WRT_SESS_m13;


// thread trampoline for pthread_create_m13(): carries the spawner's behavior (snapshot at spawn) into the new thread
typedef struct {
	pthread_fn_m13	fn;
	void		*arg;
	ui4		behavior;
	ui8		task_id; // spawner's task - named until the thread leaves
} PTHREAD_TRAMPOLINE_m13;

// Prototypes

// geolocation
tern	WRT_format_geotag_m13(sf8 latitude, sf8 longitude, sf8 altitude_meters, si1 *format_out, si1 *data_out);
	// formats an ISO 6709 point string (datum WGS 84) into data_out (>= METADATA_GEOTAG_DATA_BYTES_m13)
	// & sets format_out (>= METADATA_GEOTAG_FORMAT_BYTES_m13) to "ISO 6709". altitude_meters NAN => omitted.
tern	WRT_acquire_geotag_m13(si1 *format_out, si1 *data_out);
	// STUB: automatic geolocation (OS location services / IP geolocation) -> WRT_format_geotag_m13().
	// Must remain OPTIONAL & fail cleanly with no network: deployments may be AIR-GAPPED by requirement.

// config loaders: fill the structs from RC / CS files (an acquisition program's field vocabulary)
tern	WRT_config_read_m13(const si1 *rc_path, METADATA_m13 *md, WRT_OPTIONS_m13 *opt);
tern	WRT_config_write_m13(const si1 *rc_path, METADATA_m13 *md, WRT_OPTIONS_m13 *opt); // writes a full rc template (NULL structs => "DEFAULT"); documents the vocabulary
si4	WRT_cs_read_m13(const si1 *cs_path, si1 ***chan_names, METADATA_m13 **md_overrides, WRT_OPTIONS_m13 **opt_overrides);
	// returns n_chans; allocates the three arrays (caller frees); overrides are ready for a field-wise merge

// magic ring buffer: double-mapped, so any window of <= len elements is linear (element-size agnostic)
typedef struct {
	void	*data;		// double-mapped base (2 * len elements addressable)
	si8	len;		// ring length in ELEMENTS (byte size is page-multiple)
	si8	el_bytes;	// element size
	si8	map_bytes;	// bytes mapped per half (page-rounded); free with this, not len * el_bytes (munmap needs the exact length)
	void	*_map_hdl;	// platform mapping handle (internal)
} WRT_RING_m13;

tern	WRT_ring_alloc_m13(WRT_RING_m13 *ring, si8 min_elements, si8 el_bytes);	// rounds up to page multiple
void	WRT_ring_free_m13(WRT_RING_m13 *ring);

// "YYYY-MM-DD HH:MM:SS[.ffffff]" (space or 'T'), LOCAL time at the site -> uutc; TIME_NO_ENTRY_m13 on failure
si8	WRT_parse_time_string_m13(void *level_header, const si1 *time_str);

// defaults (zero-filled structs from bindings are equivalent to calling these)
void	WRT_metadata_defaults_m13(METADATA_m13 *md);	// initialize a template to library defaults/NO_ENTRYs
void	WRT_options_defaults_m13(WRT_OPTIONS_m13 *opt);

// Tier 1 one-shot: samples[chan][samp], all channels same length & rate; chan_names NULL => "ch_0001" style
tern	WRT_session_m13(const si1 *sess_path, si4 **samples, si4 n_chans, si8 n_samps, sf8 sampling_frequency,
			      si1 **chan_names, METADATA_m13 *md, WRT_OPTIONS_m13 *opt);
			      // chan_names/md/opt may all be NULL; sampling_frequency is authoritative for the session
tern	WRT_session_sf8_m13(const si1 *sess_path, sf8 **samples, si4 n_chans, si8 n_samps, sf8 sampling_frequency,
			      si1 **chan_names, METADATA_m13 *md, WRT_OPTIONS_m13 *opt);
			      // physical-units one-shot: the library auto-ranges amplitude_units_conversion_factor unless md supplies one

// Tier 2 - streaming
WRT_SESS_m13	*WRT_create_session_m13(const si1 *sess_path, METADATA_m13 *md, WRT_OPTIONS_m13 *opt);
si4	WRT_add_ts_channel_m13(WRT_SESS_m13 *ws, const si1 *chan_name,
			       METADATA_m13 *md_override, WRT_OPTIONS_m13 *opt_override);  // FIELD-WISE merge over session defaults; NULL => inherit all
// control requests a channel applies at its NEXT block (see WRT_TELEM_m13.requests_pending)
#define WRT_REQ_CODEC_m13		((ui4) 1)
#define WRT_REQ_VDS_ATTEMPTS_m13	((ui4) 2)
// the codecs a writer records with (RED1 / PRED1: decode only; SRRED & SSE: code only, no block-flag bit)
#define WRT_WRITABLE_CODECS_m13		(CPS_DF_PANS_ALGORITHM_m13 | CPS_DF_RED2_ALGORITHM_m13 | CPS_DF_PRED2_ALGORITHM_m13 | CPS_DF_VDS_ALGORITHM_m13 | CPS_DF_MBE_ALGORITHM_m13)
// the deepest decimation a writer takes (input rate / output rate): its antialias filter loses accuracy beyond it (400x recorded zeros)
#define WRT_AA_MAX_DECIMATION_RATIO_m13	((sf8) 100.0)

// per-channel telemetry for the throttle controller: a lock-free snapshot, not for sample accounting
typedef struct {
	si8	pending_in;		// chain input samples ingested but not yet serviced (0 for direct)
	si8	pending_out;		// output samples accumulated but not yet encoded
	sf8	in_ring_fill;		// chain ring occupancy [0,1] (0 for direct)
	sf8	out_ring_fill;		// output ring occupancy [0,1]
	sf8	encode_lag_secs;	// data time waiting to be encoded ((pending_in/in_fs) + (pending_out/fs))
	sf8	inherent_lag_secs;	// lag held by design: one block's accumulation (block_in_samples / in_fs)
				// a long block legitimately waits its full length: judge a throttle on excess_lag_secs, not encode_lag_secs
	sf8	excess_lag_secs;	// encode_lag_secs beyond inherent_lag_secs, floored at 0: the number a throttle should judge
	sf8	visit_cost_ewma_us;	// worker visit cost, exponentially weighted mean (pool mode; 0 in caller mode)
	sf8	visit_cost_peak_us;	// decaying peak (throttle budgets against bursts, not means - VDS cost is correlated)
	si8	visits;			// total worker visits
	si4	events_pending;		// unprocessed boundary events
	si8	events_folded;		// boundary times replaced by one read from a packet
	sf8	line_noise_score;	// latest block's line-noise score [0,1] (0 clean); NAN before first score or scoring off
	sf8	noise_scores[CMP_NS_BYTES_m13];	// most recent encoded block's four noise scores [0,1] (0 clean), by CMP_NS_*_IDX_m13; NAN when not computed
	ui4	requests_pending;	// control requests not yet applied (WRT_REQ_*_m13): each applies at the channel's next block
	ui8	codec;			// the codec the channel records with now (a CPS_DF_*_ALGORITHM_m13 directive, with PANS its profile)
} WRT_TELEM_m13;

// housekeeping timings (WRT_housekeeping_stats_m13()): wall uutc; TIME_NO_ENTRY_m13 == not yet
typedef struct {
	si4	preopen_seg;		// the segment the last pre-open pass was posted for (0: none yet)
	si8	preopen_post_time;	// when that pass was posted
	si8	preopen_done_time;	// when its last channel's triple was published (NO_ENTRY: still in progress)
	si4	preopen_n_posted;	// channels posted in that pass
	si4	preopen_n_done;		// channels finished (ready + failed)
	si4	preopen_n_failed;	// channels whose pre-open failed (the boundary created inline)
	si4	settle_seg;		// the last CLOSED segment whose deferred settles have ALL completed (0: none yet)
	si8	settle_post_time;	// when its roll posted them (the boundary pass)
	si8	settle_done_time;	// when the last one completed
	si4	settle_n;		// channels settled by the housekeeping threads in that pass
} WRT_HK_STATS_m13;

// CSig attestation counters, cumulative per session (WRT_csig_stats_m13() open, WRT_csig_totals_m13() after close)
// due == written + failed (+ parked); "streamed" + "reread" == written + failed
typedef struct {
	si8	written;	// attestations appended to a channel record pair
	si8	streamed;	// ... whose digest came from the writer's stream (no re-read)
	si8	reread;		// digest re-read from the settled file (dirty / unusable / absent stream); 0 on a clean run
	si8	failed;		// NOT written: failed settle, missing header, failed build or append (each warned)
	si8	parked;		// signed bodies parked while the pair was busy; drained == landed later, park_now / park_peak
	si8	drained;
	si8	park_now;
	si8	park_peak;
	si8	dropped;	// (tripwire) attestations dropped - never, by design: 0
	si8	uncollected;	// digest streams freed WITHOUT a finalize (process-wide, DGST_uncollected_count_m13())
} WRT_CSIG_STATS_m13;
#define WRT_CSIG_REC_MAX_BYTES_m13	( REC_HDR_BYTES_m13 + REC_CSig_v11_BODY_BYTES_m13 + REC_BODY_ALIGNMENT_BYTES_m13 )  // a built attestation record: header + largest body + pad

// WRT_CLOSE_PROGRESS_m13: the session close's shared progress, one per process (WRT_close_progress_m13() snapshots
// it);
// the close is minutes over a network link, so it names its phase, counts channels & carries a weighted fraction
#define WRT_CLOSE_NONE_m13		((si4) 0)
#define WRT_CLOSE_FLUSH_m13		((si4) 1)	// the final blocks: every filter stage drained, the partials emitted (the encode pool)
#define WRT_CLOSE_PRIOR_m13		((si4) 2)	// housekeeping still in flight from the last roll (the previous segment's deferred settles, a pre-open)
#define WRT_CLOSE_DISCARD_m13		((si4) 3)	// the pre-opened next segment's files, never used: closed & removed
#define WRT_CLOSE_SETTLE_m13		((si4) 4)	// the final segment's files: settled & closed
#define WRT_CLOSE_SESSION_m13		((si4) 5)	// the session-level files: Sgmt, session records, SSR, video, attestations
#define WRT_CLOSE_RECORDS_m13		((si4) 6)	// the channel record pairs: settled & closed
#define WRT_CLOSE_CLEANUP_m13		((si4) 7)	// empty pre-created segment directories removed
#define WRT_CLOSE_PARITY_m13		((si4) 8)	// terminal parity (options.close_parity; PRTY_progress_m13() has the detail)
#define WRT_CLOSE_FREE_m13		((si4) 9)	// memory
#define WRT_CLOSE_N_PHASES_m13		((si4) 10)
typedef struct {
	volatile tern	active;			// a close is in progress
	volatile si4	phase;			// WRT_CLOSE_*_m13
	volatile si4	n_done, n_total;	// the current phase's units (channels); 0/0 == the phase is not counted
	volatile si4	n_failed;		// units whose file work failed (the close returns FALSE after finishing the rest)
	volatile si8	start_time;		// uutc: when the close began
	volatile si8	phase_start_time;	// uutc: when the current phase began
	volatile si8	end_time;		// uutc: when the last close in this process ended (0: none yet)
	volatile si4	n_chans;
	volatile si4	n_threads;		// the file phases' parallelism (housekeeping threads; 1 == serial on the closing thread)
	volatile sf8	units_before[WRT_CLOSE_N_PHASES_m13], units[WRT_CLOSE_N_PHASES_m13], units_total;  // the weighting: units of work (channel-settle equivalents) before each phase, in each phase, in all
} WRT_CLOSE_PROGRESS_m13;

tern	WRT_set_codec_m13(WRT_SESS_m13 *ws, si4 chan_idx, ui8 codec);  // mid-recording codec switch at a block boundary; CHANNEL_NUMBER_ALL_CHANNELS_m13 = all
tern	WRT_set_encode_workers_m13(WRT_SESS_m13 *ws, si4 n_workers);  // live pool resize (grow = new PROC jobs, shrink at visit boundaries); ceiling = logical cores
si8	WRT_bytes_written_m13(WRT_SESS_m13 *ws, si8 *segment_bytes);
tern	WRT_preopen_next_segment_m13(WRT_SESS_m13 *ws);  // post pre-open of segment N+1's files (idempotent; needs options.preopen_lead_secs > 0)
tern	WRT_housekeeping_idle_m13(WRT_SESS_m13 *ws);  // no pre-open / settle work queued or running
tern	WRT_segment_settled_m13(WRT_SESS_m13 *ws, si4 seg_num);  // a CLOSED segment's settles are done (files final); TRUE without housekeeping
tern	WRT_housekeeping_stats_m13(WRT_SESS_m13 *ws, WRT_HK_STATS_m13 *stats);  // duration of last pre-open & settle passes; FALSE without housekeeping
tern	WRT_csig_stats_m13(WRT_SESS_m13 *ws, WRT_CSIG_STATS_m13 *stats);  // session's attestation counters so far; FALSE when write_CSigs is off
tern	WRT_csig_totals_m13(WRT_CSIG_STATS_m13 *stats);  // last CLOSED session's totals (readable after the handle is gone)
void	WRT_close_progress_m13(WRT_CLOSE_PROGRESS_m13 *progress);  // snapshot of the running close's progress (active FALSE == none running)
sf8	WRT_close_fraction_m13(WRT_CLOSE_PROGRESS_m13 *progress);  // fraction [0, 1] of the close's weighted work done, from a snapshot
const si1	*WRT_close_phase_str_m13(si4 phase);  // a phase's user-facing name
si8	WRT_close_estimate_m13(WRT_SESS_m13 *ws);  // usecs the close should take, from settle (else pre-open) history; -1 none; call BEFORE close
sf8	WRT_close_unit_usecs_m13(WRT_SESS_m13 *ws);  // usecs of housekeeping per channel on this media; -1.0 == no history (basis of WRT_close_estimate_m13())
tern	WRT_parity_building_m13(void);  // a per-roll parity build is running or queued (see PRTY_progress_m13())
si4	WRT_parity_queued_m13(void);  // per-roll parity builds waiting behind the running one
ui4	WRT_parity_flags_m13(WRT_SESS_m13 *ws, tern session_close);  // PRTY_* flags the engine would build with (session_close TRUE: terminal); 0 == parity NONE
ui4	WRT_parity_residual_m13(void);  // after a close: parity classes no accumulator wrote (an app building terminal parity must); normally 0
si4	WRT_record_sorts_m13(void);  // after a close: record pairs the gate had to sort (out of time order); normally 0
tern	WRT_set_VDS_goal_attempts_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 attempts);  // cap VDS refinement rounds live (the cheap half-step before a full PRED2 switch; 0 = library default)
tern	WRT_set_vid_display_transform_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, ui1 display_transform);
tern	WRT_set_vid_color_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, ui1 color_range, const sf8 *color_gains);  // app-owned: sample range (VID_METADATA_COLOR_RANGE_*) & display gains (r, g, b; NULL: none); any time before close
tern	WRT_set_vid_channel_description_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const si1 *description);  // camera description (model, viewpoint); NULL/empty leaves it; any time before close
tern	WRT_telemetry_m13(WRT_SESS_m13 *ws, si4 chan_idx, WRT_TELEM_m13 *t);
ui8	WRT_channel_UID_m13(WRT_SESS_m13 *ws, si4 chan_idx);  // channel UID (same in every segment); UID_NO_ENTRY_m13 for NULL ws, bad index, or before WRT_start_m13(); no lock

// VIEWPOINTS: read-only taps for a live viewer on each chain stage's cells & the output ring. A window is
// linear on the magic ring & valid until ingest wraps it: consume, then WRT_view_valid_m13(); FALSE => discard.
// Views share the INPUT index domain except OUT (decimated). Cursors publish release/acquire.
#define WRT_VIEW_RAW_m13	((si4) 0)	// chain ring cells as ingested (chain channels only - a direct channel's samples are the caller's own)
#define WRT_VIEW_LNF_m13	((si4) 1)	// after the line-noise stage
#define WRT_VIEW_AA_m13		((si4) 2)	// after the antialias stage (full input rate: before decimation)
#define WRT_VIEW_OUT_m13	((si4) 3)	// the si4 output ring: what is recorded (decimated & quantized)
#define WRT_VIEW_STAGES_m13	4
#define WRT_VIEW_TAP_BIN_USECS_m13	((si8) 1000)	// tap bin width (1 ms: finer than any display column)
#define WRT_VIEW_TAP_SLACK_SECS_m13	((si8) 4)	// tap ring = session's worst view lag + this slack, for display stalls
#define WRT_VIEW_TAP_MIN_SECS_m13	((si8) 6)	// & never less than this
typedef struct {
	tern		available;	// the channel produces this view (RAW/LNF/AA: the chain ring & that stage exist; OUT: always)
	tern		is_si4;		// OUT: si4 cells (multiply by quantum for the sf8 stages' units); else sf8 cells
	tern		is_bins;	// LNF/AA/OUT with options.view_taps: ptr is NULL; window is the tap bins below
				// bin_samps samples each (OUT: output samples, quantized units): bin b == index (from_bin + b) % bin_len;
				// from_idx == from_bin * bin_samps; n == whole bins available (<= max_n)
	const sf4	*bin_min, *bin_max, *bin_sum;
	si8		bin_len, bin_samps, from_bin;
	const void	*ptr;		// linear window: cells [from_idx, from_idx + n)
	si8		from_idx;	// absolute index (this view's domain) of ptr[0] - the from you asked, raised to oldest_idx if that was behind
	si8		n;		// cells at ptr (0 == nothing new; <= max_n)
	si8		published_idx;	// the view's published cursor: cells < this are finished
	si8		ingest_idx;	// published input cursor (input domain) - the live edge every view lags
	si8		oldest_idx;	// oldest index still retained (this view's domain): cells below are gone
	sf8		fs;		// this view's rate (input rate; OUT: the output rate)
	sf8		in_fs;		// input rate
	sf8		dec_step;	// in_fs / fs (1.0 when not decimating)
	si8		anchor_time;	// oUTC of anchor_idx (this domain): time(i) == anchor_time + ((i - anchor_idx) / fs) * 1e6
	si8		anchor_idx;
	si8		anchor_in_idx;	// OUT: input index at the anchor; else == anchor_idx
	sf8		quantum;	// OUT: amplitude quantum applied by the terminal (1.0 == none)
	si8		lag_samples;	// worst-case availability lag of this view behind ingest_idx, in INPUT samples (0 for RAW)
} WRT_VIEW_m13;
tern	WRT_view_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 stage, si8 from_idx, si8 max_n, WRT_VIEW_m13 *v);  // FALSE == bad arguments / not started; v->available says whether the channel has the view
tern	WRT_view_valid_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 stage, si8 from_idx);  // after consuming a window from from_idx: TRUE if nothing at or above it has been overwritten since

// PREVIEW: engine runs every chain stage but the terminal drops its output (filters warm before Record).
// Switching is a planned boundary at T, like a roll; the call before the first feed only sets the start mode.
// Records are the app's to gate: only SAMPLES are dropped.
tern	WRT_set_preview_m13(WRT_SESS_m13 *ws, tern on);  // FALSE + error while a previous transition is still pending (retry)
tern	WRT_previewing_m13(WRT_SESS_m13 *ws, tern *transition_pending);  // current session mode; transition_pending: an armed edge not yet crossed by every channel
si8	WRT_record_start_time_m13(WRT_SESS_m13 *ws);  // the recording's true start (oUTC; Record's T for a previewed session); TIME_NO_ENTRY_m13 until there is one
tern	WRT_start_m13(WRT_SESS_m13 *ws);  // create session files & channel state now (idempotent): call BEFORE the packet timeline starts
tern	WRT_packets_m13(WRT_SESS_m13 *ws, void *packets, si8 n_packets, si8 packet_bytes, si8 samples_offset, si4 *chan_map, si8 start_time);  // INTERLEAVED: stride packet_bytes, values at samples_offset; chan_map[w] = slot (NULL identity, <0 skip)
void	WRT_feed_time_m13(WRT_SESS_m13 *ws, si8 t);  // corrected data time of the NEXT feed's first sample (call before each WRT_packets_m13()); else legacy grid
tern	WRT_samples_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 *samps, si8 n_samps, si8 start_time);  // start_time = caller's wall-time estimate of samps[0]; TIME_NO_ENTRY_m13 = continuous flow
tern	WRT_samples_sf8_m13(WRT_SESS_m13 *ws, si4 chan_idx, sf8 *samps, si8 n_samps, si8 start_time);  // physical-units input; quantized by amplitude_units_conversion_factor at encode
tern	WRT_flush_m13(WRT_SESS_m13 *ws);  // deep-user flush - partials written as SHORT blocks, NO discontinuity mark
// ---- BOUNDED VIDEO ADOPTION: a clip may not hold frames outside its segment; video past an end is TRIMMED by copy,
// a clip after it DROPPED. WRT_video_m13() lands a clip when its bound is known, else STAGES it (lands at a roll or
// the close); WRT_video_bounded_m13(limit): bound = min(limit, T - 1). Converter sources are COPIED, never modified.
#define WRT_VID_REASON_BYTES_m13	((si4) 256)	// WRT_VID_STATS_m13.last_refused_reason
typedef struct {	// a video channel's adoption counters
	si8	clips_landed_at_once;	// adopted by the call itself (the bound was known)
	si8	clips_staged;		// held because their bound was not yet known
	si8	clips_landed_staged;	// staged clips that landed (at B, C or D)
	si8	clips_dropped_after_bound;	// started after their bound: not adopted (said once each, as a warning)
	si8	clips_trimmed;		// cut at their bound (the tail trimmed by copy)
	si8	frames_trimmed_at_end;	// present video frames those cuts removed
	si8	clips_set_aside;	// landed while another thread rolled their segment: renamed <name>.unadopted, not recorded
	si8	clips_opaque;		// adopted opaquely (unparseable; wholly inside [segment start, bound])
	si8	clips_refused;		// NOT adopted: unparseable & not inside its bound, or needed a cut its container cannot do
	si8	clips_failed;		// a landing failed (the causal error is stored; a staged clip is then freed, not retried)
	si8	staged_now;		// clips waiting right now
	si8	settle_overruns;	// segment settled with its last clip past the segment end (0 unless the bound was bypassed)
	si8	n_start_floored;	// starts raised to their segment's start ...
	si8	max_floored_usecs;	// ... & the largest such correction
	si1	last_refused_path[PATH_BYTES_m13];		// the most recent refused clip (clips_refused) ...
	si1	last_refused_reason[WRT_VID_REASON_BYTES_m13];	// ... & why - an app says it (the library's warnings are silent by default)
	si8	accum_warned;		// parity accumulators whose memory crossed options.video_accum_warn_bytes (0: none); alert on > 0
	// appended: THE FPS LANDING (converter clips, video_roll WITH_SESSION; see WRT_vid_land_fps_m13())
	si8	clips_landed_fps;	// landed through a video FPS in one pass (BY_CALLER's live temp files keep the hand-rolled landing)
	si8	clips_accumulated;	// ... of which joined their (camera, segment) parity accumulator (0 unless the session has parity)
	si8	clips_pcrc_from_memory;	// ... of which got their pcrc trailer from the live CRCs (else a read-back PCRC_write_m13())
	ui4	last_land_body_CRC;	// body CRC the live CRCs computed for the LAST FPS landing, as stamped in its footer; CRC_NO_ENTRY_m13: none
	// appended: where each (camera, segment) video parity came from, counted at the segment's release
	// (a per-roll release reports its residual nowhere else, so a read-back segment would look accumulated)
	si8	segs_parity_accumulated;	// the camera's video data parity of a segment was WRITTEN FROM ITS ACCUMULATOR (no member read back)
	si8	segs_parity_read_back;		// camera had clips in a segment whose video data class went RESIDUAL (a read-back build made its parity)
	// appended: THE LAGGED WRITE (LIVE camera): every enqueued frame is accounted once: frames_queued = frames_written
	// + the frames_* losses below (+ still queued). Apps alert on frames_dropped_full, io_failures & files_abandoned:
	// video failure never ends a recording
	si8	frames_queued;			// video frames enqueued (WRT_vid_write_au_m13())
	si8	frames_written;			// ... in files adopted (their samples after the close)
	si8	frames_trimmed_at_close;	// ... trimmed by a close (0 in a recording)
	si8	frames_in_abandoned_files;	// ... in files set aside (the close or the adoption failed; a forced roll moved the segment)
	si8	frames_not_recorded;		// released while the session previewed (or before the recording's start)
	si8	frames_in_gaps;			// released inside a feed gap (a time-series interruption interrupts the recording)
	si8	frames_lost_at_cut;		// a head with no rebuild (none on this stream, a broken GOP, a codec failure): to the camera's keyframe
	si8	frames_late;			// OUT OF ORDER: PTS at/behind a released frame, or below the next file's opening edge: dropped
	si8	frames_await_key;		// not written while the file awaited the camera's keyframe (late reference, full ring, early-ended run)
	si8	frames_lost_io;			// while the camera's files were paused after a write failure (& the frame that failed)
	si8	frames_after_end;		// queued past the session's end at the seal
	si8	frames_after_seal;		// enqueued after the seal (dropped - never queued: outside the identity)
	si8	frames_dropped_full;		// discarded by a FULL ring (its oldest)
	si8	audio_frames_queued, audio_frames_written, audio_frames_not_written, audio_frames_dropped_full;
	si8	heads_rebuilt, heads_keyframe;	// files opened at a rebuilt keyframe / at the camera's own
	si8	files_written, files_abandoned, files_orphaned;	// adopted / set aside (a failed close or adoption) / set aside (a forced roll moved the segment)
	si8	io_failures;			// write failures (each pauses the camera's files WRT_VID_IO_RETRY_USECS_m13 or to its next roll)
	si8	rule_iii_holds;			// frames the belt held (a boundary published but not decided)
	si8	stalled_rolls;			// rolls with no frame at or past T (the camera stalled, or the seal)
	si8	drain_timeouts;			// the seal stopped waiting for a frame past E
	si8	queue_peak_bytes;		// the ring's high-water mark
	si8	release_lag_max_usecs;		// the longest a frame waited in the ring
	si8	frames_time_back;		// in order but timed at/before the previously released frame (camera time stepped back): dropped, never moved
	si8	frames_in_open_file;		// LIVE: the camera's open file's frames now (outside the identity) - frames on disk = frames_written + this
	si1	last_failure[WRT_VID_REASON_BYTES_m13];	// latest contracted failure (write, create, close, adoption, roll) & its cause
	// appended: BACKEND 2 (options.video_live_write)
	si8	files_landed_live;		// files written through their FPS straight into their segment & landed from it
	si8	files_digested_live;		// files whose live SHA-256 was fed (attestations written) - 0 with write_CSigs off
	si8	frames_past_close;		// samples a file holds past its closing time on the muxer's timeline (backend 2 cannot trim them); 0 in live files
	// appended: A CONVERTER CLIP'S HEAD (more than 2 frames before its segment: cut, never shifted)
	si8	clip_heads_rebuilt;		// clips opened at a time-aligned keyframe at their segment's start (rebuilt, or their own on screen there)
	si8	clip_heads_keyframe_cut;	// clips opened at their first keyframe at or after it (no provider could rebuild one: said, with the count)
	si8	clip_head_frames_dropped;	// present frames before those clips' first (both kinds)
	si8	clip_head_frames_rebuilt;	// frames re-encoded at those heads (the keyframes included)
	si8	clips_end_floored;		// 2 frames or fewer early: floored (moved later by the overhang - n_start_floored counts them too) ...
	si8	frames_trimmed_at_floor;	// ... & their frames the move carried past the clip's own end, cut there (at most 2 a clip)
	si8	clips_floor_uncut;		// ... floored clips whose frames could not be cut (container not rewritten by the splice): landed floored
	// appended: A PIECE CUT AT A TIME-SERIES GAP'S END (WRT_video_window_m13(): cut, never shifted)
	si8	clip_gap_heads_rebuilt;		// pieces opened at a time-aligned keyframe at the gap's end
	si8	clip_gap_heads_keyframe_cut;	// pieces opened at their first keyframe at or after it (no provider could rebuild one: said, with the count)
	si8	clip_gap_head_frames_dropped;	// present frames before those pieces' first (both kinds)
	si8	clip_gap_head_frames_rebuilt;	// frames re-encoded at those heads (the keyframes included)
	si8	clips_dropped_in_gap;		// pieces with no frame from the gap's end to their bound: not adopted (said)
} WRT_VID_STATS_m13;
// a LIVE camera's timing, measured by the recorder once its time servo settles: the margins the lagged write
// releases frames by. Conservative values (measured FALSE_m13) until a full window; after Record a value may only
// RISE.
typedef struct {
	si8	reorder_margin_usecs;	// M_cam: max(one frame period, deepest reorder + one period): how long a frame waits for an earlier-stamped one
	si8	drain_usecs;		// W: max(2 x delivery lag p99.9, its max + one period): how long the seal waits for a camera's last frames
	si8	model_threshold_usecs;	// theta: k x servo residual sigma, floored at the servo's median error (time model threshold)
	si8	measured_frames;	// the frames the measurement covered (0: conservative values)
	si8	measured_usecs;		// the media time they spanned
	tern	measured;		// TRUE_m13: measured; FALSE_m13: the conservative values
} WRT_VID_TIMING_m13;
// ---- THE LAGGED WRITE: a LIVE camera's frames are enqueued as they arrive (never blocking on I/O) & written by its
// WRITER thread once the DECIDED data frontier passed them by 4 packet periods; feed-gap video is NOT recorded. Ring
// pair, max(32 MiB, 60 s); a FULL ring drops OLDEST frames (counted): video never ends a recording.
#define WRT_VQ_MIN_BYTES_m13		((si8) 32 * 1024 * 1024)	// a camera's ring: at least this ...
#define WRT_VQ_SECS_m13			60				// ... & this long at its bitrate hint (normal lag + a disk stall)
#define WRT_VQ_ENTRY_BYTES_m13		((si8) 512)			// the index ring: one entry per this many payload bytes (audio frames are ~300 bytes)
#define WRT_VID_IO_RETRY_USECS_m13	((si8) 60000000)		// a camera whose file write failed opens no new file for this long (or until its next roll)
#define WRT_VID_TICK_USECS_m13		((si8) 10000)			// the writer's wait: it also wakes to see the frontier move
#define WRT_VID_MFEED_PERIODS_m13	4				// rule (i)'s margin: a frame is released at t <= F - this many packet periods (stamps jitter by one)
#define WRT_VEDGE_RING_m13		256				// the edge log & the gap log keep this many (a frame in a ring is < 60 s old)
#define WRT_VGAP_RING_m13		256

typedef struct {	// a LIVE camera's stream: the first call launches its writer, a later one is a stream change
	VID_CODEC_PARAMS_m13	video;		// CALLER fields (codec, size, rate, colour, Annex-B config); VID_codec_libav_stream_params_m13() fills; copied
	const ui1		*audio_config;	// the AAC AudioSpecificConfig (NULL / 0: no audio track); copied
	si8			audio_config_bytes;
	ui4			audio_rate, audio_channels;
	si8			bitrate_hint;	// bits per second (the camera's setting; 0: unknown) - sizes the ring
} WRT_VID_STREAM_m13;
// TEST SEAMS (WRT_vid_test_seams_m13() bits; dev/tests/wrt_live_video_test.c); 0 in production
#define WRT_VID_TEST_NO_RULE_I_m13	((ui4) 64)	// live writer releases every frame at once (rule (i) off): the publish guard lifts T above released frames
#define WRT_VID_TEST_NO_LIVE_GUARD_m13	((ui4) 128)	// publish guard ignores live release marks: released frames past T are trimmed from the closing file (lost)
#define WRT_VID_TEST_NO_SEAL_WAIT_m13	((ui4) 256)	// the seal does not wait for the camera's last frames: the video before E that arrives after the seal is lost
#define WRT_VID_TEST_STUCK_WRITER_m13	((ui4) 1024)	// live writer STUCK at its first boundary (mux_mutex held) until the engine's backstop rolls its channel (5 s max)
#define WRT_VID_TEST_SMALL_RING_m13	((ui4) 512)	// a live camera's ring is 64 KiB (the full-ring discard)
#define WRT_VQ_AU_m13			((ui4) 1)	// a queue entry's kind: a video access unit ...
#define WRT_VQ_AUDIO_m13		((ui4) 2)	// ... an audio frame
#define WRT_VQ_END_FILE_m13		((ui4) 3)	// ... a stream break (WRT_vid_end_file_m13())
#define WRT_VQ_STREAM_m13		((ui4) 4)	// ... the stream (WRT_set_vid_stream_m13(): the writer's start, or a change)
#define WRT_VQ_F_AFTER_DROP_m13		((ui4) 1)	// the entry follows a FULL ring's discard (the writer awaits a keyframe)
typedef struct WRT_VID_LIVE_FILE_m13 {	// a LIVE camera's backend-2 file, written through its FPS into its segment; owned by writer, staged entry or landing
	FPS_m13			*fps;		// the file's FPS: live (VID_mux_open_fps_m13()); after the finalize the muxer HANDS IT OVER (open & live)
	VID_LIVE_CRC_m13	*lc;		// its live CRCs (the muxer's, handed over with the FPS)
	VID_WALK_m13		*walk;		// the container's walk FROM MEMORY (VID_mux_finalize_m13())
	si8			container_bytes;	// the container's length (unpadded): the muxer's good_end after the finalize
	PRTY_ACCUM_m13		*acc;		// its (camera, segment) parity accumulator, with the landing's reference; NULL: none
	tern			registered;	// the landing is registered with its segment's release (in_flight)
	volatile tern		aside;		// engine's backstop set it aside (STUCK writer: renamed out of the segment, accumulator invalidated)
	volatile tern		aside_done;	// ... & the rename happened (Windows refuses it while the writer holds the file: retried after its close)
	si4			epoch;		// the channel's seg_epoch at the open
	si4			seg_num;
	ui4			file_number;	// the number it was opened under (the channel's next)
	si1			enc_level;	// its level, fixed before its first byte
	si1			path[PATH_BYTES_m13];
} WRT_VID_LIVE_FILE_m13;
typedef struct {	// a STAGED clip: OWNED copies of the caller's path & times, freed when it lands or by the close
	si1	*path;
	si8	start, end;		// the caller's (TIME_NO_ENTRY_m13: contiguous / walk-derived, as WRT_video_m13()'s NULL arrays)
	si8	limit;			// WRT_video_bounded_m13()'s limit (TIME_NO_ENTRY_m13: none)
	WRT_VID_LIVE_FILE_m13	*live;	// a live camera's backend-2 file (adopted from it, not from path); NULL: a clip
	si8	after_T;		// pending session-wide roll's T the clip starts at/after when staged (TIME_NO_ENTRY_m13: none); a roll carries it on
	si8	keep_from;		// WRT_video_window_m13()'s cut (TIME_NO_ENTRY_m13: none) - the head before it is cut at its landing
} WRT_VID_PEND_m13;
// TEST SEAMS (WRT_vid_test_seams_m13(); controls of dev/tests/wrt_video_bound_test.c & wrt_video_test.c); 0 in
// production
#define WRT_VID_TEST_NO_TAIL_TRIM_m13	((ui4) 1)	// a clip past its bound lands WHOLE (the drop still applies)
#define WRT_VID_TEST_LATE_LANDING_m13	((ui4) 2)	// landing point C moves AFTER the video Sgmt settle (inside WRT_roll_video_m13())
#define WRT_VID_TEST_NO_IMMEDIATE_m13	((ui4) 4)	// rule 1 off: a clip that ends behind the frontier is staged (a live adoption waits for the roll)
#define WRT_VID_TEST_HAND_ROLLED_m13	((ui4) 8)	// a converter's clip takes the HAND-ROLLED landing (reference for vid_land_fps_test.c); parity goes residual
#define WRT_VID_TEST_NO_ACCUM_m13	((ui4) 16)	// FPS landing takes NO accumulator: the video data class goes RESIDUAL & read-back builds it (the control)
#define WRT_VID_TEST_FAIL_STREAM_m13	((ui4) 32)	// untrimmed FPS landing's stream copy FAILS after its first chunk: exercises the abandon path (vid_land_fps_test.c)
// ---- THE CLOSE PATH: WRT_vid_file_close_m13() closes a muxer's file & adopts it (public while a recorder calls it).
// Start SNAPS to the opening edge (within 2 frames); frames after closing time C trimmed, end SET TO C if past it or
// < 2 frames short; empty: discarded. C = T - 1 at a roll, T_edge - 1 at a pause, E at stop.
typedef struct {	// what WRT_vid_file_close_m13() did: for the caller's lines, telemetry & muxer-call log
	si1	path[PATH_BYTES_m13];	// the file as the muxer named it (before the adoption moved it into the segment)
	// the muxer's answers, in the order the close asked for them (for a caller logging its muxer calls)
	si8	snap_anchor_usecs;	// VID_mux_anchor_offset_usecs_m13(), for the snap (before the trim)
	si8	trim_end_usecs;		// the end given to VID_mux_trim_usecs_m13() - C less the snap; TIME_NO_ENTRY_m13: no closing time, no trim
	si8	frames_trimmed;		// the trim's return: frames dropped (-1: a failed handle refused it; 0 also when no trim ran)
	si8	anchor_usecs;		// VID_mux_anchor_offset_usecs_m13(), for the start (not asked for an empty file)
	si8	duration_usecs;		// VID_mux_duration_usecs_m13() (not asked for an empty file)
	tern	av_asked;		// VID_mux_av_offset_usecs_m13() was asked (the file has an audio track) ...
	si8	av_offset_usecs;	// ... & answered (VID_MUX_AV_OFFSET_UNKNOWN_m13 when not asked)
	si8	a_n;			// audio frames in the file at its close (after the trim)
	tern	close_ret;		// VID_mux_close_m13()'s answer - VID_mux_discard_m13()'s for an empty file; UNKNOWN_m13: no file was open
	// what the close decided
	si8	snap_shift_usecs;	// the start's move to the opening edge (0: none)
	si8	start_otc, end_otc;	// the span given to the adoption (TIME_NO_ENTRY_m13: not adopted)
	tern	latched;		// the muxer's failure latch had fired (VID_mux_failed_m13()) ...
	si8	lost_video, lost_audio;	// ... the access units & audio frames it refused (n_refused, a_refused) ...
	si8	kept_video;		// ... & the samples the file kept (n_samples) - all read before the close
	tern	discarded;		// the file held no sample: closed & removed, not adopted
	tern	bounded;		// adopted through WRT_video_bounded_m13() (a closing time was given), else WRT_video_m13()
	tern	adopted;		// the adoption's answer (UNKNOWN_m13: none was attempted)
	si8	file_bytes;		// G_file_length_m13() of the file between close & adoption (0: not measured, no file adopted)
	si8	frames_past_close;	// backend 2: samples the trim WOULD have dropped (it cannot trim); 0 on backend 1
} WRT_VID_CLOSE_m13;

si4	WRT_add_vid_channel_m13(WRT_SESS_m13 *ws, const si1 *chan_name);  // register a video channel (before writing starts); returns video channel index
tern	WRT_video_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si1 **file_paths, si4 n_files, si8 *file_start_times, si8 *file_end_times);  // UNBOUNDED: lands each clip if its bound is known, else stages; never overwrites; a late failure: FALSE
tern	WRT_video_bounded_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si1 **file_paths, si4 n_files, si8 *file_start_times, si8 *file_end_times, si8 limit_otc);  // lands now, bound = min(limit_otc, T - 1 of the decided pending boundary); caller KNOWS the end
tern	WRT_video_window_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si1 *file_path, si8 file_start_time, si8 file_end_time, si8 keep_from_otc, si8 limit_otc);  // one clip bounded as WRT_video_bounded_m13(), head before keep_from_otc CUT (not shifted); converters only
tern	WRT_vid_stats_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, WRT_VID_STATS_m13 *stats);  // snapshot of the channel's adoption counters (FALSE: bad arguments)
tern	WRT_set_vid_timing_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const WRT_VID_TIMING_m13 *t);  // a live camera's measured margins; after Record a value may only RISE
tern	WRT_vid_timing_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, WRT_VID_TIMING_m13 *t);  // margins in force (all zero & measured FALSE_m13 until set)
si8	WRT_video_bytes_written_m13(WRT_SESS_m13 *ws);
tern	WRT_set_vid_file_policy_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si8 max_file_usecs);  // a live camera's files end at its first keyframe this long after their start (0: one per segment)
tern	WRT_set_vid_stream_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const WRT_VID_STREAM_m13 *st);  // FIRST call makes the camera LIVE (ring & writer); a later one is a stream change, in order with the frames
tern	WRT_vid_end_file_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx);  // a live camera's stream break: its file ends at its own end
tern	WRT_vid_seal_m13(WRT_SESS_m13 *ws, si8 wait_usecs);  // feeding stopped: drain live cameras to E (waits <= min(W, wait_usecs)), roll, close at E, join; idempotent
si8	WRT_vid_write_audio_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const ui1 *frame, si8 bytes, ui8 pts, si8 t_otc);  // AAC frame, enqueued (t_otc TIME_NO_ENTRY_m13: derived from latest video); 0, -1 refused
si8	WRT_vid_write_au_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const ui1 *au, si8 bytes, ui8 pts, si8 t_otc);  // every access unit (preview too), enqueued, never waits on I/O; 0, -1 refused
tern	WRT_video_attach_file_m13(WRT_SESS_m13 *ws, void *fp);  // a BY_CALLER recorder's own temp video file feeds the session's video bytes (bytes so far included)
si8	WRT_vid_end_time_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx);  // closing time of a pause/stop file: T - 1 if pending T is DECIDED, else session end; TIME_NO_ENTRY_m13: bad args
tern	WRT_vid_file_close_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, VID_MUX_m13 **mux, si8 close_otc, si8 open_otc, si8 first_arrival, WRT_VID_CLOSE_m13 *res);  // close & adopt a muxer's file (THE CLOSE PATH); res may be NULL; *mux NULL after; TRUE adopted/none; FALSE failed
ui8	WRT_vid_test_file_UID_m13(ui8 file_UID);  // TEST ONLY: the NEXT landed video file's file_UID (CTR nonce), once; UID_NO_ENTRY_m13 disarms; returns previous
ui4	WRT_vid_test_seams_m13(ui4 seams);  // TEST ONLY: WRT_VID_TEST_* bits (0 == production); returns previous. Process-wide, single-threaded tests only
tern	WRT_roll_video_channel_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx);  // video_roll == BY_CALLER: do this channel's PENDING roll after adopting the straddling file; TRUE also if none
tern	WRT_video_roll_pending_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si8 *boundary_time);  // is a video roll pending (session rolled, caller has not)? boundary_time (may be NULL) = closed segment's boundary T
tern	WRT_set_line_noise_filter_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern on);  // chan_idx or CHANNEL_NUMBER_ALL_CHANNELS_m13
tern	WRT_set_antialias_filter_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern on);   // decimating channels only (AA exists for decimation)
tern	WRT_mark_discontinuity_m13(WRT_SESS_m13 *ws, si8 new_start_time);  // applies to all channels
tern	WRT_break_m13(WRT_SESS_m13 *ws);  // THE STREAM STOPPED: close every channel's open continuity now, during the silence; FALSE only if misconfigured
tern	WRT_new_segment_m13(WRT_SESS_m13 *ws, const si1 *segment_description);  // MANUAL segmenting: close current segment, open the next; NULL description = keep current
tern	WRT_new_segment_at_time_m13(WRT_SESS_m13 *ws, const si1 *segment_description, si8 next_start_time);  // as above, but the incoming start is SUPPLIED (first sample's corrected time); TIME_NO_ENTRY_m13 == plain form
si8	WRT_segment_start_time_m13(WRT_SESS_m13 *ws);  // current segment's TRUE start (seg 1 = first block start, then closing end + 1); TIME_NO_ENTRY before first emit
si8	WRT_segment_end_time_m13(WRT_SESS_m13 *ws);
si8	WRT_session_end_time_m13(WRT_SESS_m13 *ws);
si8	WRT_data_frontier_m13(WRT_SESS_m13 *ws);  // DECIDED data frontier: last decided packet + one period - 1 (else next sample - 1); TIME_NO_ENTRY_m13 before feed
// ========== PER-CHANNEL ROLL API (options.per_channel_roll) ==========
typedef struct {
	si4	seg_num;		// the segment
	si8	seg_start, seg_end;	// its boundary [T_prev, T - 1] (oUTC)
	si8	planned_uutc;		// when its boundary was published (wall)
	si4	n_chans, n_video;	// members counted
	si4	n_done, n_forced, n_failed;	// members that rolled; of them forced (cut short of T); whose seam failed (warned, recording continued)
	si8	first_done_uutc, last_done_uutc;	// the first & the last member's completion (wall)
	si8	closed_bytes;		// the segment's data + index + metadata bytes, banked at each member's seam
	tern	complete;		// every member rolled (& the parity release launched)
	tern	parity_launched;	// the accumulated classes' release was launched (the detached writer) at completion
} WRT_SEG_INFO_m13;
si8	WRT_plan_segment_m13(WRT_SESS_m13 *ws, si8 T, const si1 *desc);  // THE roll call: T, or TIME_NO_ENTRY_m13 = next sample fed; returns boundary T (TIME_NO_ENTRY_m13: refused)
si4	WRT_segments_complete_m13(WRT_SESS_m13 *ws);  // lock-free: highest segment every channel has rolled out of (parity release launched); 0 before the first
tern	WRT_segment_info_m13(WRT_SESS_m13 *ws, si4 seg_num, WRT_SEG_INFO_m13 *info);  // the facts of a planned/complete segment (a ring of the last 16); FALSE when not held
tern	WRT_segment_pending_m13(WRT_SESS_m13 *ws, si4 *seg_num, si8 *T);  // a boundary is published & not every channel has rolled: the closing segment & its T
// session's EXTRAPOLATED end as the close will stamp it (valid once feeding stopped); last CLOSED segment's
// session-tier end (start - 1)
tern	WRT_arm_segment_m13(WRT_SESS_m13 *ws, si8 boundary_time);  // arm the planned boundary T (call with seconds of lead); every emit path then caps at T
tern	WRT_segment_armed_m13(WRT_SESS_m13 *ws);  // is a planned boundary still armed? lock-free; the engine self-disarms under backpressure/gap/flush
tern	WRT_segment_armed_ready_m13(WRT_SESS_m13 *ws);
tern	WRT_segment_executed_m13(WRT_SESS_m13 *ws);  // the ARMED boundary was executed by the engine (ring backpressure); WRT_new_segment_at_m13() then returns TRUE
tern	WRT_new_segment_at_m13(WRT_SESS_m13 *ws, const si1 *segment_description);  // execute the ARMED roll: every channel cuts at exactly T; falls back to the completion horizon (warning) on a stall
tern	WRT_disarm_segment_m13(WRT_SESS_m13 *ws);  // cancel an armed boundary (timeout/termination paths)
tern	WRT_precreate_seg_dirs_m13(WRT_SESS_m13 *ws, si4 n_threads, si4 *n_made);  // make the NEXT segment's directories ahead of the boundary
							// (DIRECTORIES ONLY, never files.) mkdir is the dearest roll op on a latency-bound share. BLOCKS FOR SECONDS: call
							// on a detached job, never an ingest thread. Partial completion is by design (a miss is made at the boundary).
							// n_made may be NULL; pass n_threads = 4
struct REC_WRITE_m13;  // defined in medrec_m13.h (included below - the record machinery lives there)
si1	WRT_record_level_m13(WRT_SESS_m13 *ws, ui4 type_code);  // a record type's level (options.record_levels; 0 when the type has none): what its requests usually carry
tern	WRT_record_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req);  // SESSION-level record via REC_write_m13; takes rec_mutex only (no pool drain, not a control op)
tern	WRT_ssr_record_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req);  // SEGMENTED-SESSION record, CURRENT segment: the tier is the entry point called, not the type code; takes rec_mutex
// WRT_ssr_record_m13(): a record starting before its segment takes the segment's start (a text record says so;
// warned); session-tier records are not moved. REGISTERED RECORDS: fixed time, written later; a roll's (2 s) or
// the close's (5 s) flush waits for them, then goes on, warned
tern	WRT_record_register_m13(WRT_SESS_m13 *ws);  // a record's time is fixed & it will be written: a flush waits for it; blocks while a flush is under way
tern	WRT_record_tryregister_m13(WRT_SESS_m13 *ws);  // as WRT_record_register_m13(), never blocking: FALSE_m13 (nothing taken) during a flush: use WRT_record_m13()
tern	WRT_record_unregister_m13(WRT_SESS_m13 *ws);  // a registered record abandoned
tern	WRT_record_registered_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req);  // as WRT_record_m13(), for a registered record: its registration is dropped on every return
tern	WRT_ssr_record_registered_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req);  // as WRT_ssr_record_m13(), for a registered record: its registration is dropped on every return
tern	WRT_close_session_m13(WRT_SESS_m13 *ws);  // flush, settle UHs, write final metadata, free

// post-block callback: after each block is encoded & written, on the writing thread; read-only facts (e.g. alert =
// noise_scores[0])
typedef struct {
	si4	chan_idx;
	si8	start_time;			// block start (uutc/oUTC per time_mode)
	ui4	n_samples;
	ui4	total_block_bytes;
	ui4	algorithm;			// CMP_BF_*_ENCODING_m13 flag actually used
	ui1	noise_scores[4];		// 0xFF = not computed
	tern	discontinuity;
} WRT_BLOCK_INFO_m13;
typedef void	(*MED_write_block_callback_m13)(WRT_SESS_m13 *ws, const WRT_BLOCK_INFO_m13 *info, void *user_data);
tern	WRT_set_block_callback_m13(WRT_SESS_m13 *ws, MED_write_block_callback_m13 fn, void *user_data);

// phase stagger: channels sharing an input block size N_in are dealt the M slots of one grid (slot s's first
// block = round(s x N_in / M)), in cost-class order (options.stagger_class). Called by WRT_start_writing_m13() when
// stagger_blocks is on (default); setup only: refused once writing has started.
tern	WRT_spread_block_phases_m13(WRT_SESS_m13 *ws);

//**********************************************************************************//
//******************************  RC field table  ***************************//
//**********************************************************************************//
// Single source of truth for the config reader, the template writer & the binding docs.
// Names are the standard vocabulary (an acquisition program's where a field existed there): EXACT match,
// no aliases. Unknown fields in a file are ignored with a warning (app-specific fields
// legitimately share rc files). Missing fields keep their defaults; an explicit "NO ENTRY"
// is equivalent to the default for these fields.

enum {  // value kinds
	WRT_RC_KSTR_m13,	// string -> si1[bytes]
	WRT_RC_KSF8_m13,	// float -> sf8 (struct_value = rc_value * scale)
	WRT_RC_KSI1_m13,	// integer -> si1
	WRT_RC_KSI4_m13,	// integer -> si4
	WRT_RC_KUI4_m13,	// integer -> ui4
	WRT_RC_KSI8_m13,	// integer -> si8
	WRT_RC_KTERN_m13,	// ternary -> tern
	WRT_RC_KMAP1_m13,	// OPTIONS ONLY -> si1 code (opt_vals)
	WRT_RC_KMAP8_m13,	// OPTIONS ONLY -> ui8 flag (opt_vals)
	WRT_RC_KLAT_m13,	// special: latitude staging (formatted into Geotag Data)
	WRT_RC_KLON_m13,	// special: longitude staging
	WRT_RC_KSCORES_m13	// special: ternary -> noise_scores directive mask
};

typedef struct {
	const si1		*name;		// canonical %% FIELD name
	const si1		*type;		// "string" | "float" | "integer" | "ternary"
	const si1		*default_str;	// template DEFAULT line (must itself be a valid value)
	const si1		*notes;		// '\n'-separated NOTES lines (NULL => none)
	const si1 * const	*opts;		// option tokens (NULL => free entry)
	tern			only;		// TRUE => OPTIONS ONLY (ternary rows list YES/NO as guidance but allow NO ENTRY -> UNKNOWN)
	const si8		*opt_vals;	// stored value per option (parallel to opts)
	si4			n_opts;
	si1			dest;		// WRT_RC_MD_m13 / WRT_RC_OPT_m13
	si1			kind;		// WRT_RC_K*
	ui8			offset;		// into METADATA_m13 / WRT_OPTIONS_m13
	si4			bytes;		// KSTR: destination size
	sf8			scale;		// KSF8: struct_value = rc_value * scale
	sf8			no_entry_f;	// KSF8: struct value that writes as "NO ENTRY" (NAN => never)
	si8			no_entry_i;	// integer kinds: value that writes as "NO ENTRY" (WRT_RC_NO_SENT_m13 => never)
} WRT_RC_FIELD_m13;

// an SSR record held for the INCOMING segment's pair while a roll is pending (records route by TIME). Built on
// arrival (REC_build_m13()),
// appended verbatim later (REC_append_built_m13()), so the hold knows nothing about record types
typedef struct {
	REC_HDR_m13	*rec;		// header + body, rec->total_record_bytes long (malloc'd copy)
	si4		tier;		// WRT_REC_TIER_*: which stream it is held for (session, SSR, a channel's)
	si4		chan_idx;	// (channel tier)
} WRT_HELD_REC_m13;

// DATA TIMELINE ring of (input-sample index, corrected time) pairs: the session's, or PER-CHANNEL (WRT_samples_m13()
// start_time); a channel's time: own ring, else session's, else anchor grid. Per channel because sources with their
// OWN clocks (Neuralynx CSC) drift ppm from nominal, so a free-running grid re-anchors early (false discontinuities).
typedef struct {
	si8		*in;		// input-sample index of the pair (the holder's domain, above)
	si8		*t;		// that sample's corrected data time (oUTC)
	ui1		*brk;		// 1 = the pair STARTS a continuity (first data / a gap): the newest of equal-index pairs wins the lookup
	si8		len;		// entries retained (entry i lives at i % len)
	volatile si8	count;		// pairs ever appended
} WRT_TL_m13;

typedef struct {	// a live camera's queue entry (index ring: payload's place in the byte ring, its stamps, its kind)
	si8		off, bytes;	// the payload: [off, off + bytes) in the byte ring's monotonic offsets
	ui8		pts;
	si8		t;		// the recording's time (the caller's - audio: derived when the caller gave none)
	si8		enq_mono;	// enqueued at (the monotonic clock): the release lag
	ui4		kind, flags;	// WRT_VQ_*_m13, WRT_VQ_F_*_m13
	tern		held;		// the belt held it (counted once)
} WRT_VQ_ENT_m13;

// housekeeping job (see HOUSEKEEPING below the worker pool; kinds & states in the header)
typedef struct WRT_HK_JOB_m13 {
	si4		kind;
	si4		chan_idx;
	si4		seg_num;	// pre-open: the segment to create; settle: the segment being settled
	tern		attest;		// settle: write the CSig attestations of the closed triple
	tern		keep_fps;	// settle: the FPS are the session's (the close's final segment: freed with the session), not freed here
	tern		at_close;	// the close's job: counted down in hk_close_left, failure in hk_close_failed (the close returns FALSE)
	tern		pcr;		// per-channel roll: this settle's completion counts a member of its segment (WRT_pcr_member_done_m13)
	tern		pcr_forced;	// ... which was FORCED (cut short of T: a dead source, a disarm with seams taken)
	tern		settle_failed;	// the settle reported a failure (counted for the segment's info)
	FPS_m13		*fps[3];	// settle: the outgoing triple (metadata, data, indices) - closed & freed by the settle
	DGST_RESULT_m13	dgst[3];	// the triple's streamed digests, collected by the settle's closing writes (fps[] order: metadata, data, indices)
	tern		dgst_ok[3];	// ... TRUE where the stream saw the whole data region (else the attestation re-reads, counted)
	UH_m13		uh[3];		// ... settled universal headers copied after each closing write, so the attestation needs no read under a lock
	si8		seg_first, seg_end, seg_start_samp, seg_samples, discontinuities, sess_start, rto, attest_time;
	si1		seg_path[PATH_BYTES_m13], seg_name[SEG_NAME_BYTES_m13];
} WRT_HK_JOB_m13;

typedef struct {	// WRT_pcr_publish_m13()'s body: the request in, the boundary as decided out
	si8		T, t_now;
	const si1	*desc;
	tern		supplied, discontinuous;
} WRT_PCR_PUBLISH_m13;

// parity is synchronous: a closed segment is not DONE until its parity exists (the immediately-copyable
// guarantee); failure warns, not kills (data files are settled). Async parity: args snapshot for the detached
// builder + its single-flight gate
typedef struct {
	si1		path[PATH_BYTES_m13];
	ui4		flags;
	si4		seg_num;
	WRT_SESS_m13	*ws;  // accumulated classes are released ON THE BUILDER (each parity write is longest-member sized); the close waits for it
	tern		release;
} WRT_PARITY_ARGS_m13;

// per-roll parity QUEUE: a detached build can outlast the next segment, so a roll never waits: a running builder
// takes the queued segment next. Bounded array, oldest first; rolling faster than parity builds is a configuration
// problem seen via WRT_parity_building_m13() / PRTY_progress_m13()
#define WRT_PARITY_QUEUE_MAX_m13	64
typedef struct { si1 path[PATH_BYTES_m13]; ui4 flags; si4 seg_num; WRT_SESS_m13 *ws; tern release; } WRT_PARITY_QUEUE_ENTRY_m13;

typedef struct {	// WRT_new_segment_ctl_m13()'s drained body
	const si1	*desc;
	si8		next_start_time;
	tern		horizon;
} WRT_NEW_SEG_m13;

// one channel's record pair, settled & closed (run by housekeeping threads). THE PARK: a signed attestation built
// while its pair was busy is kept & appended at the next drain (pair's close at latest, before Term): never requeued
// or dropped. One mutex for every park (push & detach only), never held with rec_mutex.
typedef struct {
	si8	bytes;		// the record's total bytes
	tern	streamed;	// its digest came from the writer's stream (the counters)
} WRT_CSIG_PARK_HDR_m13;	// followed by the record

#define WRT_CSIG_IDLE_DRAIN_USECS_m13	50000

// PRECREATE: make the NEXT segment's DIRECTORIES (only) ahead of the boundary: mkdir is the dearest roll op on a
// latency-bound share. Never the files (a pre-created file pre-stamps a start & over-claims a gap; repair_MED aborts
// on an empty terminal segment). Partial completion is by design; 4 threads measured best.
typedef struct {
	WRT_SESS_m13	*ws;
	si4		seg_num;	// the segment number being pre-created (snapshot)
	si4		n_chans;
	si4		next_chan;	// atomic cursor, FETCH_ADD_m13()
	si4		n_made;		// atomic; informational only
} WRT_PRECREATE_m13;

// ========== THE CLOSE'S PROGRESS (see WRT_CLOSE_PROGRESS_m13) ========== single writer per field (closing thread:
// phase & serial counts; housekeeping threads: close-phase jobs under hk_mutex); volatile, read as a snapshot.
// WEIGHTS: work units per channel; a segment settle (~6 round trips) = 1.0.
#define WRT_CLOSE_W_FLUSH_m13		((sf8) 0.10)	// block writes: bytes, on the pool, in parallel
#define WRT_CLOSE_W_PRIOR_m13		((sf8) 1.00)	// per job still in flight (a settle or a pre-open: ~6 round trips either way)
#define WRT_CLOSE_W_DISCARD_m13	((sf8) 1.10)	// 3 closes, 3 removes & a directory remove
#define WRT_CLOSE_W_SETTLE_m13		((sf8) 1.00)
#define WRT_CLOSE_W_SESSION_m13	((sf8) 4.00)	// fixed: the Sgmt stubs at every tier, the session pair, the SSR pair, video
#define WRT_CLOSE_W_RECORDS_m13	((sf8) 0.70)	// UH write + close, index append + close
#define WRT_CLOSE_W_CLEANUP_m13	((sf8) 0.15)	// a stat (& a remove when the directory is there)
#define WRT_CLOSE_W_FREE_m13		((sf8) 0.02)	// memory (fixed)

// Prototypes (library internal)
void WRT_fork_reset_m13(void);

// Prototypes (library internal)
PRTY_ACCUM_m13	*WRT_accum_m13(WRT_SESS_m13 *ws, ui4 class_flag, si4 seg_num);
void	WRT_alloc_view_taps_m13(WRT_SESS_m13 *ws);
tern	WRT_antialias_body_m13(WRT_SESS_m13 *ws, si4 chan_idx, void *arg);
void	WRT_apply_metadata_m13(METADATA_m13 *base, METADATA_m13 *tmpl);
tern	WRT_apply_time_m13(WRT_SESS_m13 *ws, si4 chan_idx, si8 start_time);
void	WRT_arm_deferred_roll_m13(WRT_SESS_m13 *ws, const si1 *desc, si8 T, tern supplied, tern autoroll);
void	WRT_attest_ts_segment_m13(WRT_SESS_m13 *ws, si4 chan_idx, si8 record_time);
void	WRT_attest_vid_segment_m13(WRT_SESS_m13 *ws, si4 vid_idx, si8 record_time);
tern	WRT_auto_arm_check_m13(WRT_SESS_m13 *ws);
void	WRT_build_parity_m13(WRT_SESS_m13 *ws, si4 seg_num, tern session_close);
void	WRT_build_Sgmt_req_m13(struct REC_WRITE_m13 *req, REC_Sgmt_v11_m13 *Sgmt, si8 seg_start, si8 seg_end, si8 start_idx, si8 end_idx, sf8 rate, si4 seg_num, const si1 *desc, si1 encryption_level);
void	WRT_capture_settle_job_m13(WRT_SESS_m13 *ws, si4 chan_idx, struct WRT_HK_JOB_m13 *job);
tern	WRT_chain_flush_m13(WRT_SESS_m13 *ws, si4 chan_idx, si8 limit);
tern	WRT_chain_service_m13(WRT_SESS_m13 *ws, si4 chan_idx, si8 limit);
tern	WRT_chan_held_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern (*body)(WRT_SESS_m13 *ws, si4 chan_idx, void *arg), void *arg);
tern	WRT_check_session_options_m13(const WRT_OPTIONS_m13 *o);
void	WRT_close_backlog_m13(WRT_SESS_m13 *ws, si4 *n_prior, si4 *n_discard);
tern	WRT_close_flush_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_close_hk_wait_m13(WRT_SESS_m13 *ws);
void	WRT_close_phase_m13(WRT_SESS_m13 *ws, si4 phase, si4 n_total);
void	WRT_close_phase_count_m13(si4 n_done);
void	WRT_close_progress_begin_m13(WRT_SESS_m13 *ws);
void	WRT_close_progress_end_m13(void);
void	WRT_close_record_pair_m13(WRT_SESS_m13 *ws, si4 chan_idx, si8 sess_start, si8 chan_end);
void	WRT_close_release_held_m13(WRT_SESS_m13 *ws);
tern	WRT_close_segment_files_m13(WRT_SESS_m13 *ws, si4 chan_idx);
void	WRT_close_units_m13(WRT_SESS_m13 *ws, si4 n_prior, si4 n_discard, sf8 *units);
tern	WRT_complete_deferred_roll_m13(WRT_SESS_m13 *ws, const si1 *why);
tern	WRT_complete_deferred_roll_body_m13(WRT_SESS_m13 *ws, void *arg);
void	WRT_confirm_tick_m13(WRT_SESS_m13 *ws);
void	WRT_control_lock_m13(WRT_SESS_m13 *ws);
void	WRT_control_unlock_m13(WRT_SESS_m13 *ws);
WRT_SESS_m13	*WRT_create_refused_m13(WRT_SESS_m13 *ws, FPS_m13 *proto);
void	WRT_csig_park_m13(WRT_SESS_m13 *ws, si4 chan_idx, const ui1 *rec, si8 rec_bytes, tern streamed);
void	WRT_csig_park_drain_idle_m13(WRT_SESS_m13 *ws);
void	WRT_csig_park_drain_locked_m13(WRT_SESS_m13 *ws, si4 chan_idx);
void	WRT_declare_parity_groups_m13(WRT_SESS_m13 *ws, si4 seg_num);
tern	WRT_deferred_ready_m13(WRT_SESS_m13 *ws, tern drained);
void	WRT_disarm_roll_m13(WRT_SESS_m13 *ws);
void	WRT_discard_next_ssr_m13(WRT_SESS_m13 *ws, tern remove_files);
void	WRT_discard_next_triple_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern remove_files);
si8	WRT_dist_feed_chan_m13(WRT_SESS_m13 *ws, si4 w, si4 slot, si1 *base, si8 packet_bytes, si8 n_packets, si8 done);
tern	WRT_emit_block_m13(WRT_SESS_m13 *ws, si4 chan_idx);
tern	WRT_emit_pending_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern all);
tern	WRT_execute_deferred_roll_m13(WRT_SESS_m13 *ws);
tern	WRT_execute_deferred_roll_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_fed_past_m13(WRT_SESS_m13 *ws, si8 T);
tern	WRT_first_time_ok_m13(WRT_SESS_m13 *ws, si8 t, const si1 *what);
tern	WRT_flush_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_flush_ctl_m13(WRT_SESS_m13 *ws);
void	WRT_free_chan_state_m13(WRT_SESS_m13 *ws);
void	WRT_held_stream_m13(WRT_SESS_m13 *ws, si4 tier, si4 chan_idx, FPS_m13 **rd, FPS_m13 **ri);
void	WRT_hk_attest_m13(WRT_SESS_m13 *ws, WRT_HK_JOB_m13 *job);
void	WRT_hk_close_job_done_m13(WRT_SESS_m13 *ws, tern ok);
void	WRT_hk_drain_m13(WRT_SESS_m13 *ws);
void	WRT_hk_hold_m13(WRT_SESS_m13 *ws, tern on);
tern	WRT_hk_post_m13(WRT_SESS_m13 *ws, WRT_HK_JOB_m13 *job);
tern	WRT_hk_preopen_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 seg_num, tern launch);
void	WRT_hk_preopen_check_m13(WRT_SESS_m13 *ws);
tern	WRT_hk_preopen_ssr_m13(WRT_SESS_m13 *ws, si4 seg_num);
void	WRT_hk_settle_m13(WRT_SESS_m13 *ws, WRT_HK_JOB_m13 *job);
void	WRT_hk_settle_ssr_m13(WRT_SESS_m13 *ws, WRT_HK_JOB_m13 *job);
tern	WRT_hk_start_m13(WRT_SESS_m13 *ws);
void	WRT_hk_stop_m13(WRT_SESS_m13 *ws);
pthread_rval_m13	WRT_hk_thread_m13(void *arg);
tern	WRT_hold_record_m13(WRT_SESS_m13 *ws, FPS_m13 *rd_fps, struct REC_WRITE_m13 *req, si4 tier, si4 chan_idx);
tern	WRT_inputs_cover_m13(WRT_SESS_m13 *ws, si8 T);
tern	WRT_launch_seg_io_m13(WRT_SESS_m13 *ws, si4 chan_idx);
tern	WRT_line_noise_body_m13(WRT_SESS_m13 *ws, si4 chan_idx, void *arg);
tern	WRT_mark_discontinuity_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_mark_discontinuity_ctl_m13(WRT_SESS_m13 *ws, si8 new_start_time);
tern	WRT_new_segment_at_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_new_segment_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_new_segment_ctl_m13(WRT_SESS_m13 *ws, const si1 *segment_description, si8 next_start_time, tern horizon);
tern	WRT_note_signature_m13(WRT_SESS_m13 *ws, FPS_m13 *rd_fps, struct REC_WRITE_m13 *req, ui1 *body, struct REC_WRITE_m13 *nreq);
void	WRT_order_closed_records_m13(const si1 *rd_path, const si1 *ri_path, tern ordered_flag);
tern	WRT_packets_pool_m13(WRT_SESS_m13 *ws, void *packets, si8 n_packets, si8 packet_bytes, si8 samples_offset, si4 *chan_map, si8 start_time);
tern	WRT_packets_pool_split_m13(WRT_SESS_m13 *ws, void *packets, si8 n_packets, si8 packet_bytes, si8 samples_offset, si4 *chan_map, si8 start_time);
si8	WRT_pair_time_m13(WRT_TL_m13 *tl, si8 cnt, sf8 in_pos, sf8 in_fs);
pthread_rval_m13	WRT_parity_thread_m13(void *arg);
sf8	WRT_pcr_acquisition_fs_m13(WRT_SESS_m13 *ws);
void	WRT_pcr_complete_m13(WRT_SESS_m13 *ws, si4 seg_num);
void	WRT_pcr_disarm_m13(WRT_SESS_m13 *ws);
tern	WRT_pcr_disarm_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_pcr_force_m13(WRT_SESS_m13 *ws, si4 chan_idx);
void	WRT_pcr_member_done_m13(WRT_SESS_m13 *ws, si4 seg_num, tern forced, tern failed);
void	WRT_pcr_plan_decide_m13(WRT_SESS_m13 *ws, si8 idx);
void	WRT_pcr_plan_decide_at_m13(WRT_SESS_m13 *ws, si8 idx, si8 T);
tern	WRT_pcr_publish_m13(WRT_SESS_m13 *ws, si8 T, const si1 *desc, tern supplied, tern discontinuous);
tern	WRT_pcr_publish_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_pcr_seam_m13(WRT_SESS_m13 *ws, si4 chan_idx);
void	WRT_pcr_sess_edge_apply_m13(WRT_SESS_m13 *ws, si8 idx_at_T);
void	WRT_pcr_sess_edge_cross_m13(WRT_SESS_m13 *ws, si8 t0, sf8 fs, si8 n_packets);
void	WRT_pcr_sess_edge_cross_pt_m13(WRT_SESS_m13 *ws, si8 base_idx, si8 n_packets);
si8	WRT_pcr_sess_idx_at_m13(WRT_SESS_m13 *ws, si8 T, si8 t0, sf8 fs);
tern	WRT_pcr_session_step_m13(WRT_SESS_m13 *ws, si8 sess_idx_at_T);
tern	WRT_pool_boundary_pass_m13(WRT_SESS_m13 *ws, ui4 op);
tern	WRT_pool_drain_m13(WRT_SESS_m13 *ws);
tern	WRT_pool_quiesce_m13(WRT_SESS_m13 *ws);
void	WRT_pool_resume_m13(WRT_SESS_m13 *ws);
tern	WRT_pool_start_m13(WRT_SESS_m13 *ws);
void	WRT_pool_stop_m13(WRT_SESS_m13 *ws);
tern	WRT_pool_visit_m13(WRT_SESS_m13 *ws, si4 chan_idx);
pthread_rval_m13	WRT_pool_worker_m13(void *arg);
pthread_rval_m13	WRT_precreate_worker_m13(void *arg);
void	WRT_prune_ssr_pair_m13(WRT_SESS_m13 *ws, FPS_m13 *rd_fps, FPS_m13 *ri_fps);
tern	WRT_quiesced_m13(WRT_SESS_m13 *ws, tern (*body)(WRT_SESS_m13 *ws, void *arg), void *arg);
void	WRT_rc_old_codec_names_m13(si1 *buf);
si1	*WRT_rc_token_m13(const si1 *entry, const si1 *label, si1 *out);
tern	WRT_ready_roll_body_m13(WRT_SESS_m13 *ws, void *arg);
tern	WRT_rec_flush_begin_m13(WRT_SESS_m13 *ws, si8 wait_usecs, const si1 *what);
void	WRT_rec_flush_end_m13(WRT_SESS_m13 *ws, tern owned);
tern	WRT_rec_list_start_m13(WRT_SESS_m13 *ws);
void	WRT_rec_list_stop_m13(WRT_SESS_m13 *ws);
pthread_rval_m13	WRT_rec_list_thread_m13(void *arg);
tern	WRT_record_ctl_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req_tagged);
tern	WRT_record_level_ok_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req);
tern	WRT_record_register_ctl_m13(WRT_SESS_m13 *ws, tern block);
ui4	WRT_release_accums_m13(WRT_SESS_m13 *ws, ui4 flags, si4 seg_num, tern may_wait);
void	WRT_release_all_accums_m13(WRT_SESS_m13 *ws);
void	WRT_release_held_all_m13(WRT_SESS_m13 *ws);
void	WRT_release_held_before_m13(WRT_SESS_m13 *ws, si8 T);
void	WRT_release_held_below_m13(WRT_SESS_m13 *ws, si8 T);
si4	WRT_release_held_early_m13(WRT_SESS_m13 *ws, si4 n);
void	WRT_release_held_recs_m13(WRT_SESS_m13 *ws, si4 tier, si4 chan_idx, FPS_m13 *rd_fps, FPS_m13 *ri_fps);
void	WRT_release_held_streams_m13(WRT_SESS_m13 *ws);
void	WRT_release_pg_m13(WRT_SESS_m13 *ws);
ui4	WRT_release_vid_accums_m13(WRT_SESS_m13 *ws, si4 seg_num, tern may_wait);
si4	WRT_rename_over_m13(const si1 *path, const si1 *new_path);
tern	WRT_reserve_Sgmt_m13(WRT_SESS_m13 *ws, si8 seg_start, si8 start_idx, si4 seg_num, const si1 *desc);
tern	WRT_retarget_segment_m13(WRT_SESS_m13 *ws, si4 chan_idx);
tern	WRT_roll_channel_files_m13(WRT_SESS_m13 *ws, si4 chan_idx);
tern	WRT_roll_segment_m13(WRT_SESS_m13 *ws, const si1 *new_desc, si8 next_start_time);
si8	WRT_roll_T_now_m13(WRT_SESS_m13 *ws);
tern	WRT_roll_video_m13(WRT_SESS_m13 *ws, si4 vid_idx, si8 sess_start, si8 seg_start, si8 seg_end, si4 incoming_seg_num);
tern	WRT_roll_video_channel_locked_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx);
void	WRT_seal_pair_m13(WRT_SESS_m13 *ws, FPS_m13 *rd_fps, FPS_m13 *ri_fps, si8 record_time, tern listed);
void	WRT_set_accum_m13(WRT_SESS_m13 *ws, FPS_m13 *fps, ui4 class_flag, si4 seg_num);
tern	WRT_set_codec_ctl_m13(WRT_SESS_m13 *ws, si4 chan_idx, ui8 codec);
tern	WRT_set_encode_workers_ctl_m13(WRT_SESS_m13 *ws, si4 n_workers);
void	WRT_settle_record_pair_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, si8 sess_start, si8 file_start, si8 file_end);
tern	WRT_settle_segment_files_m13(WRT_SESS_m13 *ws, WRT_HK_JOB_m13 *job, tern free_fps);
tern	WRT_settle_Sgmt_m13(WRT_SESS_m13 *ws, si8 seg_end, si8 end_idx);
void	WRT_settle_vid_seg_m13(WRT_SESS_m13 *ws, si4 vid_idx, si8 sess_start, si8 seg_start, si8 seg_end);
ui8	WRT_settled_file_UID_m13(const si1 *path);
tern	WRT_setup_seg_io_m13(WRT_SESS_m13 *ws, si4 chan_idx, tern reuse_cps);
tern	WRT_setup_vid_seg_io_m13(WRT_SESS_m13 *ws, si4 vid_idx);
tern	WRT_ssr_next_ready_m13(WRT_SESS_m13 *ws, si4 seg_num);
tern	WRT_ssr_record_ctl_m13(WRT_SESS_m13 *ws, struct REC_WRITE_m13 *req_tagged);
void	WRT_ssr_retarget_at_roll_m13(WRT_SESS_m13 *ws, tern ssr_swapped);
tern	WRT_ssr_settle_at_roll_m13(WRT_SESS_m13 *ws, si8 seg_end);
tern	WRT_stage_m13(WRT_SESS_m13 *ws, si4 chan_idx, si4 *samps, si8 n_samps);
void	WRT_stamp_true_start_m13(WRT_SESS_m13 *ws, si8 first_otc);
tern	WRT_start_failed_m13(WRT_SESS_m13 *ws);
tern	WRT_start_writing_m13(WRT_SESS_m13 *ws);
tern	WRT_tl_before_break_m13(WRT_TL_m13 *tl, si8 cnt, sf8 in_pos);
tern	WRT_tl_publish_m13(WRT_TL_m13 *tl, si8 in_idx, si8 t, ui1 brk);
tern	WRT_toggle_boundary_m13(WRT_SESS_m13 *ws, si4 chan_idx);
tern	WRT_unwind_unstarted_m13(WRT_SESS_m13 *ws);
tern	WRT_vid_accum_done_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si4 seg_num, tern member_ok);
PRTY_ACCUM_m13	*WRT_vid_accum_take_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si4 seg_num, tern accumulate, tern hold, tern *registered);
tern	WRT_vid_accum_wanted_m13(WRT_SESS_m13 *ws);
tern	WRT_vid_adopt_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si1 **file_paths, si4 n_files, si8 *file_start_times, si8 *file_end_times, si8 limit, tern bounded, WRT_VID_LIVE_FILE_m13 *lf, si8 keep_from);
void	WRT_vid_close_span_m13(VID_MUX_m13 *m, si8 close_otc, si8 open_otc, si8 first_arrival, tern trim, WRT_VID_CLOSE_m13 *r, si8 *start, si8 *end);
void	WRT_vid_file_UID_m13(ui8 *file_UID);
tern	WRT_vid_land_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const si1 *src, si8 start_in, si8 end_in, si8 bound, tern rec_held, tern staged, si4 expect_epoch, WRT_VID_LIVE_FILE_m13 *lf, si8 keep_from);
tern	WRT_vid_land_abandon_m13(FPS_m13 *fps, PRTY_ACCUM_m13 *acc, const si1 *dst_path, tern set_aside, ui4 file_number);
tern	WRT_vid_land_fps_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const si1 *src, const si1 *dst_path, VID_WALK_m13 *walk, si8 start_raw, si8 file_start, si8 file_end, si8 floor_shift, si8 dur_usecs, si8 file_bytes, si8 bound, si8 end_in, si8 head_cut_otc, si8 own_end, tern rec_held, tern staged, si4 epoch, ui4 file_number, si4 seg_num, PRTY_ACCUM_m13 *acc, tern registered, WRT_VID_LIVE_FILE_m13 *lf, tern gap_cut);
tern	WRT_vid_land_live_m13(FPS_m13 *fps, VID_LIVE_CRC_m13 **lc);
tern	WRT_vid_land_staged_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, si8 bound, tern rec_held, tern carry);
tern	WRT_vid_land_stream_m13(const si1 *src, FPS_m13 *fps, si8 n_bytes);
void	WRT_vid_live_abandon_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, WRT_VID_LIVE_FILE_m13 *lf, tern set_aside);
void	WRT_vid_live_free_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, WRT_VID_LIVE_FILE_m13 *lf, tern member_ok);
void	WRT_vid_record_file_m13(WRT_SESS_m13 *ws, si4 vid_chan_idx, const si1 *dst_path, VID_WALK_m13 *walk, si8 file_start, si8 file_end, tern end_given, si8 dur_usecs, si8 file_bytes, ui4 file_number, si8 floor_shift, si8 *file_max_clip_bytes);
tern	WRT_video_set_aside_m13(const si1 *path, ui4 file_number);
void	WRT_void_roll_m13(WRT_SESS_m13 *ws);
tern	WRT_vq_put_m13(WRT_SESS_m13 *ws, si4 v, ui4 kind, const ui1 *p1, si8 b1, const ui1 *p2, si8 b2, const ui1 *p3, si8 b3, ui8 pts, si8 t);
void	WRT_vw_audio_m13(WRT_SESS_m13 *ws, si4 v, ui8 pts, si8 t, const ui1 *frame, si8 bytes);
tern	WRT_vw_belt_m13(WRT_SESS_m13 *ws, si8 t);
void	WRT_vw_count_m13(WRT_SESS_m13 *ws, si8 *field, si8 n);
void	WRT_vw_failed_m13(WRT_SESS_m13 *ws, si4 v, const si1 *what);
void	WRT_vw_file_close_m13(WRT_SESS_m13 *ws, si4 v, si8 close_otc);
void	WRT_vw_file_close_live_m13(WRT_SESS_m13 *ws, si4 v, si8 close_otc);
tern	WRT_vw_file_open_m13(WRT_SESS_m13 *ws, si4 v, si8 t);
tern	WRT_vw_file_open_live_m13(WRT_SESS_m13 *ws, si4 v, si8 t);
void	WRT_vw_finish_m13(WRT_SESS_m13 *ws, si4 v);
void	WRT_vw_io_failed_m13(WRT_SESS_m13 *ws, si4 v);
tern	WRT_vw_is_ref_m13(ui4 codec, const ui1 *au, si8 bytes);
void	WRT_vw_open_samples_m13(WRT_SESS_m13 *ws, si4 v);
tern	WRT_vw_recorded_m13(WRT_SESS_m13 *ws, si8 t, si8 *close_otc, si8 *open_edge, tern *in_gap);
void	WRT_vw_roll_m13(WRT_SESS_m13 *ws, si4 v, si8 T);
void	WRT_vw_stream_m13(WRT_SESS_m13 *ws, si4 v, const ui1 *payload, si8 bytes);
pthread_rval_m13	WRT_vw_thread_m13(void *arg);
void	WRT_vw_video_m13(WRT_SESS_m13 *ws, si4 v, ui8 pts, si8 t, ui4 flags, const ui1 *au, si8 bytes);
void	WRT_withdraw_accum_member_m13(WRT_SESS_m13 *ws, FPS_m13 *fps);
void	WRT_write_CSigs_m13(WRT_SESS_m13 *ws);





//**********************************************************************************//
//************  m13 printf / scanf family - long arguments on Windows  *************//
//**********************************************************************************//

// THE m13 CONVENTION: %ld %li %lu %lx %lX %lo (%lb %lB) take a 64-bit si8 / ui8 on EVERY platform. On Windows (LLP64)
// the formatter rewrites "l" to "ll" & each family entry point is a macro passing variadics through FMT_P_m13() (long
// -> si8). Cast to (si8) / (ui8), never (long). A new variadic formatter needs a parenthesized definition.
#if defined WINDOWS_m13 && !defined __cplusplus && !defined FMT_NO_WIDEN_m13
#define FMT_WIDEN_m13
#if defined _MSC_VER && !defined __clang__ && (!defined _MSVC_TRADITIONAL || _MSVC_TRADITIONAL)
	#error "medlib_m13.h: compile with /std:c17 (it selects the conforming preprocessor the m13 printf-family macros need)"
#endif
#ifdef FMT_LONG_CHECK_m13
struct ERROR_long_argument_to_m13_printf_family_cast_it_to_si8_m13;
struct ERROR_unsigned_long_argument_to_m13_printf_family_cast_it_to_ui8_m13;
#define FMT_P_m13(x)		((void) sizeof(*_Generic((x), long: (struct ERROR_long_argument_to_m13_printf_family_cast_it_to_si8_m13 *) 0, \
				unsigned long: (struct ERROR_unsigned_long_argument_to_m13_printf_family_cast_it_to_ui8_m13 *) 0, default: (const si1 *) 0)), (x))
#else
// (each cast sees only its own type: an unselected "(si8) 1e300" would be constant-folded, MSVC C4056); a struct /
// union argument is a compile error
#define FMT_P_m13(x)		_Generic((x), long: (si8) _Generic((x), long: (x), default: 0L), unsigned long: (ui8) _Generic((x), unsigned long: (x), default: 0UL), default: (x))
#endif
// (qualified targets too: "&volatile_long" is a volatile long *, not a long *)
struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13;
#define FMT_S_m13(x)		((void) sizeof(*_Generic((x), long *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, \
				unsigned long *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, \
				volatile long *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, \
				volatile unsigned long *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, \
				_Atomic(long) *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, \
				_Atomic(unsigned long) *: (struct ERROR_long_pointer_to_m13_scanf_family_use_si8_or_si4_m13 *) 0, default: (const si1 *) 0)), (x))
#endif  // FMT_WIDEN_m13 (FMT_P_m13, FMT_S_m13)
#ifndef __cplusplus  // (FMT_MAP_m13() also maps the 8-byte varargs, on every platform: below)
// FMT_MAP_m13(f, a1, a2 ...) -> "f(a1), f(a2) ..." for 1 - 32 arguments; 33 - 64 name an undefined
// FMT_MAP_FMT_TOO_MANY_ARGUMENTS_m13 (compile error)
#define FMT_CAT_m13(a, b, c)	FMT_CAT_I_m13(a, b, c)
#define FMT_CAT_I_m13(a, b, c)	a ## b ## c
#define FMT_NARGS_m13(...)	FMT_NARGS_I_m13(__VA_ARGS__, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, FMT_TOO_MANY_ARGUMENTS, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, ~)
#define FMT_NARGS_I_m13(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, _44, _45, _46, _47, _48, _49, _50, _51, _52, _53, _54, _55, _56, _57, _58, _59, _60, _61, _62, _63, _64, n, ...)	n
#define FMT_MAP_m13(f, ...)	FMT_CAT_m13(FMT_MAP_, FMT_NARGS_m13(__VA_ARGS__), _m13)(f, __VA_ARGS__)
#define FMT_MAP_1_m13(f, a)	f(a)
#define FMT_MAP_2_m13(f, a, ...)	f(a), FMT_MAP_1_m13(f, __VA_ARGS__)
#define FMT_MAP_3_m13(f, a, ...)	f(a), FMT_MAP_2_m13(f, __VA_ARGS__)
#define FMT_MAP_4_m13(f, a, ...)	f(a), FMT_MAP_3_m13(f, __VA_ARGS__)
#define FMT_MAP_5_m13(f, a, ...)	f(a), FMT_MAP_4_m13(f, __VA_ARGS__)
#define FMT_MAP_6_m13(f, a, ...)	f(a), FMT_MAP_5_m13(f, __VA_ARGS__)
#define FMT_MAP_7_m13(f, a, ...)	f(a), FMT_MAP_6_m13(f, __VA_ARGS__)
#define FMT_MAP_8_m13(f, a, ...)	f(a), FMT_MAP_7_m13(f, __VA_ARGS__)
#define FMT_MAP_9_m13(f, a, ...)	f(a), FMT_MAP_8_m13(f, __VA_ARGS__)
#define FMT_MAP_10_m13(f, a, ...)	f(a), FMT_MAP_9_m13(f, __VA_ARGS__)
#define FMT_MAP_11_m13(f, a, ...)	f(a), FMT_MAP_10_m13(f, __VA_ARGS__)
#define FMT_MAP_12_m13(f, a, ...)	f(a), FMT_MAP_11_m13(f, __VA_ARGS__)
#define FMT_MAP_13_m13(f, a, ...)	f(a), FMT_MAP_12_m13(f, __VA_ARGS__)
#define FMT_MAP_14_m13(f, a, ...)	f(a), FMT_MAP_13_m13(f, __VA_ARGS__)
#define FMT_MAP_15_m13(f, a, ...)	f(a), FMT_MAP_14_m13(f, __VA_ARGS__)
#define FMT_MAP_16_m13(f, a, ...)	f(a), FMT_MAP_15_m13(f, __VA_ARGS__)
#define FMT_MAP_17_m13(f, a, ...)	f(a), FMT_MAP_16_m13(f, __VA_ARGS__)
#define FMT_MAP_18_m13(f, a, ...)	f(a), FMT_MAP_17_m13(f, __VA_ARGS__)
#define FMT_MAP_19_m13(f, a, ...)	f(a), FMT_MAP_18_m13(f, __VA_ARGS__)
#define FMT_MAP_20_m13(f, a, ...)	f(a), FMT_MAP_19_m13(f, __VA_ARGS__)
#define FMT_MAP_21_m13(f, a, ...)	f(a), FMT_MAP_20_m13(f, __VA_ARGS__)
#define FMT_MAP_22_m13(f, a, ...)	f(a), FMT_MAP_21_m13(f, __VA_ARGS__)
#define FMT_MAP_23_m13(f, a, ...)	f(a), FMT_MAP_22_m13(f, __VA_ARGS__)
#define FMT_MAP_24_m13(f, a, ...)	f(a), FMT_MAP_23_m13(f, __VA_ARGS__)
#define FMT_MAP_25_m13(f, a, ...)	f(a), FMT_MAP_24_m13(f, __VA_ARGS__)
#define FMT_MAP_26_m13(f, a, ...)	f(a), FMT_MAP_25_m13(f, __VA_ARGS__)
#define FMT_MAP_27_m13(f, a, ...)	f(a), FMT_MAP_26_m13(f, __VA_ARGS__)
#define FMT_MAP_28_m13(f, a, ...)	f(a), FMT_MAP_27_m13(f, __VA_ARGS__)
#define FMT_MAP_29_m13(f, a, ...)	f(a), FMT_MAP_28_m13(f, __VA_ARGS__)
#define FMT_MAP_30_m13(f, a, ...)	f(a), FMT_MAP_29_m13(f, __VA_ARGS__)
#define FMT_MAP_31_m13(f, a, ...)	f(a), FMT_MAP_30_m13(f, __VA_ARGS__)
#define FMT_MAP_32_m13(f, a, ...)	f(a), FMT_MAP_31_m13(f, __VA_ARGS__)
#endif  // !__cplusplus
#ifdef FMT_WIDEN_m13
// the entry points (after every prototype; the v* functions take a va_list whose arguments were widened at the call)
#define G_error_message_m13(...)						(G_error_message_m13)(FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define G_message_m13(...)							(G_message_m13)(FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define G_warning_message_m13(...)						(G_warning_message_m13)(FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define G_set_error_exec_m13(function, line, code, ...)				(G_set_error_exec_m13)(function, line, code, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))  // (G_set_error_m13() expands to this)
#define TR_send_message_m13(trans_info, type, encrypt, ...)			(TR_send_message_m13)(trans_info, type, encrypt, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define MCHK_add_finding_m13(report, code, severity, path, offset, index, expected, observed, ...)	(MCHK_add_finding_m13)(report, code, severity, path, offset, index, expected, observed, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define asprintf_m13(target, ...)						(asprintf_m13)(target, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define fprintf_m13(fp, ...)							(fprintf_m13)(fp, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))  // (eprintf_m13() expands to this)
#define printf_m13(...)								(printf_m13)(FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define snprintf_m13(target, target_field_bytes, ...)				(snprintf_m13)(target, target_field_bytes, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define sprintf_m13(target, ...)						(sprintf_m13)(target, FMT_MAP_m13(FMT_P_m13, __VA_ARGS__))
#define fscanf_m13(fp, ...)							(fscanf_m13)(fp, FMT_MAP_m13(FMT_S_m13, __VA_ARGS__))
#define scanf_m13(...)								(scanf_m13)(FMT_MAP_m13(FMT_S_m13, __VA_ARGS__))
#define sscanf_m13(target, ...)							(sscanf_m13)(target, FMT_MAP_m13(FMT_S_m13, __VA_ARGS__))
#endif  // FMT_WIDEN_m13

// THE NON-FORMAT 8-BYTE VARARGS: these read integer varargs as si8 / ui8; a narrower int left the slot's upper half
// undefined (Windows x64). Each entry point is a macro passing arguments through VA_8_m13(); a parenthesized call or
// function pointer bypasses it. C only. G_read_data_m13() & G_read_session_m13() take an si4 first: not mapped.
#if !defined __cplusplus && !defined VA_NO_WIDEN_m13
#define VA_8_m13(x)		_Generic((x), _Bool: (ui8) _Generic((x), _Bool: (x), default: 0), char: (si8) _Generic((x), char: (x), default: 0), \
				signed char: (si8) _Generic((x), signed char: (x), default: 0), unsigned char: (ui8) _Generic((x), unsigned char: (x), default: 0), \
				short: (si8) _Generic((x), short: (x), default: 0), unsigned short: (ui8) _Generic((x), unsigned short: (x), default: 0), \
				int: (si8) _Generic((x), int: (x), default: 0), unsigned int: (ui8) _Generic((x), unsigned int: (x), default: 0), \
				long: (si8) _Generic((x), long: (x), default: 0L), unsigned long: (ui8) _Generic((x), unsigned long: (x), default: 0UL), default: (x))
#define FPS_open_m13(...)							(FPS_open_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define FPS_read_m13(...)							(FPS_read_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define FPS_reopen_m13(...)							(FPS_reopen_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define FPS_resolve_offset_m13(...)						(FPS_resolve_offset_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define FPS_seek_m13(...)							(FPS_seek_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define FPS_write_m13(...)							(FPS_write_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define G_decrypt_records_m13(...)						(G_decrypt_records_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define G_index_for_time_m13(...)						(G_index_for_time_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define G_time_for_index_m13(...)						(G_time_for_index_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define G_read_channel_m13(...)							(G_read_channel_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define G_read_segment_m13(...)							(G_read_segment_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#define PAR_launch_m13(...)							(PAR_launch_m13)(FMT_MAP_m13(VA_8_m13, __VA_ARGS__))
#endif  // !__cplusplus && !VA_NO_WIDEN_m13

// fopen_m13(path, mode), (path, mode, slot), (path, mode, permissions) or (path, mode, slot, permissions) (see the prototype): a 3rd
// argument that is a FILE_m13 * or NULL is the slot, an integer or a string the permissions; other argument counts: compile error.
// fclose_m13(fp): the argument's type says whether it is the address of the caller's pointer (FILE_m13 **, FILE **, void **)
#define fopen_m13(...)			FOPEN_PICK_m13(__VA_ARGS__, FOPEN_COUNT_m13, FOPEN_COUNT_m13, FOPEN_4_m13, FOPEN_3_m13, FOPEN_2_m13, FOPEN_COUNT_m13, ~)(__VA_ARGS__)
#define FOPEN_PICK_m13(_1, _2, _3, _4, _5, _6, name, ...)	name
#define FOPEN_2_m13(path, mode)		(fopen_m13)(path, mode, NULL, FILE_PERM_NONE_m13)
#define FOPEN_3_m13(path, mode, x)	(fopen_m13)(path, mode, FOPEN_SLOT_m13(x), FOPEN_PERMS_m13(x))
#define FOPEN_4_m13(path, mode, slot, perms)	(fopen_m13)(path, mode, slot, FOPEN_PERMS4_m13(perms))
#define FOPEN_SLOT_m13(x)		_Generic((x), FILE_m13 *: (x), void *: (x), default: (FILE_m13 *) NULL)
#define FOPEN_PERMS_m13(x)		_Generic((x), si1 *: FILE_permissions_m13(FOPEN_STR_m13(x)), const si1 *: FILE_permissions_m13(FOPEN_STR_m13(x)), FILE_m13 *: FILE_PERM_NONE_m13, void *: FILE_PERM_NONE_m13, default: FOPEN_NUM_m13(x))
#define FOPEN_PERMS4_m13(x)		_Generic((x), si1 *: FILE_permissions_m13(FOPEN_STR_m13(x)), const si1 *: FILE_permissions_m13(FOPEN_STR_m13(x)), default: FOPEN_NUM_m13(x))
#define FOPEN_STR_m13(x)		_Generic((x), si1 *: (x), const si1 *: (x), default: (const si1 *) NULL)
#define FOPEN_NUM_m13(x)		_Generic((x), si1 *: 0, const si1 *: 0, FILE_m13 *: 0, void *: 0, default: (x))
#define FOPEN_COUNT_m13(...)		ERROR_fopen_m13_takes_2_3_or_4_arguments
#ifndef __cplusplus
#define fclose_m13(fp)			(fclose_m13)((void *) (fp), _Generic((fp), FILE_m13 **: TRUE_m13, FILE **: TRUE_m13, void **: TRUE_m13, default: FALSE_m13))
#endif

#include "medrec_m13.h"


#endif // MEDLIB_IN_m13

