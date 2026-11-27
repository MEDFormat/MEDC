
//**********************************************************************************//
//***************************  MED 1.1.3 C Library Records  ************************//
//**********************************************************************************//


// Multiscale Electrophysiology Data (MED) Format Software Library, Version 1.0.2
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
// Dan Crepeau, Jan Cimbálnik, Jon Lange, and Jon Halford for their contributions
// in design, coding, testing, implementation, and adoption.

// Claude (Anthropic) is a full collaborator on the current library, contributing to
// design, coding, debugging, hardening, and testing throughout.

// The encryption / decryption algorithm is the 128-bit AES standard ( http://www.csrc.nist.gov/publications/fips/fips197/fips-197.pdf ).
// AES routines (128 bit only) are included in the library, with attribution, for convenience.

// The hash algorithm is the SHA-256 standard ( http://csrc.nist.gov/publications/fips/fips180-4/fips-180-4.pdf ).
// Basic SHA-256 routines are included in the library, with attribution, for convenience.

// Strings are encoded in the Universal Character Set standard, ISO/IEC 10646:2012 otherwise known as UTF-8.
// ( http://standards.iso.org/ittf/PubliclyAvailableStandards/c056921_ISO_IEC_10646_2012.zip )
// Mnimal UTF-8 manipulation routines are included in the library, for convenience.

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
// with the suffix "_mFL" (for "MED major format 'F', library 'L'").

// MED_FORMAT_VERSION_MAJOR is restricted to single digits 1 through 9
// MED_FORMAT_VERSION_MINOR is restricted to 0 through 254, minor version resets to zero with new major format version
// MED_LIBRARY_VERSION is restricted to 1 through 254, library version resets to one with new major format version

// MED_FULL_FORMAT_NAME == "<MED_VERSION_MAJOR_m13>.<MED_VERSION_MINOR_m13>"
// MED_FULL_LIBRARY_NAME == "<MED_FULL_FORMAT_NAME_m13>.<MED_LIBRARY_VERSION_m13>"
// MED_LIBRARY_TAG == "<MED_VERSION_MAJOR_m13>.<MED_LIBRARY_VERSION_m13>"

// Examples:
// "_m13" indicates "MED format major version 1, library version 3"
// "_m21" indicates "MED format major version 2, library version 1" (for MED 2)
// "_m213" indicates "MED format major version 2, library version 13" (for MED 2)

// All library versions associated with a particular major format version are guaranteed to work on MED files of that major version.
// Minor format versions may add fields to the format in protected regions, but no preexisting fields will be removed or moved.
// Only library versions released on or afer a minor version will make use of new fields, and only if the minor version of the files contains them.
// Backward compatibility will be maintained between major versions if practical.


#ifndef MEDREC_IN_m13
#define MEDREC_IN_m13

#include "medlib_m13.h"

//*************************************************************************************//
//***************************   General Record Constants   ****************************//
//*************************************************************************************//

// Constants
// LARGEST_RECORD_BYTES_m13 needs to be kept up to date, and can fail with arbitrary size records
// (structure layouts are verified at compile time: see the layout assertions at the end of this header)
#define REC_LARGEST_RECORD_BYTES_m13		METADATA_FILE_BYTES_m13  // 16 kB
#define REC_BODY_ALIGNMENT_BYTES_m13		8  // record body size must be multiple of this
#define REC_LARGEST_BODY_BYTES_m13		((REC_LARGEST_RECORD_BYTES_m13 - REC_HDR_BYTES_m13) & ~(REC_BODY_ALIGNMENT_BYTES_m13 - 1))  // a record body's bytes at most, padding included (18920): the writers refuse more
#define REC_NO_RECORD_NUMBER_m13		-1

// one record -> fields, for programs & bindings: the header's always; the body as REC_show_record_m13() shows it
#define REC_FIELD_INTEGER_m13		1	// value.integer
#define REC_FIELD_UNSIGNED_m13		2	// value.unsigned_integer
#define REC_FIELD_FLOAT_m13		3	// value.real
#define REC_FIELD_TIME_m13		4	// value.integer, in the record's time base
#define REC_FIELD_STRING_m13		5	// text only
#define REC_FIELDS_HEADER_N_m13		7	// type, type_code, version, encryption_level, start_time, total_record_bytes, record_CRC
#define REC_SHOW_BODY_START_m13		"----------------- Record Body - START -----------------\n"  // REC_show_record_m13()'s lines around a body
#define REC_SHOW_BODY_END_m13		"------------------ Record Body - END ------------------\n"

typedef struct {
	const si1	*name;
	ui1		kind;		// REC_FIELD_..._m13
	union {
		si8	integer;
		ui8	unsigned_integer;
		sf8	real;
	} value;
	si1		*text;		// the value as REC_show_record_m13() prints it
} REC_FIELD_m13;

// Prototypes
si4	REC_fields_m13(FPS_m13 *fps, REC_HDR_m13 *record_header, REC_FIELD_m13 **fields);  // *fields: one block (caller free_m13()s); returns the number of fields, -1 on error
tern	REC_show_record_m13(FPS_m13 *fps, REC_HDR_m13 *record_header, si8 record_number);

// generic record writer: one type-opaque interface, dispatching to the type-aware writers below.
// appends index entry + header + body, padded; types not in the dispatch write req->body verbatim
typedef struct REC_WRITE_m13 {  // tagged: medlib's WRT section forward-declares it (included first)
	ui4		type_code;
	ui1		version_major;
	ui1		version_minor;
	si1		encryption_level;	// index gets +level; header gets -level (currently-unencrypted convention)
	si8		start_time;		// oUTC
	const void	*body;			// type's fixed struct (NULL if the type is text-only)
	si8		body_bytes;		// used by the RAW fallback only (dispatched types know their own sizes)
	const si1	*text;			// optional trailing text (Note/SyLg text, Sgmt description)
} REC_WRITE_m13;

tern	REC_write_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req);  // pass NO_RECORD_NUMBER_m13 (for record_number) to suppress record number display
// the two halves of REC_write_m13(): build now, append later (write engine hold path)
tern	REC_build_m13(FPS_m13 *rd_fps, REC_WRITE_m13 *req);  // header + body into rd_fps->rec_data (total_record_bytes set); nothing written
tern	REC_append_built_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, const REC_HDR_m13 *rec);  // index entry + append of a built record (rec may be rd_fps->rec_data)

// reserve at segment start, settle at segment end: keeps the file time-ordered on disk (Sgmt record)
typedef struct {
	si8	file_offset;		// where the record sits in the record DATA file
	si8	idx_offset;		// where its entry sits in the record INDEX file
	si8	reserved_bytes;		// the slot's exact length - the settle is refused if it would differ
} REC_SLOT_m13;

tern	REC_reserve_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req, REC_SLOT_m13 *slot);  // append a stub & capture its slot; body fields not yet known are passed as their NO_ENTRY sentinels
si8	REC_built_bytes_m13(FPS_m13 *rd_fps, REC_WRITE_m13 *req);  // built size of a record; nothing written
tern	REC_settle_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req, const REC_SLOT_m13 *slot);  // overwrite reserved slot in place: record only, index entry untouched

// Prototypes (library internal)
void	REC_finish_body_m13(REC_HDR_m13 *rh, si8 content_bytes);
tern	REC_build_record_m13(FPS_m13 *rd_fps, struct REC_WRITE_m13 *req);


//*************************************************************************************//
//********************************   Record Types   ***********************************//
//*************************************************************************************//

// Use CamelCase for 4-letter type string (case sensitive types)
// Translate to type code one byte at a time with ascii table
// (note that bytes, and therefore letters, are reversed in little-endian versions)
// #defines, structure names, and function names should follow the format in examples below
// Record versions are specified in defines and structure names as v<version major><version minor>
// e.g. version 1.0 is denoted by v10
// Record structures require 8-byte alignment. Pad structures where necessary.


//*************************************************************************************//


//*************************************************************************************//
//*****************   RETIRED TYPE CODES - RESERVED, DO NOT REUSE   *******************//
//*************************************************************************************//

// "Anch" (0x68636e41 LE): retired recovery-anchor record (anchor is now in metadata section 1);
// code listed here so no new type claims it: older files still carry Anch records

//*************************************************************************************//
//******************************   Term: Terminal Record   ****************************//
//*************************************************************************************//

// Constants
#define REC_Term_TYPE_STRING_m13        "Term"                  // ascii[4]
#define REC_Term_TYPE_CODE_m13          (ui4) 0x6d726554        // ui4 (little endian)
// #define REC_Term_TYPE_CODE_m13       (ui4) 0x5465726d        // ui4 (big endian)

// If there are any records, there is an additional a terminal record index
// This is for terminal index only, there is no corresponding "Term" record data entry
// File Offset = record data file length
// Start Time = segment end μUTC + 1
// Type String = REC_Term_TYPE_STRING_m13
// Type Code = REC_Term_TYPE_CODE_m13
// Format Version Major = 0xFF
// Format Version Minor = 0xFF
// Encryption Level = 0

//*************************************************************************************//
//*******************************   Sgmt: Segment Record   ****************************//
//*************************************************************************************//

// A segment record is entered at the Session and or Channel Level for each new segment
// The encryption level for these records is typically set to the same as for metadata section 2

// Constants
#define REC_Sgmt_TYPE_STRING_m13        "Sgmt"                  // ascii[4]
#define REC_Sgmt_TYPE_CODE_m13          (ui4) 0x746D6753        // ui4 (little endian)
// #define REC_Sgmt_TYPE_CODE_m13       (ui4) 0x53676D74        // ui4 (big endian)

// Version 1.0 (for compatibility)
#define REC_Sgmt_v10_BYTES_m13				48
#define REC_Sgmt_v10_END_TIME_OFFSET_m13		0						// si8
#define REC_Sgmt_v10_START_IDX_OFFSET_m13		8						// si8
#define REC_Sgmt_v10_START_IDX_NO_ENTRY_m13		SAMPLE_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v10_END_IDX_OFFSET_m13			16						// si8
#define REC_Sgmt_v10_END_IDX_NO_ENTRY_m13		SAMPLE_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v10_SEG_UID_OFFSET_m13			24						// ui8
#define REC_Sgmt_v10_SEG_NUM_OFFSET_m13			32						// si4
#define REC_Sgmt_v10_SEG_NUM_NO_ENTRY_m13		SEGMENT_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v10_ACQ_CHAN_NUM_OFFSET_m13		36						// si4
#define REC_Sgmt_v10_ACQ_CHAN_NUM_NO_ENTRY_m13		CHANNEL_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v10_ACQ_CHAN_NUM_ALL_CHANNELS_m13	CHANNEL_NUMBER_ALL_CHANNELS_m13
#define REC_Sgmt_v10_RATE_OFFSET_m13			40						// sf8
#define REC_Sgmt_v10_RATE_NO_ENTRY_m13			RATE_NO_ENTRY_m13
#define REC_Sgmt_v10_RATE_VARIABLE_m13			RATE_VARIABLE_m13
#define REC_Sgmt_v10_DESCRIPTION_OFFSET_m13		REC_Sgmt_v10_BYTES_m13				// si1 (arbitrary length, padded to REC_BODY_ALIGNMENT_BYTES_m13)

// Structure defined in medlib_m13.h due to codependency

// Version 1.1
#define REC_Sgmt_v11_BYTES_m13				32
#define REC_Sgmt_v11_END_TIME_OFFSET_m13		0						// si8
#define REC_Sgmt_v11_START_IDX_OFFSET_m13		8						// si8
#define REC_Sgmt_v11_START_IDX_NO_ENTRY_m13		SAMPLE_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v11_END_IDX_OFFSET_m13			16						// si8
#define REC_Sgmt_v11_END_IDX_NO_ENTRY_m13		SAMPLE_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v11_SEG_NUM_OFFSET_m13			24						// si4
#define REC_Sgmt_v11_SEG_NUM_NO_ENTRY_m13		SEGMENT_NUMBER_NO_ENTRY_m13
#define REC_Sgmt_v11_RATE_OFFSET_m13			28						// sf4
#define REC_Sgmt_v11_RATE_NO_ENTRY_m13			((sf4) RATE_NO_ENTRY_m13)
#define REC_Sgmt_v11_RATE_VARIABLE_m13			((sf4) RATE_VARIABLE_m13)
#define REC_Sgmt_v11_DESCRIPTION_OFFSET_m13		REC_Sgmt_v11_BYTES_m13				// si1 (arbitrary length, padded to 8-byte alignment)

// Structure defined in medlib.h due to codependency

// Prototypes
tern	REC_show_Sgmt_type_m13(REC_HDR_m13 *record_header, void *level_header);
tern	REC_write_Sgmt_type_m13(REC_HDR_m13 *record_header, const void *body, const si1 *text);


//*************************************************************************************//
//*****************************   Stat: Statistics Record   ***************************//
//*************************************************************************************//

// Constants
#define REC_Stat_TYPE_STRING_m13        "Stat"                  // ascii[4]
#define REC_Stat_TYPE_CODE_m13          (ui4) 0x74617453        // ui4 (little endian)
// #define REC_Sgmt_TYPE_CODE_m13       (ui4) 0x53746174        // ui4 (big endian)

// Version 1.0
#define REC_Stat_v10_BYTES_m13			32
#define REC_Stat_v10_MINIMUM_OFFSET_m13		0                       // si4
#define REC_Stat_v10_MINIMUM_NO_ENTRY_m13	NAN_SI4_m13
#define REC_Stat_v10_MAXIMUM_OFFSET_m13		4                       // si4
#define REC_Stat_v10_MAXIMUM_NO_ENTRY_m13	NAN_SI4_m13
#define REC_Stat_v10_MEAN_OFFSET_m13		8                       // si4
#define REC_Stat_v10_MEAN_NO_ENTRY_m13		NAN_SI4_m13
#define REC_Stat_v10_MEDIAN_OFFSET_m13		12                      // si4
#define REC_Stat_v10_MEDIAN_NO_ENTRY_m13	NAN_SI4_m13
#define REC_Stat_v10_MODE_OFFSET_m13		16			// si4
#define REC_Stat_v10_MODE_NO_ENTRY_m13		NAN_SI4_m13
#define REC_Stat_v10_VARIANCE_OFFSET_m13	20                      // sf4
#define REC_Stat_v10_VARIANCE_NO_ENTRY_m13	((sf4) NAN)             // NOTE this value must be tested with isnan(), or an equivalent function, rather than ==
#define REC_Stat_v10_SKEWNESS_OFFSET_m13	24                      // sf4
#define REC_Stat_v10_SKEWNESS_NO_ENTRY_m13	((sf4) NAN)             // NOTE this value must be tested with isnan(), or an equivalent function, rather than ==
#define REC_Stat_v10_KURTOSIS_OFFSET_m13	28                      // sf4
#define REC_Stat_v10_KURTOSIS_NO_ENTRY_m13	((sf4) NAN)             // NOTE this value must be tested with isnan(), or an equivalent function, rather than ==

// Structures
// REC_Stat_v10_m13 defined in medlib_m13.h due to codependency

// Prototypes
tern	REC_show_Stat_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//******************************   EDFA: EDF Annotation   *****************************//
//*************************************************************************************//
// Constants
#define REC_EDFA_TYPE_STRING_m13        "EDFA"			// ascii[4]
#define REC_EDFA_TYPE_CODE_m13		(ui4) 0x41464445	// ui4 (little endian)
// #define REC_EDFA_TYPE_CODE_m13    	(ui4) 0x45444641	// ui4 (big endian)

// Version 1.0
#define REC_EDFA_v10_BYTES_m13			8
#define REC_EDFA_v10_DURATION_OFFSET_m13        0			// si8
#define REC_EDFA_v10_ANNOTATION_OFFSET_m13      REC_EDFA_v10_BYTES_m13	// si1

// Structures
typedef struct {
	si8	duration;  // microseconds (single element structure not really necessary, but done for consistency).
} REC_EDFA_v10_m13;
// Annotation follows structure - arbitrary length array of si1s, padded (structure + string) to REC_BODY_ALIGNMENT_BYTES_m13

// Prototypes
tern	REC_show_EDFA_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//********************************   Note: Note Record   ******************************//
//*************************************************************************************//

// Constants
#define REC_Note_TYPE_STRING_m13        "Note"			// ascii[4]
#define REC_Note_TYPE_CODE_m13		(ui4) 0x65746f4e	// ui4 (little endian)
// #define REC_Note_TYPE_CODE_m13       (ui4) 0x4e6f7465	// ui4

// Version 1.0
#define REC_Note_v10_TEXT_OFFSET_m13    0

// Structures
// (none)
// Annotation follows header - aribitrary length array of si1s padded to 8 byte alignment

// Version 1.1
#define REC_Note_v11_BYTES_m13			8
#define REC_Note_v11_END_TIME_OFFSET_m13	0
#define REC_Note_v11_TEXT_OFFSET_m13		REC_Note_v11_BYTES_m13

// Structures
typedef struct {
	si8     end_time;  // time when note entered into record (header start time is time when note initiated)
} REC_Note_v11_m13;
// Annotation follows structure - aribitrary length array of si1s padded to 8 byte alignment (struct plus text)

// v1.2 signed note: seal = SHA-256 over start time, end_time, signator, role, text (pad excluded)
// unencrypted it is tamper-EVIDENT only (a password holder can re-seal), not a signature
// unused parts are NO-ENTRY (end_time, signator, role); role is free text; 1.0 & 1.1 stay current
#define REC_Note_v12_BYTES_m13			136
#define REC_Note_v12_DIGEST_OFFSET_m13		0
#define REC_Note_v12_DIGEST_BYTES_m13		32	// SHA-256 (== SHA_HASH_BYTES_m13)
#define REC_Note_v12_END_TIME_OFFSET_m13	32
#define REC_Note_v12_SIGNATOR_OFFSET_m13	40
#define REC_Note_v12_SIGNATOR_BYTES_m13		64
#define REC_Note_v12_ROLE_OFFSET_m13		104
#define REC_Note_v12_ROLE_BYTES_m13		32
#define REC_Note_v12_TEXT_OFFSET_m13		REC_Note_v12_BYTES_m13
#define REC_Note_v12_SEAL_COVER_OFFSET_m13	REC_Note_v12_END_TIME_OFFSET_m13	// the seal covers the body from here through the text's terminator

// Structures
typedef struct {
	ui1	digest[REC_Note_v12_DIGEST_BYTES_m13];		// the seal (see above); written by REC_write_Note_type_m13(), a caller's value is ignored
	si8	end_time;					// as 1.1; UUTC_NO_ENTRY_m13 when not used
	si1	signator[REC_Note_v12_SIGNATOR_BYTES_m13];	// who wrote the note; "" = no entry
	si1	role[REC_Note_v12_ROLE_BYTES_m13];		// the signator's role, free text; "" = no entry
} REC_Note_v12_m13;
// Annotation follows structure - arbitrary length array of si1s padded to 8 byte alignment (struct plus text)


// Prototypes
tern	REC_Note_v12_digest_m13(si8 start_time, const ui1 *body, si8 body_bytes, ui1 *digest);  // digest[32] of a decrypted 1.2 body; FALSE: too short or unterminated
tern	REC_Note_v12_verify_m13(const REC_HDR_m13 *record_header);  // TRUE seal matches; FALSE not (or malformed); UNKNOWN still encrypted
tern	REC_show_Note_type_m13(REC_HDR_m13 *record_header);
tern	REC_write_Note_type_m13(REC_HDR_m13 *record_header, const void *body, const si1 *text);



//*************************************************************************************//
//*****************************   NSig: Note Signature   ******************************//
//*************************************************************************************//

// signature of a signed note (1.2): own record after it, same time & encryption level as the note
// hybrid signature (HSIG_PURPOSE_NOTE_m13) over prefix, note start, seal, signator, role, algorithm
// written when options.sign_notes is set & a signing key is registered; unknown-type readers skip it
#define REC_NSig_TYPE_STRING_m13		"NSig"			// ascii[4]
#define REC_NSig_TYPE_CODE_m13			(ui4) 0x6769534e	// ui4 (little endian)
// #define REC_NSig_TYPE_CODE_m13		(ui4) 0x4e536967	// ui4 (big endian)
#define REC_NSig_MESSAGE_PREFIX_m13		"MED NSig signature"	// + its terminating zero: 19 bytes
#define REC_NSig_MESSAGE_PREFIX_BYTES_m13	19
#define REC_NSig_MESSAGE_BYTES_m13		( REC_NSig_MESSAGE_PREFIX_BYTES_m13 + 8 + REC_Note_v12_DIGEST_BYTES_m13 + REC_Note_v12_SIGNATOR_BYTES_m13 + REC_Note_v12_ROLE_BYTES_m13 + 4 )	// 159

// Version 1.0
#define REC_NSig_v10_BYTES_m13				56
#define REC_NSig_v10_NOTE_DIGEST_OFFSET_m13		0	// ui1[32] (the signed note's seal)
#define REC_NSig_v10_SIGNATURE_ALGORITHM_OFFSET_m13	32	// ui4 (2 = Ed25519 + ML-DSA-65; any other not verified)
#define REC_NSig_v10_PAD_OFFSET_m13			36	// ui4 (zero)
#define REC_NSig_v10_KEY_HANDLE_OFFSET_m13		40	// ui1[16] (REC_CSig_key_handle_m13(): per session)
#define REC_NSig_v10_KEY_HANDLE_BYTES_m13		16
#define REC_NSig_v10_SIGNATURE_OFFSET_m13		REC_NSig_v10_BYTES_m13	// the hybrid signature (HSIG_SIGNATURE_BYTES_m13)
#define REC_NSig_v10_BODY_BYTES_m13			( REC_NSig_v10_BYTES_m13 + HSIG_SIGNATURE_BYTES_m13 )	// 3429

typedef struct {
	ui1	note_digest[REC_Note_v12_DIGEST_BYTES_m13];
	ui4	signature_algorithm;
	ui4	pad;
	ui1	key_handle[REC_NSig_v10_KEY_HANDLE_BYTES_m13];
} REC_NSig_v10_m13;
// the signature follows

