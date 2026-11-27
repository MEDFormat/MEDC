
// Make this file the first include
#ifndef TARGETS_IN_m13
#define TARGETS_IN_m13

//**********************************************************************************//
//************************************  Target OS  *********************************//
//**********************************************************************************//

// Target OS Options. Define one of these here:
// #define MACOS_m13		// uncomment to compile for MacOS
// #define LINUX_m13		// uncomment to compile for Linux
#define WINDOWS_m13		// uncomment to compile for Windows

#ifdef WINDOWS_m13
	#define _CRT_SECURE_NO_WARNINGS
	#define WIN_SOCKETS_m13  // define this if winsock2.h needed in application, otherwise comment it out
#endif

#ifdef LINUX_m13
	#ifndef _GNU_SOURCE
		#define _GNU_SOURCE
	#endif
#endif


//**********************************************************************************//
//******************************  Target Applications  *****************************//
//**********************************************************************************//

// Target Application Options: DATABASE_m13, MATLAB_m13 (2026-10-12: MATLAB_PERSISTENT_m13 retired - libc memory under MATLAB too),
// Define one of these here if appropriate
// #define DATABASE_m13			// MED database (DB) functions (postgres only at this time)
// #define MATLAB_m13			// for screen output & exit functions


//**********************************************************************************//
//***********************************  Debug Modes  ********************************//
//**********************************************************************************//

// #define FT_DEBUG_m13  // uncomment to enable function tracking (and recompile medlib_m13.c)
			 // (the AT_FULL_m13 level below turns this on as well)
// #define FS_DEBUG_m13  // uncomment to trace file system removes & moves (and recompile medlib_m13.c)
			 // DRY RUN: rm_m13() & mv_m13() log every call to stderr ("FS_TRACE ...") & perform NOTHING
			 // for diagnosing destructive path bugs safely (found the 2026-08 aliased-path deletion)
// #define AT_CHECK_OVERWRITES_m13  // uncomment to check if memory was written past requested extents

// ensure AT_DEBUG_m13 is defined if AT_CHECK_OVERWRITES_m13 is defined
#ifdef AT_CHECK_OVERWRITES_m13
	#ifndef AT_DEBUG_m13
		#define AT_DEBUG_m13
	#endif
#endif

//--------------------------  Allocation Tracking Level  ---------------------------//
//
// Choose ONE. These are the front door for allocation tracking; the flags they set (AT_DEBUG_m13,
// FT_DEBUG_m13, AT_OFF_m13) are DERIVED below & are not meant to be set directly here.
//
//   AT_LIGHT_m13  DEFAULT, & the only level intended for production. The address map only: every
//                 library allocation records its address & requested size, so heap_allocated_m13() &
//                 malloc_size_m13() are EXACT rather than a per-platform guess, & free_m13() can
//                 refuse an address that is not currently live. One hash insert per allocation, one
//                 remove per free, & nothing retained.
//   AT_MID_m13    + the AT list & quarantine. Records WHERE each block was allocated & last freed, so
//                 a bad free is reported as "Double Free" naming BOTH call sites, & live allocations
//                 can be listed at exit. Freed addresses are HELD rather than reissued, which is what
//                 makes a stale double free detectable at all - & is why this is a debug level: it
//                 retains memory on purpose.
//   AT_FULL_m13   + function tracking. When AT raises the error, the error system freezes the live
//                 function stack, so G_show_function_stack_m13() prints the PATH to the offending
//                 free & not merely its call site. Pays a push/pop at every instrumented function.
//   AT_OFF_m13    no allocation tracking at all, including the map - for hardened builds that cannot
//                 pay for it. ⚠️ heap_allocated_m13() then falls back to interrogating the platform
//                 allocator, which is why that fallback still exists: it is a guess, not an answer.
//
// ⚠️ COMMENTING ALL FOUR OUT LEAVES THE LIGHT LEVEL, NOT OFF. Deliberate: compile scripts may use a
// LOCAL copy of this file, & a local copy written before these levels existed names none of them.
// Defaulting the un-named case to OFF would silently strip tracking from exactly those builds, with
// no diagnostic - & the preprocessor cannot tell a stale header from a deliberately blank one.
// Turning tracking off is a decision, so it has to be said out loud.

#define AT_LIGHT_m13
// #define AT_MID_m13
// #define AT_FULL_m13
// #define AT_OFF_m13

// ---- derive the internal flags ----
// AT_DEBUG_m13 & FT_DEBUG_m13 are still honored if defined by hand or passed with -D, so an existing
// build script that says -DAT_DEBUG_m13 keeps working. A hand-set flag only ADDS to the level.
#ifdef AT_FULL_m13
	#ifndef AT_DEBUG_m13
		#define AT_DEBUG_m13
	#endif
	#ifndef FT_DEBUG_m13
		#define FT_DEBUG_m13
	#endif
#endif

#ifdef AT_MID_m13
	#ifndef AT_DEBUG_m13
		#define AT_DEBUG_m13
	#endif
#endif

// AT_OFF_m13 is the explicit opt-out & overrides any level or hand-set flag: the AT list is layered
// ON the map, so leaving AT_DEBUG_m13 defined with the map compiled out would be incoherent.
// FT_DEBUG_m13 is NOT undefined here - function tracking is an independent axis, & is useful on its
// own in a build that wants no allocation tracking.
#ifdef AT_OFF_m13
	#undef AT_DEBUG_m13
	#undef AT_CHECK_OVERWRITES_m13
#endif


#endif  // TARGETS_IN_m13