// Prototypes
si8	REC_NSig_message_m13(ui1 *message, si8 note_start_time, const ui1 *note_digest, const si1 *signator, const si1 *role, ui4 signature_algorithm); // M (REC_NSig_MESSAGE_BYTES_m13): signator & role are the note's fields as stored (64 & 32 bytes)
tern	REC_build_NSig_body_m13(ui1 *body, si8 note_start_time, const ui1 *note_digest, const si1 *signator, const si1 *role, ui8 session_UID); // TRUE signed; UNKNOWN no signing key; FALSE failed (error set)
tern	REC_verify_NSig_m13(const ui1 *body, si8 body_bytes, si8 note_start_time, const si1 *signator, const si1 *role, const HSIG_PUBLIC_KEY_m13 *key); // TRUE valid; FALSE invalid; UNKNOWN malformed or not the key's algorithm
tern	REC_show_NSig_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//*******************************   Seiz: Seizure Record   ****************************//
//*************************************************************************************//

// Constants
#define REC_Seiz_TYPE_STRING_m13        "Seiz"                  // ascii[4]
#define REC_Seiz_TYPE_CODE_m13          (ui4) 0x7a696553        // ui4 (little endian)
// #define REC_Seiz_TYPE_CODE_m13       (ui4) 0x5365697a        // ui4 (big endian)

// Version 1.0
// REC_Seiz_v10_m13 offsets below apply to base address of record
#define REC_Seiz_v10_BYTES_m13					1296
#define REC_Seiz_v10_LATEST_OFFSET_TIME_OFFSET_m13		0	// si8
#define REC_Seiz_v10_NUMBER_OF_CHANNELS_OFFSET_m13		8	// si4
#define REC_Seiz_v10_ONSET_CODE_OFFSET_m13			12	// si4
#define REC_Seiz_v10_MARKER_NAME_1_OFFSET_m13			16	// utf8[31]
#define REC_Seiz_v10_MARKER_NAME_BYTES_m13			128
#define REC_Seiz_v10_MARKER_NAME_2_OFFSET_m13			144	// utf8[31]
#define REC_Seiz_v10_ANNOTATION_OFFSET_m13			272	// utf8[255]
#define REC_Seiz_v10_ANNOTATION_BYTES_m13			1024
#define REC_Seiz_v10_CHANNELS_OFFSET_m13			REC_Seiz_v10_BYTES_m13
// REC_Seiz_v10_CHANNEL_m13 offsets below apply to base address of channel
#define REC_Seiz_v10_CHANNEL_BYTES_m13				280
#define REC_Seiz_v10_CHANNEL_NAME_OFFSET_m13			0	// utf8[63]
#define REC_Seiz_v10_CHANNEL_ONSET_TIME_OFFSET_m13		256	// si8
#define REC_Seiz_v10_CHANNEL_OFFSET_TIME_OFFSET_m13		264	// si8
#define REC_Seiz_v10_CHANNEL_SEGMENT_NUMBER_OFFSET_m13		272	// si4
#define REC_Seiz_v10_CHANNEL_SEGMENT_NUMBER_NO_ENTRY_m13	SEGMENT_NUMBER_NO_ENTRY_m13
#define REC_Seiz_v10_CHANNEL_PAD_OFFSET_m13			276	// ui1[4]
#define REC_Seiz_v10_CHANNEL_PAD_BYTES_m13			4
// Onset Codes
#define REC_Seiz_v10_ONSET_NO_ENTRY_m13		-1
#define REC_Seiz_v10_ONSET_UNKNOWN_m13		0
#define REC_Seiz_v10_ONSET_FOCAL_m13            1
#define REC_Seiz_v10_ONSET_GENERALIZED_m13      2
#define REC_Seiz_v10_ONSET_PROPAGATED_m13       3
#define REC_Seiz_v10_ONSET_MIXED_m13            4

// Structures
typedef struct {
        // earliest_onset_time is in the record header
        si8	latest_offset_time;                                     // uutc
        si4	number_of_channels;
        si4	onset_code;
        si1	marker_name_1[REC_Seiz_v10_MARKER_NAME_BYTES_m13];	// utf8[31]
        si1	marker_name_2[REC_Seiz_v10_MARKER_NAME_BYTES_m13];	// utf8[31]
        si1	annotation[REC_Seiz_v10_ANNOTATION_BYTES_m13];		// utf8[255]
} REC_Seiz_v10_m13;

typedef struct {
 	si1	name[NAME_BYTES_m13]; // channel name, no extension
       	si8	onset_time;                     // uutc
        si8	offset_time;                    // uutc
        si4     segment_number;
        ui1     pad[REC_Seiz_v10_CHANNEL_PAD_BYTES_m13];	// for 8 byte alignment (couldn't think of a use for them)
} REC_Seiz_v10_CHANNEL_m13;

// Prototypes
tern	REC_show_Seiz_type_m13(REC_HDR_m13 *record_header, void *level_header);


//*************************************************************************************//
//****************************   Perm: Data-Use Permissions   *************************//
//*************************************************************************************//

// session level only, level 0; one record = the whole permission set; a newer one replaces it
// every record kept, chained by previous digest; hybrid-signed (HSIG_PURPOSE_DATA_USE_m13)
// unrecognised version/algorithm/code GRANTS NOTHING; numbers never reused (the Python package shares them)
#define REC_Perm_TYPE_STRING_m13		"Perm"			// ascii[4]
#define REC_Perm_TYPE_CODE_m13			(ui4) 0x6d726550	// ui4 (little endian)
// #define REC_Perm_TYPE_CODE_m13		(ui4) 0x5065726d	// ui4 (big endian)

// Version 1.0: main structure || N entries || the hybrid signature
#define REC_Perm_v10_BYTES_m13				496
#define REC_Perm_v10_SEQUENCE_OFFSET_m13		0	// ui8 (1, 2, 3 ... in the session's chain)
#define REC_Perm_v10_SESSION_UID_OFFSET_m13		8	// ui8
#define REC_Perm_v10_NUMBER_OF_ENTRIES_OFFSET_m13	16	// si4
#define REC_Perm_v10_SIGNATURE_ALGORITHM_OFFSET_m13	20	// ui4 (HSIG_ALGORITHM_HYBRID_m13; any other: refused)
#define REC_Perm_v10_FLAGS_OFFSET_m13			24	// ui4 (REC_Perm_FLAG_*)
#define REC_Perm_v10_CONTACT_PERMITTED_OFFSET_m13	28	// ui2 (REC_Perm_CONTACT_* bits)
#define REC_Perm_v10_CONTACT_NOT_PERMITTED_OFFSET_m13	30	// ui2 (the same bits; in neither: not stated)
#define REC_Perm_v10_PREVIOUS_DIGEST_OFFSET_m13	32	// ui1[32] (SHA-256 of the previous record's signed message || its signature; zeros for sequence 1)
#define REC_Perm_v10_DIGEST_BYTES_m13			32
#define REC_Perm_v10_KEY_HANDLE_OFFSET_m13		64	// ui1[16] (REC_CSig_key_handle_m13(): per session, over both public keys - a hint, never a credential)
#define REC_Perm_v10_KEY_HANDLE_BYTES_m13		16
#define REC_Perm_v10_POLICY_REFERENCE_OFFSET_m13	80	// utf8[127]
#define REC_Perm_v10_REFERENCE_BYTES_m13		128
#define REC_Perm_v10_CONSENT_REFERENCE_OFFSET_m13	208	// utf8[127]
#define REC_Perm_v10_AUTHOR_REFERENCE_OFFSET_m13	336	// utf8[63] (a staff ID or account code, never a name)
#define REC_Perm_v10_AUTHOR_BYTES_m13			64
#define REC_Perm_v10_AUTHOR_ROLE_OFFSET_m13		400	// utf8[63]
#define REC_Perm_v10_SOURCE_POLICY_DIGEST_OFFSET_m13	464	// ui1[32] (SHA-256 of the signed permission-sets file the record was built from; zeros: none)
#define REC_Perm_v10_ENTRIES_OFFSET_m13		REC_Perm_v10_BYTES_m13
// REC_Perm_v10_ENTRY_m13 offsets below apply to the base address of an entry
#define REC_Perm_v10_ENTRY_BYTES_m13			152
#define REC_Perm_v10_ENTRY_LIST_OFFSET_m13		0	// ui2 (REC_Perm_LIST_*)
#define REC_Perm_v10_ENTRY_ITEM_OFFSET_m13		2	// ui2 (the purpose, in that list)
#define REC_Perm_v10_ENTRY_AUDIENCE_OFFSET_m13		4	// ui2 (REC_Perm_AUDIENCE_*)
#define REC_Perm_v10_ENTRY_HANDLING_OFFSET_m13		6	// ui2 (REC_Perm_HANDLING_* bits)
#define REC_Perm_v10_ENTRY_PERMITTED_OFFSET_m13	8	// si1 (REC_Perm_PERMITTED_m13 / REC_Perm_NOT_PERMITTED_m13)
#define REC_Perm_v10_ENTRY_BASIS_OFFSET_m13		9	// ui1 (REC_Perm_BASIS_*)
#define REC_Perm_v10_ENTRY_DATA_FORM_OFFSET_m13	10	// ui1 (REC_Perm_FORM_*)
#define REC_Perm_v10_ENTRY_DATA_SCOPE_OFFSET_m13	11	// ui1 (REC_Perm_SCOPE_* bits)
#define REC_Perm_v10_ENTRY_PAD_OFFSET_m13		12	// ui1[4] (zero)
#define REC_Perm_v10_ENTRY_PAD_BYTES_m13		4
#define REC_Perm_v10_ENTRY_EXPIRY_OFFSET_m13		16	// si8 (µUTC; UUTC_NO_ENTRY_m13: never)
#define REC_Perm_v10_ENTRY_DESCRIPTION_OFFSET_m13	24	// utf8[127]
#define REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13	128
#define REC_Perm_v10_SIGNATURE_BYTES_m13		HSIG_SIGNATURE_BYTES_m13	// 3373 (algorithm 2), after the entries
#define REC_Perm_v10_MAX_ENTRIES_m13			1024
#define REC_Perm_MESSAGE_PREFIX_m13			"MED Perm signature"	// (+ zero) || the record header's start time, type code, version & encryption level || main || entries
#define REC_Perm_MESSAGE_PREFIX_BYTES_m13		19

// flags & contact bits
#define REC_Perm_FLAG_AFTER_RECORDING_m13		((ui4) 1)	// written after the recording (not in the session's seal chain)
#define REC_Perm_FLAG_CUSTODIAN_m13			((ui4) 2)	// created by the data custodian for the institution
#define REC_Perm_FLAGS_DEFINED_m13			((ui4) 3)
#define REC_Perm_CONTACT_FUTURE_STUDIES_m13		((ui2) 1)	// contacting the person about future studies (through the institution)
#define REC_Perm_CONTACT_DEFINED_m13			((ui2) 1)

// lists (an entry's list)
#define REC_Perm_LIST_MED_m13				((ui2) 1)	// MED's own purposes (below)
#define REC_Perm_LIST_DUO_m13				((ui2) 2)	// GA4GH Data Use Ontology: DUO's own numbers (DUO:0000042 -> item 42; not tabled in MED)
#define REC_Perm_LIST_HL7_m13				((ui2) 3)	// HL7 FHIR purpose of use, numbered by MED (below)
#define REC_Perm_LIST_SITE_FIRST_m13			((ui2) 1000)	// 1000 and up: a site's own lists

// MED list 1: purposes
#define REC_Perm_MED_AI_TRAINING_m13                  ((ui2) 1)	// AI / machine-learning model training, by any user
#define REC_Perm_MED_AI_EVALUATION_m13                ((ui2) 2)	// AI / ML model evaluation (model tested, data not used to train it)
#define REC_Perm_MED_ALGORITHM_DEVELOPMENT_m13        ((ui2) 3)	// signal-processing & algorithm development (not machine learning)
#define REC_Perm_MED_COMMERCIAL_DEVELOPMENT_m13       ((ui2) 4)	// commercial product development
#define REC_Perm_MED_VALIDATION_m13                   ((ui2) 5)	// device & software validation, by any user
#define REC_Perm_MED_TEACHING_m13                     ((ui2) 6)	// teaching & training, by any user
#define REC_Perm_MED_SYNTHETIC_DATA_m13               ((ui2) 7)	// generating synthetic data from the recordings
#define REC_Perm_MED_LINKAGE_m13                      ((ui2) 8)	// linkage with other data about the same person
#define REC_Perm_MED_PUBLICATION_FIGURES_m13          ((ui2) 9)	// figures or excerpts of the signals in publications & presentations
#define REC_Perm_MED_ITEMS_m13				((ui2) 9)
// list 3: HL7 FHIR purpose of use (CodeSystem v3-ActReason 4.0.0, the codes under PurposeOfUse in HL7's order)
#define REC_Perm_HL7_HMARKT_m13                       ((ui2) 1)	// healthcare marketing
#define REC_Perm_HL7_HOPERAT_m13                      ((ui2) 2)	// healthcare operations
#define REC_Perm_HL7_CAREMGT_m13                      ((ui2) 3)	// care management
#define REC_Perm_HL7_DONAT_m13                        ((ui2) 4)	// donation
#define REC_Perm_HL7_FRAUD_m13                        ((ui2) 5)	// fraud
#define REC_Perm_HL7_GOV_m13                          ((ui2) 6)	// government
#define REC_Perm_HL7_HACCRED_m13                      ((ui2) 7)	// health accreditation
#define REC_Perm_HL7_HCOMPL_m13                       ((ui2) 8)	// health compliance
#define REC_Perm_HL7_HDECD_m13                        ((ui2) 9)	// decedent
#define REC_Perm_HL7_HDIRECT_m13                      ((ui2) 10)	// directory
#define REC_Perm_HL7_HDM_m13                          ((ui2) 11)	// healthcare delivery management
#define REC_Perm_HL7_HLEGAL_m13                       ((ui2) 12)	// legal
#define REC_Perm_HL7_HOUTCOMS_m13                     ((ui2) 13)	// health outcome measure
#define REC_Perm_HL7_HPRGRP_m13                       ((ui2) 14)	// health program reporting
#define REC_Perm_HL7_HQUALIMP_m13                     ((ui2) 15)	// health quality improvement
#define REC_Perm_HL7_HSYSADMIN_m13                    ((ui2) 16)	// health system administration
#define REC_Perm_HL7_LABELING_m13                     ((ui2) 17)	// labeling
#define REC_Perm_HL7_METAMGT_m13                      ((ui2) 18)	// metadata management
#define REC_Perm_HL7_MEMADMIN_m13                     ((ui2) 19)	// member administration
#define REC_Perm_HL7_MILCDM_m13                       ((ui2) 20)	// military command
#define REC_Perm_HL7_PATADMIN_m13                     ((ui2) 21)	// patient administration
#define REC_Perm_HL7_PATSFTY_m13                      ((ui2) 22)	// patient safety
#define REC_Perm_HL7_PERFMSR_m13                      ((ui2) 23)	// performance measure
#define REC_Perm_HL7_RECORDMGT_m13                    ((ui2) 24)	// records management
#define REC_Perm_HL7_SYSDEV_m13                       ((ui2) 25)	// system development
#define REC_Perm_HL7_HTEST_m13                        ((ui2) 26)	// test health data
#define REC_Perm_HL7_TRAIN_m13                        ((ui2) 27)	// training
#define REC_Perm_HL7_MLTRAINING_m13                   ((ui2) 28)	// machine learning training
#define REC_Perm_HL7_HPAYMT_m13                       ((ui2) 29)	// healthcare payment
#define REC_Perm_HL7_CLMATTCH_m13                     ((ui2) 30)	// claim attachment
#define REC_Perm_HL7_COVAUTH_m13                      ((ui2) 31)	// coverage authorization
#define REC_Perm_HL7_COVERAGE_m13                     ((ui2) 32)	// coverage under policy or program
#define REC_Perm_HL7_ELIGDTRM_m13                     ((ui2) 33)	// eligibility determination
#define REC_Perm_HL7_ELIGVER_m13                      ((ui2) 34)	// eligibility verification
#define REC_Perm_HL7_ENROLLM_m13                      ((ui2) 35)	// enrollment
#define REC_Perm_HL7_MILDCRG_m13                      ((ui2) 36)	// military discharge
#define REC_Perm_HL7_REMITADV_m13                     ((ui2) 37)	// remittance advice
#define REC_Perm_HL7_PMTDS_m13                        ((ui2) 38)	// decision support assisted payment decision
#define REC_Perm_HL7_HRESCH_m13                       ((ui2) 39)	// healthcare research
#define REC_Perm_HL7_BIORCH_m13                       ((ui2) 40)	// biomedical research
#define REC_Perm_HL7_CLINTRCH_m13                     ((ui2) 41)	// clinical trial research
#define REC_Perm_HL7_CLINTRCHNPC_m13                  ((ui2) 42)	// clinical trial research without patient care
#define REC_Perm_HL7_CLINTRCHPC_m13                   ((ui2) 43)	// clinical trial research with patient care
#define REC_Perm_HL7_PRECLINTRCH_m13                  ((ui2) 44)	// preclinical trial research
#define REC_Perm_HL7_DSRCH_m13                        ((ui2) 45)	// disease specific healthcare research
#define REC_Perm_HL7_POARCH_m13                       ((ui2) 46)	// population origins or ancestry healthcare research
#define REC_Perm_HL7_TRANSRCH_m13                     ((ui2) 47)	// translational healthcare research
#define REC_Perm_HL7_PATRQT_m13                       ((ui2) 48)	// patient requested
#define REC_Perm_HL7_FAMRQT_m13                       ((ui2) 49)	// family requested
#define REC_Perm_HL7_PWATRNY_m13                      ((ui2) 50)	// power of attorney
#define REC_Perm_HL7_SUPNWK_m13                       ((ui2) 51)	// support network
#define REC_Perm_HL7_PUBHLTH_m13                      ((ui2) 52)	// public health
#define REC_Perm_HL7_DISASTER_m13                     ((ui2) 53)	// disaster
#define REC_Perm_HL7_THREAT_m13                       ((ui2) 54)	// threat
#define REC_Perm_HL7_TREAT_m13                        ((ui2) 55)	// treatment
#define REC_Perm_HL7_CLINTRL_m13                      ((ui2) 56)	// clinical trial
#define REC_Perm_HL7_COC_m13                          ((ui2) 57)	// coordination of care
#define REC_Perm_HL7_ETREAT_m13                       ((ui2) 58)	// Emergency Treatment
#define REC_Perm_HL7_BTG_m13                          ((ui2) 59)	// break the glass
#define REC_Perm_HL7_ERTREAT_m13                      ((ui2) 60)	// emergency room treatment
#define REC_Perm_HL7_POPHLTH_m13                      ((ui2) 61)	// population health
#define REC_Perm_HL7_TREATDS_m13                      ((ui2) 62)	// decision support assisted treatment decision
#define REC_Perm_HL7_ITEMS_m13				((ui2) 62)
// audiences
#define REC_Perm_AUDIENCE_ANY_m13                      ((ui2) 0)	// any
#define REC_Perm_AUDIENCE_CARE_m13                     ((ui2) 1)	// personnel involved in the person's care
#define REC_Perm_AUDIENCE_INSTITUTION_STAFF_m13        ((ui2) 2)	// the recording institution's staff
#define REC_Perm_AUDIENCE_INSTITUTION_RESEARCHERS_m13  ((ui2) 3)	// the recording institution's researchers, under its review board's approval
#define REC_Perm_AUDIENCE_COLLABORATORS_m13            ((ui2) 4)	// named collaborating institutions
#define REC_Perm_AUDIENCE_DATA_NETWORK_m13             ((ui2) 5)	// a data network or custodian the institution has an agreement with
#define REC_Perm_AUDIENCE_COMMERCIAL_PARTNERS_m13      ((ui2) 6)	// commercial partners under agreement
#define REC_Perm_AUDIENCE_PUBLIC_m13                   ((ui2) 7)	// the public
#define REC_Perm_AUDIENCES_m13				((ui2) 8)	// codes 0 to this - 1; 1000 and up: a site's own
#define REC_Perm_AUDIENCE_SITE_FIRST_m13		((ui2) 1000)
// handling bits (per entry: the handling permitted with its purpose)
#define REC_Perm_HANDLING_COPY_LEAVES_m13		((ui2) 1)	// a copy may leave the custodian (the institution or the network holding the data)
#define REC_Perm_HANDLING_CLOUD_m13			((ui2) 2)	// cloud storage
#define REC_Perm_HANDLING_PAST_RETENTION_m13		((ui2) 4)	// keeping the data past the retention period
#define REC_Perm_HANDLING_DEFINED_m13			((ui2) 7)
// permitted, basis, data form, data scope
#define REC_Perm_PERMITTED_m13				((si1) 1)
#define REC_Perm_NOT_PERMITTED_m13			((si1) -1)
#define REC_Perm_BASIS_PATIENT_m13			((ui1) 1)	// the patient's wishes
#define REC_Perm_BASIS_POLICY_m13			((ui1) 2)	// institutional policy
#define REC_Perm_FORM_IDENTIFIED_m13			((ui1) 1)
#define REC_Perm_FORM_DEIDENTIFIED_m13			((ui1) 2)
#define REC_Perm_FORM_EITHER_m13			((ui1) 3)
#define REC_Perm_SCOPE_RAW_m13				((ui1) 1)	// raw signals
#define REC_Perm_SCOPE_DERIVED_m13			((ui1) 2)	// derived data (features, annotations)
#define REC_Perm_SCOPE_VIDEO_m13			((ui1) 4)
#define REC_Perm_SCOPE_AUDIO_m13			((ui1) 8)
#define REC_Perm_SCOPE_DEFINED_m13			((ui1) 15)

// why nothing is permitted (REC_PERM_SET_m13.finding)
#define REC_Perm_OK_m13				((si4) 0)	// a governing record
#define REC_Perm_NONE_m13				((si4) 1)	// no data-use record
#define REC_Perm_NO_TRUST_SET_m13			((si4) 2)	// no trust set: signers not checked
#define REC_Perm_SIGNATURE_m13				((si4) 3)	// a record no trusted key verifies
#define REC_Perm_CHAIN_m13				((si4) 4)	// a gap, a duplicate, a digest that does not match, another session's record
#define REC_Perm_MALFORMED_m13				((si4) 5)	// a record or entry that breaks the format's rules
#define REC_Perm_UNKNOWN_m13				((si4) 6)	// a version or signature algorithm this library does not recognise
#define REC_Perm_WINDOW_m13				((si4) 7)	// signed outside its key's valid time
#define REC_Perm_UNREADABLE_m13			((si4) 8)	// the session's records could not be read

// Structures
typedef struct {
	ui8	sequence;
	ui8	session_UID;
	si4	number_of_entries;
	ui4	signature_algorithm;
	ui4	flags;
	ui2	contact_permitted;
	ui2	contact_not_permitted;
	ui1	previous_digest[REC_Perm_v10_DIGEST_BYTES_m13];
	ui1	key_handle[REC_Perm_v10_KEY_HANDLE_BYTES_m13];
	si1	policy_reference[REC_Perm_v10_REFERENCE_BYTES_m13];	// utf8[127]
	si1	consent_reference[REC_Perm_v10_REFERENCE_BYTES_m13];	// utf8[127]
	si1	author_reference[REC_Perm_v10_AUTHOR_BYTES_m13];	// utf8[63]
	si1	author_role[REC_Perm_v10_AUTHOR_BYTES_m13];		// utf8[63]
	ui1	source_policy_digest[REC_Perm_v10_DIGEST_BYTES_m13];	// zeros: none
} REC_Perm_v10_m13;
// N entries follow, then the hybrid signature

typedef struct {
	ui2	list;
	ui2	item;
	ui2	audience;
	ui2	handling;
	si1	permitted;
	ui1	basis;
	ui1	data_form;
	ui1	data_scope;
	ui1	pad[REC_Perm_v10_ENTRY_PAD_BYTES_m13];
	si8	expiry;		// µUTC
	si1	description[REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13];	// utf8[127]
} REC_Perm_v10_ENTRY_m13;

// a record to write (REC_build_Perm_m13(), REC_write_Perm_m13())
typedef struct {
	const REC_Perm_v10_ENTRY_m13	*entries;
	si4		n_entries;
	ui4		flags;			// REC_Perm_FLAG_*
	ui2		contact_permitted, contact_not_permitted;
	const si1	*policy_reference, *consent_reference, *author_reference, *author_role;	// NULL: empty
	const si1	*subject_name, *subject_ID;	// under Enforce, no text field may contain these (or a date); NULL: not checked
	const ui1	*source_policy_digest;		// SHA-256 of the signed permission-sets file it is built from (REC_Perm_verify_policy_file_m13()), or NULL
} REC_PERM_REQ_m13;

// the governing permission set of a session (REC_Perm_chain_m13(), REC_Perm_read_set_m13())
typedef struct {
	tern		status;		// TRUE_m13 a governing record (governing != NULL); FALSE_m13 NOTHING is permitted (finding & reason say why)
	si4		finding;	// REC_Perm_OK_m13 or why not
	si1		reason[320];
	si4		n_records;	// Perm records seen
	si4		window;		// HSIG_WINDOW_*_m13: every record's signer's window (NOT_CHECKABLE when any was)
	si4		key_idx;	// the governing record's signer in the trust set
	REC_HDR_m13	*governing;	// a copy of the governing record (header + body), allocated
} REC_PERM_SET_m13;

// a use to decide (REC_Perm_permits_m13())
typedef struct {
	ui2	list, item;	// its purpose
	ui2	audience;	// its user (not 0)
	ui2	handling;	// every handling it needs (REC_Perm_HANDLING_* bits)
	ui1	data_form;	// REC_Perm_FORM_IDENTIFIED_m13 or REC_Perm_FORM_DEIDENTIFIED_m13
	ui1	data_scope;	// the parts it uses (REC_Perm_SCOPE_* bits, not 0)
	si8	now;		// µUTC (entry expiry is real time)
} REC_PERM_JOB_m13;

// Prototypes
const si1	*REC_Perm_code_words_m13(ui2 list, ui2 item); // a code's standard description; NULL: not a code MED tables (DUO terms: by number; a site's: its own)
const si1	*REC_Perm_audience_words_m13(ui2 audience); // NULL: not an audience MED tables
tern		REC_Perm_code_known_m13(ui2 list, ui2 item); // TRUE: a purpose a job may state (MED's & HL7's as tabled, DUO's & a site's by number)
tern		REC_show_Perm_type_m13(REC_HDR_m13 *record_header);
si8		REC_Perm_record_bytes_m13(si4 n_entries); // a version 1.0 record's total bytes (header + body + pad)
si8		REC_Perm_message_m13(ui1 **message, const REC_HDR_m13 *rh); // the signed message (allocated; the caller frees it): its bytes, or FALSE_m13 (a malformed record)
si8		REC_build_Perm_m13(const REC_PERM_REQ_m13 *req, ui8 session_UID, ui8 sequence, const ui1 *previous_digest, si8 record_time, REC_HDR_m13 *rec); // signed record into rec: its bytes, or FALSE_m13 (error set)
tern		REC_verify_Perm_m13(const REC_HDR_m13 *rh, const HSIG_PUBLIC_KEY_m13 *key); // TRUE valid; FALSE invalid; UNKNOWN malformed / other version, algorithm or key
tern		REC_Perm_chain_m13(REC_HDR_m13 * const *recs, si4 n_recs, ui8 session_UID, si8 recording_time_offset, REC_PERM_SET_m13 *set); // governing set from a session's Perm records (any order); FALSE: bad argument
tern		REC_Perm_read_set_m13(const si1 *session_path, si8 recording_time_offset, REC_PERM_SET_m13 *set); // the session-level records' Perm records -> REC_Perm_chain_m13()
void		REC_Perm_free_set_m13(REC_PERM_SET_m13 *set);
tern		REC_Perm_permits_m13(const REC_PERM_SET_m13 *set, const REC_PERM_JOB_m13 *job, si1 *why, si4 why_bytes); // TRUE_m13 permitted; FALSE_m13 not (why says why)
tern		REC_Perm_contact_permitted_m13(const REC_PERM_SET_m13 *set); // TRUE permitted; FALSE not permitted or not stated
tern		REC_write_Perm_m13(const si1 *session_path, si8 record_time, const REC_PERM_REQ_m13 *req); // append next signed chain record; settled pair is re-terminated; time oUTC
si4		REC_Perm_list_sets_m13(const si1 *path, si1 (*names)[REC_Perm_v10_REFERENCE_BYTES_m13], si4 max_names); // the permission sets in a site's file (rc format): their count (names filled), or -1 (error set)
tern		REC_Perm_sign_policy_file_m13(const si1 *policy_path, const si1 *signature_path, si8 signed_time); // sign the permission-sets file once (paired sig file; existing refused)
tern		REC_Perm_verify_policy_file_m13(const si1 *policy_path, const si1 *signature_path, ui1 *digest, si4 *key_idx); // TRUE signed by trusted key in valid time (digest = file SHA-256); else FALSE
tern		REC_Perm_matches_policy_m13(const REC_HDR_m13 *rh, const si1 *policy_path, const si1 *signature_path, si1 *why, si4 why_bytes); // TRUE: record matches the signed file's source digest & one set exactly
si4		REC_Perm_read_set_file_m13(const si1 *path, const si1 *set_name, REC_PERM_REQ_m13 *req, REC_Perm_v10_ENTRY_m13 *entries, si4 max_entries, si1 *texts, si8 text_bytes); // set (NULL: first) into req/entries; req strings in texts (4x128): count or -1

// signed permission-sets file + paired rc signature file; a record's source digest = file SHA-256
// fields: Signed File, File SHA-256, Signed Time (uUTC), Signature Algorithm (2), Signer keys, Signature
// message: "MED Perm policy signature" 0 || file SHA-256 || signed time (si8 LE)
#define REC_Perm_POLICY_PREFIX_m13		"MED Perm policy signature"
#define REC_Perm_POLICY_PREFIX_BYTES_m13	26

// Prototypes (library internal)
si4	REC_session_collect_m13(const si1 *session_path, ui4 type_code, ui1 **buf, REC_HDR_m13 ***recs, ui8 *session_UID);
// append a built record to a level's pair (data, index); a settled pair is re-terminated after
tern	REC_pair_append_m13(const si1 *rd_path, const si1 *ri_path, const REC_HDR_m13 *rec);

// Prototypes (library internal)
tern	REC_Perm_audience_known_m13(ui2 audience);
tern	REC_Perm_terminated_m13(const si1 *s, si4 bytes);
const si1	*REC_Perm_malformed_m13(const REC_HDR_m13 *rh);
tern	REC_Perm_digest_m13(const REC_HDR_m13 *rh, ui1 *digest);
tern	REC_Perm_refuse_m13(REC_PERM_SET_m13 *set, si4 finding, const si1 *fmt, ...);
si4	REC_Perm_seq_cmp_m13(const void *a, const void *b);
tern	REC_Perm_append_m13(const si1 *level_path, const REC_HDR_m13 *rec);
tern	REC_Perm_settled_m13(const si1 *level_path);
tern	REC_Perm_next_field_m13(const si1 **p, si1 *field, si1 *value);
si1	*REC_Perm_read_file_m13(const si1 *path);
tern	REC_Perm_has_word_m13(const si1 *value, const si1 *word);
tern	REC_Perm_file_digest_m13(const si1 *path, ui1 *digest);
void	REC_Perm_policy_message_m13(ui1 *m, const ui1 *digest, si8 signed_time);
const si1	*REC_Perm_value_m13(const si1 *t, const si1 *field, si8 *len);
si8	REC_Perm_unhex_m13(const si1 *h, si8 n_chars, ui1 *out, si8 max);
void	REC_Perm_hex_line_m13(FILE_m13 *fp, const si1 *field, const ui1 *b, si8 n);




//*************************************************************************************//
//*****************************   SyLg: System Log Record   ***************************//
//*************************************************************************************//

// Constants
#define REC_SyLg_TYPE_STRING_m13        "SyLg"			// ascii[4]
#define REC_SyLg_TYPE_CODE_m13	        (ui4) 0x674c7953	// ui4 (little endian)
// #define REC_SyLg_TYPE_CODE_m13       (ui4) 0x53794c67	// ui4 (big endian)

// Version 1.0
#define REC_SyLg_v10_TEXT_OFFSET_m13    0

// Structures
// (none)
// Log text follows header - arbitrary length array of si1s, padded to REC_BODY_ALIGNMENT_BYTES_m13

// Prototype
tern	REC_show_SyLg_type_m13(REC_HDR_m13 *record_header);
tern	REC_write_SyLg_type_m13(REC_HDR_m13 *record_header, const si1 *text);



//*************************************************************************************//
//***************************   NlxP: NeuraLynx Port Record   *************************//
//*************************************************************************************//

// Constants
#define REC_NlxP_TYPE_STRING_m13             "NlxP"                  // ascii[4]
#define REC_NlxP_TYPE_CODE_m13               (ui4) 0x50786C4E        // ui4 (little endian)
// #define REC_NlxP_TYPE_CODE_m13            (ui4) 0x4E6C7850        // ui4 (big endian)

// Trigger Modes
#define REC_NlxP_v10_NO_TRIGGER_m13		((ui1) 0)
#define REC_NlxP_v10_ANY_BIT_CHANGE_m13		((ui1) 1)
#define REC_NlxP_v10_HIGH_BIT_SET_m13		((ui1) 2)
#define REC_NlxP_v10_UNKNOWN_TRIGGER_MODE_m13	((ui1) 0xFF)

// Version 1.0
#define REC_NlxP_v10_BYTES_m13                          16
#define REC_NlxP_v10_RAW_PORT_VALUE_OFFSET_m13          0	// ui4
#define REC_NlxP_v10_VALUE_OFFSET_m13                   4	// ui4
#define REC_NlxP_v10_SUBPORT_OFFSET_m13                 8	// ui1
#define REC_NlxP_v10_NUMBER_OF_SUBPORTS_OFFSET_m13      9	// ui1
#define REC_NlxP_v10_TRIGGER_MODE_OFFSET_m13            10	// ui1
#define REC_NlxP_v10_PAD_OFFSET_m13               	11	// ui1
#define REC_NlxP_v10_PAD_BYTES_m13                      5

// Structures
typedef struct {
        ui4     raw_port_value;         // full port value (no bits masked out)
        ui4     value;                  // subport value only (high bits masked out in HIGH BIT SET trigger mode)
        ui1     subport;                // [1 to <number_of_subports>]  (subport that triggered this record)
        ui1     number_of_subports;     // [1, 2, or 4]  (one 32-bit, two 16-bit, or four 8-bit)
        ui1     trigger_mode;           // REC_NlxP_v10_NO_TRIGGER_m13, REC_NlxP_v10_ANY_BIT_CHANGE_m13, or REC_NlxP_v10_HIGH_BIT_SET_m13
        ui1     pad[REC_NlxP_v10_PAD_BYTES_m13];
} REC_NlxP_v10_m13;

// Prototypes
tern	REC_show_NlxP_type_m13(REC_HDR_m13 *record_header);
tern	REC_write_NlxP_type_m13(REC_HDR_m13 *record_header, const void *body);


//*************************************************************************************//
//***********************   Curs: Cadwell EMG Cursor Annotation   *********************//
//*************************************************************************************//

// Constants
#define REC_Curs_TYPE_STRING_m13	"Curs"                  // ascii[4]
#define REC_Curs_TYPE_CODE_m13		(ui4) 0x73727543        // ui4 (little endian)
// #define REC_Curs_TYPE_CODE_m13	(ui4) 0x43757273        // ui4 (big endian)

// Version 1.0
#define REC_Curs_v10_BYTES_m13			160
#define REC_Curs_v10_ID_NUMBER_OFFSET_m13	0	// si8
#define REC_Curs_v10_LATENCY_OFFSET_m13		8	// si8
#define REC_Curs_v10_VALUE_OFFSET_m13		16	// sf8
#define REC_Curs_v10_NAME_OFFSET_m13		24	// si1[136]
#define REC_Curs_v10_NAME_BYTES_m13		136

// Structures
typedef struct {
    si8 id_number;
    si8 latency;
    sf8 value;
    si1 name[REC_Curs_v10_NAME_BYTES_m13];
} REC_Curs_v10_m13;

// Prototypes
tern	REC_show_Curs_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//****************************   Epoc: Sleep Stage Record   ***************************//
//*************************************************************************************//

// Constants
#define REC_Epoc_TYPE_STRING_m13	"Epoc"                  // ascii[4]
#define REC_Epoc_TYPE_CODE_m13		(ui4) 0x636F7045        // ui4 (little endian)
// #define REC_Epoc_TYPE_CODE_m13	(ui4) 0x45706F63        // ui4 (big endian)

// Version 1.0 Defines
#define REC_Epoc_v10_BYTES_m13				56
#define REC_Epoc_v10_END_TIME_OFFSET_m13		0	// si8: the epoch's last microsecond (inclusive, as MED's end times)
#define REC_Epoc_v10_STAGE_CODE_OFFSET_m13		8	// ui1
#define REC_Epoc_v10_STAGE_PROBABILITY_OFFSET_m13	9	// ui1[5]: awake, NREM 1, NREM 2, NREM 3, REM
#define REC_Epoc_v10_STAGE_PROBABILITY_BYTES_m13	5
#define REC_Epoc_v10_FLAGS_OFFSET_m13			14	// ui1
#define REC_Epoc_v10_INPUTS_OFFSET_m13			15	// ui1
#define REC_Epoc_v10_SCORER_ID_OFFSET_m13		16	// si1[40]
#define REC_Epoc_v10_SCORER_ID_BYTES_m13		40

// stage codes
#define REC_Epoc_v10_STAGE_AWAKE_m13		0
#define REC_Epoc_v10_STAGE_NREM_1_m13		1
#define REC_Epoc_v10_STAGE_NREM_2_m13		2
#define REC_Epoc_v10_STAGE_NREM_3_m13		3	// AASM N3 (R&K's stages 3 & 4)
#define REC_Epoc_v10_STAGE_NREM_4_m13		4	// Rechtschaffen & Kales only (AASM merged 3 & 4 into N3)
#define REC_Epoc_v10_STAGE_REM_m13		5
#define REC_Epoc_v10_STAGE_UNKNOWN_m13		255

// stage probabilities: probability x 254, rounded (the noise scores' scale); 255 = not given (e.g. a human score)
#define REC_Epoc_v10_PROBABILITY_SCALE_m13	254
#define REC_Epoc_v10_PROBABILITY_NO_ENTRY_m13	255
#define REC_Epoc_v10_PROBABILITY_AWAKE_m13	0	// stage_probability[] indices
#define REC_Epoc_v10_PROBABILITY_NREM_1_m13	1
#define REC_Epoc_v10_PROBABILITY_NREM_2_m13	2
#define REC_Epoc_v10_PROBABILITY_NREM_3_m13	3	// R&K: stages 3 & 4 together
#define REC_Epoc_v10_PROBABILITY_REM_m13	4

// flags: why "unknown", and how the call was made (bits 0-5); the scoring rules (bit 6; bit 7 reserved, 0)
#define REC_Epoc_v10_FLAG_LOW_CONFIDENCE_m13	((ui1) 1 << 0)
#define REC_Epoc_v10_FLAG_ARTEFACT_m13		((ui1) 1 << 1)
#define REC_Epoc_v10_FLAG_SEIZURE_m13		((ui1) 1 << 2)
#define REC_Epoc_v10_FLAG_TOO_FEW_CHANNELS_m13	((ui1) 1 << 3)
#define REC_Epoc_v10_FLAG_CONTEXT_CHANGED_m13	((ui1) 1 << 4)	// context changed the evidence-only twin's call
#define REC_Epoc_v10_FLAG_LOOK_AHEAD_CUT_m13	((ui1) 1 << 5)	// a roll or the close cut the look-ahead short
#define REC_Epoc_v10_FLAG_RK_RULES_m13		((ui1) 1 << 6)	// scored by Rechtschaffen & Kales (clear: AASM, where a stage 4 is written as N3)
#define REC_Epoc_v10_FLAGS_RESERVED_m13		((ui1) 0x80)

// inputs: what the scorer used; 0 for a human score (bit 7 reserved, 0)
#define REC_Epoc_v10_INPUT_INTRACRANIAL_m13	((ui1) 1 << 0)
#define REC_Epoc_v10_INPUT_SCALP_EEG_m13	((ui1) 1 << 1)
#define REC_Epoc_v10_INPUT_EOG_m13		((ui1) 1 << 2)
#define REC_Epoc_v10_INPUT_EMG_m13		((ui1) 1 << 3)
#define REC_Epoc_v10_INPUT_EKG_m13		((ui1) 1 << 4)
#define REC_Epoc_v10_INPUT_VIDEO_m13		((ui1) 1 << 5)
#define REC_Epoc_v10_INPUT_BREATHING_m13	((ui1) 1 << 6)	// effort belts, airflow, oximetry
#define REC_Epoc_v10_INPUTS_RESERVED_m13	((ui1) 0x80)

// Version 1.0 Structure
typedef struct {
	si8	end_time;
	ui1	stage_code;
	ui1	stage_probability[REC_Epoc_v10_STAGE_PROBABILITY_BYTES_m13];
	ui1	flags;
	ui1	inputs;
	si1	scorer_id[REC_Epoc_v10_SCORER_ID_BYTES_m13];  // person or algorithm, with its version
} REC_Epoc_v10_m13;

// Prototypes
tern	REC_show_Epoc_type_m13(REC_HDR_m13 *record_header);
tern	REC_write_Epoc_type_m13(REC_HDR_m13 *record_header, const void *body);



//*************************************************************************************//
//**************************   ESti: Electrical Stimulation   *************************//
//*************************************************************************************//

// Constants
#define REC_ESti_TYPE_STRING_m13	"ESti"                  // ascii[4]
#define REC_ESti_TYPE_CODE_m13		(ui4) 0x69745345        // ui4 (little endian)
// #define REC_ESti_TYPE_CODE_m13	(ui4) 0x45537469        // ui4 (big endian)

// Version 1.0
#define REC_ESti_v10_BYTES_m13          		416
#define REC_ESti_v10_AMPLITUDE_OFFSET_m13          	0	// sf8
#define REC_ESti_v10_FREQUENCY_OFFSET_m13  		8	// sf8
#define REC_ESti_v10_PULSE_WIDTH_OFFSET_m13		16	// si8
#define REC_ESti_v10_AMP_UNIT_CODE_OFFSET_m13		24	// si4
#define REC_ESti_v10_MODE_CODE_OFFSET_m13		28	// si4
#define REC_ESti_v10_WAVEFORM_OFFSET_m13		32	// utf8[31]
#define REC_ESti_v10_WAVEFORM_BYTES_m13			128
#define REC_ESti_v10_ANODE_OFFSET_m13			160	// utf8[31]
#define REC_ESti_v10_ANODE_BYTES_m13			128
#define REC_ESti_v10_CATHODE_OFFSET_m13			288	// utf8[31]
#define REC_ESti_v10_CATHODE_BYTES_m13			128

// Unit codes
#define REC_ESti_v10_AMP_UNIT_NO_ENTRY_m13	-1
#define REC_ESti_v10_AMP_UNIT_UNKNOWN_m13	0
#define REC_ESti_v10_AMP_UNIT_MA_m13		1
#define REC_ESti_v10_AMP_UNIT_V_m13		2

// Mode codes
#define REC_ESti_v10_MODE_NO_ENTRY_m13		-1
#define REC_ESti_v10_MODE_UNKNOWN_m13		0
#define REC_ESti_v10_MODE_CURRENT_m13		1
#define REC_ESti_v10_MODE_VOLTAGE_m13		2

// Structures
typedef struct {
	sf8	amplitude;
	sf8	frequency;
	si8	pulse_width;
	si4	amp_unit_code;
	si4	mode_code;
	si1	waveform[REC_ESti_v10_WAVEFORM_BYTES_m13];
	si1	anode[REC_ESti_v10_ANODE_BYTES_m13];
	si1	cathode[REC_ESti_v10_CATHODE_BYTES_m13];
} REC_ESti_v10_m13;

// Prototypes
tern	REC_show_ESti_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//****************   CSig: Cryptographic Signature (digest / signature)   *************//
//*************************************************************************************//

// digest = the file's DATA REGION only, never the UH: password change / re-key never touches it
// video (UH = footer): [0, footer), head digested last; digest_head_bytes records the head size
// v1.0 unsigned: 24-byte region + digest; v1.1 signed: 224-byte region (frozen) + digest + signature

// Constants
#define REC_CSig_TYPE_STRING_m13	"CSig"			// ascii[4]
#define REC_CSig_TYPE_CODE_m13		(ui4) 0x67695343	// ui4 (little endian)
// #define REC_CSig_TYPE_CODE_m13	(ui4) 0x43536967	// ui4 (big endian)

// Digest algorithm codes
#define REC_CSig_DIGEST_NONE_m13		((ui4) 0)
#define REC_CSig_DIGEST_SHA256_m13		((ui4) 1)	// SHA-256 of the data region (see above & the DGST module, medlib_m13.h): 32 bytes
#define REC_CSig_DIGEST_SET_ROOT_m13		((ui4) 2)	// the SEAL (below): root[32] || count ui8 = 40 bytes
#define REC_CSig_DIGEST_SHA256_BYTES_m13	DGST_BYTES_m13	// 32 == digest_bytes for algorithm 1
#define REC_CSig_DIGEST_SET_ROOT_BYTES_m13	40		// == digest_bytes for algorithm 2
#define REC_CSig_DIGEST_MAX_BYTES_m13		256		// buffer bound for a reader (a declared length above it is malformed, not read)

// signature algorithm codes: parse by LENGTH fields; unknown code = not verified, not a forgery
#define REC_CSig_SIG_NONE_m13		((ui4) 0)	// digest only (v1.0: tamper-evidence, no attribution); in a v1.1 record: malformed
#define REC_CSig_SIG_ED25519_m13	((ui4) 1)	// Ed25519 alone, 64 bytes; verified, no longer written
#define REC_CSig_SIG_ED25519_BYTES_m13	EDDSA_SIGNATURE_BYTES_m13	// 64
#define REC_CSig_SIG_HYBRID_m13		((ui4) 2)	// Ed25519 + ML-DSA-65 over REC_CSig_message_m13(); the one written
#define REC_CSig_SIG_HYBRID_BYTES_m13	HSIG_SIGNATURE_BYTES_m13	// 3373
#define REC_CSig_SIG_MAX_BYTES_m13	8192		// buffer bound for a reader (room for ML-DSA-87 (4627) & a hybrid; a declared length above it is malformed)

// occasion codes (why the record was generated); an unknown occasion is verified normally (INFO)
#define REC_CSig_OCCASION_UNSPECIFIED_m13	((ui1) 0)
#define REC_CSig_OCCASION_CLOSE_m13		((ui1) 1) // file finalized by its writer (acquisition segment close)
#define REC_CSig_OCCASION_CONVERSION_m13	((ui1) 2) // format conversion completed
#define REC_CSig_OCCASION_TRANSFER_m13		((ui1) 3) // transfer hand-off
#define REC_CSig_OCCASION_ARCHIVE_m13		((ui1) 4) // archive commit (a holder's fresh attestation - not a receipt)
#define REC_CSig_OCCASION_REPAIR_m13		((ui1) 5) // post-repair
#define REC_CSig_OCCASION_REKEY_m13		((ui1) 6) // post re-encryption (the data region changed: a new digest)
#define REC_CSig_OCCASION_DEMAND_m13		((ui1) 7) // on demand
#define REC_CSig_OCCASION_RELABEL_m13		((ui1) 8) // header relabel (session / channel rename): new identity_digest, re-signed
#define REC_CSig_OCCASION_INGEST_m13		((ui1) 9) // archive countersignature (ref = SHA-256(M || sig)); custodian keys only
#define REC_CSig_OCCASION_SEAL_m13		((ui1) 10) // a seal of the records file that holds it (digest algorithm 2; signed with purpose HSIG_PURPOSE_SEAL_m13)

// flags (v1.1 byte 23; written 0; a reader IGNORES undefined bits, never rejects them)
#define REC_CSig_FLAG_TIME_IS_PLACEMENT_m13	((ui1) 1) // bit 0: attest_time is a PLACEMENT in time order, not the signer's clock

// Version 1.0 - UNSIGNED attestation
#define REC_CSig_v10_BYTES_m13				24	// fixed region; the digest follows
#define REC_CSig_v10_TARGET_FILE_UID_OFFSET_m13		0	// ui8 (File UID of the file this record vouches for; named by UID, not path)
#define REC_CSig_v10_DIGEST_ALGORITHM_OFFSET_m13	8	// ui4
#define REC_CSig_v10_SIGNATURE_ALGORITHM_OFFSET_m13	12	// ui4 (0 in v1.0)
#define REC_CSig_v10_DIGEST_BYTES_OFFSET_m13		16	// ui2 (d)
#define REC_CSig_v10_SIGNATURE_BYTES_OFFSET_m13		18	// ui2 (s == 0)
#define REC_CSig_v10_PUBLIC_KEY_BYTES_OFFSET_m13	20	// ui2 (k == 0)
#define REC_CSig_v10_OCCASION_OFFSET_m13		22	// ui1 (REC_CSig_OCCASION_*)
#define REC_CSig_v10_PAD_OFFSET_m13			23	// ui1[1]
#define REC_CSig_v10_PAD_BYTES_m13			1
#define REC_CSig_v10_VARIABLE_REGION_OFFSET_m13		REC_CSig_v10_BYTES_m13	// digest (d bytes)
#define REC_CSig_v10_BODY_BYTES_m13			( REC_CSig_v10_BYTES_m13 + REC_CSig_DIGEST_SHA256_BYTES_m13 )	// 56 (a multiple of REC_BODY_ALIGNMENT_BYTES_m13: no pad)

// Version 1.1 - SIGNED attestation. Bytes 0-23 as v1.0 (byte 23 = flags). FROZEN for all 1.x.
#define REC_CSig_v11_BYTES_m13				224	// fixed region; digest (d) || signature (s) || public key (k == 0) follow
#define REC_CSig_v11_TARGET_FILE_UID_OFFSET_m13		0	// ui8
#define REC_CSig_v11_DIGEST_ALGORITHM_OFFSET_m13	8	// ui4
#define REC_CSig_v11_SIGNATURE_ALGORITHM_OFFSET_m13	12	// ui4 (0 == malformed in v1.1)
#define REC_CSig_v11_DIGEST_BYTES_OFFSET_m13		16	// ui2 (d)
#define REC_CSig_v11_SIGNATURE_BYTES_OFFSET_m13		18	// ui2 (s)
#define REC_CSig_v11_PUBLIC_KEY_BYTES_OFFSET_m13	20	// ui2 (k: 0 for every algorithm - no key material in the file; nonzero == malformed)
#define REC_CSig_v11_OCCASION_OFFSET_m13		22	// ui1 (REC_CSig_OCCASION_*)
#define REC_CSig_v11_FLAGS_OFFSET_m13			23	// ui1 (REC_CSig_FLAG_*)
#define REC_CSig_v11_ATTEST_TIME_OFFSET_m13		24	// si8 (oUTC: the session's time base; == the record header's start_time)
#define REC_CSig_v11_SEQUENCE_OFFSET_m13		32	// ui8 (1-based per RECORDS FILE, one counter continued by every signer; 0 == malformed; "newest" == highest)
#define REC_CSig_v11_SESSION_UID_OFFSET_m13		40	// ui8 (the target's, verbatim)
#define REC_CSig_v11_CHANNEL_UID_OFFSET_m13		48	// ui8 (the target's; 0 for a session-level file)
#define REC_CSig_v11_SEGMENT_UID_OFFSET_m13		56	// ui8 (the target's; 0 for a session- or channel-level file)
#define REC_CSig_v11_TARGET_TYPE_CODE_OFFSET_m13	64	// ui4 (the target UH's type code, verbatim; 0 == malformed)
#define REC_CSig_v11_SEGMENT_NUMBER_OFFSET_m13		68	// si4 (the target UH's segment_number, verbatim: -2 channel-level, -3 session-level)
#define REC_CSig_v11_REFERENCE_OFFSET_m13		72	// ui1[32] (SHA-256(M || signature) of the record this one countersigns (INGEST) or supersedes; zeros == none)
#define REC_CSig_v11_REFERENCE_BYTES_m13		32
#define REC_CSig_v11_IDENTITY_DIGEST_OFFSET_m13		104	// ui1[32] (SHA-256(UH session_name[256] || UH channel_name[256]) as stored - REC_CSig_identity_digest_m13())
#define REC_CSig_v11_IDENTITY_DIGEST_BYTES_m13		32
#define REC_CSig_v11_KEY_HANDLE_OFFSET_m13		136	// ui1[16] per-session key handle: a routing hint, never a credential
#define REC_CSig_v11_KEY_HANDLE_BYTES_m13		16
#define REC_CSig_v11_DATA_BYTES_OFFSET_m13		152	// si8 (bytes digested: the data region's length; video: [0, footer UH))
#define REC_CSig_v11_DIGEST_HEAD_BYTES_OFFSET_m13	160	// ui4 data bytes digested LAST (0 = natural order)
#define REC_CSig_v11_PAD_OFFSET_m13			164	// ui4 (zero)
#define REC_CSig_v11_RESERVED_OFFSET_m13		168	// ui1[56] zero; carved front-first in 8-byte fields at 8-aligned offsets
#define REC_CSig_v11_RESERVED_BYTES_m13			56
#define REC_CSig_v11_VARIABLE_REGION_OFFSET_m13		REC_CSig_v11_BYTES_m13	// digest (d bytes) || signature (s bytes) || public key (k bytes, 0)
#define REC_CSig_v11_BODY_BYTES_m13			( REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SHA256_BYTES_m13 + REC_CSig_SIG_HYBRID_BYTES_m13 )	// 3629 (algorithm 2, the hybrid; padded to 3632 in the record)

// signed message M: domain prefix || type || version || fixed region || digest element, as stored
// via REC_CSig_message_m13(), never re-serialized; header, signature, pad & index entry are unsigned
#define REC_CSig_MESSAGE_PREFIX_m13		"MED CSig signature"	// + its terminating zero: 19 bytes (domain separation: the format)
#define REC_CSig_MESSAGE_PREFIX_BYTES_m13	19
#define REC_CSig_MESSAGE_HEAD_BYTES_m13		( REC_CSig_MESSAGE_PREFIX_BYTES_m13 + 4 + 2 )	// 25: prefix || "CSig" || version_major, version_minor
#define REC_CSig_MESSAGE_BYTES_m13		( REC_CSig_MESSAGE_HEAD_BYTES_m13 + REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SHA256_BYTES_m13 )	// 281 (algorithm 1)
#define REC_CSig_MESSAGE_MAX_BYTES_m13		( REC_CSig_MESSAGE_HEAD_BYTES_m13 + REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_MAX_BYTES_m13 )	// 505: a reader's buffer bound
#define REC_CSig_SELF_TEST_PREFIX_m13		"MED CSig self-test"	// (+ zero) a signer's probe message can never be a CSig message
#define REC_CSig_KEY_HANDLE_PREFIX_m13		"MED CSig key handle"	// + zero || algorithm || session_UID || public key(s) -> SHA-256, first 16 B
#define REC_CSig_KEY_HANDLE_PREFIX_BYTES_m13	20

// Structures
typedef struct {
	ui8	target_file_UID;	// File UID of the file this record vouches for
	ui4	digest_algorithm;	// REC_CSig_DIGEST_*
	ui4	signature_algorithm;	// REC_CSig_SIG_NONE_m13
	ui2	digest_bytes;		// d (32)
	ui2	signature_bytes;	// 0
	ui2	public_key_bytes;	// 0
	ui1	occasion;		// REC_CSig_OCCASION_*
	ui1	pad[REC_CSig_v10_PAD_BYTES_m13];
} REC_CSig_v10_m13;
// Variable region follows structure: digest[d]

typedef struct {
	ui8	target_file_UID;	// File UID of the file this record vouches for
	ui4	digest_algorithm;	// REC_CSig_DIGEST_*
	ui4	signature_algorithm;	// REC_CSig_SIG_* (never NONE)
	ui2	digest_bytes;		// d
	ui2	signature_bytes;	// s
	ui2	public_key_bytes;	// k == 0
	ui1	occasion;		// REC_CSig_OCCASION_*
	ui1	flags;			// REC_CSig_FLAG_*
	si8	attest_time;		// oUTC; == record header start_time
	ui8	sequence;		// 1-based per records file
	ui8	session_UID;		// the target's
	ui8	channel_UID;		// the target's (0: session-level)
	ui8	segment_UID;		// the target's (0: session- or channel-level)
	ui4	target_type_code;	// the target UH's type code
	si4	segment_number;		// the target UH's segment number
	ui1	reference[REC_CSig_v11_REFERENCE_BYTES_m13];		// countersigned / superseded record: SHA-256(M || signature); zeros == none
	ui1	identity_digest[REC_CSig_v11_IDENTITY_DIGEST_BYTES_m13];	// SHA-256(session_name || channel_name) as stored in the target's UH
	ui1	key_handle[REC_CSig_v11_KEY_HANDLE_BYTES_m13];		// per-session salted handle of the signer's public key
	si8	data_bytes;		// bytes digested
	ui4	digest_head_bytes;	// leading bytes digested last (0: natural order)
	ui4	pad;			// 0
	ui1	reserved[REC_CSig_v11_RESERVED_BYTES_m13];		// 0, signed as stored
} REC_CSig_v11_m13;
// Variable region follows structure: digest[d] || signature[s] || public_key[k == 0]

// build request for REC_build_CSig_body_m13(): what a writer must say about the file it attests
typedef struct {
	const si1		*target_file_path;	// attested file; read for UH & digest if not given (may be NULL when both are)
	const UH_m13		*target_uh;		// target's UH (video: footer); NULL => read from file (signed needs it)
	ui8			target_file_UID;	// the attested file's UID, or UID_NO_ENTRY_m13 => the header's; both given & different == error
	ui1			occasion;		// REC_CSig_OCCASION_*
	ui1			flags;			// REC_CSig_FLAG_* (0)
	ui8			sequence;		// v1.1: 1-based per file, caller-reserved; 0 => builder refuses to sign
	si8			attest_time;		// oUTC; the record's start_time (the signed copy)
	const DGST_RESULT_m13	*dgst;			// the digest, precomputed (streamed) - or NULL => by re-read of target_file_path (DGST_file_m13())
	const ui1		*reference;		// 32 bytes, or NULL (zeros)
} REC_CSig_REQ_m13;

// a file's NEWEST attestation in a level's pair (REC_find_CSig_m13()): signed by sequence, unsigned by
// record time (a tie to the later); a signed one always outranks an unsigned one
typedef struct {
	si8	record_time;	// oUTC (the record header's start time)
	si8	offset;		// the record's offset in the level's records data file
	ui8	sequence;	// v1.1: the signed sequence; 0 for v1.0
	ui1	occasion;	// REC_CSig_OCCASION_*
	ui1	version_minor;	// 0 unsigned / 1 signed
	DGST_RESULT_m13	dgst;	// stored data-region digest (+ v1.1 data_bytes & head_bytes; v1.0: 0, 0)
} REC_CSig_FOUND_m13;

// Prototypes
void	REC_CSig_level_dir_m13(const si1 *target_file_path, si1 *level_dir); // attestation dir: the file's CHANNEL dir (segment file: its parent)
tern	REC_CSig_identity_digest_m13(const UH_m13 *uh, ui1 *digest); // SHA-256 of UH session & channel names as stored (identity a signature pins)
tern	REC_CSig_key_handle_m13(ui1 *handle, ui4 signature_algorithm, ui8 session_UID, const HSIG_PUBLIC_KEY_m13 *key); // 16-byte per-session key handle: a routing hint, never a credential
si8	REC_CSig_message_m13(ui1 *message, const ui1 *body, si8 body_bytes); // M for a v1.1 body: bytes written, or FALSE (malformed, error set)
si8	REC_CSig_next_sequence_m13(const si1 *level_path); // 1 + highest v1.1 sequence in the level's pair; FALSE: unreadable (error set)
tern	REC_find_CSig_m13(const si1 *level_path, ui8 target_file_UID, REC_CSig_FOUND_m13 *found); // TRUE found; UNKNOWN none / no pair; FALSE unreadable (error set)
tern	REC_show_CSig_type_m13(REC_HDR_m13 *record_header);
si8	REC_build_CSig_body_m13(const REC_CSig_REQ_m13 *req, ui1 *body, ui1 *version_minor); // fills a body (signed v1.1 w/ key, else v1.0; *version_minor); bytes or FALSE
tern	REC_verify_CSig_m13(const ui1 *body, si8 body_bytes, const HSIG_PUBLIC_KEY_m13 *key); // TRUE valid; FALSE invalid; UNKNOWN malformed or algorithm/key mismatch
tern	REC_write_CSig_m13(const si1 *level_path, si8 record_time, const si1 *target_file_path, ui8 target_file_UID, ui1 occasion, const DGST_RESULT_m13 *dgst); // append CSig to level's records; dgst NULL => re-read; refuses a SETTLED index
tern	REC_write_CSig_settled_m13(const si1 *level_path, si8 record_time, const si1 *target_file_path, ui8 target_file_UID, ui1 occasion, const DGST_RESULT_m13 *dgst); // as above for a SETTLED level: un-settle, append, re-terminate

// SEALS: CSig v1.1, occasion SEAL, SET_ROOT digest, purpose HSIG_PURPOSE_SEAL_m13, over records data
// root_n = SHA-256(root_(n-1) || bytes from end of seal n-1 (data start; root_0 zeros) to seal n)
// written after each settle & by late writers; links verified; a sealed file is never re-sorted
#define REC_SEAL_ROOT_BYTES_m13		32
#define REC_SEAL_BODY_BYTES_m13		( REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13 + REC_CSig_SIG_HYBRID_BYTES_m13 )	// 3637 (padded to 3648 in the record)

typedef struct {
	si8		offset;		// the seal record's offset in the records data file
	si8		index;		// its record number from 0: the records before it
	si8		record_time;	// its record header's start time
	ui8		sequence;	// its CSig sequence (one counter with the file's attestations)
	ui8		count;		// the records before it, as stated
	si8		data_bytes;	// its offset in the data region, as stated
	ui1		root[REC_SEAL_ROOT_BYTES_m13];	// as stated
	tern		link_ok;	// TRUE root/count/offset match; FALSE changed or moved; UNKNOWN unchecked
	tern		malformed;	// TRUE: not a well-formed seal (occasion, digest length or size)
	const ui1	*body;		// its record body, in the caller's buffer
	si8		body_bytes;
	ui1		occasion;	// SEAL; REPAIR / REKEY: a re-seal, its chain from the data region
	ui1		reference[REC_SEAL_ROOT_BYTES_m13];	// a REPAIR / REKEY seal's: the replaced chain's final root (zeros: none)
} REC_SEAL_LINK_m13;

typedef struct {
	si8	n_records;		// records walked
	si8	records_after;		// records after the newest seal (all of them when there is none)
	si8	end;			// where the walk ended: the offset a seal written now would take
	si8	last_start_time;	// the newest record time (TIME_NO_ENTRY_m13: none)
	ui8	max_sequence;		// the highest CSig version 1.1 sequence
	ui1	root[REC_SEAL_ROOT_BYTES_m13];	// the root a seal written now would state
	tern	broken;			// the records break before the end (nothing can be sealed)
	tern	provenance;		// TRUE: an unsigned repaired copy's record (CSig version 1.0, occasion REPAIR / REKEY, SET_ROOT) is here
	ui1	provenance_occasion;
	ui1	provenance_root[REC_SEAL_ROOT_BYTES_m13];	// the chain the repair replaced: its final root
	ui8	provenance_count;			// & its count
} REC_SEAL_TAIL_m13;

// CSig records of a level's pair in index order: body as stored, body_bytes = bytes read
// visit: TRUE continue, FALSE stop. Returns TRUE scanned, UNKNOWN no pair/entries, FALSE unreadable
#define REC_CSig_SCAN_BYTES_m13	( REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_MAX_BYTES_m13 )

typedef struct {
	ui8	max_sequence;
} REC_CSig_SEQ_SCAN_m13;

typedef struct {
	ui8			target_file_UID;
	tern			have;
	REC_CSig_FOUND_m13	*found;
} REC_CSig_FIND_SCAN_m13;

// Prototypes (library internal)
void	REC_show_CSig_algorithms_m13(ui4 digest_algorithm, ui4 signature_algorithm, ui2 digest_bytes, ui2 signature_bytes, ui2 public_key_bytes);
void	REC_show_CSig_occasion_m13(ui1 occasion);
tern	REC_CSig_scan_m13(const si1 *level_path, tern (*visit)(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset), void *arg);
tern	REC_CSig_next_sequence_visit_m13(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset);
tern	REC_find_CSig_visit_m13(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset);
tern	REC_CSig_custody_ok_m13(const si1 *level_path, const si1 *target_file_path, ui8 target_file_UID, si8 *sequence);


//*************************************************************************************//
//*****************************   Clos: Session Close   *******************************//
//*************************************************************************************//

// session level only, level 0; one per close, after every records file below is sealed
// before the session's seal; chained by previous digest; lists each file's final seal root & count
// hybrid-signed (HSIG_PURPOSE_SEAL_m13) over REC_Clos_MESSAGE_PREFIX_m13 || header fields || body
#define REC_Clos_TYPE_STRING_m13		"Clos"			// ascii[4]
#define REC_Clos_TYPE_CODE_m13			(ui4) 0x736f6c43	// ui4 (little endian)
// #define REC_Clos_TYPE_CODE_m13		(ui4) 0x436c6f73	// ui4 (big endian)
#define REC_Clos_MESSAGE_PREFIX_m13		"MED Clos signature"	// + its terminating zero: 19 bytes
#define REC_Clos_MESSAGE_PREFIX_BYTES_m13	19
#define REC_Clos_MESSAGE_HEAD_BYTES_m13		( REC_Clos_MESSAGE_PREFIX_BYTES_m13 + 8 + 4 + 3 )	// 34
#define REC_Clos_MESSAGE_BYTES_m13(n)		( (si8) REC_Clos_MESSAGE_HEAD_BYTES_m13 + (si8) REC_Clos_v10_BYTES_m13 + (si8) (n) * (si8) REC_Clos_v10_ENTRY_BYTES_m13 )
#define REC_Clos_DIGEST_BYTES_m13		32

// Version 1.0
#define REC_Clos_v10_BYTES_m13				72
#define REC_Clos_v10_SEQUENCE_OFFSET_m13		0	// ui8 (1, 2, 3 ... per session; the newest governs)
#define REC_Clos_v10_SESSION_UID_OFFSET_m13		8	// ui8
#define REC_Clos_v10_NUMBER_OF_FILES_OFFSET_m13		16	// si4
#define REC_Clos_v10_SIGNATURE_ALGORITHM_OFFSET_m13	20	// ui4 (2 = Ed25519 + ML-DSA-65; any other refused)
#define REC_Clos_v10_PREVIOUS_DIGEST_OFFSET_m13		24	// ui1[32] (SHA-256(the previous close record's message || its signature); zeros for sequence 1)
#define REC_Clos_v10_KEY_HANDLE_OFFSET_m13		56	// ui1[16] (REC_CSig_key_handle_m13(): per session)
#define REC_Clos_v10_KEY_HANDLE_BYTES_m13		16
#define REC_Clos_v10_ENTRY_BYTES_m13			56
#define REC_Clos_v10_ENTRY_FILE_UID_OFFSET_m13		0	// ui8 (the records data file's UID)
#define REC_Clos_v10_ENTRY_CHANNEL_UID_OFFSET_m13	8	// ui8
#define REC_Clos_v10_ENTRY_COUNT_OFFSET_m13		16	// ui8 (the count its final seal states)
#define REC_Clos_v10_ENTRY_ROOT_OFFSET_m13		24	// ui1[32] (its final seal's root)

typedef struct {
	ui8	sequence;
	ui8	session_UID;
	si4	number_of_files;
	ui4	signature_algorithm;
	ui1	previous_digest[REC_Clos_DIGEST_BYTES_m13];
	ui1	key_handle[REC_Clos_v10_KEY_HANDLE_BYTES_m13];
} REC_Clos_v10_m13;
// entries follow, then the signature (HSIG_SIGNATURE_BYTES_m13)

typedef struct {
	ui8	file_UID;
	ui8	channel_UID;
	ui8	count;
	ui1	root[REC_SEAL_ROOT_BYTES_m13];
} REC_Clos_v10_ENTRY_m13;

// Prototypes
si4		REC_seal_chain_m13(const ui1 *rd, si8 rd_len, tern verify_links, REC_SEAL_LINK_m13 **links, REC_SEAL_TAIL_m13 *tail); // seals in a records file in memory: count or -1; caller frees *links
tern		REC_write_seal_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, REC_Clos_v10_ENTRY_m13 *sealed); // append next seal: TRUE done; UNKNOWN no key or nothing to seal; FALSE failed
tern		REC_write_seal_occasion_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, ui1 occasion, const ui1 *reference, REC_Clos_v10_ENTRY_m13 *sealed); // as REC_write_seal_m13() with occasion SEAL / REPAIR / REKEY (re-seal)
tern		REC_drop_seals_m13(const si1 *rd_path, const si1 *ri_path, PASSWORD_DATA_m13 *pwd, ui1 *final_root, ui8 *final_count, si4 *n_dropped); // rewrite pair without seals; final_root/final_count = newest seal's
tern		REC_write_repair_provenance_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, ui1 occasion, const ui1 *replaced_root, ui8 replaced_count); // unsigned repaired-copy record (CSig 1.0, REPAIR / REKEY, SET_ROOT)
tern		REC_level_seal_m13(const si1 *level_path, si8 record_time); // the same, for a level's own records pair (a late writer, after its record)
tern		REC_records_sealed_m13(const si1 *rd_path); // TRUE holds a seal; UNKNOWN cannot tell - treat as sealed; FALSE no seal
si8		REC_Clos_record_bytes_m13(si4 n_files); // header + body, padded
const si1	*REC_Clos_malformed_m13(const REC_HDR_m13 *rh); // NULL: well formed; else why not
si8		REC_Clos_message_m13(ui1 *message, const REC_HDR_m13 *rh); // M (REC_Clos_MESSAGE_BYTES_m13(n) bytes); FALSE_m13 when malformed (error set)
tern		REC_Clos_digest_m13(const REC_HDR_m13 *rh, ui1 *digest); // SHA-256(M || its signature): the next close record's previous digest
tern		REC_verify_Clos_m13(const REC_HDR_m13 *rh, const HSIG_PUBLIC_KEY_m13 *key); // TRUE valid; FALSE invalid; UNKNOWN malformed, or not the key's algorithm
tern		REC_write_Clos_m13(const si1 *session_path, si8 record_time, const REC_Clos_v10_ENTRY_m13 *entries, si4 n_entries); // append next close record; UNKNOWN: nothing written (no signing key)
tern		REC_show_Clos_type_m13(REC_HDR_m13 *record_header);

// Prototypes (library internal)
tern	REC_read_whole_m13(const si1 *path, ui1 **data, si8 *len);
tern	REC_write_whole_m13(const si1 *path, const ui1 *data, si8 len);



//*************************************************************************************//
//***************************   CSti: Cognitive Stimulation   *************************//
//*************************************************************************************//

// Constants
#define REC_CSti_TYPE_STRING_m13	"CSti"                  // ascii[4]
#define REC_CSti_TYPE_CODE_m13		(ui4) 0x69745343        // ui4 (little endian)
// #define REC_CSti_TYPE_CODE_m13	(ui4) 0x43537469        // ui4 (big endian)

// Version 1.0
#define REC_CSti_v10_BYTES_m13          		208
#define REC_CSti_v10_STIMULUS_DURATION_OFFSET_m13	0	// si8
#define REC_CSti_v10_TASK_TYPE_OFFSET_m13  		8	// utf8[15]
#define REC_CSti_v10_TASK_TYPE_BYTES_m13		64
#define REC_CSti_v10_STIMULUS_TYPE_OFFSET_m13		72	// utf8[15]
#define REC_CSti_v10_STIMULUS_TYPE_BYTES_m13		64
#define REC_CSti_v10_PATIENT_RESPONSE_OFFSET_m13	136	// utf8[15]
#define REC_CSti_v10_PATIENT_RESPONSE_BYTES_m13		64
#define REC_CSti_v10_PAD_OFFSET_m13			200	// ui1[8]
#define REC_CSti_v10_PAD_BYTES_m13			8

// Structures
typedef struct {
	si8	stimulus_duration;
	si1	task_type[REC_CSti_v10_TASK_TYPE_BYTES_m13];
	si1	stimulus_type[REC_CSti_v10_STIMULUS_TYPE_BYTES_m13];
	si1	patient_response[REC_CSti_v10_PATIENT_RESPONSE_BYTES_m13];
	ui1	pad[REC_CSti_v10_PAD_BYTES_m13];
} REC_CSti_v10_m13;

// Prototypes
tern	REC_show_CSti_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//******************************   HFOc: CS HFO Detection   ***************************//
//*************************************************************************************//

// Constants
#define REC_HFOc_TYPE_STRING_m13			"HFOc"                  // ascii[4]
#define REC_HFOc_TYPE_CODE_m13				(ui4) 0x634F4648        // ui4 (little endian)
// #define REC_HFOc_TYPE_CODE_m13			(ui4) 0x48464F63        // ui4 (big endian)

// CS HFO bands
#define REC_HFOc_NUMBER_OF_BANDS_m13			4
#define REC_HFOc_BAND_STARTS_m13			{44, 73, 120, 197}
#define REC_HFOc_BAND_CENTERS_m13			{73, 120, 197, 326}
#define REC_HFOc_BAND_STOPS_m13				{120, 197, 326, 537}

// Version 1.0 (onset time only)
#define REC_HFOc_v10_BYTES_m13          		0

// Version 1.1 (minimal info)
#define REC_HFOc_v11_BYTES_m13          		16
#define REC_HFOc_v11_END_TIME_OFFSET_m13		0	// si8
#define REC_HFOc_v11_START_FREQUENCY_OFFSET_m13		8	// sf4
#define REC_HFOc_v11_END_FREQUENCY_OFFSET_m13		12	// sf4

// Version 1.2 (standard info)
#define REC_HFOc_v12_BYTES_m13          		96
#define REC_HFOc_v12_END_TIME_OFFSET_m13		REC_HFOc_v11_END_TIME_OFFSET_m13
#define REC_HFOc_v12_START_FREQUENCY_OFFSET_m13		REC_HFOc_v11_START_FREQUENCY_OFFSET_m13
#define REC_HFOc_v12_END_FREQUENCY_OFFSET_m13		REC_HFOc_v11_END_FREQUENCY_OFFSET_m13
#define REC_HFOc_v12_START_TIMES_OFFSET_m13		16	// si8[4]
#define REC_HFOc_v12_END_TIMES_OFFSET_m13		48	// si8[4]
#define REC_HFOc_v12_COMBINATIONS_OFFSET_m13		80	// sf4[4]

// Version 1.3 (maximal info)
#define REC_HFOc_v13_BYTES_m13          		160
#define REC_HFOc_v13_END_TIME_OFFSET_m13		REC_HFOc_v12_END_TIME_OFFSET_m13
#define REC_HFOc_v13_START_FREQUENCY_OFFSET_m13		REC_HFOc_v12_START_FREQUENCY_OFFSET_m13
#define REC_HFOc_v13_END_FREQUENCY_OFFSET_m13		REC_HFOc_v12_END_FREQUENCY_OFFSET_m13
#define REC_HFOc_v13_START_TIMES_OFFSET_m13		REC_HFOc_v12_START_TIMES_OFFSET_m13
#define REC_HFOc_v13_END_TIMES_OFFSET_m13		REC_HFOc_v12_END_TIMES_OFFSET_m13
#define REC_HFOc_v13_COMBINATIONS_OFFSET_m13		REC_HFOc_v12_COMBINATIONS_OFFSET_m13
#define REC_HFOc_v13_AMPLITUDES_OFFSET_m13		96	// sf4[4]
#define REC_HFOc_v13_FREQUENCY_DOMINANCES_OFFSET_m13	112	// sf4[4]
#define REC_HFOc_v13_PRODUCTS_OFFSET_m13		128	// sf4[4]
#define REC_HFOc_v13_CYCLES_OFFSET_m13			144	// sf4[4]

// Structures

// version 1.1
typedef struct {
	si8	end_time;  // conglomerate end time
	sf4	start_frequency;  // lowest frequency  (in detected bands)
	sf4	end_frequency;  // highest frequency  (in detected bands)
} REC_HFOc_v11_m13;

// version 1.2
typedef struct {
	si8	end_time;  // conglomerate end time
	sf4	start_frequency;  // lowest frequency  (in detected bands)
	sf4	end_frequency;  // highest frequency  (in detected bands)
	si8	start_times[REC_HFOc_NUMBER_OF_BANDS_m13];
	si8	end_times[REC_HFOc_NUMBER_OF_BANDS_m13];
	sf4	combinations[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized combination scores (0 - 1)
} REC_HFOc_v12_m13;

// version 1.3
typedef struct {
	si8	end_time;  // conglomerate end time
	sf4	start_frequency;  // lowest frequency  (in detected bands)
	sf4	end_frequency;  // highest frequency  (in detected bands)
	si8	start_times[REC_HFOc_NUMBER_OF_BANDS_m13];
	si8	end_times[REC_HFOc_NUMBER_OF_BANDS_m13];
	sf4	combinations[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized combination scores (0 - 1)
	sf4	amplitudes[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized amplitude scores (0 - 1)
	sf4	frequency_dominances[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized frequency dominance scores (0 - 1)
	sf4	products[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized product scores (0 - 1)
	sf4	cycles[REC_HFOc_NUMBER_OF_BANDS_m13];  // normalized cycles scores (0 - 1)
} REC_HFOc_v13_m13;

// Prototypes
void	REC_show_HFOc_type_m13(REC_HDR_m13 *record_header);



//*************************************************************************************//
//*************************   PSti: Phase-locked Stimulation   ************************//
//*************************************************************************************//

// one record per stimulus decision; header start time = stimulus (landing) time
// floats NaN & integer codes -1 for no entry; source channel UIDs follow the fixed part (ui8 each)
// WEIGHTED adds an sf4 weight per channel, padded to 8 bytes; v1.1 keeps v1.0's first 48 bytes

// Constants
#define REC_PSti_TYPE_STRING_m13	"PSti"                  // ascii[4]
#define REC_PSti_TYPE_CODE_m13		(ui4) 0x69745350        // ui4 (little endian)
// #define REC_PSti_TYPE_CODE_m13	(ui4) 0x50537469        // ui4 (big endian)

// Source codes (both versions): how the channel list is read
#define REC_PSti_v10_SOURCE_NO_ENTRY_m13		-1
#define REC_PSti_v10_SOURCE_UNKNOWN_m13			0	// any number of channels
#define REC_PSti_v10_SOURCE_SINGLE_m13			1	// 1 channel: as recorded
#define REC_PSti_v10_SOURCE_BIPOLAR_m13			2	// 2 channels: UID[0] - UID[1]
#define REC_PSti_v10_SOURCE_LAPLACIAN_m13		3	// >= 3 channels: UID[0] - the mean of the rest
#define REC_PSti_v10_SOURCE_COMMON_AVERAGE_m13		4	// >= 2 channels: UID[0] - the mean of all listed (itself included)
#define REC_PSti_v10_SOURCE_AVERAGE_m13			5	// >= 2 channels: the mean of the listed channels
#define REC_PSti_v10_SOURCE_WEIGHTED_m13		6	// >= 1 channel: sum of weight[k] x UID[k]

// Output types (both versions): what the lines did
#define REC_PSti_v10_OUTPUT_NO_ENTRY_m13		-1
#define REC_PSti_v10_OUTPUT_NONE_m13			0	// nothing delivered (output lines 0)
#define REC_PSti_v10_OUTPUT_UNSPECIFIED_m13		1	// lines fired; what they did is up to the user

// Version 1.0
#define REC_PSti_v10_BYTES_m13				48	// fixed part
#define REC_PSti_v10_OUTPUT_LINES_OFFSET_m13		0	// ui8 (bit k: output line k + 1 fired)
#define REC_PSti_v10_OUTPUT_LINES_NONE_m13		((ui8) 0)
#define REC_PSti_v10_OUTPUT_LINES_NO_ENTRY_m13		((ui8) 0xFFFFFFFFFFFFFFFF)
#define REC_PSti_v10_BAND_LO_HZ_OFFSET_m13		8	// sf4
#define REC_PSti_v10_BAND_HI_HZ_OFFSET_m13		12	// sf4
#define REC_PSti_v10_TARGET_DEG_OFFSET_m13		16	// sf4 (sine degrees: 90 peak, 270 trough)
#define REC_PSti_v10_ACTUAL_DEG_OFFSET_m13		20	// sf4
#define REC_PSti_v10_FREQUENCY_HZ_OFFSET_m13		24	// sf4
#define REC_PSti_v10_SOURCE_CONFIG_OFFSET_m13		28	// si4 (REC_PSti_v10_SOURCE_*)
#define REC_PSti_v10_N_CHANNELS_OFFSET_m13		32	// si4
#define REC_PSti_v10_OUTPUT_TYPE_OFFSET_m13		36	// si4 (REC_PSti_v10_OUTPUT_*)
#define REC_PSti_v10_DURATION_S_OFFSET_m13		40	// sf4 (the stimulus duration, seconds)
#define REC_PSti_v10_PAD_OFFSET_m13			44	// ui1[4]
#define REC_PSti_v10_PAD_BYTES_m13			4
#define REC_PSti_v10_CHANNEL_UIDS_OFFSET_m13		REC_PSti_v10_BYTES_m13	// ui8[n_channels]
#define REC_PSti_v10_FLOAT_NO_ENTRY_m13			((sf4) NAN)	// every sf4 field; test with isnan(), not ==
#define REC_PSti_v10_CHANNEL_UID_BYTES_m13		8	// ui8 per channel
#define REC_PSti_v10_WEIGHT_BYTES_m13			4	// sf4 per channel (source WEIGHTED)
#define REC_PSti_v10_WEIGHTS_BYTES_m13(n_channels)	( (((si8) (n_channels) * REC_PSti_v10_WEIGHT_BYTES_m13) + 7) & ~((si8) 7) )	// padded to 8 bytes
#define REC_PSti_v10_BODY_BYTES_m13(n_channels, source_config)	( (si8) REC_PSti_v10_BYTES_m13 + ((si8) (n_channels) * REC_PSti_v10_CHANNEL_UID_BYTES_m13) + \
								  (((source_config) == REC_PSti_v10_SOURCE_WEIGHTED_m13) ? REC_PSti_v10_WEIGHTS_BYTES_m13(n_channels) : (si8) 0) )

// Version 1.1 (tuning)
#define REC_PSti_v11_BYTES_m13				104	// fixed part
#define REC_PSti_v11_OUTPUT_LINES_OFFSET_m13		REC_PSti_v10_OUTPUT_LINES_OFFSET_m13
#define REC_PSti_v11_BAND_LO_HZ_OFFSET_m13		REC_PSti_v10_BAND_LO_HZ_OFFSET_m13
#define REC_PSti_v11_BAND_HI_HZ_OFFSET_m13		REC_PSti_v10_BAND_HI_HZ_OFFSET_m13
#define REC_PSti_v11_TARGET_DEG_OFFSET_m13		REC_PSti_v10_TARGET_DEG_OFFSET_m13
#define REC_PSti_v11_ACTUAL_DEG_OFFSET_m13		REC_PSti_v10_ACTUAL_DEG_OFFSET_m13
#define REC_PSti_v11_FREQUENCY_HZ_OFFSET_m13		REC_PSti_v10_FREQUENCY_HZ_OFFSET_m13
#define REC_PSti_v11_SOURCE_CONFIG_OFFSET_m13		REC_PSti_v10_SOURCE_CONFIG_OFFSET_m13
#define REC_PSti_v11_N_CHANNELS_OFFSET_m13		REC_PSti_v10_N_CHANNELS_OFFSET_m13
#define REC_PSti_v11_OUTPUT_TYPE_OFFSET_m13		REC_PSti_v10_OUTPUT_TYPE_OFFSET_m13
#define REC_PSti_v11_DURATION_S_OFFSET_m13		REC_PSti_v10_DURATION_S_OFFSET_m13
#define REC_PSti_v11_PAD_OFFSET_m13			REC_PSti_v10_PAD_OFFSET_m13
#define REC_PSti_v11_PAD_BYTES_m13			REC_PSti_v10_PAD_BYTES_m13
#define REC_PSti_v11_HORIZON_US_OFFSET_m13		48	// si4 (landing minus decision)
#define REC_PSti_v11_PREDICTED_DEG_OFFSET_m13		52	// sf4
#define REC_PSti_v11_AMPLITUDE_UV_OFFSET_m13		56	// sf4
#define REC_PSti_v11_CONFIDENCE_OFFSET_m13		60	// sf4
#define REC_PSti_v11_THRESHOLD_OFFSET_m13		64	// sf4
#define REC_PSti_v11_FLOOR_UV_OFFSET_m13		68	// sf4
#define REC_PSti_v11_AGREE_DEG_OFFSET_m13		72	// sf4
#define REC_PSti_v11_FIR_ERR_DEG_OFFSET_m13		76	// sf4
#define REC_PSti_v11_FLAGS_OFFSET_m13			80	// ui4 (REC_PSti_v11_FLAG_*)
#define REC_PSti_v11_FIR_REFITS_OFFSET_m13		84	// si4
#define REC_PSti_v11_CONF_REFITS_OFFSET_m13		88	// si4
#define REC_PSti_v11_PERIOD_CV_OFFSET_m13		92	// sf4
#define REC_PSti_v11_BG_EXCESS_DB_OFFSET_m13		96	// sf4
#define REC_PSti_v11_EKG_COHERENCE_OFFSET_m13		100	// sf4
#define REC_PSti_v11_CHANNEL_UIDS_OFFSET_m13		REC_PSti_v11_BYTES_m13	// ui8[n_channels]
#define REC_PSti_v11_FLOAT_NO_ENTRY_m13			REC_PSti_v10_FLOAT_NO_ENTRY_m13
#define REC_PSti_v11_BODY_BYTES_m13(n_channels, source_config)	( REC_PSti_v10_BODY_BYTES_m13(n_channels, source_config) + (si8) (REC_PSti_v11_BYTES_m13 - REC_PSti_v10_BYTES_m13) )

// Flags (version 1.1)
#define REC_PSti_v11_FLAG_PASSED_m13			((ui4) 1)	// bit 0: the candidate passed (0: refused by the confidence)
#define REC_PSti_v11_FLAG_LATE_m13			((ui4) 2)	// bit 1: late
#define REC_PSti_v11_FLAG_GATE_RULES_SHIFT_m13		8		// bits 8+: which gate rules passed

// Structures
typedef struct {
	ui8	output_lines;	// bitmap: bit k = output line k + 1 fired
	sf4	band_lo_hz;
	sf4	band_hi_hz;
	sf4	target_deg;
	sf4	actual_deg;	// true phase at landing
	sf4	frequency_hz;	// the rhythm's frequency estimate at the decision
	si4	source_config;	// REC_PSti_v10_SOURCE_*
	si4	n_channels;
	si4	output_type;	// REC_PSti_v10_OUTPUT_*
	sf4	duration_s;	// the stimulus duration, seconds
	ui1	pad[REC_PSti_v10_PAD_BYTES_m13];
} REC_PSti_v10_m13;
// Channel UIDs follow structure: ui8[n_channels]; source WEIGHTED: then sf4[n_channels] weights, padded to 8 bytes

typedef struct {
	ui8	output_lines;	// as 1.0
	sf4	band_lo_hz;
	sf4	band_hi_hz;
	sf4	target_deg;
	sf4	actual_deg;
	sf4	frequency_hz;
	si4	source_config;
	si4	n_channels;
	si4	output_type;
	sf4	duration_s;
	ui1	pad[REC_PSti_v11_PAD_BYTES_m13];
	si4	horizon_us;	// landing minus decision
	sf4	predicted_deg;	// the predicted phase at landing
	sf4	amplitude_uv;	// the rhythm's envelope at the decision
	sf4	confidence;	// the learned chance of landing within 45 degrees of the target
	sf4	threshold;	// the confidence the knob required
	sf4	floor_uv;	// the presence threshold in force
	sf4	agree_deg;	// the online FIR's phase minus the ecHT's
	sf4	fir_err_deg;	// the FIR's median error on its latest new data
	ui4	flags;		// REC_PSti_v11_FLAG_*
	si4	fir_refits;	// the FIR's version
	si4	conf_refits;	// the confidence model's version
	sf4	period_cv;
	sf4	bg_excess_db;
	sf4	ekg_coherence;
} REC_PSti_v11_m13;
// Channel UIDs follow structure: ui8[n_channels]; source WEIGHTED: then sf4[n_channels] weights, padded to 8 bytes

// Prototypes
tern	REC_show_PSti_type_m13(REC_HDR_m13 *record_header);

// Prototypes (library internal)
void	REC_show_PSti_common_m13(const REC_PSti_v10_m13 *ps);
void	REC_show_PSti_channels_m13(const ui1 *uids_start, si8 body_bytes, si8 need_bytes, si4 n_channels, si4 source_config);
void	REC_show_PSti_float_m13(const si1 *label, sf4 value, const si1 *units);




//*************************************************************************************//
//****************   Record structure layouts (compile-time verified)   **************//
//*************************************************************************************//
// alignment assertions:
// a construction error - or a compiler with different packing - fails the BUILD at the exact
// field, at zero runtime cost

// Sgmt
LAYOUT_SIZE_m13(REC_Sgmt_v10_m13, REC_Sgmt_v10_BYTES_m13);
LAYOUT_SIZE_m13(REC_Sgmt_v11_m13, REC_Sgmt_v11_BYTES_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, end_time, REC_Sgmt_v10_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, start_idx, REC_Sgmt_v10_START_IDX_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, end_idx, REC_Sgmt_v10_END_IDX_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, seg_UID, REC_Sgmt_v10_SEG_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, seg_num, REC_Sgmt_v10_SEG_NUM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, acq_chan_num, REC_Sgmt_v10_ACQ_CHAN_NUM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v10_m13, rate, REC_Sgmt_v10_RATE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v11_m13, end_time, REC_Sgmt_v11_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v11_m13, start_idx, REC_Sgmt_v11_START_IDX_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v11_m13, end_idx, REC_Sgmt_v11_END_IDX_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v11_m13, seg_num, REC_Sgmt_v11_SEG_NUM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Sgmt_v11_m13, rate, REC_Sgmt_v11_RATE_OFFSET_m13);

// Stat
LAYOUT_SIZE_m13(REC_Stat_v10_m13, REC_Stat_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, minimum, REC_Stat_v10_MINIMUM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, maximum, REC_Stat_v10_MAXIMUM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, mean, REC_Stat_v10_MEAN_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, median, REC_Stat_v10_MEDIAN_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, mode, REC_Stat_v10_MODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, variance, REC_Stat_v10_VARIANCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, skewness, REC_Stat_v10_SKEWNESS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Stat_v10_m13, kurtosis, REC_Stat_v10_KURTOSIS_OFFSET_m13);

// NSig
LAYOUT_SIZE_m13(REC_NSig_v10_m13, REC_NSig_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_NSig_v10_m13, signature_algorithm, REC_NSig_v10_SIGNATURE_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NSig_v10_m13, key_handle, REC_NSig_v10_KEY_HANDLE_OFFSET_m13);

// Note
LAYOUT_SIZE_m13(REC_Note_v11_m13, REC_Note_v11_BYTES_m13);
LAYOUT_FIELD_m13(REC_Note_v11_m13, end_time, REC_Note_v11_END_TIME_OFFSET_m13);
LAYOUT_SIZE_m13(REC_Note_v12_m13, REC_Note_v12_BYTES_m13);
LAYOUT_FIELD_m13(REC_Note_v12_m13, digest, REC_Note_v12_DIGEST_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Note_v12_m13, end_time, REC_Note_v12_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Note_v12_m13, signator, REC_Note_v12_SIGNATOR_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Note_v12_m13, role, REC_Note_v12_ROLE_OFFSET_m13);
LAYOUT_ASSERT_m13(REC_Note_v12_DIGEST_BYTES_m13 == SHA_HASH_BYTES_m13, "a Note 1.2 seal is a SHA-256 digest");

// EDFA
LAYOUT_SIZE_m13(REC_EDFA_v10_m13, REC_EDFA_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_EDFA_v10_m13, duration, REC_EDFA_v10_DURATION_OFFSET_m13);

// Clos
LAYOUT_SIZE_m13(REC_Clos_v10_m13, REC_Clos_v10_BYTES_m13);
LAYOUT_SIZE_m13(REC_Clos_v10_ENTRY_m13, REC_Clos_v10_ENTRY_BYTES_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_m13, session_UID, REC_Clos_v10_SESSION_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_m13, number_of_files, REC_Clos_v10_NUMBER_OF_FILES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_m13, signature_algorithm, REC_Clos_v10_SIGNATURE_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_m13, previous_digest, REC_Clos_v10_PREVIOUS_DIGEST_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_m13, key_handle, REC_Clos_v10_KEY_HANDLE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_ENTRY_m13, channel_UID, REC_Clos_v10_ENTRY_CHANNEL_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_ENTRY_m13, count, REC_Clos_v10_ENTRY_COUNT_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Clos_v10_ENTRY_m13, root, REC_Clos_v10_ENTRY_ROOT_OFFSET_m13);

// Perm
LAYOUT_SIZE_m13(REC_Perm_v10_m13, REC_Perm_v10_BYTES_m13);
LAYOUT_SIZE_m13(REC_Perm_v10_ENTRY_m13, REC_Perm_v10_ENTRY_BYTES_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, number_of_entries, REC_Perm_v10_NUMBER_OF_ENTRIES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, contact_not_permitted, REC_Perm_v10_CONTACT_NOT_PERMITTED_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, previous_digest, REC_Perm_v10_PREVIOUS_DIGEST_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, key_handle, REC_Perm_v10_KEY_HANDLE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, policy_reference, REC_Perm_v10_POLICY_REFERENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, consent_reference, REC_Perm_v10_CONSENT_REFERENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, author_reference, REC_Perm_v10_AUTHOR_REFERENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, author_role, REC_Perm_v10_AUTHOR_ROLE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_m13, source_policy_digest, REC_Perm_v10_SOURCE_POLICY_DIGEST_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_ENTRY_m13, handling, REC_Perm_v10_ENTRY_HANDLING_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_ENTRY_m13, permitted, REC_Perm_v10_ENTRY_PERMITTED_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_ENTRY_m13, data_scope, REC_Perm_v10_ENTRY_DATA_SCOPE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_ENTRY_m13, expiry, REC_Perm_v10_ENTRY_EXPIRY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Perm_v10_ENTRY_m13, description, REC_Perm_v10_ENTRY_DESCRIPTION_OFFSET_m13);

// Seiz
LAYOUT_SIZE_m13(REC_Seiz_v10_m13, REC_Seiz_v10_BYTES_m13);
LAYOUT_SIZE_m13(REC_Seiz_v10_CHANNEL_m13, REC_Seiz_v10_CHANNEL_BYTES_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, latest_offset_time, REC_Seiz_v10_LATEST_OFFSET_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, number_of_channels, REC_Seiz_v10_NUMBER_OF_CHANNELS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, onset_code, REC_Seiz_v10_ONSET_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, marker_name_1, REC_Seiz_v10_MARKER_NAME_1_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, marker_name_2, REC_Seiz_v10_MARKER_NAME_2_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_m13, annotation, REC_Seiz_v10_ANNOTATION_OFFSET_m13);

// SyLg

// NlxP
LAYOUT_SIZE_m13(REC_NlxP_v10_m13, REC_NlxP_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, raw_port_value, REC_NlxP_v10_RAW_PORT_VALUE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, value, REC_NlxP_v10_VALUE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, subport, REC_NlxP_v10_SUBPORT_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, number_of_subports, REC_NlxP_v10_NUMBER_OF_SUBPORTS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, trigger_mode, REC_NlxP_v10_TRIGGER_MODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_NlxP_v10_m13, pad, REC_NlxP_v10_PAD_OFFSET_m13);

// Curs
LAYOUT_SIZE_m13(REC_Curs_v10_m13, REC_Curs_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_Curs_v10_m13, id_number, REC_Curs_v10_ID_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Curs_v10_m13, latency, REC_Curs_v10_LATENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Curs_v10_m13, value, REC_Curs_v10_VALUE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Curs_v10_m13, name, REC_Curs_v10_NAME_OFFSET_m13);

// Epoc
LAYOUT_SIZE_m13(REC_Epoc_v10_m13, REC_Epoc_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, end_time, REC_Epoc_v10_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, stage_code, REC_Epoc_v10_STAGE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, stage_probability, REC_Epoc_v10_STAGE_PROBABILITY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, flags, REC_Epoc_v10_FLAGS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, inputs, REC_Epoc_v10_INPUTS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Epoc_v10_m13, scorer_id, REC_Epoc_v10_SCORER_ID_OFFSET_m13);

// ESti
LAYOUT_SIZE_m13(REC_ESti_v10_m13, REC_ESti_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, amplitude, REC_ESti_v10_AMPLITUDE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, frequency, REC_ESti_v10_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, pulse_width, REC_ESti_v10_PULSE_WIDTH_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, amp_unit_code, REC_ESti_v10_AMP_UNIT_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, mode_code, REC_ESti_v10_MODE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, waveform, REC_ESti_v10_WAVEFORM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, anode, REC_ESti_v10_ANODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_ESti_v10_m13, cathode, REC_ESti_v10_CATHODE_OFFSET_m13);

// CSig
LAYOUT_SIZE_m13(REC_CSig_v10_m13, REC_CSig_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, target_file_UID, REC_CSig_v10_TARGET_FILE_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, digest_algorithm, REC_CSig_v10_DIGEST_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, signature_algorithm, REC_CSig_v10_SIGNATURE_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, digest_bytes, REC_CSig_v10_DIGEST_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, signature_bytes, REC_CSig_v10_SIGNATURE_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, public_key_bytes, REC_CSig_v10_PUBLIC_KEY_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, occasion, REC_CSig_v10_OCCASION_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v10_m13, pad, REC_CSig_v10_PAD_OFFSET_m13);
LAYOUT_SIZE_m13(REC_CSig_v11_m13, REC_CSig_v11_BYTES_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, target_file_UID, REC_CSig_v11_TARGET_FILE_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, digest_algorithm, REC_CSig_v11_DIGEST_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, signature_algorithm, REC_CSig_v11_SIGNATURE_ALGORITHM_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, digest_bytes, REC_CSig_v11_DIGEST_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, signature_bytes, REC_CSig_v11_SIGNATURE_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, public_key_bytes, REC_CSig_v11_PUBLIC_KEY_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, occasion, REC_CSig_v11_OCCASION_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, flags, REC_CSig_v11_FLAGS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, attest_time, REC_CSig_v11_ATTEST_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, sequence, REC_CSig_v11_SEQUENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, session_UID, REC_CSig_v11_SESSION_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, channel_UID, REC_CSig_v11_CHANNEL_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, segment_UID, REC_CSig_v11_SEGMENT_UID_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, target_type_code, REC_CSig_v11_TARGET_TYPE_CODE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, segment_number, REC_CSig_v11_SEGMENT_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, reference, REC_CSig_v11_REFERENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, identity_digest, REC_CSig_v11_IDENTITY_DIGEST_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, key_handle, REC_CSig_v11_KEY_HANDLE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, data_bytes, REC_CSig_v11_DATA_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, digest_head_bytes, REC_CSig_v11_DIGEST_HEAD_BYTES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, pad, REC_CSig_v11_PAD_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSig_v11_m13, reserved, REC_CSig_v11_RESERVED_OFFSET_m13);

// CSti
LAYOUT_SIZE_m13(REC_CSti_v10_m13, REC_CSti_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_CSti_v10_m13, stimulus_duration, REC_CSti_v10_STIMULUS_DURATION_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSti_v10_m13, task_type, REC_CSti_v10_TASK_TYPE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSti_v10_m13, stimulus_type, REC_CSti_v10_STIMULUS_TYPE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_CSti_v10_m13, patient_response, REC_CSti_v10_PATIENT_RESPONSE_OFFSET_m13);

// HFOc
LAYOUT_SIZE_m13(REC_HFOc_v11_m13, REC_HFOc_v11_BYTES_m13);
LAYOUT_SIZE_m13(REC_HFOc_v12_m13, REC_HFOc_v12_BYTES_m13);
LAYOUT_SIZE_m13(REC_HFOc_v13_m13, REC_HFOc_v13_BYTES_m13);
LAYOUT_FIELD_m13(REC_HFOc_v11_m13, end_time, REC_HFOc_v11_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v11_m13, start_frequency, REC_HFOc_v11_START_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v11_m13, end_frequency, REC_HFOc_v11_END_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, end_time, REC_HFOc_v12_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, start_frequency, REC_HFOc_v12_START_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, end_frequency, REC_HFOc_v12_END_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, end_time, REC_HFOc_v13_END_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, start_frequency, REC_HFOc_v13_START_FREQUENCY_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, end_frequency, REC_HFOc_v13_END_FREQUENCY_OFFSET_m13);
// Seiz channel substructure (offsets are substructure-relative)
LAYOUT_FIELD_m13(REC_Seiz_v10_CHANNEL_m13, name, REC_Seiz_v10_CHANNEL_NAME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_CHANNEL_m13, onset_time, REC_Seiz_v10_CHANNEL_ONSET_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_CHANNEL_m13, offset_time, REC_Seiz_v10_CHANNEL_OFFSET_TIME_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_CHANNEL_m13, segment_number, REC_Seiz_v10_CHANNEL_SEGMENT_NUMBER_OFFSET_m13);
LAYOUT_FIELD_m13(REC_Seiz_v10_CHANNEL_m13, pad, REC_Seiz_v10_CHANNEL_PAD_OFFSET_m13);

// HFOc v1.2 / v1.3 band arrays
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, start_times, REC_HFOc_v12_START_TIMES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, end_times, REC_HFOc_v12_END_TIMES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v12_m13, combinations, REC_HFOc_v12_COMBINATIONS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, start_times, REC_HFOc_v13_START_TIMES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, end_times, REC_HFOc_v13_END_TIMES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, combinations, REC_HFOc_v13_COMBINATIONS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, amplitudes, REC_HFOc_v13_AMPLITUDES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, frequency_dominances, REC_HFOc_v13_FREQUENCY_DOMINANCES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, products, REC_HFOc_v13_PRODUCTS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_HFOc_v13_m13, cycles, REC_HFOc_v13_CYCLES_OFFSET_m13);

// PSti
LAYOUT_SIZE_m13(REC_PSti_v10_m13, REC_PSti_v10_BYTES_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, output_lines, REC_PSti_v10_OUTPUT_LINES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, band_lo_hz, REC_PSti_v10_BAND_LO_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, band_hi_hz, REC_PSti_v10_BAND_HI_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, target_deg, REC_PSti_v10_TARGET_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, actual_deg, REC_PSti_v10_ACTUAL_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, frequency_hz, REC_PSti_v10_FREQUENCY_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, source_config, REC_PSti_v10_SOURCE_CONFIG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, n_channels, REC_PSti_v10_N_CHANNELS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, output_type, REC_PSti_v10_OUTPUT_TYPE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, duration_s, REC_PSti_v10_DURATION_S_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v10_m13, pad, REC_PSti_v10_PAD_OFFSET_m13);
LAYOUT_SIZE_m13(REC_PSti_v11_m13, REC_PSti_v11_BYTES_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, output_lines, REC_PSti_v11_OUTPUT_LINES_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, band_lo_hz, REC_PSti_v11_BAND_LO_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, band_hi_hz, REC_PSti_v11_BAND_HI_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, target_deg, REC_PSti_v11_TARGET_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, actual_deg, REC_PSti_v11_ACTUAL_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, frequency_hz, REC_PSti_v11_FREQUENCY_HZ_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, source_config, REC_PSti_v11_SOURCE_CONFIG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, n_channels, REC_PSti_v11_N_CHANNELS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, output_type, REC_PSti_v11_OUTPUT_TYPE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, duration_s, REC_PSti_v11_DURATION_S_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, pad, REC_PSti_v11_PAD_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, horizon_us, REC_PSti_v11_HORIZON_US_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, predicted_deg, REC_PSti_v11_PREDICTED_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, amplitude_uv, REC_PSti_v11_AMPLITUDE_UV_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, confidence, REC_PSti_v11_CONFIDENCE_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, threshold, REC_PSti_v11_THRESHOLD_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, floor_uv, REC_PSti_v11_FLOOR_UV_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, agree_deg, REC_PSti_v11_AGREE_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, fir_err_deg, REC_PSti_v11_FIR_ERR_DEG_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, flags, REC_PSti_v11_FLAGS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, fir_refits, REC_PSti_v11_FIR_REFITS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, conf_refits, REC_PSti_v11_CONF_REFITS_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, period_cv, REC_PSti_v11_PERIOD_CV_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, bg_excess_db, REC_PSti_v11_BG_EXCESS_DB_OFFSET_m13);
LAYOUT_FIELD_m13(REC_PSti_v11_m13, ekg_coherence, REC_PSti_v11_EKG_COHERENCE_OFFSET_m13);
LAYOUT_ASSERT_m13(REC_PSti_v10_BYTES_m13 % REC_BODY_ALIGNMENT_BYTES_m13 == 0 && REC_PSti_v11_BYTES_m13 % REC_BODY_ALIGNMENT_BYTES_m13 == 0, "PSti channel UIDs (ui8) follow the fixed part: it must be 8-byte aligned");


// Types that use record structures (from medlib_m13.c: phase 3 C)
typedef struct {
	si1			path[PATH_BYTES_m13];
	si1			level_dir[PATH_BYTES_m13];  // its attestations' level
	si8			header_offset;  // 0, or a video data file's footer
	UH_m13			old_uh;  // as found
	UH_m13			new_uh;  // as it will be (the same when it keeps its name: already renamed, or signed with no key)
	tern			video;  // a video data footer: no ordinary group's (rewritten through the bracket, one clip at a time)
	tern			valid;  // a MED 1.1 header of its type (the header recovery collects the others too)
	tern			written;
	si4			group;  // its parity group (-1: none)
	tern			csig_r;
	REC_CSig_FOUND_m13	csig;
} RENAME_ENTRY_m13;

typedef struct {
	si1		par_path[PATH_BYTES_m13];
	ui1		range[UH_BYTES_m13];  // the parity's [0, UH_BYTES_m13): the xor of its members' new headers
	si4		n_entries;
	tern		qualifies;  // its range is written first
	tern		range_ok;  // ... & it was
	FILE_m13	*lock_fp;
} RENAME_GROUP_m13;

typedef struct {
	RENAME_ENTRY_m13	*entries;
	si4			n_entries, entries_alloc;
	si4			probe;  // the walk's trigger (its last entry; -1: none): rewritten after every group without it is made fresh
	RENAME_GROUP_m13	*groups;
	si4			n_groups, groups_alloc;
} RENAME_PLAN_m13;

typedef struct {
	REC_SLOT_m13	slot;		// where the stub sits: data offset, index offset, exact reserved length
	crc4		crc_snap;	// CRC1: uh->body_CRC as it stood BEFORE the stub was appended (the PREFIX).
				// no tail field: after the reserve uh->body_CRC is the tail; its length comes from the file length
	si8		start_time;	// as reserved (oUTC) - the settle reuses it, never recomputes
	si8		start_idx;	// as reserved
	sf8		rate;		// as reserved
	si4		seg_num;	// as reserved
	si1		enc_level;	// as reserved
	si1		desc[METADATA_SEGMENT_DESCRIPTION_BYTES_m13];	// a COPY: wi->plan.desc is rewritten by the next publish
	tern		has_desc;	// a description was given at the reserve (the settle passes NULL for none, exactly as the reserve did)
	tern		open;		// a stub is reserved & not yet settled (UNKNOWN/FALSE => nothing to settle)
} WRT_Sgmt_RSV_m13;

typedef struct {
	si1			name[NAME_BYTES_m13];
	METADATA_m13		metadata;	// merged channel template (session defaults + override)
	WRT_OPTIONS_m13	options;	// channel options (override or session copy)
	sf8			fs;		// sampling frequency (input rate; decimation not yet implemented)
	ui4			block_samples;		// the CURRENT block's output samples (the block grid: WRT_block_next_m13())
	ui4			target_block_samples;	// the largest full block in output samples (buffer sizing)
	si8			block_in_samples;	// a full block in INPUT samples
	sf8			block_out_span;		// block_in_samples in output samples (fractional when decimating)
	sf8			block_carry;		// the grid's output-domain remainder at the current block's start (in (-1, 0])
	ui4			initial_block_samples;	// phase stagger, in INPUT samples: first-block target after any session-wide
						// block phase (0 = no stagger: blocks fire as they fill); set by WRT_spread_block_phases_m13() or the app
						// every channel accumulates output in an si4 magic ring; the encoder reads its block as a linear window (zero copy)
	WRT_RING_m13		out_ring;
	si8			out_ingest_idx;	// absolute si4 samples accumulated
	si8			encoded_idx;	// absolute si4 samples encoded (pending == out_ingest - encoded)
	si8			anchor_time;	// oUTC start of current continuous run
	si8			anchor_out_idx;	// absolute out_ingest_idx AT anchor: output samples since anchor == out_ingest_idx -
					// anchor_out_idx (times derive from these, no rounding drift); written only at anchor events, so nothing is shared
	si8			in_anchor_idx;	// chain channels: absolute ingest_idx at anchor - the INPUT-domain time base
					// chain output trails input by the stage lags: expected-time checks must use ingest progress, not emitted samples
	WRT_TL_m13		*tl;		// own data timeline, lazily allocated by first timed feed
					// NULL / count 0 => the session's ring, else the anchor grid). Owned by the feeding thread.
	si8			tl_spacing;	// input samples between published non-break pairs: max(block_in / 256, in_fs / 64)
	si8			seg_samples;	// samples WRITTEN this segment (next block's start_samp_num)
	si8			seg_blocks;
	ui8			ns_n[TS_METADATA_NOISE_SCORE_BYTES_m13], ns_s1[TS_METADATA_NOISE_SCORE_BYTES_m13], ns_s2[TS_METADATA_NOISE_SCORE_BYTES_m13];  // this segment's scored samples, sum(n x), sum(n x^2) per noise score
	si8			contig_blocks, contig_block_bytes, contig_samples;
	si8			discontinuities;
	tern			pending_discont;
	si8			mark_fed_idx;	// fed edge at the last gap mark (0: none) & last sample time fed before it
	si8			mark_last_otc;	//   moves the next sample's time to the gap's end with nothing fed (WRT_fed_last_chan_m13())
	tern			has_data;
	tern			dropping;	// preview: this channel's terminal drops output (flips at its cut for edge_T)
	tern			edge_done;	// this channel has flipped for the armed edge_T
	si8			edge_cut_idx;	// edge's cut, decided once when input covers edge_T, then frozen
	tern			edge_cut_frozen;
	si8			edge_first_time;	// first recorded sample's time, evaluated once at the channel's flip for edge_T
					// same map that placed the cut; consumed by the first recorded block (WRT_emit_block_m13); else NO_ENTRY
					// once only: the map moves under the servo, and re-evaluating put the first block 4-21 us off T
	si8			first_time;	// first block start (oUTC; SESSION scope)
	si8			end_time;	// end of last staged/written sample (oUTC; session scope)
	// segmenting: segment identity & bounds; closed segments are settled & freed, the slot re-initialized in place
	SEG_m13			*seg;		// current segment (segs[0] slot, re-initialized per segment)
	si8			sess_samples;	// cumulative samples emitted, session scope
	si8			seg_start_samp;	// this segment's absolute start sample (session_start_sample_number)
	si8			seg_first_time;	// first block start until the boundary stamps it; at roll/close = segment START
	si8			seg_end_time;	// last sample end until the boundary stamps it; at roll/close = segment END
	// per-channel roll: this channel's segment identity & its part of the boundary (wi->seg_num = latest opened segment)
	// cut index computed once when input covers T, then frozen; roll_done: seam taken; drained: boundary flushed the chain
	si4			seg_num;
	si8			seg_start_T;
	si8			roll_cut_idx;
	tern			roll_cut_frozen;
	tern			roll_done;
	tern			drained;
	tern			pcr_forced;	// this seam is a force (the settle job & the count record it)
	tern			pcr_posted;	// the seam's settle was posted to the housekeeping threads (its completion counts the member)
	si8			seg_next_start_time;	// next sample's corrected time, stored when the block before it was emitted
					// seg_end_time = this - 1, reused by the next segment so end(N) + 1 == start(N+1) exactly
					// decimation/filter chain: absolute-index cursors (anti-slip), plain si8 only while all stages run on one thread
					// distributor mode: ingest_idx & retain_from are _Atomic si8 (release/acquire); others plain
	tern			chain_active;	// ring path engaged (any filter stage, or decimation)
	WRT_RING_m13		ring;
	si8			ingest_idx;	// absolute input samples ingested (ring pos = idx % len)
	si8			avail_in_idx;	// stage availability bound: stages consume cells < this. Caller mode keeps it
					// == ingest_idx; pool workers bound it at unprocessed events so no stage reads across a continuity boundary
	si8			avail_out_idx;	// emit availability bound (== out_ingest_idx in caller mode; worker-bounded in pool mode)
	si8			retain_from;	// published lowest chain-ring index still needed (worker RELEASE_STOREs
					// pool mode: pool_state & the event mailbox are pool-mutex protected; dist_* mirror is distributor-private
	ui1			pool_state;	// IDLE / QUEUED / RUNNING
	si8			pool_enq_uutc;	// SCAFFOLD (WRT_VISIT_PROF): when the channel was queued
	tern			pool_held;	// a per-channel control op holds the channel: no worker runs it (WRT_chan_held_m13())
	ui4			req_flags;	// control requests waiting for the channel's next block (WRT_REQ_*_m13): set & taken under req_mutex
	ui8			req_codec;	// WRT_REQ_CODEC_m13's codec directive
	si8			req_codec_at;	// ... for the first block starting at/after this output index (staged when it was asked)
	si4			req_VDS_goal_attempts;	// WRT_REQ_VDS_ATTEMPTS_m13's cap (0: the library default)
	si8			req_VDS_at;	// ... for the first block starting at/after this output index
	si8			serviced_in_idx;// worker: chain input serviced through here (visit-pending check)
	si8			visit_thresh;	// enqueue when unserviced input reaches this (chain: ~100 ms; direct: a block)
	si4			n_events;	// pending boundary events (pool-mutex protected)
	si4			events_cap;	// ... their array's room: it doubles when full (a gap storm costs memory, never the recording)
	struct WRT_BND_EVENT_m13 {
		si8	at_in_idx;	// chain: boundary in INGEST domain (worker services/flushes to here first)
		si8	at_out_idx;	// direct: boundary in OUT-RING domain
		si8	new_time;	// oUTC anchor for the data after the boundary
		tern	time_read;	// TRUE: time read from a packet; FALSE: computed (a boundary the engine guessed)
	}			*events;
					// the merge decides on the incoming kind alone (a read time supersedes any), so this is a record, not an input
	si8			events_folded;	// boundary times replaced by a read one (telemetry)
	si8			dist_anchor_time;   // distributor's private time base (mirrors the worker's anchor)
	si8			dist_anchor_in_idx;
	tern			dist_anchored;
	// telemetry: worker-written, racy-read by the control/GUI thread (snapshot semantics)
	sf8			visit_cost_ewma_us;
	sf8			visit_cost_peak_us;
	si8			visit_count;
	ui1			last_line_noise_byte;	// last block's score byte, captured at encode (staging is memset after pack)
	ui4			last_noise_scores;	// last block's packed noise scores (byte i = score i); NO_ENTRY until scored
	si8			reset_at_idx;	// armed phase reset: continuity restarts at this absolute index
	// viewpoints (WRT_view_m13): published cursors & anchors, seqlock-guarded (view_gen odd while writing)
	si8			view_gen;	// seqlock generation (even == stable)
	si8			view_in_idx;	// == ingest_idx as published
	si8			view_lnf_idx;	// == lnf_finished_idx
	si8			view_aa_idx;	// == aa_finished_idx
	si8			view_out_idx;	// == avail_out_idx (out cells below this are complete)
	si8			view_anchor_time, view_anchor_in_idx, view_anchor_out_idx;
	// LNF stage (first in chain): sliding batch on the ring, central span written back in place, margin saved raw
	// margin = template context (~1 s) so outputs match a continuous run; cells behind lnf_finished_idx are filtered
	tern			lnf_active;
	si8			lnf_finished_idx;	// absolute: ring cells < this are filtered
	si8			lnf_start_idx;		// current continuity start (head semantics below it)
	si8			lnf_margin;		// template context samples
	si8			lnf_hop;		// steady-state central span
	si8			lnf_first_span;		// stagger: FIRST span of each continuity (uniform spread across
						// (channels staggered so 512 LNF batch storms do not fire in lockstep)
	si8			lnf_next_span;		// the next span to process (first_span at continuity start, hop after)
	sf8			*lnf_y, *lnf_fy;	// batch scratch
	// view taps (options.view_taps): min/max/sum bins per stage output ([0] LNF, [1] AA input, [2] OUT output)
	// folded by the stage as it writes; allocated by WRT_alloc_view_taps_m13() once every channel's lag is known
	sf4			*tap_min[3], *tap_max[3], *tap_sum[3];
	si8			tap_bin_samps, tap_out_bin_samps, tap_len;
	sf8			*lnf_save;		// raw trailing-margin save
	FILT_LN_CACHE_m13	lnf_cache;		// reusable LNF filters/buffers, designed once per channel
	si8			lnf_save_len;		// valid samples in lnf_save (< margin only just after head)
	ui1			lnf_score_byte;		// latest true score (deposited into noise_scores[0] per block)
	sf8			lnf_line_freq;
	// antialias stage: streaming zero-phase lowpass via FILT_filtfilt_head/mid/tail, chunked mid; 6-pole Butterworth
	// cutoff = decimation_freq / 3.5 samples-per-cycle, rolloff starting ~4 (an acquisition program's constants)
	tern			aa_active;
	FILTPS_m13		*aa_filtps;
	FILTFILT_DATA_m13	*aa_fd;
	tern			aa_headed;	// head consumed for this continuity
	si8			aa_head_len;	// FIXED head quantum (config constant): the head must be arrival-
					// chunking must not depend on visit/call boundaries, or outputs stop being deterministic
	si8			aa_fed_idx;	// cells consumed into the filter
	si8			aa_finished_idx;// zero-phase outputs written back through here
	sf8			*aa_out;	// head/mid/tail output scratch
	si8			aa_out_len;
	// terminal quantizer (options.amplitude_quantum): both paths, last step before the codec; FALSE keeps the si4 memcpy
	tern			quantizing;
	sf8			quantum_recip;	// 1.0 / options.amplitude_quantum (multiply, not divide - m12 did the same)
	si4			quantum_shift;	// log2(quantum) when it is an exact power of two, else 0 (float form).
					// measured on 20M samples: sign-corrected round+shift is 3.5x faster than the float form, identical results
	tern			decimating;
	tern			dec_phase_reset; // consumed-once: a discontinuity boundary starts with the NEXT call's data
					// (pending_discont is NOT usable here: it stays set until the first block EMITS)
	sf8			in_fs;		// input rate (cs->fs stays the OUTPUT rate: block sizing & recorded fs)
	sf8			dec_step;	// in_fs / out_fs
	sf8			next_out_in_idx; // ABSOLUTE input index of next output sample (fractional)
	WRT_Sgmt_RSV_m13	Sgmt_rsv;	// this channel's open Sgmt stub (channel-level record stream)
	_Atomic ui8		csig_seq;	// attestation seq (1-based per records file); atomic increment, never a scan
	ui1			**csig_park;	// signed records parked while the pair was busy; appended at next drain or close
	si4			n_csig_park, csig_park_cap;
	// pre-opened next segment (options.preopen_lead_secs): triple created ahead by a housekeeping thread
	// next_state: 0 none, 1 posted, 2 ready (hk_mutex), -1 failed (roll creates at boundary); stale triple is removed
	FPS_m13			*next_fps[3];	// metadata, data, indices - the order of the slot's pointers
	volatile si4		next_state;
	si4			next_seg_num;
	// lazy launch: the boundary never depends on the media: queued pre-open cancelled, triple built in memory & swapped
	// files are created by the first block write (WRT_launch_seg_io_m13) or the settle; same header values, written later
	tern			next_launched;	// the READY triple's files exist (a housekeeping pre-open) - else the swap sets launch_pending
	volatile tern		launch_pending;	// the slot's triple exists in memory only: the next block write (or the settle) creates the files
	// the slot's settled triple for attestations that read the slot (roll, close); written by settle, cleared by attest
	DGST_RESULT_m13		seg_dgst[3];
	tern			seg_dgst_ok[3];
	UH_m13			seg_uh[3];
	tern			seg_settle_ok;	// the slot's last settle: FALSE - it failed (its triple is never attested)
	ui8			channel_UID;	// channel UID in every file of the channel: set once when writing starts
} WRT_CHAN_m13;

typedef struct {
	si1		name[NAME_BYTES_m13];
	SEG_m13		*seg;		// current video segment
	ui4		file_num;	// last adopted file number (1-based)
	si8		seg_frames;	// present frames so far (file start frame = this)
	si8		seg_keyframes;
	si8		next_start_otc;	// derived start of the next file (contiguous mode)
	si8		first_otc, end_otc;
	tern		first_file_adopted;
	// walk facts for the metadata settle (from the first parseable file; maxima across all)
	sf8		frame_rate;
	ui4		h_pixels, v_pixels;
	tern		has_audio;
	si1		video_format[VID_METADATA_VIDEO_FORMAT_BYTES_m13];
	ui4		codec_config_bytes;
	ui1		codec_config[VID_METADATA_CODEC_CONFIG_MAX_BYTES_m13];
	si8		max_clip_frames, max_clip_bytes;
	sf8		max_clip_dur;
	si8		n_discont;
	si8		run_clips, run_frames, run_bytes;
	si8		max_contig_clips, max_contig_frames, max_contig_bytes;
	si8		last_file_bytes;  // last adopted file's UNPADDED container length (terminal vidx entry)
	si8		seg_start_frame;  // session-relative first frame of the current segment; advanced at each roll
	si8		seg_start_otc;	// segment start: floor on its files' start times; NO_ENTRY before first roll
	si8		n_start_floored;  // files whose reported start was below it (anchor offset is a jitter estimate)
	si8		max_floored_usecs;  // the largest such contradiction seen (telemetry: how far the estimate was reaching)
	tern		seg_first_file;	// TRUE until the segment's first file is adopted (first video is a discontinuity)
	ui1		display_transform;  // app-owned (WRT_set_vid_display_transform_m13()); NO_ENTRY until set
	ui1		color_range;	// app-owned (the stream may not say): WRT_set_vid_color_m13(); NO_ENTRY until set
	sf8		color_gains[3];	// ... the acquisition's display gains; NO_ENTRY until set
	si1		channel_description[METADATA_CHANNEL_DESCRIPTION_BYTES_m13];  // app-owned; empty until WRT_set_vid_channel_description_m13()
				// viewpoint & model, the thing no walk can know. Empty until WRT_set_vid_channel_description_m13().
	si1		**adopted;	// canonical paths of adopted files, in adoption order over the session
	si4		n_adopted;	// files adopted this session (file_num restarts at _n0001 per segment)
	si4		n_adopted_alloc;
	si4		seg_adopted_start;  // index into adopted[] of the current segment's first file
	WRT_Sgmt_RSV_m13	Sgmt_rsv;	// this channel's open Sgmt stub (reserve/settle), in frames
	_Atomic ui8		csig_seq;	// attestation seq (1-based per records file); atomic increment, never a scan
	ui1			**csig_park;	// signed records parked while the pair was busy; appended at next drain or close
	si4			n_csig_park, csig_park_cap;
	// video_roll == BY_CALLER: roll recorded by the time-series pass, performed by WRT_roll_video_channel_m13()
	// once the caller adopted the straddling file into the closing segment
	tern		roll_pending;
	tern		pcr_forced;				// the engine performed this roll itself (video bound / close): counted forced
	si8		pending_seg_start, pending_seg_end;	// the closed segment's session-tier span (the settle's arguments)
	si8		pending_vid_end;			// the closed segment's DATA end (the video Sgmt settle's end, as the roll computed it)
	si8		pending_next_start;			// the incoming segment's start (its Sgmt reserve)
	si4		pending_seg_num;			// the CLOSED segment's number (incoming = + 1)
	si1		pending_desc[METADATA_SEGMENT_DESCRIPTION_BYTES_m13];
	// bounded adoption: clips waiting for their bound (owned copies, in order) & counters, under vid_mutex
	// segment epoch: advanced by every video roll (rec_mutex held), re-checked by a landing's record step
	WRT_VID_PEND_m13	*pend;
	si4		n_pend, pend_alloc;
	WRT_VID_STATS_m13	stats;
	si4		seg_epoch;
	WRT_VID_TIMING_m13	timing;		// the camera's margins as the recorder measured them; vid_mutex once writing
	// lagged write for a live camera (WRT_set_vid_stream_m13()): queue (vq_mutex, a leaf), writer & state (mux_mutex)
	volatile tern		live;		// a writer exists (the first WRT_set_vid_stream_m13())
	WRT_SESS_m13		*ws;		// (the writer's argument)
	si4			idx;
	WRT_RING_m13		vq_ent, vq_buf;	// the ring pair: entries & payload bytes, in arrival order
	si8			vq_in, vq_out;	// entries enqueued / taken (monotonic: the queue is [vq_out, vq_in))
	si8			vq_bin, vq_bout;	// payload bytes, ditto
	tern			vq_after_drop;	// a full ring discarded entries: the next video entry is flagged
	si8			vq_frames_queued, vq_audio_queued, vq_dropped_full, vq_audio_dropped_full, vq_after_seal, vq_peak_bytes;	// the queue's counters (vq_mutex)
	si8			vq_release_lag_max, vq_belt_holds, vq_drain_timeouts;	// the writer's counters kept under vq_mutex (folded into the stats)
	pthread_mutex_t_m13	vq_mutex;
	pthread_cond_t_m13	vq_cond;
	pthread_t_m13		writer;
	tern			joined;
	pthread_mutex_t_m13	mux_mutex;	// the writer's: the routing & every write
	volatile tern		sealing, sealed;
	si8			seal_E, seal_wait_usecs, seal_t0;
	volatile tern		adopting_live;	// the writer is adopting its own file (WRT_vid_adopt_m13() refuses every other adoption on a live channel)
	ui8			last_v_pts;	// the caller's latest video (pts, t): the audio time derivation's anchor (the caller's thread)
	si8			last_v_t;
	si8			release_hwm, audio_hwm;	// the highest t released (a frame at or before it is not written)
	ui8			release_pts;	// the PTS of the last video frame taken (release_pts_have): ORDER - a frame at or behind it is late
	tern			release_pts_have;
	VID_MUX_m13		*mux;		// the open file (a temporary file in the session directory)
	si4			file_seq;	// vtmp_<camera>_<n>.mp4
	si4			file_epoch;	// seg_epoch when the file opened (a forced roll moved it: the file is set aside)
	si8			file_first_t;	// the file's first frame's time (the close's first_arrival)
	si8			file_open_edge;	// its opening edge (TIME_NO_ENTRY_m13: none)
	si8			next_open_edge;	// the next file's (a roll's T, a resume, the recording's start, a gap's end)
	si8			max_file_usecs;	// WRT_set_vid_file_policy_m13() (0: none)
	tern			recorded_prev;	// the previous released video frame was recorded
	si8			io_latched_until;	// monotonic usecs: no new file before (a write failed)
	VID_CUT_m13		cut;
	tern			cut_ready;
	WRT_VID_STREAM_m13	stream;		// the stream in force (its config & audio config: stream_bufs)
	ui1			*stream_bufs;
	ui1			*cam_sets;	// the camera's CURRENT parameter sets (seeded into new files)
	si8			cam_sets_bytes;
	ui1			*wbuf;		// the taken entry's payload
	si8			wbuf_cap;
	ui4			mux_codec;	// VID_MUX_CODEC_*_m13
	ui4			nominal_delta;	// ticks per frame (90 kHz)
	WRT_VID_LIVE_FILE_m13	*live_file;	// writer's open backend-2 file; under rec_mutex (engine backstop reads it)
	// segment's settled .vidx/.vmet for the attestation (written by WRT_settle_vid_seg_m13(), read & cleared by the attest)
	// live digests beside the adopted paths (same indices; set by the landing under rec_mutex, read by the roll's attest)
	DGST_RESULT_m13		seg_dgst[2];
	tern			seg_dgst_ok[2];
	UH_m13			seg_uh[2];
	DGST_RESULT_m13		*adopted_dgst;
	tern			*adopted_dgst_ok;
	si4			last_adopted_idx;	// WRT_vid_record_file_m13(): the entry it appended (-1: the list stayed short)
} WRT_VID_m13;

typedef struct {	// hangs off ws->chan_state_int
	WRT_VID_m13	*vids;		// video channel states (separate array: chans[] is the flexible member)
	si4		*packets_scratch;	// WRT_packets_m13 per-channel gather buffer
	si8		packets_scratch_len;
	// worker pool: K persistent workers over a channel ready-queue; one distributor thread (WRT_packets_m13) ingests
	// queue & channel pool_state under pool_mutex
	tern			start_failed;	// the start failed & was unwound: the session can only be closed
	tern			pool_active;
	tern			pool_stop;
	tern			pool_paused;	// quiesce barrier: workers finish current visits & idle
	si4			quiesce_depth;	// WRT_quiesced_m13() nesting (control thread): only the outermost drains & resumes
	tern			pool_error;	// any worker failed (session is dead; error stored)
	ui4			pool_boundary_op;	// != NONE: popped channels run it instead of a visit (workers paused, pool_mutex)
	si4			pool_n_workers;	// live worker count (== pool_target_workers once resizes settle)
	si4			pool_target_workers;	// resize target - workers with index >= target exit at their next loop top
	si4			pool_workers_cap;	// pool_jobs[] capacity (fixed at start: live workers hold pointers into it)
	si1			worker_affinity_str[64];	// persists for the jobs' affinity_str pointers (launch + resize)
	si1			(*worker_aff_strs)[16];	// per-worker affinity, one physical core; NULL/empty => worker_affinity_str
	si8			closed_seg_bytes;	// bytes in closed segments (current segment is measured live from open files)
	si4			pool_n_running;
	si4			pool_q_head;
	si4			pool_q_count;
	si4			*pool_q;	// ready-queue ring of channel indices (capacity n_chans)
	PROC_JOB_m13		*pool_jobs;	// workers as PROC jobs: named, registered, priority applied at spawn
	pthread_mutex_t_m13	pool_mutex;
	pthread_cond_t_m13	pool_cond;	// idle workers park here; signalled on queue, broadcast at resume/stop/shrink
	pthread_mutex_t_m13	req_mutex;	// the channels' control requests (a leaf; caller mode too)
	pthread_mutex_t_m13	meta_mutex;	// the segment metadata's section-2 totals: the emit updates them, a pre-open copies them
	pthread_mutex_t_m13	control_mutex;	// serializes control entry points; not on the data path
					// record writes are not control ops: see rec_mutex
	pthread_mutex_t_m13	vid_mutex;	// staged-clip queues & adoption counters: a leaf (taken inside rec_mutex)
	pthread_mutex_t_m13	rec_mutex;	// records are written when they happen, never waiting on data mechanics
	pthread_mutex_t_m13	csig_park_mutex;	// attestation park (push & detach only); never held together with rec_mutex
					// rec_mutex covers session record appends & session-level Sgmt reserve/settle: a record waits out a stub op, not a roll
					// records no longer take control_mutex: a roll held it 108 s at 512 channels over NAS, overflowing the UDP socket
					// LOCK ORDER: control_mutex -> rec_mutex (the roll takes both); a record write takes rec_mutex alone
	tern			rec_closed;	// set under rec_mutex when the close settles the session record files:
					// a late record from a still-live thread is refused, not written into a closed FPS
	const si1	*roll_new_desc;	// set before a WRT_POOL_BOUNDARY_SEG_FILES pass; read-only in the workers
	si8		roll_attest_time;  // roll's attestation event time (oUTC); closing segment's CSigs carry it
	si8		session_start_otc;
	si8		sess_first_otc;	// first block start of the whole session (set at first emit)
	si8		seg_start_time;	// segment true start (prev end + 1); NO_ENTRY before first roll
	volatile si8	pending_roll_time;	// armed planned boundary T (NO_ENTRY = unarmed); emit capped at its cut index
	// deferred rolls: every roll is a planned boundary at one time T shared by all channels; filter lag never shows
	// emission caps at T; the roll executes from the ingest path once every channel's output has crossed T
	tern		roll_deferred;	// library-owned pending roll; close/flush/mark/backpressure complete it
	tern		roll_auto;	// AUTO planner's pending roll: T = start + interval; flush/mark may drop it
	tern		roll_T_supplied;  // T is the caller's (at_time): a channel whose pipeline is EMPTY is complete for it -
					// (caller asserts no sample below T can still arrive; library T: complete only when output has crossed T)
	tern		roll_desc_set;	// the description given with the pending roll (applies to the NEW segment)
	si1		roll_desc[METADATA_SEGMENT_DESCRIPTION_BYTES_m13];
	// preview: engine ingests & runs every stage but the terminal drops output instead of emitting blocks
	// either transition is a planned boundary at T: every channel flips at its cut, so recording starts on one sample
	tern		previewing;	// session mode: TRUE == dropping (set by WRT_set_preview_m13; channels follow at their cuts)
	si8		edge_T;		// armed transition time (TIME_NO_ENTRY_m13: none pending)
	tern		edge_to_preview;// the mode the channels flip TO at edge_T
	si4		edge_pending;	// channels that have not flipped yet (pool-mutex protected); 0 clears edge_T
	tern		gap_marked;	// a gap mark since the last feed: that feed's first packet is the declared gap (WRT_packets_pool_split_m13())
	WRT_HELD_REC_m13 *held_recs;	// records of ANY tier timed >= T that arrived while the roll was pending: BUILT on arrival
	si4		n_held_recs;	// appended at the roll: SSR into incoming pair, others after their Sgmt stubs
	si4		held_recs_cap;	// record list (record_lag_s != 0): written by list thread, roll or close
	tern		held_roll_busy;	// roll's session step has the streams between settle & reserve; list thread waits
	tern		rec_list_active;	// the record list's thread runs
	tern		rec_list_stop;		// (under rec_mutex)
	pthread_cond_t_m13	rec_list_cond;	// the thread waits here on rec_mutex: its tick, its stop
	PROC_JOB_m13	rec_list_job;
	isem_t_m13	rec_reg;	// registered records in flight (WRT_record_register_m13()): a flush owns it & waits for the count to drain
	tern		rec_reg_closed;	// (atomic) the close has shut the records: no flush waits for a registration any more
	si8		rto;		// subtracted from caller times in UUTC mode (0 in OUTC mode)
	tern		outc_mode;
	si4		seg_num;	// current segment number (1-based)
	// data timeline: (input index, corrected time) pairs, one per app feed; output times derive from the newest pair
	// single writer (control lock), lock-free readers: entries stored before the count publishes; no pairs: anchor grid
	WRT_TL_m13	tl;				// session ring, allocated by the first pool publication
	si8		in_count_total;			// input samples ingested by pool feeds (pair.in domain)
	// per-channel roll: session-tier sample numbers are in the recorded domain: feed count less what the edges dropped
	// (preview before Record & pause..resume stretches), accounted at each edge's arm (WRT_set_preview_m13())
	si8		sess_dropped_total;		// fed but not recorded (acquisition samples)
	si8		sess_pause_fed;			// the feed's count at the last preview edge (SAMPLE_NUMBER_NO_ENTRY_m13: recording)
	si8		sess_edge_T;			// pending preview/record edge not yet crossed by the feed (NO_ENTRY: none)
	tern		sess_edge_on;			// that edge's direction (TRUE: into preview)
	si4		sess_chan;			// caller mode: session-index channel: highest rate (ties: lowest index)
						// its seam runs the session-tier step; its recorded count is the session Sgmt's sample number; -1 in pool mode
	tern		feed_time_armed;		// WRT_feed_time_m13() called; consumed by the next pool feed (calloc'd 0 == not armed)
	si8		feed_time;
	// packet times by input index: sole time source in pool mode if packet_time_offset >= 0 (caller mode untouched)
	// single writer (control lock): stamps stored, then count released; a boundary is one packet index, its stamp its time
	struct {
		si8		*t;		// the stamps: a ring of len entries (a power of two)
		si8		len;
		volatile si8	count;		// stamps published: indices [count - len, count) are readable
		si8		period;		// one acquisition period (us, rounded): the one permitted extrapolation, past the last packet
		sf8		fs;
		tern		warned;		// a read below the retained window was clamped (said once)
		volatile si8	decided;	// stamps whose boundary decisions are made; WRT_data_frontier_m13() reads it
	} pt;
	si8		sess_edge_in_idx;		// pending edge's packet index (-1: feed has not reached it)
						// channel's edge cut is arithmetic from it; the edge's time is its stamp
	WRT_Sgmt_RSV_m13 Sgmt_rsv;	// the SESSION-level record stream's open Sgmt stub (channels carry their own)
	tern		sgmt1_reserved;	// segment 1 Sgmt stubs reserved by the untimed-first-feed fallback (pool path)
				// timed path reserves inside WRT_stamp_true_start_m13(), guarded by sess_first_otc)
	tern		ssr_any_kept;	// some SSR pair held a record: else the empty .ssr dir is removed at close
				// empty .ssr directory is removed at close (see WRT_prune_ssr_pair_m13())
	tern		ssr_settled;	// SSR: the CURRENT segment's pair has had its terminal Term index written & been
				// per-tier, for close idempotence only (admission is rec_closed's); cleared once new pair is live
				// housekeeping: low-priority threads for the roll's file work (pre-open, settle/close): boundary = pointer swap
				// exists only while options.preopen_lead_secs > 0; hk_mutex guards the queue & the channels' next_state
	PROC_JOB_m13		*hk_jobs;	// the threads (housekeeping_threads of them)
	si8			confirm_next_uutc;	// confirmed writes: when a feed next posts a WRT_HK_CONFIRM_m13 job
	tern			confirm_posted;		// ... one is queued or running (no other is posted)
	si4			hk_n_threads;
	tern			hk_active;
	volatile tern		hk_stop;
	pthread_mutex_t_m13	hk_mutex;
	struct WRT_HK_JOB_m13	*hk_q;		// FIFO; capacity 3 x n_chans (pre-open, settle, requeued attestation each)
	si4			hk_q_head, hk_q_count, hk_q_cap;
	volatile si4		hk_running;	// jobs being executed right now
	si4			hk_preopen_seg;	// the segment number the last pre-open pass was posted for (idempotence)
	si4			hk_slow_settle_ms;	// TEST SCAFFOLD (WRT_HK_SLOW_SETTLE_MS): each deferred settle naps this long first (0 in production)
	si4			hk_slow_preopen_ms;	// test scaffold (WRT_HK_SLOW_PREOPEN_MS): each pre-open naps first; 0 in production
	si4			hk_settle_left[WRT_HK_SETTLE_RING_m13];	// deferred settles still queued/running for segment N, at N % ring
	tern			hk_parity_armed[WRT_HK_SETTLE_RING_m13];	// the roll found settles in flight: the LAST one builds the parity
	si4			hk_video_left[WRT_HK_SETTLE_RING_m13];	// video rolls not yet performed for segment N; its parity waits
	tern			hk_parity_video_wait[WRT_HK_SETTLE_RING_m13];	// settles done & build waits on video rolls: the last video roll launches it
	// parity accumulators: one per class per segment, made before members open, last release writes parity
	// under WRT_accum_mutex_m13; video (camera, segment) ones are made lazily by a segment's first landed clip
	// release waits for landings in flight; a residual class invalidates every camera's accumulator of the segment
	struct { si4 seg_num; ui4 class_flag; PRTY_ACCUM_m13 *acc; si4 vid_idx; si4 in_flight; tern residual; tern warn_seen; }	accums[WRT_ACCUM_MAX_m13];
	si4			n_accums;
	tern			vid_accum_untracked;	// table full at a landing: every video data class is residual from then on
	ui4			parity_residual;	// classes whose accumulator could not write its parity (read-back build does)
	// timings (WRT_housekeeping_stats_m13; under hk_mutex): pre-open pass & settle passes by ring slot
	si8			hk_preopen_post_uutc, hk_preopen_done_uutc;
	si4			hk_preopen_n_posted, hk_preopen_n_done, hk_preopen_n_failed;
	tern			hk_preopen_posting;	// the pass is still being posted: a fast completion must not mark it done early
	tern			hk_settle_posting;	// the roll's boundary pass is still posting settles (same reason; one roll at a time)
	si8			hk_settle_post_uutc[WRT_HK_SETTLE_RING_m13], hk_settle_done_uutc[WRT_HK_SETTLE_RING_m13];
	si4			hk_settle_n[WRT_HK_SETTLE_RING_m13];
	si4			hk_settle_seg[WRT_HK_SETTLE_RING_m13];	// per-channel roll: the segment the slot is timing (the ring reuses slots)
	si4			hk_settle_last_seg;	// the last segment whose settle pass completed
	// boundary never cut short: executes once every channel's input has reached it (see WRT_packets_pool_m13)
	// the plan: one boundary at a time (second refused until all members roll); completion ring & counter
	struct {
		// lock-free head: ACQUIRE_LOAD_m13() readers (workers, roll gate, video writers); RELEASE_STORE_m13() writes only
		// a plain write races with those loads; readers test active first; a plan is published only when none is active
		tern		active;		// published & not complete
		si8		T;		// the boundary (oUTC)
		si8		in_idx;		// boundary packet index in the feed domain (-1: feed has not reached it)
					// (a "now" boundary is the next packet to be fed); channel cuts are WRT_pt_cut_m13(cs, in_idx)
		volatile tern	T_final;	// T == pt.t[in_idx]: packet landed, its stamp is the boundary at every tier
		si4		seg_num;	// the CLOSING segment (THE RESET STARTS HERE)
		si1		desc[METADATA_SEGMENT_DESCRIPTION_BYTES_m13];	// the incoming segment's description
		tern		supplied;	// T was the caller's (a converter: an empty pipeline completes a channel)
		tern		discontinuous;	// a pause/gap boundary: channels drain & cut at their staged end
		volatile si4	left;		// members (ts + video) that have not rolled (pool_mutex)
		tern		session_done;	// the session-tier step (the feed crossed T) ran
		tern		completing;	// completion claimed (pool_mutex) by the last member or the session step
		si8		sess_idx_at_T;	// the session's (acquisition-rate) sample index at T - the session Sgmt's indices
		si8		published_uutc;
		si4		n_forced, n_failed;
		si8		first_done_uutc, last_done_uutc;
		si8		closed_bytes;
	} plan;
	WRT_SEG_INFO_m13	seg_info[WRT_HK_SETTLE_RING_m13];	// by seg_num % ring
	volatile si4		segments_complete;	// the highest complete segment (RELEASE_STORE; the app ACQUIRE_LOADs)
	si8			app_armed_T;		// the app's WRT_arm_segment_m13() boundary (TIME_NO_ENTRY: none)
	si8			last_roll_T;		// the boundary the last executed roll cut at
	si8			*dist_fed;		// the distributor's per-channel count of this batch's packets fed (round robin over stalled channels)
	si4			hk_close_left;		// jobs of the current close phase still queued/running (progress count)
	si4			hk_close_failed;	// ... & how many of them failed (the close finishes the rest, then returns FALSE)
	// the hold: jobs posted while the roll body runs are held & released at its end (pre-opens never go out during a roll)
	// measured: deferred settles started at once queued the roll body's round trips behind them for 25 s at 496 channels
	tern			hk_hold;
	struct WRT_HK_JOB_m13	*hk_held;	// capacity hk_q_cap (the queue's), under hk_mutex
	si4			hk_held_count;
	// SSR pair pre-opened: the incoming segmented-session-record pair, created by a housekeeping thread
	// & swapped in by the roll; the outgoing pair's settle + prune + free go to a housekeeping job (WRT_HK_SETTLE_SSR_m13)
	FPS_m13			*ssr_next[2];	// [0] record data, [1] record indices
	si4			ssr_next_state;	// WRT_HK_NEXT_* (under hk_mutex)
	si4			ssr_next_seg_num;
	_Atomic si8		video_bytes;	// the session's video bytes as written: every video file's growth
	// attestation counters (WRT_CSIG_STATS_m13), atomic: updated from roll, pool & housekeeping threads
	_Atomic si8		csigs_written, csigs_streamed, csigs_reread, csigs_failed, csigs_parked, csigs_drained, csig_park_now, csig_park_peak, csigs_dropped;
	_Atomic tern		csig_idle_draining;	// a housekeeping thread is landing the parked attestations (WRT_csig_park_drain_idle_m13()): one at a time
	si8			csig_idle_drain_uutc;	// that drain's last attempt (written by the thread holding csig_idle_draining)
	tern			csig_force_park;	// TEST SCAFFOLD (WRT_CSIG_FORCE_PARK): every attestation parks, as if its record pair were busy
	// edge log: preview/record edges for live video record routing; appended provisional, final at the feed's crossing
	// a writer releases a frame only below the decided frontier, where every edge is final; ring (frames < 60 s old)
	struct { si8 T; tern to_preview; volatile tern final; }	vedge[WRT_VEDGE_RING_m13];
	volatile si4		n_vedge;
	// feed gap log: stretches the packets' stamps skip beyond the discontinuity tolerance: video inside is NOT recorded
	// stored before pt.decided passes them
	struct { si8 start, end; }	vgap[WRT_VGAP_RING_m13];
	volatile si4		n_vgap;
	pthread_mutex_t_m13	seal_mutex;	// the sealed list (channel pairs close on housekeeping threads)
	REC_Clos_v10_ENTRY_m13	*sealed;	// records files below the session sealed by it: the close record's entries
	si4			n_sealed, sealed_alloc;
	WRT_CHAN_m13	chans[];
} WRT_INT_m13;

// Prototypes (library internal)
tern	G_rename_apply_m13(RENAME_PLAN_m13 *plan, si8 record_time);
tern	G_rename_collect_m13(RENAME_PLAN_m13 *plan, const si1 *path, const si1 *fs_name, const si1 *uh_name);
void	G_rename_finish_m13(RENAME_PLAN_m13 *plan, si4 j);
void	G_rename_free_m13(RENAME_PLAN_m13 *plan);
tern	G_rename_groups_m13(RENAME_PLAN_m13 *plan, tern qualify);
tern	G_rename_range_m13(RENAME_PLAN_m13 *plan, si4 j);
tern	G_rename_write_m13(RENAME_ENTRY_m13 *e, tern untracked, si8 record_time);
tern	PRTY_recover_collect_m13(RENAME_PLAN_m13 *plan, const si1 *dir);
tern	WRT_aa_process_m13(WRT_CHAN_m13 *cs, tern flush);
tern	WRT_append_CSig_record_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, const ui1 *rec, tern streamed, WRT_INT_m13 *wi);
void	WRT_apply_requests_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, CPS_m13 *cps);
void	WRT_block_done_m13(WRT_CHAN_m13 *cs, ui4 n);
void	WRT_block_next_m13(WRT_CHAN_m13 *cs, sf8 span_out);
void	WRT_block_rearm_m13(WRT_CHAN_m13 *cs);
sf8	WRT_block_span_out_m13(WRT_CHAN_m13 *cs, si8 n_in);
si8	WRT_build_CSig_record_m13(FPS_m13 *rd_fps, si8 record_time, const si1 *target, ui1 occasion, const UH_m13 *uh, const DGST_RESULT_m13 *dgst, _Atomic ui8 *seq_counter, WRT_INT_m13 *wi, ui1 *rec);
si8	WRT_chain_drain_m13(WRT_CHAN_m13 *cs);
si8	WRT_chain_retain_m13(WRT_CHAN_m13 *cs);
tern	WRT_chan_complete_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 T, tern supplied, tern drained);
si8	WRT_chan_in_idx_m13(WRT_CHAN_m13 *cs);
WRT_TL_m13	*WRT_chan_tl_m13(WRT_INT_m13 *wi, WRT_CHAN_m13 *cs, si8 *cnt);
tern	WRT_chan_tl_publish_m13(WRT_CHAN_m13 *cs, si8 t, ui1 brk);
tern	WRT_codec_flip_m13(WRT_CHAN_m13 *cs, CPS_m13 *cps, ui8 codec);
tern	WRT_config_chain_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
void	WRT_csig_fill_stats_m13(WRT_INT_m13 *wi, WRT_CSIG_STATS_m13 *stats);
si8	WRT_edge_cut_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 T);
tern	WRT_edge_step_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
si8	WRT_emit_avail_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
tern	WRT_engage_chain_m13(WRT_CHAN_m13 *cs);
si8	WRT_ev_bnd_idx_m13(WRT_CHAN_m13 *cs, si4 ev);
si8	WRT_fed_last_chan_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
tern	WRT_hk_grow_locked_m13(WRT_INT_m13 *wi, si4 cap);
si8	WRT_in_time_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 in_idx);
tern	WRT_ingest_roll_check_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
tern	WRT_lnf_process_m13(WRT_CHAN_m13 *cs, tern flush);
si8	WRT_next_time_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
si8	WRT_out_time_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 out_idx);
tern	WRT_pcr_beyond_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 T);
si8	WRT_pcr_cap_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 avail);
si8	WRT_pcr_sess_rec_idx_m13(WRT_INT_m13 *wi, si8 idx);
tern	WRT_pool_declare_boundary_locked_m13(WRT_INT_m13 *wi, si4 n_chans, si4 chan_idx, si8 t, tern t_read);
void	WRT_pool_enqueue_locked_m13(WRT_INT_m13 *wi, si4 n_chans, si4 chan_idx);
tern	WRT_pool_pending_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs);
void	WRT_proc_metadata_m13(WRT_CHAN_m13 *cs, TS_METADATA_SECTION_2_m13 *tsm2);
si8	WRT_pt_cut_m13(WRT_CHAN_m13 *cs, si8 bnd_in_idx);
si8	WRT_pt_get_m13(WRT_INT_m13 *wi, si8 idx);
si8	WRT_pt_idx_at_m13(WRT_INT_m13 *wi, si8 T, si8 lo);
si8	WRT_pt_tail_m13(WRT_INT_m13 *wi);
si8	WRT_pt_time_m13(WRT_INT_m13 *wi, sf8 in_pos);
void	WRT_publish_view_m13(WRT_CHAN_m13 *cs);
tern	WRT_reserve_Sgmt_stream_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, WRT_Sgmt_RSV_m13 *rsv, si8 seg_start, si8 start_idx, sf8 rate, si4 seg_num, const si1 *desc, si1 enc_level);
si8	WRT_roll_cut_idx_m13(WRT_SESS_m13 *ws, WRT_CHAN_m13 *cs, si8 T);
tern	WRT_same_cost_class_m13(WRT_CHAN_m13 *a, WRT_CHAN_m13 *b);
tern	WRT_settle_Sgmt_stream_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, WRT_Sgmt_RSV_m13 *rsv, si8 seg_end, si8 end_idx);
void	WRT_stagger_workers_m13(WRT_INT_m13 *wi);
void	WRT_tap_fold_m13(WRT_CHAN_m13 *cs, si4 which, si8 start_idx, const sf8 *vals, si8 n);
void	WRT_tap_fold_out_m13(WRT_CHAN_m13 *cs, si8 start_idx, si8 n);
tern	WRT_vid_pending_T_m13(WRT_SESS_m13 *ws, WRT_VID_m13 *vs, si8 *T, tern *final);
void	WRT_vid_refuse_m13(WRT_INT_m13 *wi, WRT_VID_m13 *vs, si4 vid_chan_idx, const si1 *path, const si1 *why);
ui4	WRT_vid_staged_live_m13(WRT_INT_m13 *wi, WRT_VID_m13 *vs, si4 epoch);
void	WRT_vid_stat_add_m13(WRT_INT_m13 *wi, si8 *counter, si8 n);
si8	WRT_vw_frontier_bound_m13(WRT_SESS_m13 *ws, WRT_VID_m13 *vs, tern *sealing);
tern	WRT_write_CSig_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, si8 record_time, const si1 *target, ui1 occasion, const UH_m13 *uh, const DGST_RESULT_m13 *dgst, _Atomic ui8 *seq_counter, WRT_INT_m13 *wi);


// Layout checks on record structures (from medlib_m13.c: phase 3 C)
LAYOUT_ASSERT_m13(MCHK_CSIG_BODY_MAX_BYTES_m13 == REC_CSig_v11_BODY_BYTES_m13, "check_MED keeps a signed CSig body whole: its buffer must be the record body size");
LAYOUT_ASSERT_m13(REC_CSig_SIG_ED25519_m13 == HSIG_ALGORITHM_ED25519_m13 && REC_CSig_SIG_HYBRID_m13 == HSIG_ALGORITHM_HYBRID_m13, "a CSig's signature algorithm is the trust set's");

#endif // MEDREC_IN_m13

