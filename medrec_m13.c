
//**********************************************************************************//
//***************************  MED 1.1.3 C Library Records  ************************//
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



#include "medrec_m13.h"



//*************************************************************************************//
//*********************************   REC_fields()   **********************************//
//*************************************************************************************//


si4	REC_fields_m13(FPS_m13 *fps, REC_HDR_m13 *record_header, REC_FIELD_m13 **fields)
{
	static const si1	*names[REC_FIELDS_HEADER_N_m13 + 1] = { "type", "type_code", "version", "encryption_level", "start_time", "total_record_bytes", "record_CRC", "body" };
	si1			*shown, *body, *body_end, *text, *texts[REC_FIELDS_HEADER_N_m13 + 1], strs[REC_FIELDS_HEADER_N_m13][TIME_STRING_BYTES_m13];
	si1			hex_str[HEX_STR_BYTES_m13(CRC_BYTES_m13, 1)], not_shown[128];
	si4			i, n_fields, err;
	si8			len, text_bytes;
	REC_FIELD_m13		*f;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (fields == NULL || record_header == NULL) {
		G_set_error_m13(E_REC_m13, "no record");
		return_m13(-1);
	}
	*fields = NULL;

	// the body: REC_show_record_m13()'s lines (it decrypts, when it can)
	err = G_error_code_m13();
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	if (G_capture_printf_start_m13() == FALSE_m13) {
		G_pop_behavior_m13();
		G_set_error_m13(E_REC_m13, "this thread's printf_m13() is already captured");
		return_m13(-1);
	}
	REC_show_record_m13(fps, record_header, REC_NO_RECORD_NUMBER_m13);
	shown = G_capture_printf_end_m13();
	if (shown == NULL) {
		G_pop_behavior_m13();
		return_m13(-1);
	}
	body = strstr(shown, REC_SHOW_BODY_START_m13);
	body = (body == NULL) ? shown + strlen(shown) : body + strlen(REC_SHOW_BODY_START_m13);
	body_end = strstr(body, REC_SHOW_BODY_END_m13);
	if (body_end != NULL)
		*body_end = 0;
	if (*body == 0) {  // an unrecognized type or version, or a body the show refused
		snprintf_m13(not_shown, (si4) sizeof(not_shown), "not shown: an unrecognized type or version, or a record too short for its version (%u bytes)\n", record_header->total_record_bytes);
		body = not_shown;
	}

	// the header
	if (record_header->type_code)
		snprintf_m13(strs[0], TIME_STRING_BYTES_m13, "%.4s", record_header->type_string);
	else
		snprintf_m13(strs[0], TIME_STRING_BYTES_m13, "no entry");
	STR_hex_m13(hex_str, (ui1 *) record_header->type_string, CRC_BYTES_m13, NULL, TRUE_m13);
	snprintf_m13(strs[1], TIME_STRING_BYTES_m13, "0x%s", hex_str);
	if (record_header->version_major == REC_HDR_VERSION_MAJOR_NO_ENTRY_m13 || record_header->version_minor == REC_HDR_VERSION_MINOR_NO_ENTRY_m13)
		snprintf_m13(strs[2], TIME_STRING_BYTES_m13, "no entry");
	else
		snprintf_m13(strs[2], TIME_STRING_BYTES_m13, "%hhu.%hhu", record_header->version_major, record_header->version_minor);
	switch (record_header->encryption_level) {
		case NO_ENCRYPTION_m13:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "none");
			break;
		case LEVEL_1_ENCRYPTION_m13:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "level 1, currently encrypted");
			break;
		case LEVEL_2_ENCRYPTION_m13:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "level 2, currently encrypted");
			break;
		case LEVEL_1_ENCRYPTION_DECRYPTED_m13:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "level 1, currently decrypted");
			break;
		case LEVEL_2_ENCRYPTION_DECRYPTED_m13:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "level 2, currently decrypted");
			break;
		default:
			snprintf_m13(strs[3], TIME_STRING_BYTES_m13, "unrecognized code");
			break;
	}
	if (record_header->start_time == REC_HDR_START_TIME_NO_ENTRY_m13)
		snprintf_m13(strs[4], TIME_STRING_BYTES_m13, "no entry");
	else
		STR_time_m13((LH_m13 *) fps, record_header->start_time, strs[4], TRUE_m13, FALSE_m13, FALSE_m13);
	if (record_header->total_record_bytes == REC_HDR_TOTAL_RECORD_BYTES_NO_ENTRY_m13)
		snprintf_m13(strs[5], TIME_STRING_BYTES_m13, "no entry");
	else
		snprintf_m13(strs[5], TIME_STRING_BYTES_m13, "%u", record_header->total_record_bytes);
	if (record_header->record_CRC == REC_HDR_CRC_NO_ENTRY_m13) {
		snprintf_m13(strs[6], TIME_STRING_BYTES_m13, "not calculated");
	} else {
		STR_hex_m13(hex_str, (ui1 *) &record_header->record_CRC, CRC_BYTES_m13, NULL, TRUE_m13);
		snprintf_m13(strs[6], TIME_STRING_BYTES_m13, "0x%s", hex_str);
	}
	G_pop_behavior_m13();  // quiet through the header texts too (STR_time_m13() without a level warns)
	if (err == E_NONE_m13 && G_error_code_m13() != E_NONE_m13)
		G_clear_error_m13();  // the show's (an unrecognized version)

	// one block: the fields, then their texts
	n_fields = REC_FIELDS_HEADER_N_m13 + 1;
	for (i = 0; i < REC_FIELDS_HEADER_N_m13; ++i)
		texts[i] = strs[i];
	texts[i] = body;
	text_bytes = 0;
	for (i = 0; i < n_fields; ++i)
		text_bytes += (si8) strlen(texts[i]) + 1;
	f = (REC_FIELD_m13 *) calloc_m13((ui8) 1, (si8) (n_fields * sizeof(REC_FIELD_m13)) + text_bytes);
	if (f == NULL) {
		free_m13(shown);
		return_m13(-1);
	}
	text = (si1 *) (f + n_fields);
	for (i = 0; i < n_fields; ++i) {
		len = (si8) strlen(texts[i]) + 1;
		memcpy(text, texts[i], (size_t) len);
		f[i].name = names[i];
		f[i].kind = REC_FIELD_STRING_m13;
		f[i].text = text;
		text += len;
	}
	f[1].kind = REC_FIELD_UNSIGNED_m13;
	f[1].value.unsigned_integer = (ui8) record_header->type_code;
	f[3].kind = REC_FIELD_INTEGER_m13;
	f[3].value.integer = (si8) record_header->encryption_level;
	f[4].kind = REC_FIELD_TIME_m13;
	f[4].value.integer = record_header->start_time;
	f[5].kind = REC_FIELD_UNSIGNED_m13;
	f[5].value.unsigned_integer = (ui8) record_header->total_record_bytes;
	f[6].kind = REC_FIELD_UNSIGNED_m13;
	f[6].value.unsigned_integer = (ui8) record_header->record_CRC;
	free_m13(shown);
	*fields = f;

	return_m13(n_fields);
}



//*************************************************************************************//
//**********************************   show_record()   ********************************//
//*************************************************************************************//


tern	REC_show_record_m13(FPS_m13 *fps, REC_HDR_m13 *record_header, si8 record_number)
{
	ui4	type_code;
	si1	time_str[TIME_STRING_BYTES_m13], hex_str[HEX_STR_BYTES_m13(CRC_BYTES_m13, 1)];

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// decrypt record body if necesary
	if (record_header->encryption_level > NO_ENCRYPTION_m13 && fps)
		G_decrypt_records_m13(fps, record_header, 1);
		    
	// display record header fields
	if (record_number != REC_NO_RECORD_NUMBER_m13)
		printf_m13("Record Number: %ld\n", record_number);
	printf_m13("---------------- Record Header - START ----------------\n");
	if (record_header->record_CRC == REC_HDR_CRC_NO_ENTRY_m13) {
		printf_m13("Record CRC: 0 (not calculated, or the CRC of its bytes is 0)\n");
	} else {
		STR_hex_m13(hex_str, (ui1 *) &record_header->record_CRC, CRC_BYTES_m13, NULL, TRUE_m13);
		printf_m13("Record CRC: 0x%s\n", hex_str);
	}
	type_code = record_header->type_code;
	if (type_code) {
		STR_hex_m13(hex_str, (ui1 *) record_header->type_string, CRC_BYTES_m13, NULL, TRUE_m13);
		printf_m13("Record Type String: %s  (0x%s)\n", record_header->type_string, hex_str);
	} else {
		printf_m13("Record Type String: no entry\n");
	}
	if (record_header->version_major == REC_HDR_VERSION_MAJOR_NO_ENTRY_m13 || record_header->version_minor == REC_HDR_VERSION_MINOR_NO_ENTRY_m13) {
		if (record_header->version_major == REC_HDR_VERSION_MAJOR_NO_ENTRY_m13)
			printf_m13("Record Version Major: no entry\n");
		else
			printf_m13("Record Version Major: %u\n", record_header->version_major);
		if (record_header->version_minor == REC_HDR_VERSION_MINOR_NO_ENTRY_m13)
			printf_m13("Record Version Minor: no entry\n");
		else
			printf_m13("Record Version Minor: %u\n", record_header->version_minor);
	} else {
		printf_m13("Record Version: %hu.%hu\n", record_header->version_major, record_header->version_minor);
	}
	printf_m13("Record Encryption Level: %hd  ", record_header->encryption_level);
	if (record_header->encryption_level == NO_ENCRYPTION_m13)
		printf_m13("(none)\n");
	else if (record_header->encryption_level == LEVEL_1_ENCRYPTION_m13)
		printf_m13("(level 1, currently encrypted)\n");
	else if (record_header->encryption_level == LEVEL_2_ENCRYPTION_m13)
		printf_m13("(level 2, currently encrypted)\n");
	else if (record_header->encryption_level == LEVEL_1_ENCRYPTION_DECRYPTED_m13)
		printf_m13("(level 1, currently decrypted)\n");
	else if (record_header->encryption_level == LEVEL_2_ENCRYPTION_DECRYPTED_m13)
		printf_m13("(level 2, currently decrypted)\n");
	else
		printf_m13("(unrecognized code)\n");
	if (record_header->total_record_bytes == REC_HDR_TOTAL_RECORD_BYTES_NO_ENTRY_m13)
		printf_m13("Record Total Record Bytes: no entry\n");
	else
		printf_m13("Record Total Record Bytes: %u\n", record_header->total_record_bytes);

	if (record_header->start_time == REC_HDR_START_TIME_NO_ENTRY_m13)
		printf_m13("Record Start Time: no entry\n");
	else {
		STR_time_m13((LH_m13 *) fps, record_header->start_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
		printf_m13("Record Start Time: %ld (oUTC), %s\n", record_header->start_time, time_str);
	}
	printf_m13("----------------- Record Header - END -----------------\n");

	// record body
	printf_m13("----------------- Record Body - START -----------------\n");
	if (record_header->encryption_level > NO_ENCRYPTION_m13) {
		printf_m13("No access to the body of this record\n");
		printf_m13("------------------ Record Body - END ------------------\n\n");
		return_m13(TRUE_m13);
	}

	// pass the display off to custom functions - new records types should be added here (maintain alphabetical order of record types)
	switch (type_code) {
		case REC_Sgmt_TYPE_CODE_m13:
			REC_show_Sgmt_type_m13(record_header, (void *) fps);
			break;
		case REC_Stat_TYPE_CODE_m13:
			REC_show_Stat_type_m13(record_header);
			break;
		case REC_Note_TYPE_CODE_m13:
			REC_show_Note_type_m13(record_header);
			break;
		case REC_EDFA_TYPE_CODE_m13:
			REC_show_EDFA_type_m13(record_header);
			break;
		case REC_Perm_TYPE_CODE_m13:
			REC_show_Perm_type_m13(record_header);
			break;
		case REC_Clos_TYPE_CODE_m13:
			REC_show_Clos_type_m13(record_header);
			break;
		case REC_NSig_TYPE_CODE_m13:
			REC_show_NSig_type_m13(record_header);
			break;
		case REC_Seiz_TYPE_CODE_m13:
			REC_show_Seiz_type_m13(record_header, (void *) fps);
			break;
		case REC_SyLg_TYPE_CODE_m13:
			REC_show_SyLg_type_m13(record_header);
			break;
		case REC_NlxP_TYPE_CODE_m13:
			REC_show_NlxP_type_m13(record_header);
			break;
		case REC_Curs_TYPE_CODE_m13:
			REC_show_Curs_type_m13(record_header);
			break;
		case REC_Epoc_TYPE_CODE_m13:
			REC_show_Epoc_type_m13(record_header);
			break;
		case REC_ESti_TYPE_CODE_m13:
			REC_show_ESti_type_m13(record_header);
			break;
		case REC_CSig_TYPE_CODE_m13:
			REC_show_CSig_type_m13(record_header);
			break;
		case REC_CSti_TYPE_CODE_m13:
			REC_show_CSti_type_m13(record_header);
			break;
		case REC_HFOc_TYPE_CODE_m13:
			REC_show_HFOc_type_m13(record_header);
			break;
		case REC_PSti_TYPE_CODE_m13:
			REC_show_PSti_type_m13(record_header);
			break;
		default:
			G_warning_message_m13("%s(): 0x%08x is an unrecognized record type code\n", __FUNCTION__, type_code);
			break;
	}
	printf_m13("------------------ Record Body - END ------------------\n\n");

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//*********************   check_record_structure_alignments()   ***********************//
//*************************************************************************************//



//*************************************************************************************//
//*******************************   Sgmt: Segment Record   ****************************//
//*************************************************************************************//


tern	REC_show_Sgmt_type_m13(REC_HDR_m13 *record_header, void *level_header)  // level_header: the record's (its session's time constants; NULL: the thread's)
{
	si1			*segment_description;
	REC_Sgmt_v10_m13	*Sgmt_v10;
	REC_Sgmt_v11_m13	*Sgmt_v11;
	si1                     time_str[TIME_STRING_BYTES_m13], hex_str[HEX_STR_BYTES_m13(sizeof(ui8), 1)];

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Sgmt_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Sgmt record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Sgmt_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		Sgmt_v10 = (REC_Sgmt_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);

		STR_time_m13(level_header, Sgmt_v10->end_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
		printf_m13("End Time: %ld (oUTC), %s\n", Sgmt_v10->end_time, time_str);
		if (Sgmt_v10->start_idx == REC_Sgmt_v10_START_IDX_NO_ENTRY_m13)
			printf_m13("Start Index: no entry\n");
		else
			printf_m13("Start Index: %ld\n", Sgmt_v10->start_idx);
		if (Sgmt_v10->end_idx == REC_Sgmt_v10_END_IDX_NO_ENTRY_m13)
			printf_m13("End Index: no entry\n");
		else
			printf_m13("End Index: %ld\n", Sgmt_v10->end_idx);
		STR_hex_m13(hex_str, (ui1 *) &Sgmt_v10->seg_UID, sizeof(si8), NULL, TRUE_m13);
		printf_m13("Segment UID: 0x%s\n", hex_str);
		if (Sgmt_v10->seg_num == REC_Sgmt_v10_SEG_NUM_NO_ENTRY_m13)
			printf_m13("Segment Number: no entry\n");
		else
			printf_m13("Segment Number: %d\n", Sgmt_v10->seg_num);

		if (Sgmt_v10->acq_chan_num == REC_Sgmt_v10_ACQ_CHAN_NUM_ALL_CHANNELS_m13)
			printf_m13("Acquisition Channel Number: all channels\n");
		else if (Sgmt_v10->acq_chan_num == REC_Sgmt_v10_ACQ_CHAN_NUM_NO_ENTRY_m13)
			printf_m13("Acquisition Channel Number: no entry\n");
		else
			printf_m13("Acquisition Channel Number: %d\n", Sgmt_v10->acq_chan_num);

		if (Sgmt_v10->rate == REC_Sgmt_v10_RATE_NO_ENTRY_m13)
			printf_m13("Rate: no entry\n");
		else if (Sgmt_v10->rate == REC_Sgmt_v10_RATE_VARIABLE_m13)
			printf_m13("Rate: variable\n");
		else
			printf_m13("Rate: %lf\n", Sgmt_v10->rate);
		if (record_header->total_record_bytes > (REC_HDR_BYTES_m13 + REC_Sgmt_v10_BYTES_m13)) {
			segment_description = (si1 *) Sgmt_v10 + REC_Sgmt_v10_DESCRIPTION_OFFSET_m13;
			if (*segment_description)  // the text runs to the record's end
				printf_m13("Segment Description: %.*s\n", (si4) (record_header->total_record_bytes - (REC_HDR_BYTES_m13 + REC_Sgmt_v10_DESCRIPTION_OFFSET_m13)), segment_description);
			else
				printf_m13("Segment Description: no entry\n");
		} else {
			printf_m13("Segment Description: no entry\n");
		}
	}
	// Version 1.1
	else if (record_header->version_major == 1 && record_header->version_minor == 1) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Sgmt_v11_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Sgmt record of %u bytes - version 1.1 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Sgmt_v11_BYTES_m13));
			return_m13(TRUE_m13);
		}
		Sgmt_v11 = (REC_Sgmt_v11_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);

		STR_time_m13(level_header, Sgmt_v11->end_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
		printf_m13("End Time: %ld (oUTC), %s\n", Sgmt_v11->end_time, time_str);
		if (Sgmt_v11->start_idx == REC_Sgmt_v11_START_IDX_NO_ENTRY_m13)
			printf_m13("Start Index: no entry\n");
		else
			printf_m13("Start Index: %ld\n", Sgmt_v11->start_idx);
		if (Sgmt_v11->end_idx == REC_Sgmt_v11_END_IDX_NO_ENTRY_m13)
			printf_m13("End Index: no entry\n");
		else
			printf_m13("End Index: %ld\n", Sgmt_v11->end_idx);
		if (Sgmt_v11->seg_num == REC_Sgmt_v11_SEG_NUM_NO_ENTRY_m13)
			printf_m13("Segment Number: no entry\n");
		else
			printf_m13("Segment Number: %d\n", Sgmt_v11->seg_num);
		if (Sgmt_v11->rate == REC_Sgmt_v11_RATE_NO_ENTRY_m13)
			printf_m13("Rate: no entry\n");
		else if (Sgmt_v11->rate == REC_Sgmt_v11_RATE_VARIABLE_m13)
			printf_m13("Rate: variable\n");
		else
			printf_m13("Rate: %f\n", Sgmt_v11->rate);
		if (record_header->total_record_bytes > (REC_HDR_BYTES_m13 + REC_Sgmt_v11_BYTES_m13)) {
			segment_description = (si1 *) Sgmt_v11 + REC_Sgmt_v11_DESCRIPTION_OFFSET_m13;
			if (*segment_description)  // the text runs to the record's end
				printf_m13("Segment Description: %.*s\n", (si4) (record_header->total_record_bytes - (REC_HDR_BYTES_m13 + REC_Sgmt_v11_DESCRIPTION_OFFSET_m13)), segment_description);
			else
				printf_m13("Segment Description: no entry\n");
		} else {
			printf_m13("Segment Description: no entry\n");
		}
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Sgmt Record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//*******************************   Stat: Segment Record   ****************************//
//*************************************************************************************//


tern    REC_show_Stat_type_m13(REC_HDR_m13 *record_header)
{
	REC_Stat_v10_m13	*Stat;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Stat_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Stat record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Stat_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		Stat = (REC_Stat_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (Stat->minimum == REC_Stat_v10_MINIMUM_NO_ENTRY_m13)
			printf_m13("Minimum: no entry\n");
		else
			printf_m13("Minimum: %d\n", Stat->minimum);
		if (Stat->maximum == REC_Stat_v10_MAXIMUM_NO_ENTRY_m13)
			printf_m13("Maximum: no entry\n");
		else
			printf_m13("Maximum: %d\n", Stat->maximum);
		if (Stat->mean == REC_Stat_v10_MEAN_NO_ENTRY_m13)
			printf_m13("Mean: no entry\n");
		else
			printf_m13("Mean: %d\n", Stat->mean);
		if (Stat->median == REC_Stat_v10_MEDIAN_NO_ENTRY_m13)
			printf_m13("Median: no entry\n");
		else
			printf_m13("Median: %d\n", Stat->median);
		if (Stat->mode == REC_Stat_v10_MODE_NO_ENTRY_m13)
			printf_m13("Mode: no entry\n");
		else
			printf_m13("Mode: %d\n", Stat->mode);
		if (isnan(Stat->variance))
			printf_m13("Variance: no entry\n");
		else
			printf_m13("Variance: %f\n", Stat->variance);
		if (isnan(Stat->skewness))
			printf_m13("Skewness: no entry\n");
		else
			printf_m13("Skewness: %f\n", Stat->skewness);
		if (isnan(Stat->kurtosis))
			printf_m13("Kurtosis: no entry\n");
		else
			printf_m13("Kurtosis: %f\n", Stat->kurtosis);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Stat record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);

}



//*************************************************************************************//
//******************   EDFA: European Data Format Annotation Record   *****************//
//*************************************************************************************//


tern	REC_show_EDFA_type_m13(REC_HDR_m13 *record_header)
{
	REC_EDFA_v10_m13	*edfa;
	si1			*annotation;
	si8			text_bytes;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_EDFA_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): EDFA record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_EDFA_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		edfa = (REC_EDFA_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		printf_m13("Duration %ld microseconds\n", edfa->duration);
		annotation = (si1 *) edfa + REC_EDFA_v10_ANNOTATION_OFFSET_m13;
		text_bytes = (si8) record_header->total_record_bytes - (si8) (REC_HDR_BYTES_m13 + REC_EDFA_v10_ANNOTATION_OFFSET_m13);  // the text runs to the record's end
		if (text_bytes > 0 && *annotation)
			printf_m13("Annotation: %.*s\n", (si4) text_bytes, annotation);
		else
			printf_m13("Annotation: no entry\n");
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized EDFA record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//********************************   Note: Note Record   ******************************//
//*************************************************************************************//


tern	REC_show_Note_type_m13(REC_HDR_m13 *record_header)
{
	si1			*note_text;
	REC_Note_v11_m13	*note;
	
#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif
	
	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes > REC_HDR_BYTES_m13) {
			note_text = (si1 *) record_header + REC_HDR_BYTES_m13;
			if (*note_text)  // the text runs to the record's end
				printf_m13("Text: %.*s\n", (si4) (record_header->total_record_bytes - REC_HDR_BYTES_m13), note_text);
			else
				printf_m13("Text: no entry\n");
		} else {
			printf_m13("Text: no entry\n");
		}
	}
	// Version 1.1
	else if (record_header->version_major == 1 && record_header->version_minor == 1) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Note_v11_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Note record of %u bytes - version 1.1 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Note_v11_BYTES_m13));
			return_m13(TRUE_m13);
		}
		note = (REC_Note_v11_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (note->end_time <= 0)  // covers zero & UUTC_NO_ENTRY_m13
			printf_m13("End Time: no entry\n");
		else
			printf_m13("End Time: %ld\n", note->end_time);
		note_text = (si1 *) ((ui1 *) note + REC_Note_v11_TEXT_OFFSET_m13);
		if (record_header->total_record_bytes > (ui4) (REC_HDR_BYTES_m13 + REC_Note_v11_TEXT_OFFSET_m13) && *note_text)  // the text runs to the record's end
			printf_m13("Text: %.*s\n", (si4) (record_header->total_record_bytes - (REC_HDR_BYTES_m13 + REC_Note_v11_TEXT_OFFSET_m13)), note_text);
		else
			printf_m13("Text: no entry\n");
	}
	// Version 1.2 (signed - see medrec_m13.h)
	else if (record_header->version_major == 1 && record_header->version_minor == 2) {
		si8			body_bytes, text_max, i;
		tern			sealed;
		REC_Note_v12_m13	*note12;

		body_bytes = (si8) record_header->total_record_bytes - (si8) REC_HDR_BYTES_m13;
		if (body_bytes < (si8) REC_Note_v12_BYTES_m13) {
			printf_m13("Body: %ld byte(s) - too short for a version 1.2 Note (%d precede the text)\n", (si8) body_bytes, REC_Note_v12_BYTES_m13);
			return_m13(TRUE_m13);
		}
		note12 = (REC_Note_v12_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (note12->end_time <= 0)  // covers zero & UUTC_NO_ENTRY_m13
			printf_m13("End Time: no entry\n");
		else
			printf_m13("End Time: %ld\n", note12->end_time);
		if (*note12->signator)
			printf_m13("Signator: %.*s\n", REC_Note_v12_SIGNATOR_BYTES_m13 - 1, note12->signator);  // (bounded: a damaged field may have no terminator)
		else
			printf_m13("Signator: no entry\n");
		if (*note12->role)
			printf_m13("Role: %.*s\n", REC_Note_v12_ROLE_BYTES_m13 - 1, note12->role);
		else
			printf_m13("Role: no entry\n");
		G_push_behavior_m13(RETURN_QUIETLY_m13);
		sealed = REC_Note_v12_verify_m13(record_header);
		G_pop_behavior_m13();
		if (sealed == TRUE_m13) {
			printf_m13("Seal: verified\n");
		} else if (sealed == UNKNOWN_m13) {
			printf_m13("Seal: not checked (encrypted)\n");
		} else {
			G_clear_error_m13();
			printf_m13("Seal: MISMATCH - altered after it was written, or damaged\n");
		}
		note_text = (si1 *) note12 + REC_Note_v12_TEXT_OFFSET_m13;
		text_max = body_bytes - (si8) REC_Note_v12_TEXT_OFFSET_m13;
		for (i = 0; i < text_max && note_text[i]; ++i);
		if (i == text_max)
			printf_m13("Text: not terminated within the record\n");
		else if (*note_text)
			printf_m13("Text: %s\n", note_text);
		else
			printf_m13("Text: no entry\n");
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Note record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}


// seal of a version 1.2 Note: SHA-256 over the start time (8 bytes, as stored) then the body from end time THROUGH
// THE TEXT'S TERMINATING ZERO (pad not covered). Body must be DECRYPTED. Shared by writer & verifiers
tern	REC_Note_v12_digest_m13(si8 start_time, const ui1 *body, si8 body_bytes, ui1 *digest)
{
	si8		text_max, text_len;
	const si1	*text;
	SHA_CTX_m13	ctx;

	if (body == NULL || digest == NULL || body_bytes < (si8) REC_Note_v12_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "a version 1.2 Note body has %d bytes before its text (%ld given)", REC_Note_v12_BYTES_m13, (si8) body_bytes);
		return(FALSE_m13);
	}
	text = (const si1 *) body + REC_Note_v12_TEXT_OFFSET_m13;
	text_max = body_bytes - (si8) REC_Note_v12_TEXT_OFFSET_m13;
	for (text_len = 0; text_len < text_max && text[text_len]; ++text_len);
	if (text_len == text_max) {
		G_set_error_m13(E_REC_m13, "a version 1.2 Note's text is not terminated within its record");
		return(FALSE_m13);
	}
	SHA_init_tables_m13();  // self-guarding (SHA_init_m13() alone does not initialize the tables)
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, (const ui1 *) &start_time, (si8) sizeof(si8));
	SHA_update_m13(&ctx, body + REC_Note_v12_SEAL_COVER_OFFSET_m13, (si8) (REC_Note_v12_TEXT_OFFSET_m13 - REC_Note_v12_SEAL_COVER_OFFSET_m13) + text_len + 1);
	SHA_finalize_m13(&ctx, digest);

	return(TRUE_m13);
}


tern	REC_Note_v12_verify_m13(const REC_HDR_m13 *record_header)
{
	ui1		digest[REC_Note_v12_DIGEST_BYTES_m13];
	const ui1	*body;

	if (record_header == NULL || record_header->type_code != REC_Note_TYPE_CODE_m13 || record_header->version_major != 1 || record_header->version_minor != 2) {
		G_set_error_m13(E_REC_m13, "not a version 1.2 Note record");
		return(FALSE_m13);
	}
	if (record_header->encryption_level > NO_ENCRYPTION_m13)
		return(UNKNOWN_m13);  // still encrypted: the seal lies inside the ciphertext
	body = (const ui1 *) record_header + REC_HDR_BYTES_m13;
	if (REC_Note_v12_digest_m13(record_header->start_time, body, (si8) record_header->total_record_bytes - (si8) REC_HDR_BYTES_m13, digest) == FALSE_m13)
		return(FALSE_m13);
	if (memcmp((const void *) digest, (const void *) (body + REC_Note_v12_DIGEST_OFFSET_m13), (size_t) REC_Note_v12_DIGEST_BYTES_m13) != 0)
		return(FALSE_m13);

	return(TRUE_m13);
}



//*************************************************************************************//
//**************************   NSig: Note Signature   *********************************//
//*************************************************************************************//


si8	REC_NSig_message_m13(ui1 *message, si8 note_start_time, const ui1 *note_digest, const si1 *signator, const si1 *role, ui4 signature_algorithm)
{
	ui1	*p;

	// "MED NSig signature" 0x00 || start time || seal || signator & role as stored (zero-filled to their widths) ||
	// signature algorithm
	if (message == NULL || note_digest == NULL || signator == NULL || role == NULL)
		return(FALSE_m13);
	p = message;
	memcpy((void *) p, (const void *) REC_NSig_MESSAGE_PREFIX_m13, (size_t) REC_NSig_MESSAGE_PREFIX_BYTES_m13);
	p += REC_NSig_MESSAGE_PREFIX_BYTES_m13;
	memcpy((void *) p, (const void *) &note_start_time, sizeof(si8));
	p += sizeof(si8);
	memcpy((void *) p, (const void *) note_digest, (size_t) REC_Note_v12_DIGEST_BYTES_m13);
	p += REC_Note_v12_DIGEST_BYTES_m13;
	memcpy((void *) p, (const void *) signator, (size_t) REC_Note_v12_SIGNATOR_BYTES_m13);
	p += REC_Note_v12_SIGNATOR_BYTES_m13;
	memcpy((void *) p, (const void *) role, (size_t) REC_Note_v12_ROLE_BYTES_m13);
	p += REC_Note_v12_ROLE_BYTES_m13;
	memcpy((void *) p, (const void *) &signature_algorithm, sizeof(ui4));
	p += sizeof(ui4);

	return((si8) (p - message));
}


tern	REC_build_NSig_body_m13(ui1 *body, si8 note_start_time, const ui1 *note_digest, const si1 *signator, const si1 *role, ui8 session_UID)
{
	ui1			message[REC_NSig_MESSAGE_BYTES_m13];
	si8			m_bytes;
	HSIG_PUBLIC_KEY_m13	key;
	REC_NSig_v10_m13	*ns;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the computer's signature of a signed note: its seal, signator & role, signed with the registered key (purpose
	// "note")
	if (body == NULL || note_digest == NULL || signator == NULL || role == NULL) {
		G_set_error_m13(E_REC_m13, "note signature: NULL argument");
		return_m13(FALSE_m13);
	}
	if (HSIG_signing_hybrid_public_key_m13(&key) != TRUE_m13)
		return_m13(UNKNOWN_m13);  // no signing key: no signature
	memset((void *) body, 0, (size_t) REC_NSig_v10_BODY_BYTES_m13);
	ns = (REC_NSig_v10_m13 *) body;
	memcpy((void *) ns->note_digest, (const void *) note_digest, (size_t) REC_Note_v12_DIGEST_BYTES_m13);
	ns->signature_algorithm = REC_CSig_SIG_HYBRID_m13;
	if (REC_CSig_key_handle_m13(ns->key_handle, REC_CSig_SIG_HYBRID_m13, session_UID, &key) != TRUE_m13)
		return_m13(FALSE_m13);
	m_bytes = REC_NSig_message_m13(message, note_start_time, note_digest, signator, role, ns->signature_algorithm);
	if (m_bytes != (si8) REC_NSig_MESSAGE_BYTES_m13 || HSIG_sign_hybrid_m13(body + REC_NSig_v10_SIGNATURE_OFFSET_m13, HSIG_PURPOSE_NOTE_m13, message, m_bytes) != TRUE_m13) {
		G_set_error_m13(E_REC_m13, "note signature: could not be signed");
		return_m13(FALSE_m13);
	}

	return_m13(TRUE_m13);
}


tern	REC_verify_NSig_m13(const ui1 *body, si8 body_bytes, si8 note_start_time, const si1 *signator, const si1 *role, const HSIG_PUBLIC_KEY_m13 *key)
{
	ui1			message[REC_NSig_MESSAGE_BYTES_m13];
	si8			m_bytes;
	const REC_NSig_v10_m13	*ns;

	// over the NSig's own note digest: caller pairs it with the note (same time & seal) & passes the note's signator &
	// role
	if (body == NULL || key == NULL || signator == NULL || role == NULL || body_bytes < (si8) REC_NSig_v10_BODY_BYTES_m13)
		return(UNKNOWN_m13);
	ns = (const REC_NSig_v10_m13 *) body;
	if (ns->signature_algorithm != REC_CSig_SIG_HYBRID_m13 || key->algorithm != ns->signature_algorithm)
		return(UNKNOWN_m13);
	m_bytes = REC_NSig_message_m13(message, note_start_time, ns->note_digest, signator, role, ns->signature_algorithm);
	if (m_bytes != (si8) REC_NSig_MESSAGE_BYTES_m13)
		return(UNKNOWN_m13);

	return((HSIG_verify_m13(body + REC_NSig_v10_SIGNATURE_OFFSET_m13, HSIG_PURPOSE_NOTE_m13, message, m_bytes, key) == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


tern	REC_show_NSig_type_m13(REC_HDR_m13 *record_header)
{
	si1			hex_str[HEX_STR_BYTES_m13(REC_Note_v12_DIGEST_BYTES_m13, 1)];
	si8			body_bytes;
	REC_NSig_v10_m13	*ns;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (record_header->version_major != 1 || record_header->version_minor != 0) {
		printf_m13("Note signature: a version this library does not read (%hhd.%hhd)\n", record_header->version_major, record_header->version_minor);
		return_m13(TRUE_m13);
	}
	body_bytes = (si8) record_header->total_record_bytes - (si8) REC_HDR_BYTES_m13;
	if (body_bytes < (si8) REC_NSig_v10_BODY_BYTES_m13) {
		printf_m13("Malformed note signature: %ld bytes, %d needed\n", body_bytes, REC_NSig_v10_BODY_BYTES_m13);
		return_m13(TRUE_m13);
	}
	ns = (REC_NSig_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
	STR_hex_m13(hex_str, ns->note_digest, (si8) REC_Note_v12_DIGEST_BYTES_m13, "-", FALSE_m13);
	printf_m13("Signed Note's Seal: %s\n", hex_str);
	printf_m13("Signature Algorithm: %s\n", (ns->signature_algorithm == REC_CSig_SIG_HYBRID_m13) ? "Ed25519 + ML-DSA-65, both must verify" : "not known to this library (not verified)");
	STR_hex_m13(hex_str, ns->key_handle, (si8) REC_NSig_v10_KEY_HANDLE_BYTES_m13, "-", FALSE_m13);
	printf_m13("Signer Key Handle (per session): %s\n", hex_str);

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//*******************************   Seiz: Seizure Record   ****************************//
//*************************************************************************************//


tern	REC_show_Seiz_type_m13(REC_HDR_m13 *record_header, void *level_header)  // level_header: the record's (its session's time constants; NULL: the thread's)
{
	tern				mn1 = FALSE_m13, mn2 = FALSE_m13;
	si4			        i;
	REC_Seiz_v10_m13		*Seiz;
	REC_Seiz_v10_CHANNEL_m13	*chans;
	si1			        time_str[TIME_STRING_BYTES_m13];
	PROC_GLOBS_m13			*proc_globs;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Seiz_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Seiz record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Seiz_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		proc_globs = G_proc_globs_m13(level_header);  // (the record's session: its recording time offset)
		Seiz = (REC_Seiz_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (Seiz->number_of_channels < 0 || (si8) record_header->total_record_bytes < (si8) (REC_HDR_BYTES_m13 + REC_Seiz_v10_BYTES_m13) + ((si8) Seiz->number_of_channels * (si8) REC_Seiz_v10_CHANNEL_BYTES_m13)) {  // the channels must fit
			G_warning_message_m13("%s(): Seiz record of %u bytes - %d channel(s) do not fit\n", __FUNCTION__, record_header->total_record_bytes, Seiz->number_of_channels);
			return_m13(TRUE_m13);
		}
		STR_time_m13(level_header, Seiz->latest_offset_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
		printf_m13("Latest Offset Time: %ld (oUTC), %ld (µUTC), %s\n", Seiz->latest_offset_time, Seiz->latest_offset_time + proc_globs->time_constants.recording_time_offset, time_str);
		printf_m13("Number of Channels: %d\n", Seiz->number_of_channels);
		printf_m13("Onset Code: %d ", Seiz->onset_code);
		switch (Seiz->onset_code) {
		case REC_Seiz_v10_ONSET_NO_ENTRY_m13:
			printf_m13("(no entry)\n");
			break;
		case REC_Seiz_v10_ONSET_UNKNOWN_m13:
			printf_m13("(unknown)\n");
			break;
		case REC_Seiz_v10_ONSET_FOCAL_m13:
			printf_m13("(focal)\n");
			break;
		case REC_Seiz_v10_ONSET_GENERALIZED_m13:
			printf_m13("(generalized)\n");
			break;
		case REC_Seiz_v10_ONSET_PROPAGATED_m13:
			printf_m13("(propagated)\n");
			break;
		case REC_Seiz_v10_ONSET_MIXED_m13:
			printf_m13("(mixed)\n");
			break;
		default:
			G_warning_message_m13("%s(): %d is an unrecognized Seiz onset code", __FUNCTION__, Seiz->onset_code);
			break;
		}
		if (*Seiz->marker_name_1)
			mn1 = TRUE_m13;
		if (*Seiz->marker_name_2)
			mn2 = TRUE_m13;
		if (mn1 == TRUE_m13 && mn2 == TRUE_m13)
			printf_m13("Marker Names: %.*s %.*s\n", REC_Seiz_v10_MARKER_NAME_BYTES_m13, Seiz->marker_name_1, REC_Seiz_v10_MARKER_NAME_BYTES_m13, Seiz->marker_name_2);
		else if (mn1 == TRUE_m13)
			printf_m13("Marker Name 1: %.*s\nMarker Name 2: no entry\n", REC_Seiz_v10_MARKER_NAME_BYTES_m13, Seiz->marker_name_1);
		else if (mn2 == TRUE_m13)
			printf_m13("Marker Name 1: no_entry\nMarker Name 2: %.*s\n", REC_Seiz_v10_MARKER_NAME_BYTES_m13, Seiz->marker_name_2);
		else
			printf_m13("Marker Names: no_entry\n");
		if (*Seiz->annotation)
			printf_m13("Annotation: %.*s\n", REC_Seiz_v10_ANNOTATION_BYTES_m13, Seiz->annotation);
		else
			printf_m13("Annotation: no entry\n");
		chans = (REC_Seiz_v10_CHANNEL_m13 *) ((ui1 *) Seiz + REC_Seiz_v10_CHANNELS_OFFSET_m13);
		for (i = 0; i < Seiz->number_of_channels; ++i) {
			if (*chans[i].name)
				printf_m13("Channel Name: %.*s\n", NAME_BYTES_m13, chans[i].name);
			else
				printf_m13("Channel Name: no entry\n");
			STR_time_m13(level_header, chans[i].onset_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
			printf_m13("\tOnset Time: %ld (oUTC), %ld (µUTC), %s\n", chans[i].onset_time, chans[i].onset_time + proc_globs->time_constants.recording_time_offset, time_str);
			STR_time_m13(level_header, chans[i].offset_time, time_str, TRUE_m13, FALSE_m13, FALSE_m13);
			printf_m13("\tOffset Time: %ld (oUTC), %ld (µUTC), %s\n", chans[i].offset_time, chans[i].offset_time + proc_globs->time_constants.recording_time_offset, time_str);
			if (chans[i].segment_number == REC_Seiz_v10_CHANNEL_SEGMENT_NUMBER_NO_ENTRY_m13)
				printf_m13("Segment Number: no entry\n");
			else
				printf_m13("Segment Number: %d\n", chans[i].segment_number);
		}
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Seiz record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//**************************   Perm: Data-Use Permissions   ***************************//
//*************************************************************************************//

// the standard descriptions (MED's lists; DUO's are not tabled: its numbers are DUO's own)
static const si1	*REC_Perm_med_words_m13[] = {
	"AI / machine-learning model training, by any user",
	"AI / machine-learning model evaluation (a model tested, the data not used to train it)",
	"signal-processing & algorithm development (not machine learning)",
	"commercial product development",
	"device & software validation, by any user",
	"teaching & training, by any user",
	"generating synthetic data from the recordings",
	"linkage with other data about the same person",
	"figures or excerpts of the signals in publications & presentations"
};

static const struct { const si1 *code, *words; } REC_Perm_hl7_words_m13[] = {
	{ "HMARKT", "healthcare marketing" },
	{ "HOPERAT", "healthcare operations" },
	{ "CAREMGT", "care management" },
	{ "DONAT", "donation" },
	{ "FRAUD", "fraud" },
	{ "GOV", "government" },
	{ "HACCRED", "health accreditation" },
	{ "HCOMPL", "health compliance" },
	{ "HDECD", "decedent" },
	{ "HDIRECT", "directory" },
	{ "HDM", "healthcare delivery management" },
	{ "HLEGAL", "legal" },
	{ "HOUTCOMS", "health outcome measure" },
	{ "HPRGRP", "health program reporting" },
	{ "HQUALIMP", "health quality improvement" },
	{ "HSYSADMIN", "health system administration" },
	{ "LABELING", "labeling" },
	{ "METAMGT", "metadata management" },
	{ "MEMADMIN", "member administration" },
	{ "MILCDM", "military command" },
	{ "PATADMIN", "patient administration" },
	{ "PATSFTY", "patient safety" },
	{ "PERFMSR", "performance measure" },
	{ "RECORDMGT", "records management" },
	{ "SYSDEV", "system development" },
	{ "HTEST", "test health data" },
	{ "TRAIN", "training" },
	{ "MLTRAINING", "machine learning training" },
	{ "HPAYMT", "healthcare payment" },
	{ "CLMATTCH", "claim attachment" },
	{ "COVAUTH", "coverage authorization" },
	{ "COVERAGE", "coverage under policy or program" },
	{ "ELIGDTRM", "eligibility determination" },
	{ "ELIGVER", "eligibility verification" },
	{ "ENROLLM", "enrollment" },
	{ "MILDCRG", "military discharge" },
	{ "REMITADV", "remittance advice" },
	{ "PMTDS", "decision support assisted payment decision" },
	{ "HRESCH", "healthcare research" },
	{ "BIORCH", "biomedical research" },
	{ "CLINTRCH", "clinical trial research" },
	{ "CLINTRCHNPC", "clinical trial research without patient care" },
	{ "CLINTRCHPC", "clinical trial research with patient care" },
	{ "PRECLINTRCH", "preclinical trial research" },
	{ "DSRCH", "disease specific healthcare research" },
	{ "POARCH", "population origins or ancestry healthcare research" },
	{ "TRANSRCH", "translational healthcare research" },
	{ "PATRQT", "patient requested" },
	{ "FAMRQT", "family requested" },
	{ "PWATRNY", "power of attorney" },
	{ "SUPNWK", "support network" },
	{ "PUBHLTH", "public health" },
	{ "DISASTER", "disaster" },
	{ "THREAT", "threat" },
	{ "TREAT", "treatment" },
	{ "CLINTRL", "clinical trial" },
	{ "COC", "coordination of care" },
	{ "ETREAT", "Emergency Treatment" },
	{ "BTG", "break the glass" },
	{ "ERTREAT", "emergency room treatment" },
	{ "POPHLTH", "population health" },
	{ "TREATDS", "decision support assisted treatment decision" }
};

static const si1	*REC_Perm_audience_table_m13[] = {
	"any",
	"personnel involved in the person's care",
	"the recording institution's staff",
	"the recording institution's researchers, under its review board's approval",
	"named collaborating institutions",
	"a data network or custodian the institution has an agreement with",
	"commercial partners under agreement",
	"the public"
};


const si1	*REC_Perm_code_words_m13(ui2 list, ui2 item)
{
	if (list == REC_Perm_LIST_MED_m13 && item >= 1 && item <= REC_Perm_MED_ITEMS_m13)
		return(REC_Perm_med_words_m13[item - 1]);
	if (list == REC_Perm_LIST_HL7_m13 && item >= 1 && item <= REC_Perm_HL7_ITEMS_m13)
		return(REC_Perm_hl7_words_m13[item - 1].words);

	return(NULL);
}


const si1	*REC_Perm_audience_words_m13(ui2 audience)
{
	if (audience < REC_Perm_AUDIENCES_m13)
		return(REC_Perm_audience_table_m13[audience]);

	return(NULL);
}


tern	REC_Perm_code_known_m13(ui2 list, ui2 item)
{
	if (item == 0)
		return(FALSE_m13);
	if (list == REC_Perm_LIST_MED_m13)
		return((item <= REC_Perm_MED_ITEMS_m13) ? TRUE_m13 : FALSE_m13);
	if (list == REC_Perm_LIST_HL7_m13)
		return((item <= REC_Perm_HL7_ITEMS_m13) ? TRUE_m13 : FALSE_m13);
	if (list == REC_Perm_LIST_DUO_m13 || list >= REC_Perm_LIST_SITE_FIRST_m13)
		return(TRUE_m13);  // DUO's & a site's: by number

	return(FALSE_m13);
}


tern	REC_Perm_audience_known_m13(ui2 audience)
{
	return((audience < REC_Perm_AUDIENCES_m13 || audience >= REC_Perm_AUDIENCE_SITE_FIRST_m13) ? TRUE_m13 : FALSE_m13);
}


si8	REC_Perm_record_bytes_m13(si4 n_entries)
{
	si8	body;

	body = (si8) REC_Perm_v10_BYTES_m13 + (si8) n_entries * (si8) REC_Perm_v10_ENTRY_BYTES_m13 + (si8) REC_Perm_v10_SIGNATURE_BYTES_m13;

	return((si8) REC_HDR_BYTES_m13 + ((body + (REC_BODY_ALIGNMENT_BYTES_m13 - 1)) / REC_BODY_ALIGNMENT_BYTES_m13) * REC_BODY_ALIGNMENT_BYTES_m13);
}


tern	REC_Perm_terminated_m13(const si1 *s, si4 bytes)
{
	return((memchr((const void *) s, 0, (size_t) bytes) != NULL) ? TRUE_m13 : FALSE_m13);
}


// a version 1.0 record's fixed rules (not its signature): NULL when it keeps them, else why not
const si1	*REC_Perm_malformed_m13(const REC_HDR_m13 *rh)
{
	si4				i;
	const REC_Perm_v10_m13		*pm;
	const REC_Perm_v10_ENTRY_m13	*e;

	if (rh->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Perm_v10_BYTES_m13))
		return("too short for its main structure");
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (pm->number_of_entries < 0 || pm->number_of_entries > REC_Perm_v10_MAX_ENTRIES_m13)
		return("a number of entries out of range");
	if ((si8) rh->total_record_bytes != REC_Perm_record_bytes_m13(pm->number_of_entries))
		return("its size is not its number of entries'");
	if (rh->encryption_level != NO_ENCRYPTION_m13)
		return("encrypted (a data-use record is never encrypted)");
	if (pm->sequence == 0)
		return("sequence 0");
	if (pm->flags & ~REC_Perm_FLAGS_DEFINED_m13)
		return("an undefined flag");
	if ((pm->contact_permitted | pm->contact_not_permitted) & ~REC_Perm_CONTACT_DEFINED_m13)
		return("an undefined contact bit");
	if (pm->contact_permitted & pm->contact_not_permitted)
		return("contact both permitted & not permitted");
	if (REC_Perm_terminated_m13(pm->policy_reference, REC_Perm_v10_REFERENCE_BYTES_m13) != TRUE_m13 || REC_Perm_terminated_m13(pm->consent_reference, REC_Perm_v10_REFERENCE_BYTES_m13) != TRUE_m13 || \
	    REC_Perm_terminated_m13(pm->author_reference, REC_Perm_v10_AUTHOR_BYTES_m13) != TRUE_m13 || REC_Perm_terminated_m13(pm->author_role, REC_Perm_v10_AUTHOR_BYTES_m13) != TRUE_m13)
		return("an unterminated text field");
	e = (const REC_Perm_v10_ENTRY_m13 *) ((const ui1 *) pm + REC_Perm_v10_BYTES_m13);
	for (i = 0; i < pm->number_of_entries; ++i, ++e) {
		if (e->list == 0 || e->item == 0)
			return("an entry with list or item 0");
		if (e->permitted != REC_Perm_PERMITTED_m13 && e->permitted != REC_Perm_NOT_PERMITTED_m13)
			return("an entry neither permitted nor not permitted");
		if (e->basis != REC_Perm_BASIS_PATIENT_m13 && e->basis != REC_Perm_BASIS_POLICY_m13)
			return("an entry with an undefined basis");
		if (e->data_form < REC_Perm_FORM_IDENTIFIED_m13 || e->data_form > REC_Perm_FORM_EITHER_m13)
			return("an entry with an undefined data form");
		if (e->data_scope == 0 || (e->data_scope & ~REC_Perm_SCOPE_DEFINED_m13))
			return("an entry with no data scope, or an undefined scope bit");
		if (e->handling & ~REC_Perm_HANDLING_DEFINED_m13)
			return("an entry with an undefined handling bit");
		if (G_all_zeros_m13((ui1 *) e->pad, REC_Perm_v10_ENTRY_PAD_BYTES_m13) != TRUE_m13)
			return("an entry whose pad is not zero");
		if (REC_Perm_terminated_m13(e->description, REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13) != TRUE_m13)
			return("an entry with an unterminated description");
	}

	return(NULL);
}


si8	REC_Perm_message_m13(ui1 **message, const REC_HDR_m13 *rh)
{
	ui1				*m, *p;
	si8				n, me;
	const REC_Perm_v10_m13		*pm;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// "MED Perm signature" 0 || header start time, type code, version (major, minor), encryption level || main
	// structure & entries; all as stored,
	// built from the record's own bytes (never re-serialized)

	if (message == NULL || rh == NULL) {
		G_set_error_m13(E_REC_m13, "Perm message: NULL argument");
		return_m13(FALSE_m13);
	}
	*message = NULL;
	if (rh->type_code != REC_Perm_TYPE_CODE_m13 || rh->version_major != 1 || rh->version_minor != 0 || rh->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Perm_v10_BYTES_m13)) {
		G_set_error_m13(E_REC_m13, "Perm message: not a version 1.0 Perm record");
		return_m13(FALSE_m13);
	}
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (pm->number_of_entries < 0 || pm->number_of_entries > REC_Perm_v10_MAX_ENTRIES_m13 || (si8) rh->total_record_bytes != REC_Perm_record_bytes_m13(pm->number_of_entries)) {
		G_set_error_m13(E_REC_m13, "Perm message: the record's size is not its number of entries'");
		return_m13(FALSE_m13);
	}
	me = (si8) REC_Perm_v10_BYTES_m13 + (si8) pm->number_of_entries * (si8) REC_Perm_v10_ENTRY_BYTES_m13;
	n = (si8) REC_Perm_MESSAGE_PREFIX_BYTES_m13 + 8 + 4 + 3 + me;
	m = (ui1 *) malloc_m13(n);
	if (m == NULL)
		return_m13(FALSE_m13);
	p = m;
	memcpy((void *) p, (void *) REC_Perm_MESSAGE_PREFIX_m13, (size_t) REC_Perm_MESSAGE_PREFIX_BYTES_m13);
	p += REC_Perm_MESSAGE_PREFIX_BYTES_m13;
	memcpy((void *) p, (const void *) ((const ui1 *) rh + REC_HDR_START_TIME_OFFSET_m13), (size_t) 8);
	p += 8;
	memcpy((void *) p, (const void *) ((const ui1 *) rh + REC_HDR_TYPE_CODE_OFFSET_m13), (size_t) 4);
	p += 4;
	*p++ = rh->version_major;
	*p++ = rh->version_minor;
	*p++ = (ui1) rh->encryption_level;
	memcpy((void *) p, (const void *) pm, (size_t) me);
	*message = m;

	return_m13(n);
}


// SHA-256(the record's signed message || its signature): the next record's previous digest
tern	REC_Perm_digest_m13(const REC_HDR_m13 *rh, ui1 *digest)
{
	ui1			*m;
	si8			n;
	SHA_CTX_m13		ctx;
	const REC_Perm_v10_m13	*pm;

	n = REC_Perm_message_m13(&m, rh);
	if (n == FALSE_m13)
		return(FALSE_m13);
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	SHA_init_tables_m13();
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, m, n);
	SHA_update_m13(&ctx, (const ui1 *) pm + REC_Perm_v10_BYTES_m13 + (si8) pm->number_of_entries * REC_Perm_v10_ENTRY_BYTES_m13, (si8) REC_Perm_v10_SIGNATURE_BYTES_m13);
	SHA_finalize_m13(&ctx, digest);
	free_m13((void *) m);

	return(TRUE_m13);
}


si8	REC_build_Perm_m13(const REC_PERM_REQ_m13 *req, ui8 session_UID, ui8 sequence, const ui1 *previous_digest, si8 record_time, REC_HDR_m13 *rec)
{
	ui1			*m;
	si1			reason[160];
	const si1		*subj[2], *field;
	si4			i, n_subj;
	si8			n, total;
	HSIG_PUBLIC_KEY_m13	key;
	REC_Perm_v10_m13	*pm;
	REC_Perm_v10_ENTRY_m13	*e;
	const si1		*why;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// a whole version 1.0 record, signed with the registered key (HSIG_set_signing_key_m13()): refused (FALSE_m13, error
	// set) without a key, with a
	// malformed entry, or - under Enforce - a text field containing the subject's name or ID, or a date

	if (req == NULL || rec == NULL || req->n_entries < 0 || req->n_entries > REC_Perm_v10_MAX_ENTRIES_m13 || (req->n_entries > 0 && req->entries == NULL) || sequence == 0) {
		G_set_error_m13(E_REC_m13, "Perm build: invalid argument");
		return_m13(FALSE_m13);
	}
	if (HSIG_signing_hybrid_public_key_m13(&key) != TRUE_m13) {
		G_set_error_m13(E_REC_m13, "a data-use record is signed: no signing key is registered (HSIG_set_signing_key_m13())");
		return_m13(FALSE_m13);
	}
	if (G_enforce_recommended_protection_m13() != FALSE_m13) {  // the record is readable by anyone: nothing that identifies the subject
		n_subj = 0;
		if (req->subject_name != NULL && *req->subject_name) subj[n_subj++] = req->subject_name;
		if (req->subject_ID != NULL && *req->subject_ID) subj[n_subj++] = req->subject_ID;
		for (i = -4; i < req->n_entries; ++i) {
			field = (i == -4) ? req->policy_reference : (i == -3) ? req->consent_reference : (i == -2) ? req->author_reference : (i == -1) ? req->author_role : req->entries[i].description;
			if (field != NULL && *field && G_name_identifies_m13(field, subj, n_subj, reason, (si4) sizeof(reason)) == TRUE_m13) {
				G_set_error_m13(E_REC_m13, "the data-use record's %s%.0d contains %s - its text is not encrypted, so Enforce Recommended Protection refuses it", (i == -4) ? "policy reference" : (i == -3) ? "consent-form reference" : (i == -2) ? "author reference" : (i == -1) ? "author role" : "entry description ", (i >= 0) ? i + 1 : 0, reason);
				return_m13(FALSE_m13);
			}
		}
	}
	total = REC_Perm_record_bytes_m13(req->n_entries);
	memset((void *) rec, 0, (size_t) total);
	rec->total_record_bytes = (ui4) total;
	rec->start_time = record_time;
	rec->type_code = REC_Perm_TYPE_CODE_m13;
	rec->version_major = 1;
	rec->version_minor = 0;
	rec->encryption_level = NO_ENCRYPTION_m13;
	pm = (REC_Perm_v10_m13 *) ((ui1 *) rec + REC_HDR_BYTES_m13);
	pm->sequence = sequence;
	pm->session_UID = session_UID;
	pm->number_of_entries = req->n_entries;
	pm->signature_algorithm = HSIG_ALGORITHM_HYBRID_m13;
	pm->flags = req->flags;
	pm->contact_permitted = req->contact_permitted;
	pm->contact_not_permitted = req->contact_not_permitted;
	if (previous_digest != NULL)
		memcpy((void *) pm->previous_digest, (const void *) previous_digest, (size_t) REC_Perm_v10_DIGEST_BYTES_m13);
	if (REC_CSig_key_handle_m13(pm->key_handle, HSIG_ALGORITHM_HYBRID_m13, session_UID, &key) != TRUE_m13)
		return_m13(FALSE_m13);
	if (req->policy_reference != NULL) strncpy_m13(pm->policy_reference, req->policy_reference, REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
	if (req->consent_reference != NULL) strncpy_m13(pm->consent_reference, req->consent_reference, REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
	if (req->author_reference != NULL) strncpy_m13(pm->author_reference, req->author_reference, REC_Perm_v10_AUTHOR_BYTES_m13 - 1);
	if (req->author_role != NULL) strncpy_m13(pm->author_role, req->author_role, REC_Perm_v10_AUTHOR_BYTES_m13 - 1);
	if (req->source_policy_digest != NULL) memcpy((void *) pm->source_policy_digest, (const void *) req->source_policy_digest, (size_t) REC_Perm_v10_DIGEST_BYTES_m13);
	e = (REC_Perm_v10_ENTRY_m13 *) ((ui1 *) pm + REC_Perm_v10_BYTES_m13);
	for (i = 0; i < req->n_entries; ++i) {
		e[i] = req->entries[i];
		memset((void *) e[i].pad, 0, REC_Perm_v10_ENTRY_PAD_BYTES_m13);
		e[i].description[REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13 - 1] = 0;
	}
	why = REC_Perm_malformed_m13(rec);
	if (why != NULL) {
		G_set_error_m13(E_REC_m13, "Perm build: %s", why);
		return_m13(FALSE_m13);
	}
	n = REC_Perm_message_m13(&m, rec);
	if (n == FALSE_m13)
		return_m13(FALSE_m13);
	if (HSIG_sign_hybrid_m13((ui1 *) e + (si8) req->n_entries * REC_Perm_v10_ENTRY_BYTES_m13, HSIG_PURPOSE_DATA_USE_m13, m, n) != TRUE_m13) {
		free_m13((void *) m);
		G_set_error_m13(E_REC_m13, "Perm build: the record could not be signed");
		return_m13(FALSE_m13);
	}
	free_m13((void *) m);

	return_m13(total);
}


tern	REC_verify_Perm_m13(const REC_HDR_m13 *rh, const HSIG_PUBLIC_KEY_m13 *key)
{
	ui1			*m;
	si8			n;
	tern			r;
	const REC_Perm_v10_m13	*pm;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (rh == NULL || key == NULL || key->algorithm != HSIG_ALGORITHM_HYBRID_m13 || rh->type_code != REC_Perm_TYPE_CODE_m13 || rh->version_major != 1 || rh->version_minor != 0)
		return_m13(UNKNOWN_m13);
	if (REC_Perm_malformed_m13(rh) != NULL)
		return_m13(UNKNOWN_m13);
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (pm->signature_algorithm != HSIG_ALGORITHM_HYBRID_m13)
		return_m13(UNKNOWN_m13);
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	n = REC_Perm_message_m13(&m, rh);
	G_pop_behavior_m13();
	if (n == FALSE_m13) {
		G_clear_error_m13();
		return_m13(UNKNOWN_m13);
	}
	r = HSIG_verify_m13((const ui1 *) pm + REC_Perm_v10_BYTES_m13 + (si8) pm->number_of_entries * REC_Perm_v10_ENTRY_BYTES_m13, HSIG_PURPOSE_DATA_USE_m13, m, n, key);
	free_m13((void *) m);

	return_m13((r == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


tern	REC_Perm_refuse_m13(REC_PERM_SET_m13 *set, si4 finding, const si1 *fmt, ...)
{
	va_list	args;

	set->status = FALSE_m13;
	set->finding = finding;
	va_start(args, fmt);
	vsnprintf(set->reason, sizeof(set->reason), fmt, args);
	va_end(args);
	strncat(set->reason, " - nothing is permitted", sizeof(set->reason) - strlen(set->reason) - 1);

	return(TRUE_m13);
}


si4	REC_Perm_seq_cmp_m13(const void *a, const void *b)
{
	ui8	x = ((const REC_Perm_v10_m13 *) ((const ui1 *) *(REC_HDR_m13 * const *) a + REC_HDR_BYTES_m13))->sequence;
	ui8	y = ((const REC_Perm_v10_m13 *) ((const ui1 *) *(REC_HDR_m13 * const *) b + REC_HDR_BYTES_m13))->sequence;

	return((x < y) ? -1 : (x > y) ? 1 : 0);
}


tern	REC_Perm_chain_m13(REC_HDR_m13 * const *recs, si4 n_recs, ui8 session_UID, si8 recording_time_offset, REC_PERM_SET_m13 *set)
{
	ui1				digest[REC_Perm_v10_DIGEST_BYTES_m13], handle[REC_Perm_v10_KEY_HANDLE_BYTES_m13];
	si4				i, k, n_keys, w;
	const si1			*why;
	REC_HDR_m13			**sorted;
	const REC_HDR_m13		*rh;
	const REC_Perm_v10_m13		*pm;
	const HSIG_PUBLIC_KEY_m13	*keys;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the governing record: newest of an unbroken chain (sequences 1..N, each previous digest the one before's), all
	// verified under the trust set & the signer's valid time. Anything else (gap, duplicate, unverified, malformed,
	// unknown version/algorithm, other session) permits NOTHING; set says why

	if (set == NULL || (n_recs > 0 && recs == NULL) || n_recs < 0) {
		G_set_error_m13(E_REC_m13, "Perm chain: invalid argument");
		return_m13(FALSE_m13);
	}
	memset((void *) set, 0, sizeof(REC_PERM_SET_m13));
	set->key_idx = -1;
	set->window = HSIG_WINDOW_INSIDE_m13;
	set->n_records = n_recs;
	if (n_recs == 0)
		return_m13(REC_Perm_refuse_m13(set, REC_Perm_NONE_m13, "no data-use record"));
	for (i = 0; i < n_recs; ++i) {
		rh = recs[i];
		if (rh->type_code != REC_Perm_TYPE_CODE_m13)
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_MALFORMED_m13, "data-use record %d is not a Perm record", i + 1));
		if (rh->version_major != 1 || rh->version_minor != 0)
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_UNKNOWN_m13, "a data-use record is version %hhu.%hhu, which this library does not recognise", rh->version_major, rh->version_minor));
		if ((why = REC_Perm_malformed_m13(rh)) != NULL)
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_MALFORMED_m13, "a data-use record is malformed: %s", why));
		pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
		if (pm->signature_algorithm != HSIG_ALGORITHM_HYBRID_m13)
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_UNKNOWN_m13, "data-use record %llu is signed with algorithm %u, which this library does not recognise", (unsigned long long) pm->sequence, pm->signature_algorithm));
		if (session_UID != UID_NO_ENTRY_m13 && pm->session_UID != session_UID)
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_CHAIN_m13, "data-use record %llu belongs to another session (UID 0x%016llx)", (unsigned long long) pm->sequence, (unsigned long long) pm->session_UID));
	}
	sorted = (REC_HDR_m13 **) malloc_m13((si8) n_recs * (si8) sizeof(REC_HDR_m13 *));
	if (sorted == NULL)
		return_m13(REC_Perm_refuse_m13(set, REC_Perm_UNREADABLE_m13, "no memory for the data-use records"));
	memcpy((void *) sorted, (const void *) recs, (size_t) n_recs * sizeof(REC_HDR_m13 *));
	qsort((void *) sorted, (size_t) n_recs, sizeof(REC_HDR_m13 *), REC_Perm_seq_cmp_m13);

	// the chain
	for (i = 0; i < n_recs; ++i) {
		pm = (const REC_Perm_v10_m13 *) ((const ui1 *) sorted[i] + REC_HDR_BYTES_m13);
		if (pm->sequence != (ui8) i + 1) {
			free_m13((void *) sorted);
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_CHAIN_m13, (i > 0 && pm->sequence == (ui8) i) ? "data-use record %llu appears twice" : "the data-use records skip from %llu to %llu (a record removed)", (unsigned long long) ((i > 0 && pm->sequence == (ui8) i) ? pm->sequence : (ui8) i), (unsigned long long) pm->sequence));
		}
		if (i == 0) {
			if (G_all_zeros_m13((ui1 *) pm->previous_digest, REC_Perm_v10_DIGEST_BYTES_m13) != TRUE_m13) {
				free_m13((void *) sorted);
				return_m13(REC_Perm_refuse_m13(set, REC_Perm_CHAIN_m13, "data-use record 1 names a previous record"));
			}
		} else if (REC_Perm_digest_m13(sorted[i - 1], digest) != TRUE_m13 || memcmp((const void *) digest, (const void *) pm->previous_digest, (size_t) REC_Perm_v10_DIGEST_BYTES_m13) != 0) {
			free_m13((void *) sorted);
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_CHAIN_m13, "data-use record %llu does not follow record %llu (its previous-record digest does not match)", (unsigned long long) pm->sequence, (unsigned long long) pm->sequence - 1));
		}
	}

	// the signers
	n_keys = HSIG_trusted_signing_keys_m13(&keys);
	if (n_keys == 0) {
		free_m13((void *) sorted);
		return_m13(REC_Perm_refuse_m13(set, REC_Perm_NO_TRUST_SET_m13, "data-use record signers not checked: no trust set was given"));
	}
	for (i = 0; i < n_recs; ++i) {
		rh = sorted[i];
		pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
		for (k = 0; k < n_keys; ++k) {  // by the handle first, then by trial
			if (keys[k].algorithm != HSIG_ALGORITHM_HYBRID_m13 || REC_CSig_key_handle_m13(handle, HSIG_ALGORITHM_HYBRID_m13, pm->session_UID, keys + k) != TRUE_m13)
				continue;
			if (memcmp((const void *) handle, (const void *) pm->key_handle, (size_t) REC_Perm_v10_KEY_HANDLE_BYTES_m13) == 0)
				break;
		}
		if (k == n_keys || REC_verify_Perm_m13(rh, keys + k) != TRUE_m13)
			for (k = 0; k < n_keys; ++k)
				if (REC_verify_Perm_m13(rh, keys + k) == TRUE_m13)
					break;
		if (k == n_keys) {
			free_m13((void *) sorted);
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_SIGNATURE_m13, "no trusted key verifies data-use record %llu (damaged, altered, or signed by a key not trusted here)", (unsigned long long) pm->sequence));
		}
		w = HSIG_key_window_m13(keys + k, rh->start_time, recording_time_offset);
		if (w == HSIG_WINDOW_OUTSIDE_m13) {
			free_m13((void *) sorted);
			return_m13(REC_Perm_refuse_m13(set, REC_Perm_WINDOW_m13, "data-use record %llu was signed outside its key's valid time", (unsigned long long) pm->sequence));
		}
		if (w == HSIG_WINDOW_NOT_CHECKABLE_m13)
			set->window = HSIG_WINDOW_NOT_CHECKABLE_m13;
		set->key_idx = k;
	}

	// the newest governs
	rh = sorted[n_recs - 1];
	free_m13((void *) sorted);
	set->governing = (REC_HDR_m13 *) malloc_m13((si8) rh->total_record_bytes);
	if (set->governing == NULL)
		return_m13(REC_Perm_refuse_m13(set, REC_Perm_UNREADABLE_m13, "no memory for the governing data-use record"));
	memcpy((void *) set->governing, (const void *) rh, (size_t) rh->total_record_bytes);
	set->status = TRUE_m13;
	set->finding = REC_Perm_OK_m13;
	snprintf(set->reason, sizeof(set->reason), "data-use record %llu of %d governs", (unsigned long long) ((const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13))->sequence, n_recs);

	return_m13(TRUE_m13);
}


void	REC_Perm_free_set_m13(REC_PERM_SET_m13 *set)
{
	if (set != NULL && set->governing != NULL) {
		free_m13((void *) set->governing);
		set->governing = NULL;
	}

	return;
}


tern	REC_Perm_permits_m13(const REC_PERM_SET_m13 *set, const REC_PERM_JOB_m13 *job, si1 *why, si4 why_bytes)
{
	si4				i, n_grant;
	ui2				handling;
	si1				dummy[8];
	tern				aud, live, form, scope_any;
	const REC_Perm_v10_m13		*pm;
	const REC_Perm_v10_ENTRY_m13	*e;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// permitted only if an entry for the job's purpose permits it for that audience, covers every part used, allows
	// its data form, has every handling it needs & is unexpired, & no entry refuses any of it. Several permitting
	// entries: the most restrictive. Unknown purpose / audience: not permitted

	if (why == NULL) { why = dummy; why_bytes = (si4) sizeof(dummy); }
	*why = 0;
	if (set == NULL || job == NULL || set->status != TRUE_m13 || set->governing == NULL) {
		snprintf(why, (size_t) why_bytes, "%s", (set == NULL) ? "no data-use record" : set->reason);
		return_m13(FALSE_m13);
	}
	if (REC_Perm_code_known_m13(job->list, job->item) != TRUE_m13) {
		snprintf(why, (size_t) why_bytes, "purpose %hu.%hu is not a code this library knows", job->list, job->item);
		return_m13(FALSE_m13);
	}
	if (job->audience == REC_Perm_AUDIENCE_ANY_m13 || REC_Perm_audience_known_m13(job->audience) != TRUE_m13 || job->data_scope == 0 || (job->data_scope & ~REC_Perm_SCOPE_DEFINED_m13) || \
	    (job->data_form != REC_Perm_FORM_IDENTIFIED_m13 && job->data_form != REC_Perm_FORM_DEIDENTIFIED_m13) || (job->handling & ~REC_Perm_HANDLING_DEFINED_m13)) {
		snprintf(why, (size_t) why_bytes, "the job does not say who uses the data, which parts, in what form, or with what handling");
		return_m13(FALSE_m13);
	}
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) set->governing + REC_HDR_BYTES_m13);
	e = (const REC_Perm_v10_ENTRY_m13 *) ((const ui1 *) pm + REC_Perm_v10_BYTES_m13);
	n_grant = 0;
	handling = REC_Perm_HANDLING_DEFINED_m13;
	for (i = 0; i < pm->number_of_entries; ++i, ++e) {
		if (e->list != job->list || e->item != job->item)
			continue;
		live = (e->expiry == UUTC_NO_ENTRY_m13 || job->now < e->expiry) ? TRUE_m13 : FALSE_m13;
		form = (e->data_form == REC_Perm_FORM_EITHER_m13 || e->data_form == job->data_form) ? TRUE_m13 : FALSE_m13;
		scope_any = (e->data_scope & job->data_scope) ? TRUE_m13 : FALSE_m13;
		if (e->permitted == REC_Perm_NOT_PERMITTED_m13) {
			aud = (e->audience == REC_Perm_AUDIENCE_ANY_m13 || e->audience == job->audience || REC_Perm_audience_known_m13(e->audience) != TRUE_m13) ? TRUE_m13 : FALSE_m13;
			if (aud == TRUE_m13 && live == TRUE_m13 && form == TRUE_m13 && scope_any == TRUE_m13) {
				snprintf(why, (size_t) why_bytes, "entry %d says not permitted (%s)", i + 1, e->description);
				return_m13(FALSE_m13);
			}
			continue;
		}
		aud = (e->audience == REC_Perm_AUDIENCE_ANY_m13 || e->audience == job->audience) ? TRUE_m13 : FALSE_m13;
		if (aud == TRUE_m13 && live == TRUE_m13 && form == TRUE_m13 && (e->data_scope & job->data_scope) == job->data_scope) {
			++n_grant;
			handling &= e->handling;
		}
	}
	if (n_grant == 0) {
		snprintf(why, (size_t) why_bytes, "no entry permits purpose %hu.%hu for this user, these parts & this form (now)", job->list, job->item);
		return_m13(FALSE_m13);
	}
	if ((handling & job->handling) != job->handling) {
		snprintf(why, (size_t) why_bytes, "purpose %hu.%hu is permitted, but not with%s%s%s", job->list, job->item, ((job->handling & ~handling) & REC_Perm_HANDLING_COPY_LEAVES_m13) ? " a copy leaving the custodian" : "",
			 ((job->handling & ~handling) & REC_Perm_HANDLING_CLOUD_m13) ? " cloud storage" : "", ((job->handling & ~handling) & REC_Perm_HANDLING_PAST_RETENTION_m13) ? " keeping past the retention period" : "");
		return_m13(FALSE_m13);
	}
	snprintf(why, (size_t) why_bytes, "permitted");

	return_m13(TRUE_m13);
}


tern	REC_Perm_contact_permitted_m13(const REC_PERM_SET_m13 *set)
{
	const REC_Perm_v10_m13	*pm;

	if (set == NULL || set->status != TRUE_m13 || set->governing == NULL)
		return(FALSE_m13);
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) set->governing + REC_HDR_BYTES_m13);

	return((pm->contact_permitted & REC_Perm_CONTACT_FUTURE_STUDIES_m13) ? TRUE_m13 : FALSE_m13);
}


// the session-level records data, whole, & its Perm records (pointers into *buf): the count, or -1 (error set)
si4	REC_session_collect_m13(const si1 *session_path, ui4 type_code, ui1 **buf, REC_HDR_m13 ***recs, ui8 *session_UID)
{
	si1		name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13];
	si8		len, pos;
	si4		n, alloc;
	REC_HDR_m13	*rh, **grown;
	FILE_m13	*fp;

	*buf = NULL;
	*recs = NULL;
	G_path_parts_m13(session_path, NULL, name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", session_path, name, REC_DATA_TYPE_STR_m13);
	len = G_file_length_m13(NULL, rd_path);
	if (len < (si8) UH_BYTES_m13 || len > ((si8) 1 << 30)) {
		G_set_error_m13(E_REC_m13, "no readable session-level records data at \"%s\"", rd_path);
		return(-1);
	}
	*buf = (ui1 *) malloc_m13(len);
	fp = fopen_m13(rd_path, "rf");
	if (*buf == NULL || fp == NULL || fread_m13((void *) *buf, (si8) 1, (size_t) len, fp) != len) {
		if (fp != NULL) fclose_m13(fp);
		G_set_error_m13(E_REC_m13, "could not read \"%s\"", rd_path);
		return(-1);
	}
	fclose_m13(fp);
	if (session_UID != NULL)
		*session_UID = ((UH_m13 *) *buf)->session_UID;
	n = alloc = 0;
	for (pos = (si8) UH_BYTES_m13; pos + (si8) REC_HDR_BYTES_m13 <= len; pos += (si8) rh->total_record_bytes) {
		rh = (REC_HDR_m13 *) (*buf + pos);
		if (rh->total_record_bytes < REC_HDR_BYTES_m13 || pos + (si8) rh->total_record_bytes > len)
			break;  // a broken record chain: what follows cannot be found (check_MED reports it)
		if (rh->type_code != type_code)
			continue;
		if (n == alloc) {
			grown = (REC_HDR_m13 **) realloc_m13((void *) *recs, (size_t) (alloc + 16) * sizeof(REC_HDR_m13 *));
			if (grown == NULL)
				return(-1);
			*recs = grown;
			alloc += 16;
		}
		(*recs)[n++] = rh;
	}

	return(n);
}


tern	REC_Perm_read_set_m13(const si1 *session_path, si8 recording_time_offset, REC_PERM_SET_m13 *set)
{
	ui1		*buf;
	ui8		uid;
	si4		n;
	tern		r;
	REC_HDR_m13	**recs;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (session_path == NULL || set == NULL) {
		G_set_error_m13(E_REC_m13, "Perm read: NULL argument");
		return_m13(FALSE_m13);
	}
	n = REC_session_collect_m13(session_path, REC_Perm_TYPE_CODE_m13, &buf, &recs, &uid);
	if (n < 0) {
		memset((void *) set, 0, sizeof(REC_PERM_SET_m13));
		REC_Perm_refuse_m13(set, REC_Perm_UNREADABLE_m13, "the session's records could not be read");
		r = TRUE_m13;
	} else {
		r = REC_Perm_chain_m13(recs, n, uid, recording_time_offset, set);
	}
	if (recs != NULL) free_m13((void *) recs);
	if (buf != NULL) free_m13((void *) buf);

	return_m13(r);
}


tern	REC_Perm_append_m13(const si1 *level_path, const REC_HDR_m13 *rec)
{
	si1	level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];

	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);

	return(REC_pair_append_m13(rd_path, ri_path, rec));
}


// the same, for a pair given by its paths
tern	REC_pair_append_m13(const si1 *rd_path, const si1 *ri_path, const REC_HDR_m13 *rec)
{
	tern		has_term, r, in_order;
	si8		n_idx, i, rd_offset;
	crc4		body;
	REC_IDX_m13	term, ri, *inds;
	FPS_m13		*fps;
	FILE_m13	*fp;

	memset((void *) &term, 0, sizeof(term));
	rd_offset = 0;

	// the index: settled? in time order after this record?
	has_term = FALSE_m13;
	in_order = TRUE_m13;
	inds = NULL;
	fp = fopen_m13(ri_path, "rf");
	if (fp == NULL) {
		G_set_error_m13(E_REC_m13, "no records index at \"%s\"", ri_path);
		return(FALSE_m13);
	}
	n_idx = (fp->len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
	if (n_idx > 0) {
		inds = (REC_IDX_m13 *) malloc_m13(n_idx * (si8) INDEX_BYTES_m13);
		if (inds == NULL || fseek_m13(fp, (si8) UH_BYTES_m13, SEEK_SET) != 0 || fread_m13((void *) inds, INDEX_BYTES_m13, (size_t) n_idx, fp) != n_idx) {
			fclose_m13(fp);
			if (inds != NULL) free_m13((void *) inds);
			G_set_error_m13(E_REC_m13, "could not read the records index \"%s\"", ri_path);
			return(FALSE_m13);
		}
		if (inds[n_idx - 1].type_code == REC_Term_TYPE_CODE_m13) {
			has_term = TRUE_m13;
			term = inds[n_idx - 1];
		}
		i = n_idx - ((has_term == TRUE_m13) ? 2 : 1);
		if (i >= 0 && (rec->start_time < inds[i].start_time || inds[i].start_time == TIME_NO_ENTRY_m13))
			in_order = FALSE_m13;
	}
	fclose_m13(fp);

	// un-settle: the Term entry off, the body CRC refolded over the entries that remain
	if (has_term == TRUE_m13) {
		body = CRC_START_VALUE_m13;
		for (i = 0; i < n_idx - 1; ++i)
			body = CRC_update_m13((ui1 *) (inds + i), INDEX_BYTES_m13, body);
		fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
		if (fps == NULL || ftruncate_m13(fps->params.fp, (si8) UH_BYTES_m13 + (n_idx - 1) * (si8) INDEX_BYTES_m13) != 0) {
			if (fps != NULL) FPS_free_m13(&fps);
			free_m13((void *) inds);
			G_set_error_m13(E_REC_m13, "could not un-settle the records index \"%s\"", ri_path);
			return(FALSE_m13);
		}
		fps->uh->n_entries = n_idx - 1;
		fps->uh->body_CRC = body;
		r = FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0);
		FPS_free_m13(&fps);
		if (r == FALSE_m13) {
			free_m13((void *) inds);
			return(FALSE_m13);
		}
	}
	if (inds != NULL)
		free_m13((void *) inds);

	// the record, then its index entry
	r = FALSE_m13;
	fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, rd_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
	if (fps != NULL) {
		rd_offset = fps->params.fp->len;
		if (FPS_realloc_m13(fps, (si8) rec->total_record_bytes) == TRUE_m13) {
			memcpy(fps->data_ptrs, (const void *) rec, (size_t) rec->total_record_bytes);
			if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) rec->total_record_bytes, 1) == TRUE_m13) {
				fps->uh->ordered = (fps->uh->ordered == TRUE_m13 && in_order == TRUE_m13) ? TRUE_m13 : FALSE_m13;
				r = FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0);
			}
		}
		FPS_free_m13(&fps);
	}
	if (r == TRUE_m13) {
		r = FALSE_m13;
		memset((void *) &ri, 0, sizeof(REC_IDX_m13));
		ri.file_offset = rd_offset;
		ri.start_time = rec->start_time;
		ri.type_code = rec->type_code;
		ri.version_major = rec->version_major;
		ri.version_minor = rec->version_minor;
		ri.encryption_level = rec->encryption_level;
		fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
		if (fps != NULL) {
			if (FPS_realloc_m13(fps, (si8) INDEX_BYTES_m13) == TRUE_m13) {
				memcpy(fps->data_ptrs, (const void *) &ri, (size_t) INDEX_BYTES_m13);
				if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) INDEX_BYTES_m13, 1) == TRUE_m13) {
					fps->uh->ordered = (fps->uh->ordered == TRUE_m13 && in_order == TRUE_m13) ? TRUE_m13 : FALSE_m13;
					r = FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0);
				}
			}
			FPS_free_m13(&fps);
		}
	}

	// re-terminate: the Term entry again, last, at the records data's new end
	if (has_term == TRUE_m13) {
		term.file_offset = G_file_length_m13(NULL, rd_path);
		fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
		if (fps == NULL) {
			G_set_error_m13(E_REC_m13, "could not open the records index \"%s\" to re-terminate it", ri_path);
			return(FALSE_m13);
		}
		if (FPS_realloc_m13(fps, (si8) INDEX_BYTES_m13) == FALSE_m13) {
			FPS_free_m13(&fps);
			return(FALSE_m13);
		}
		memcpy(fps->data_ptrs, (const void *) &term, (size_t) INDEX_BYTES_m13);
		if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) INDEX_BYTES_m13, 1) == FALSE_m13 || FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0) == FALSE_m13)
			r = FALSE_m13;
		FPS_free_m13(&fps);
	}

	return(r);
}


// TRUE_m13 when a level's records index ends in its Term entry (settled: the recording is over)
tern	REC_Perm_settled_m13(const si1 *level_path)
{
	si1		level_name[SEG_NAME_BYTES_m13], ri_path[PATH_BYTES_m13];
	tern		settled = FALSE_m13;
	REC_IDX_m13	last;
	FILE_m13	*fp;

	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);
	fp = fopen_m13(ri_path, "rf");
	if (fp == NULL)
		return(FALSE_m13);
	if (fp->len >= (si8) (UH_BYTES_m13 + INDEX_BYTES_m13) && fseek_m13(fp, fp->len - (si8) INDEX_BYTES_m13, SEEK_SET) == 0 && fread_m13((void *) &last, INDEX_BYTES_m13, (size_t) 1, fp) == 1)
		settled = (last.type_code == REC_Term_TYPE_CODE_m13) ? TRUE_m13 : FALSE_m13;
	fclose_m13(fp);

	return(settled);
}


tern	REC_write_Perm_m13(const si1 *session_path, si8 record_time, const REC_PERM_REQ_m13 *req)
{
	ui1			*buf, digest[REC_Perm_v10_DIGEST_BYTES_m13];
	ui8			uid, seq;
	si4			n, i;
	si8			total;
	tern			r;
	REC_HDR_m13		**recs, *newest, *rec;
	REC_PERM_REQ_m13	rq;
	const REC_Perm_v10_m13	*pm;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// next record of the session's Perm chain (sequence: newest + 1; previous digest: newest's), signed with the
	// registered key, appended to the session records. Never encrypted; a settled pair = recording over: flagged
	// "written after the recording"

	if (session_path == NULL || req == NULL) {
		G_set_error_m13(E_REC_m13, "Perm write: NULL argument");
		return_m13(FALSE_m13);
	}
	n = REC_session_collect_m13(session_path, REC_Perm_TYPE_CODE_m13, &buf, &recs, &uid);
	if (n < 0) {
		if (recs != NULL) free_m13((void *) recs);
		if (buf != NULL) free_m13((void *) buf);
		return_m13(FALSE_m13);
	}
	newest = NULL;
	seq = 0;
	for (i = 0; i < n; ++i) {
		if (recs[i]->version_major != 1 || recs[i]->version_minor != 0 || recs[i]->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Perm_v10_BYTES_m13))
			continue;
		pm = (const REC_Perm_v10_m13 *) ((const ui1 *) recs[i] + REC_HDR_BYTES_m13);
		if (pm->sequence > seq) {
			seq = pm->sequence;
			newest = recs[i];
		}
	}
	memset((void *) digest, 0, sizeof(digest));
	if (newest != NULL && REC_Perm_digest_m13(newest, digest) != TRUE_m13) {
		free_m13((void *) recs);
		free_m13((void *) buf);
		G_set_error_m13(E_REC_m13, "the session's newest data-use record is unreadable: no record can follow it (check_MED)");
		return_m13(FALSE_m13);
	}
	if (recs != NULL) free_m13((void *) recs);
	free_m13((void *) buf);
	total = REC_Perm_record_bytes_m13(req->n_entries);
	rec = (REC_HDR_m13 *) malloc_m13(total);
	if (rec == NULL)
		return_m13(FALSE_m13);
	rq = *req;
	if (REC_Perm_settled_m13(session_path) == TRUE_m13)  // the session's records are settled: written after the recording
		rq.flags |= REC_Perm_FLAG_AFTER_RECORDING_m13;
	r = (REC_build_Perm_m13(&rq, uid, seq + 1, (newest != NULL) ? digest : NULL, record_time, rec) == total) ? TRUE_m13 : FALSE_m13;
	if (r == TRUE_m13)
		r = REC_Perm_append_m13(session_path, rec);
	if (r == TRUE_m13 && (rq.flags & REC_Perm_FLAG_AFTER_RECORDING_m13) && REC_level_seal_m13(session_path, record_time) == FALSE_m13)  // after the recording: its writer seals it
		G_warning_message_m13("%s(): the data-use record is written, but it could not be sealed - check_MED will say so\n", __FUNCTION__);
	free_m13((void *) rec);

	return_m13(r);
}


tern	REC_show_Perm_type_m13(REC_HDR_m13 *record_header)
{
	si4				i;
	si1				hex_str[HEX_STR_BYTES_m13(REC_Perm_v10_DIGEST_BYTES_m13, 1)];
	const si1			*w;
	REC_Perm_v10_m13		*pm;
	REC_Perm_v10_ENTRY_m13		*e;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (record_header->version_major != 1 || record_header->version_minor != 0) {
		G_set_error_m13(E_REC_m13, "unrecognized Perm record version (%hhd.%hhd): grants nothing", record_header->version_major, record_header->version_minor);
		return_m13(TRUE_m13);
	}
	if (REC_Perm_malformed_m13(record_header) != NULL) {
		printf_m13("Malformed data-use record: %s (grants nothing)\n", REC_Perm_malformed_m13(record_header));
		return_m13(TRUE_m13);
	}
	pm = (REC_Perm_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
	printf_m13("Sequence: %lu\nSession UID: 0x%016lx\n", (ui8) pm->sequence, pm->session_UID);
	printf_m13("Signature Algorithm: %s\n", (pm->signature_algorithm == HSIG_ALGORITHM_HYBRID_m13) ? "Ed25519 + ML-DSA-65, both must verify" : "not known to this library (grants nothing)");
	printf_m13("Written after the recording: %s\n", (pm->flags & REC_Perm_FLAG_AFTER_RECORDING_m13) ? "yes" : "no");
	printf_m13("Created by the data custodian on the institution's behalf: %s\n", (pm->flags & REC_Perm_FLAG_CUSTODIAN_m13) ? "YES" : "no");
	if (G_all_zeros_m13(pm->source_policy_digest, REC_Perm_v10_DIGEST_BYTES_m13) == TRUE_m13) {
		printf_m13("Source Policy: none (not built from a signed permission-sets file)\n");
	} else {
		STR_hex_m13(hex_str, pm->source_policy_digest, (si8) REC_Perm_v10_DIGEST_BYTES_m13, "-", FALSE_m13);
		printf_m13("Source Policy (SHA-256 of the signed permission-sets file): %s\n", hex_str);
	}
	printf_m13("Contact about future studies: %s\n", (pm->contact_permitted & REC_Perm_CONTACT_FUTURE_STUDIES_m13) ? "permitted" : (pm->contact_not_permitted & REC_Perm_CONTACT_FUTURE_STUDIES_m13) ? "not permitted" : "not stated (not permitted)");
	STR_hex_m13(hex_str, pm->previous_digest, (si8) REC_Perm_v10_DIGEST_BYTES_m13, "-", FALSE_m13);
	printf_m13("Previous Record Digest: %s\n", (pm->sequence == 1) ? "none (the first)" : hex_str);
	printf_m13("Policy Reference: %s\nConsent-Form Reference: %s\nAuthor Reference: %s\nAuthor Role: %s\n", pm->policy_reference, pm->consent_reference, pm->author_reference, pm->author_role);
	printf_m13("Entries: %d\n", pm->number_of_entries);
	e = (REC_Perm_v10_ENTRY_m13 *) ((ui1 *) pm + REC_Perm_v10_BYTES_m13);
	for (i = 0; i < pm->number_of_entries; ++i, ++e) {
		w = REC_Perm_code_words_m13(e->list, e->item);
		printf_m13("  %d. %s: %s %hu.%hu", i + 1, (e->permitted == REC_Perm_PERMITTED_m13) ? "PERMITTED" : "NOT PERMITTED",
			   (e->list == REC_Perm_LIST_MED_m13) ? "MED" : (e->list == REC_Perm_LIST_DUO_m13) ? "GA4GH DUO" : (e->list == REC_Perm_LIST_HL7_m13) ? "HL7" : (e->list >= REC_Perm_LIST_SITE_FIRST_m13) ? "site list" : "unknown list", e->list, e->item);
		if (e->list == REC_Perm_LIST_HL7_m13 && e->item >= 1 && e->item <= REC_Perm_HL7_ITEMS_m13)
			printf_m13(" (%s)", REC_Perm_hl7_words_m13[e->item - 1].code);
		if (w != NULL)
			printf_m13(" %s", w);
		else if (REC_Perm_code_known_m13(e->list, e->item) != TRUE_m13)
			printf_m13(" [a code this library does not know: grants nothing]");
		printf_m13("\n     \"%s\"\n", e->description);
		w = REC_Perm_audience_words_m13(e->audience);
		printf_m13("     audience: %s; parts:%s%s%s%s; form: %s; handling:%s%s%s%s; basis: %s; expiry: ", (w != NULL) ? w : (e->audience >= REC_Perm_AUDIENCE_SITE_FIRST_m13) ? "a site's audience" : "an audience this library does not know",
			   (e->data_scope & REC_Perm_SCOPE_RAW_m13) ? " raw signals" : "", (e->data_scope & REC_Perm_SCOPE_DERIVED_m13) ? " derived data" : "", (e->data_scope & REC_Perm_SCOPE_VIDEO_m13) ? " video" : "", (e->data_scope & REC_Perm_SCOPE_AUDIO_m13) ? " audio" : "",
			   (e->data_form == REC_Perm_FORM_IDENTIFIED_m13) ? "identified" : (e->data_form == REC_Perm_FORM_DEIDENTIFIED_m13) ? "de-identified" : "either",
			   (e->handling == 0) ? " none" : "", (e->handling & REC_Perm_HANDLING_COPY_LEAVES_m13) ? " a copy may leave the custodian" : "", (e->handling & REC_Perm_HANDLING_CLOUD_m13) ? " cloud storage" : "", (e->handling & REC_Perm_HANDLING_PAST_RETENTION_m13) ? " keep past retention" : "",
			   (e->basis == REC_Perm_BASIS_PATIENT_m13) ? "the patient's wishes" : "institutional policy");
		if (e->expiry == UUTC_NO_ENTRY_m13)
			printf_m13("none\n");
		else
			printf_m13("%ld (uUTC)\n", e->expiry);
	}

	return_m13(TRUE_m13);
}


// ---- a site's permission sets: an rc-format file; each set starts "Permission Set", each entry "Permission Code".
// Set: Policy / Consent Form / Author Reference, Author Role, Contact About Future Studies. Entry: Permitted,
// Audience, Handling, Basis, Data Form, Data Scope, Expiry (µUTC / NO ENTRY), Description

// the next "%% FIELD: " / "%% VALUE: " pair from *p: TRUE_m13, FALSE_m13 at the end
tern	REC_Perm_next_field_m13(const si1 **p, si1 *field, si1 *value)
{
	const si1	*s, *eol;
	si8		n;

	*field = 0;
	for (s = *p; *s; s = (*eol) ? eol + 1 : eol) {
		eol = s + strcspn(s, "\r\n");
		n = (si8) (eol - s);
		if (n > 10 && strncmp(s, "%% FIELD: ", 10) == 0) {
			snprintf(field, RC_STRING_BYTES_m13, "%.*s", (int) (n - 10), s + 10);
			*value = 0;
		} else if (n >= 10 && strncmp(s, "%% VALUE: ", 10) == 0 && *field) {
			snprintf(value, RC_STRING_BYTES_m13, "%.*s", (int) (n - 10), s + 10);
			while (*value && value[strlen(value) - 1] == ' ')
				value[strlen(value) - 1] = 0;
			*p = (*eol) ? eol + 1 : eol;
			return(TRUE_m13);
		}
	}
	*p = s;

	return(FALSE_m13);
}


si1	*REC_Perm_read_file_m13(const si1 *path)
{
	si1		*t;
	si8		len;
	FILE_m13	*fp;

	len = G_file_length_m13(NULL, path);
	if (len < 0 || len > ((si8) 1 << 24)) {
		G_set_error_m13(E_REC_m13, "no readable permission sets file \"%s\"", (path == NULL) ? "(NULL)" : path);
		return(NULL);
	}
	t = (si1 *) malloc_m13(len + 1);
	fp = fopen_m13(path, "rf");
	if (t == NULL || fp == NULL || fread_m13((void *) t, (si8) 1, (size_t) len, fp) != len) {
		if (fp != NULL) fclose_m13(fp);
		if (t != NULL) free_m13((void *) t);
		G_set_error_m13(E_REC_m13, "could not read the permission sets file \"%s\"", path);
		return(NULL);
	}
	fclose_m13(fp);
	t[len] = 0;

	return(t);
}


si4	REC_Perm_list_sets_m13(const si1 *path, si1 (*names)[REC_Perm_v10_REFERENCE_BYTES_m13], si4 max_names)
{
	si1		*t, field[RC_STRING_BYTES_m13], value[RC_STRING_BYTES_m13];
	const si1	*p;
	si4		n;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	t = REC_Perm_read_file_m13(path);
	if (t == NULL)
		return_m13(-1);
	n = 0;
	for (p = t; REC_Perm_next_field_m13(&p, field, value) == TRUE_m13; ) {
		if (strcmp(field, "Permission Set") != 0)
			continue;
		if (strlen(value) > (size_t) (REC_Perm_v10_REFERENCE_BYTES_m13 - 1)) {  // utf8[127]: never cut short
			free_m13((void *) t);
			G_set_error_m13(E_REC_m13, "permission sets file \"%s\": the set name \"%.40s...\" is %d bytes - a set name is at most %d bytes", path, value, (si4) strlen(value), REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
			return_m13(-1);
		}
		if (names != NULL && n < max_names)
			if (snprintf(names[n], REC_Perm_v10_REFERENCE_BYTES_m13, "%s", value) >= (si4) REC_Perm_v10_REFERENCE_BYTES_m13)  // (fits: checked above)
				names[n][REC_Perm_v10_REFERENCE_BYTES_m13 - 1] = 0;
		++n;
	}
	free_m13((void *) t);

	return_m13(n);
}


tern	REC_Perm_has_word_m13(const si1 *value, const si1 *word)
{
	const si1	*s;
	si8		n = (si8) strlen(word);

	for (s = value; (s = strstr(s, word)) != NULL; s += n)
		if ((s == value || s[-1] == ',' || s[-1] == ' ') && (s[n] == 0 || s[n] == ',' || s[n] == ' '))
			return(TRUE_m13);

	return(FALSE_m13);
}


si4	REC_Perm_read_set_file_m13(const si1 *path, const si1 *set_name, REC_PERM_REQ_m13 *req, REC_Perm_v10_ENTRY_m13 *entries, si4 max_entries, si1 *texts, si8 text_bytes)
{
	si1			*t, field[RC_STRING_BYTES_m13], value[RC_STRING_BYTES_m13], *end;
	const si1		*p, *w;
	si4			n, in_set;
	ui8			list, item;
	REC_Perm_v10_ENTRY_m13	*e;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// one permission set into req & entries (set_name NULL: first); req's strings point into texts (4 x
	// REC_Perm_v10_REFERENCE_BYTES_m13); a value that is not one of its field's words is refused, naming the field
	// (unknown purpose code: read, grants nothing)

	if (req == NULL || entries == NULL || texts == NULL || text_bytes < 4 * REC_Perm_v10_REFERENCE_BYTES_m13 || max_entries < 1) {
		G_set_error_m13(E_REC_m13, "Perm set file: invalid argument");
		return_m13(-1);
	}
	t = REC_Perm_read_file_m13(path);
	if (t == NULL)
		return_m13(-1);
	memset((void *) req, 0, sizeof(REC_PERM_REQ_m13));
	memset((void *) texts, 0, (size_t) (4 * REC_Perm_v10_REFERENCE_BYTES_m13));
	req->policy_reference = texts;
	req->consent_reference = texts + REC_Perm_v10_REFERENCE_BYTES_m13;
	req->author_reference = texts + 2 * REC_Perm_v10_REFERENCE_BYTES_m13;
	req->author_role = texts + 3 * REC_Perm_v10_REFERENCE_BYTES_m13;
	req->entries = entries;
	n = 0;
	in_set = 0;  // 0 before the set, 1 in it, 2 past it
	e = NULL;
	for (p = t; in_set < 2 && REC_Perm_next_field_m13(&p, field, value) == TRUE_m13; ) {
		if (strcmp(field, "Permission Set") == 0) {
			if (strlen(value) > (size_t) (REC_Perm_v10_REFERENCE_BYTES_m13 - 1)) {  // utf8[127]: never cut short
				free_m13((void *) t);
				G_set_error_m13(E_REC_m13, "permission sets file \"%s\": the set name \"%.40s...\" is %d bytes - a set name is at most %d bytes", path, value, (si4) strlen(value), REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
				return_m13(-1);
			}
			if (in_set == 1)
				in_set = 2;
			else if (set_name == NULL || strcmp(value, set_name) == 0)
				in_set = 1;
			continue;
		}
		if (in_set != 1)
			continue;
		if (strcmp(field, "Policy Reference") == 0) {
			strncpy_m13((si1 *) req->policy_reference, value, REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
		} else if (strcmp(field, "Consent Form Reference") == 0) {
			strncpy_m13((si1 *) req->consent_reference, value, REC_Perm_v10_REFERENCE_BYTES_m13 - 1);
		} else if (strcmp(field, "Author Reference") == 0) {
			strncpy_m13((si1 *) req->author_reference, value, REC_Perm_v10_AUTHOR_BYTES_m13 - 1);
		} else if (strcmp(field, "Author Role") == 0) {
			strncpy_m13((si1 *) req->author_role, value, REC_Perm_v10_AUTHOR_BYTES_m13 - 1);
		} else if (strcmp(field, "Contact About Future Studies") == 0) {
			if (strcmp(value, "YES") == 0) req->contact_permitted |= REC_Perm_CONTACT_FUTURE_STUDIES_m13;
			else if (strcmp(value, "NO") == 0) req->contact_not_permitted |= REC_Perm_CONTACT_FUTURE_STUDIES_m13;
			else if (strcmp(value, "NO ENTRY") != 0) goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Permission Code") == 0) {
			if (n == max_entries) {
				free_m13((void *) t);
				G_set_error_m13(E_REC_m13, "permission set \"%s\": more than %d permissions", (set_name == NULL) ? "(first)" : set_name, max_entries);
				return_m13(-1);
			}
			e = entries + n++;
			memset((void *) e, 0, sizeof(REC_Perm_v10_ENTRY_m13));
			e->expiry = UUTC_NO_ENTRY_m13;
			e->data_form = REC_Perm_FORM_EITHER_m13;
			list = strtoull(value, &end, 10);
			if (*end != '.' || list == 0 || list > 65535)
				goto REC_PERM_BAD_m13;
			item = strtoull(end + 1, &end, 10);
			if (*end != 0 || item == 0 || item > 65535)
				goto REC_PERM_BAD_m13;
			e->list = (ui2) list;
			e->item = (ui2) item;
			w = REC_Perm_code_words_m13(e->list, e->item);
			if (w != NULL)
				strncpy_m13(e->description, w, REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13 - 1);
		} else if (e == NULL) {
			goto REC_PERM_BAD_m13;  // an entry's field before any Permission Code
		} else if (strcmp(field, "Permitted") == 0) {
			if (strcmp(value, "YES") == 0) e->permitted = REC_Perm_PERMITTED_m13;
			else if (strcmp(value, "NO") == 0) e->permitted = REC_Perm_NOT_PERMITTED_m13;
			else goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Audience") == 0) {
			item = strtoull(value, &end, 10);
			if (*end != 0 || item > 65535)
				goto REC_PERM_BAD_m13;
			e->audience = (ui2) item;
		} else if (strcmp(field, "Handling") == 0) {
			if (REC_Perm_has_word_m13(value, "COPY LEAVES") == TRUE_m13) e->handling |= REC_Perm_HANDLING_COPY_LEAVES_m13;
			if (REC_Perm_has_word_m13(value, "CLOUD") == TRUE_m13) e->handling |= REC_Perm_HANDLING_CLOUD_m13;
			if (REC_Perm_has_word_m13(value, "PAST RETENTION") == TRUE_m13) e->handling |= REC_Perm_HANDLING_PAST_RETENTION_m13;
			if (e->handling == 0 && strcmp(value, "NONE") != 0)
				goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Basis") == 0) {
			if (strcmp(value, "PATIENT") == 0) e->basis = REC_Perm_BASIS_PATIENT_m13;
			else if (strcmp(value, "POLICY") == 0) e->basis = REC_Perm_BASIS_POLICY_m13;
			else goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Data Form") == 0) {
			if (strcmp(value, "IDENTIFIED") == 0) e->data_form = REC_Perm_FORM_IDENTIFIED_m13;
			else if (strcmp(value, "DE-IDENTIFIED") == 0) e->data_form = REC_Perm_FORM_DEIDENTIFIED_m13;
			else if (strcmp(value, "EITHER") == 0) e->data_form = REC_Perm_FORM_EITHER_m13;
			else goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Data Scope") == 0) {
			if (REC_Perm_has_word_m13(value, "RAW SIGNALS") == TRUE_m13) e->data_scope |= REC_Perm_SCOPE_RAW_m13;
			if (REC_Perm_has_word_m13(value, "DERIVED") == TRUE_m13) e->data_scope |= REC_Perm_SCOPE_DERIVED_m13;
			if (REC_Perm_has_word_m13(value, "VIDEO") == TRUE_m13) e->data_scope |= REC_Perm_SCOPE_VIDEO_m13;
			if (REC_Perm_has_word_m13(value, "AUDIO") == TRUE_m13) e->data_scope |= REC_Perm_SCOPE_AUDIO_m13;
			if (e->data_scope == 0)
				goto REC_PERM_BAD_m13;
		} else if (strcmp(field, "Expiry") == 0) {
			if (strcmp(value, "NO ENTRY") != 0) {
				e->expiry = (si8) strtoll(value, &end, 10);
				if (*end != 0 || e->expiry <= 0)
					goto REC_PERM_BAD_m13;
			}
		} else if (strcmp(field, "Description") == 0) {
			strncpy_m13(e->description, value, REC_Perm_v10_ENTRY_DESCRIPTION_BYTES_m13 - 1);
		}
	}
	free_m13((void *) t);
	if (in_set == 0) {
		G_set_error_m13(E_REC_m13, "no permission set \"%s\" in \"%s\"", (set_name == NULL) ? "(any)" : set_name, path);
		return_m13(-1);
	}
	req->n_entries = n;

	return_m13(n);

REC_PERM_BAD_m13:
	free_m13((void *) t);
	G_set_error_m13(E_REC_m13, "permission sets file \"%s\": \"%s\" is not a value \"%s\" takes", path, value, field);
	return_m13(-1);
}


tern	REC_Perm_file_digest_m13(const si1 *path, ui1 *digest)
{
	si1		*t;
	si8		len;
	SHA_CTX_m13	ctx;

	t = REC_Perm_read_file_m13(path);
	if (t == NULL)
		return(FALSE_m13);
	len = (si8) strlen(t);
	SHA_init_tables_m13();
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, (const ui1 *) t, len);
	SHA_finalize_m13(&ctx, digest);
	free_m13((void *) t);

	return(TRUE_m13);
}


void	REC_Perm_policy_message_m13(ui1 *m, const ui1 *digest, si8 signed_time)
{
	si4	i;

	memcpy((void *) m, (const void *) REC_Perm_POLICY_PREFIX_m13, (size_t) REC_Perm_POLICY_PREFIX_BYTES_m13);
	memcpy((void *) (m + REC_Perm_POLICY_PREFIX_BYTES_m13), (const void *) digest, (size_t) SHA_HASH_BYTES_m13);
	for (i = 0; i < 8; ++i)
		m[REC_Perm_POLICY_PREFIX_BYTES_m13 + SHA_HASH_BYTES_m13 + i] = (ui1) ((ui8) signed_time >> (8 * i));
}


// a field's value in an rc-format text, in place: its start (*len its length), or NULL
const si1	*REC_Perm_value_m13(const si1 *t, const si1 *field, si8 *len)
{
	si1		head[128];
	const si1	*s, *v;

	snprintf(head, sizeof(head), "%%%% FIELD: %s\n", field);
	s = strstr(t, head);
	if (s == NULL)
		return(NULL);
	v = strstr(s + strlen(head), "%% VALUE: ");
	if (v == NULL)
		return(NULL);
	v += 10;
	*len = (si8) strcspn(v, "\r\n");

	return(v);
}


si8	REC_Perm_unhex_m13(const si1 *h, si8 n_chars, ui1 *out, si8 max)
{
	si8	i;
	si4	c, v;

	if (n_chars % 2 || n_chars / 2 > max)
		return(-1);
	for (i = 0; i < n_chars; ++i) {
		c = h[i];
		if (c >= '0' && c <= '9') v = c - '0';
		else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
		else return(-1);
		if (i % 2) out[i / 2] |= (ui1) v; else out[i / 2] = (ui1) (v << 4);
	}

	return(n_chars / 2);
}


void	REC_Perm_hex_line_m13(FILE_m13 *fp, const si1 *field, const ui1 *b, si8 n)
{
	si8	i;

	fprintf_m13(fp, "%%%% FIELD: %s\n%%%% VALUE: ", field);
	for (i = 0; i < n; ++i)
		fprintf_m13(fp, "%02x", b[i]);
	fprintf_m13(fp, "\n");
}


tern	REC_Perm_sign_policy_file_m13(const si1 *policy_path, const si1 *signature_path, si8 signed_time)
{
	ui1			digest[SHA_HASH_BYTES_m13], m[REC_Perm_POLICY_PREFIX_BYTES_m13 + SHA_HASH_BYTES_m13 + 8], sig[HSIG_SIGNATURE_BYTES_m13];
	si1			name[PATH_BYTES_m13], ext[16];
	HSIG_PUBLIC_KEY_m13	key;
	FILE_m13		*fp;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the site signs its permission-sets file once, with the registered key (any key its licence certifies); an
	// existing signature file is refused

	if (policy_path == NULL || signature_path == NULL) {
		G_set_error_m13(E_REC_m13, "policy signing: NULL argument");
		return_m13(FALSE_m13);
	}
	if (HSIG_signing_hybrid_public_key_m13(&key) != TRUE_m13) {
		G_set_error_m13(E_REC_m13, "policy signing: no signing key is registered (HSIG_set_signing_key_m13())");
		return_m13(FALSE_m13);
	}
	if (G_exists_m13(signature_path) != DOES_NOT_EXIST_m13) {
		G_set_error_m13(E_FEXIST_m13, "\"%s\" exists: a policy signature is never replaced in place (set it aside first)", signature_path);
		return_m13(FALSE_m13);
	}
	if (REC_Perm_file_digest_m13(policy_path, digest) != TRUE_m13)
		return_m13(FALSE_m13);
	REC_Perm_policy_message_m13(m, digest, signed_time);
	if (HSIG_sign_hybrid_m13(sig, HSIG_PURPOSE_DATA_USE_POLICY_m13, m, (si8) sizeof(m)) != TRUE_m13)
		return_m13(FALSE_m13);
	fp = fopen_m13(signature_path, "wf");
	if (fp == NULL)
		return_m13(FALSE_m13);
	G_path_parts_m13(policy_path, NULL, name, ext);
	fprintf_m13(fp, "%%%% the signature of a data-use permission-sets file (MED Perm policy signature): Ed25519 + ML-DSA-65, purpose \"%s\"\n", HSIG_PURPOSE_DATA_USE_POLICY_m13);
	fprintf_m13(fp, "%%%% FIELD: Signed File\n%%%% VALUE: %s%s%s\n", name, (*ext) ? "." : "", ext);
	REC_Perm_hex_line_m13(fp, "File SHA-256", digest, SHA_HASH_BYTES_m13);
	fprintf_m13(fp, "%%%% FIELD: Signed Time\n%%%% VALUE: %lld\n", (long long) signed_time);
	fprintf_m13(fp, "%%%% FIELD: Signature Algorithm\n%%%% VALUE: %u\n", HSIG_ALGORITHM_HYBRID_m13);
	REC_Perm_hex_line_m13(fp, "Signer Ed25519 Public Key", key.ed25519, EDDSA_PUBLIC_KEY_BYTES_m13);
	REC_Perm_hex_line_m13(fp, "Signer ML-DSA-65 Public Key", key.mldsa65, MLDSA_PUBLIC_KEY_BYTES_m13);
	REC_Perm_hex_line_m13(fp, "Signature", sig, HSIG_SIGNATURE_BYTES_m13);
	fclose_m13(fp);

	return_m13(TRUE_m13);
}


tern	REC_Perm_verify_policy_file_m13(const si1 *policy_path, const si1 *signature_path, ui1 *digest, si4 *key_idx)
{
	ui1				file_digest[SHA_HASH_BYTES_m13], said[SHA_HASH_BYTES_m13], m[REC_Perm_POLICY_PREFIX_BYTES_m13 + SHA_HASH_BYTES_m13 + 8], sig[HSIG_SIGNATURE_BYTES_m13];
	si1				*t, *end;
	const si1			*v;
	si8				len, signed_time;
	si4				k, n_keys;
	ui4				algorithm;
	tern				ok;
	const HSIG_PUBLIC_KEY_m13	*keys;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// TRUE: the file is the one signed (SHA-256 as signed), by a trusted hybrid key inside its valid time (real time:
	// a site file, not a session);
	// digest (may be NULL): the file's SHA-256, carried by a record built from it

	if (key_idx != NULL)
		*key_idx = -1;
	if (policy_path == NULL || signature_path == NULL) {
		G_set_error_m13(E_REC_m13, "policy verification: NULL argument");
		return_m13(FALSE_m13);
	}
	if (REC_Perm_file_digest_m13(policy_path, file_digest) != TRUE_m13)
		return_m13(FALSE_m13);
	t = REC_Perm_read_file_m13(signature_path);
	if (t == NULL)
		return_m13(FALSE_m13);
	ok = FALSE_m13;
	if ((v = REC_Perm_value_m13(t, "Signature Algorithm", &len)) == NULL || (algorithm = (ui4) strtoul(v, &end, 10)) != HSIG_ALGORITHM_HYBRID_m13) {
		G_set_error_m13(E_REC_m13, "\"%s\": not a signature algorithm this library recognises", signature_path);
	} else if ((v = REC_Perm_value_m13(t, "File SHA-256", &len)) == NULL || REC_Perm_unhex_m13(v, len, said, SHA_HASH_BYTES_m13) != SHA_HASH_BYTES_m13 || memcmp(said, file_digest, SHA_HASH_BYTES_m13) != 0) {
		G_set_error_m13(E_REC_m13, "\"%s\" is not the file its signature names (changed after signing?)", policy_path);
	} else if ((v = REC_Perm_value_m13(t, "Signed Time", &len)) == NULL || ((signed_time = (si8) strtoll(v, &end, 10)), end == v)) {
		G_set_error_m13(E_REC_m13, "\"%s\": no signed time", signature_path);
	} else if ((v = REC_Perm_value_m13(t, "Signature", &len)) == NULL || REC_Perm_unhex_m13(v, len, sig, HSIG_SIGNATURE_BYTES_m13) != HSIG_SIGNATURE_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "\"%s\": no whole signature", signature_path);
	} else {
		REC_Perm_policy_message_m13(m, file_digest, signed_time);
		n_keys = HSIG_trusted_signing_keys_m13(&keys);
		for (k = 0; k < n_keys; ++k)
			if (keys[k].algorithm == HSIG_ALGORITHM_HYBRID_m13 && HSIG_verify_m13(sig, HSIG_PURPOSE_DATA_USE_POLICY_m13, m, (si8) sizeof(m), keys + k) == TRUE_m13)
				break;
		if (k == n_keys) {
			G_set_error_m13(E_REC_m13, "no trusted key verifies the signature of \"%s\"", policy_path);
		} else if (HSIG_key_window_m13(keys + k, signed_time, 0) == HSIG_WINDOW_OUTSIDE_m13) {
			G_set_error_m13(E_REC_m13, "\"%s\" was signed outside its key's valid time", policy_path);
		} else {
			ok = TRUE_m13;
			if (key_idx != NULL)
				*key_idx = k;
			if (digest != NULL)
				memcpy((void *) digest, (const void *) file_digest, (size_t) SHA_HASH_BYTES_m13);
		}
	}
	free_m13((void *) t);

	return_m13(ok);
}


tern	REC_Perm_matches_policy_m13(const REC_HDR_m13 *rh, const si1 *policy_path, const si1 *signature_path, si1 *why, si4 why_bytes)
{
	ui1				digest[SHA_HASH_BYTES_m13];
	si1				dummy[8], (*names)[REC_Perm_v10_REFERENCE_BYTES_m13], *texts;
	si4				n_sets, i, n;
	tern				match;
	REC_PERM_REQ_m13		req;
	REC_Perm_v10_ENTRY_m13		*entries;
	const REC_Perm_v10_m13		*pm;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// TRUE: the record was copied from the signed permission-sets file & nothing added: its source-policy digest is
	// the verified file's
	// & one of the file's sets gives exactly its entries, references, author & contact

	if (why == NULL) { why = dummy; why_bytes = (si4) sizeof(dummy); }
	*why = 0;
	if (rh == NULL || REC_Perm_malformed_m13(rh) != NULL || rh->version_major != 1 || rh->version_minor != 0) {
		snprintf(why, (size_t) why_bytes, "not a well-formed version 1.0 data-use record");
		return_m13(FALSE_m13);
	}
	pm = (const REC_Perm_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (REC_Perm_verify_policy_file_m13(policy_path, signature_path, digest, NULL) != TRUE_m13) {
		snprintf(why, (size_t) why_bytes, "the permission-sets file's signature does not hold");
		return_m13(FALSE_m13);
	}
	if (memcmp((const void *) pm->source_policy_digest, (const void *) digest, (size_t) REC_Perm_v10_DIGEST_BYTES_m13) != 0) {
		snprintf(why, (size_t) why_bytes, "the record names another source policy (or none)");
		return_m13(FALSE_m13);
	}
	n_sets = REC_Perm_list_sets_m13(policy_path, NULL, 0);
	names = (si1 (*)[REC_Perm_v10_REFERENCE_BYTES_m13]) malloc_m13((si8) ((n_sets > 0) ? n_sets : 1) * REC_Perm_v10_REFERENCE_BYTES_m13);
	entries = (REC_Perm_v10_ENTRY_m13 *) malloc_m13((si8) REC_Perm_v10_MAX_ENTRIES_m13 * (si8) sizeof(REC_Perm_v10_ENTRY_m13));
	texts = (si1 *) malloc_m13((si8) (4 * REC_Perm_v10_REFERENCE_BYTES_m13));
	match = FALSE_m13;
	if (n_sets > 0 && names != NULL && entries != NULL && texts != NULL) {
		REC_Perm_list_sets_m13(policy_path, names, n_sets);
		for (i = 0; i < n_sets && match == FALSE_m13; ++i) {
			n = REC_Perm_read_set_file_m13(policy_path, names[i], &req, entries, REC_Perm_v10_MAX_ENTRIES_m13, texts, (si8) (4 * REC_Perm_v10_REFERENCE_BYTES_m13));
			if (n != pm->number_of_entries || req.contact_permitted != pm->contact_permitted || req.contact_not_permitted != pm->contact_not_permitted || \
			    strcmp(req.policy_reference, pm->policy_reference) || strcmp(req.consent_reference, pm->consent_reference) || strcmp(req.author_reference, pm->author_reference) || strcmp(req.author_role, pm->author_role))
				continue;
			if (n == 0 || memcmp((const void *) entries, (const void *) ((const ui1 *) pm + REC_Perm_v10_BYTES_m13), (size_t) n * sizeof(REC_Perm_v10_ENTRY_m13)) == 0) {
				match = TRUE_m13;
				snprintf(why, (size_t) why_bytes, "copied from set \"%s\" of the signed permission-sets file, nothing added", names[i]);
			}
		}
	}
	if (names != NULL) free_m13((void *) names);
	if (entries != NULL) free_m13((void *) entries);
	if (texts != NULL) free_m13((void *) texts);
	G_clear_error_m13();
	if (match != TRUE_m13)
		snprintf(why, (size_t) why_bytes, "no set of the signed permission-sets file gives exactly this record (something added or changed)");

	return_m13(match);
}



//*************************************************************************************//
//*****************************   SyLg: System Log Record   ***************************//
//*************************************************************************************//


tern	REC_show_SyLg_type_m13(REC_HDR_m13 *record_header)
{
	si1	*log_entry;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		log_entry = (si1 *) record_header + REC_HDR_BYTES_m13;
		if (record_header->total_record_bytes > REC_HDR_BYTES_m13 && *log_entry)  // the text runs to the record's end
			printf_m13("Log Entry:\n%.*s\n", (si4) (record_header->total_record_bytes - REC_HDR_BYTES_m13), log_entry);
		else
			printf_m13("Log Entry: no entry\n");
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized SyLg Record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//*********************   NlxP: NeuraLynx Parallel Port Record   **********************//
//*************************************************************************************//


tern	REC_show_NlxP_type_m13(REC_HDR_m13 *record_header)
{
	si1                     hex_str[HEX_STR_BYTES_m13(sizeof(ui4), 1)];
	REC_NlxP_v10_m13	*nlxp;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_NlxP_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): NlxP record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_NlxP_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		nlxp = (REC_NlxP_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		printf_m13("Value: %u\n", nlxp->value);
		printf_m13("Subport: %hhu\n", nlxp->subport);
		printf_m13("Number of Subports: %hhu\n", nlxp->number_of_subports);
		printf_m13("Trigger Mode: ");
		switch (nlxp->trigger_mode) {
		case REC_NlxP_v10_NO_TRIGGER_m13:
			printf_m13("NO TRIGGER\n");
			break;
		case REC_NlxP_v10_ANY_BIT_CHANGE_m13:
			printf_m13("ANY BIT CHANGE\n");
			break;
		case REC_NlxP_v10_HIGH_BIT_SET_m13:
			printf_m13("HIGH BIT SET\n");
			break;
		default:
			G_warning_message_m13("%s(): Unrecognized trigger mode (%hhu)", __FUNCTION__, nlxp->trigger_mode);
			break;
		}
		printf_m13("Raw Port Value: %u  (unsigned dec)\n", nlxp->raw_port_value);
		STR_hex_m13(hex_str, (ui1 *) &nlxp->raw_port_value, sizeof(ui4), "-", FALSE_m13);
		printf_m13("Raw Port Bytes: %s  (hex)\n", hex_str);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized NlxP record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//***********************   Curs: Cadwell EMG Cursor Annotation   *********************//
//*************************************************************************************//


tern    REC_show_Curs_type_m13(REC_HDR_m13 *record_header)
{
	REC_Curs_v10_m13	*curs;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Curs_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): Curs record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Curs_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		curs = (REC_Curs_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		printf_m13("ID Number: %ld\n", curs->id_number);
		printf_m13("Latency: %ld\n", curs->latency);
		printf_m13("Value: %lf\n", curs->value);
		printf_m13("Name: %.*s\n", REC_Curs_v10_NAME_BYTES_m13, curs->name);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Curs record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//****************************   Epoc: Sleep Stage Record   ***************************//
//*************************************************************************************//


tern    REC_show_Epoc_type_m13(REC_HDR_m13 *record_header)
{
	static const si1	*stages[] = { "awake", "NREM 1", "NREM 2", "NREM 3", "NREM 4", "REM" };
	static const si1	*probs[] = { "awake", "NREM 1", "NREM 2", "NREM 3", "REM" };
	static const si1	*flags[] = { "low confidence", "artefact", "seizure", "too few channels", "context changed the call", "look-ahead cut short" };
	static const si1	*inputs[] = { "intracranial", "scalp EEG", "EOG", "EMG", "EKG", "video", "breathing" };
	si4			i, n;
	REC_Epoc_v10_m13	*epoc;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (record_header->version_major != 1 || record_header->version_minor != 0) {
		G_warning_message_m13("%s(): Unrecognized Epoc Record version (%hhd.%hhd)\n", __FUNCTION__, record_header->version_major, record_header->version_minor);
		return_m13(TRUE_m13);
	}
	if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_Epoc_v10_BYTES_m13)) {  // a short body: never read past it
		G_warning_message_m13("%s(): Epoc record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_Epoc_v10_BYTES_m13));
		return_m13(TRUE_m13);
	}
	epoc = (REC_Epoc_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
	printf_m13("End Time: %ld\n", epoc->end_time);
	if (epoc->stage_code <= REC_Epoc_v10_STAGE_REM_m13)
		printf_m13("Stage: %s\n", stages[epoc->stage_code]);
	else if (epoc->stage_code == REC_Epoc_v10_STAGE_UNKNOWN_m13)
		printf_m13("Stage: unknown\n");
	else
		G_warning_message_m13("%s(): Unrecognized Epoc stage code (%hhu)\n", __FUNCTION__, epoc->stage_code);
	for (i = n = 0; i < REC_Epoc_v10_STAGE_PROBABILITY_BYTES_m13; ++i)
		n += (epoc->stage_probability[i] != REC_Epoc_v10_PROBABILITY_NO_ENTRY_m13);
	printf_m13("Stage Probabilities:%s", n ? "" : " not given");
	for (i = 0; n && i < REC_Epoc_v10_STAGE_PROBABILITY_BYTES_m13; ++i) {
		if (epoc->stage_probability[i] == REC_Epoc_v10_PROBABILITY_NO_ENTRY_m13)
			printf_m13(" %s -", probs[i]);
		else
			printf_m13(" %s %.3f", probs[i], (sf8) epoc->stage_probability[i] / (sf8) REC_Epoc_v10_PROBABILITY_SCALE_m13);
	}
	printf_m13("\nFlags:%s", (epoc->flags & ~REC_Epoc_v10_FLAG_RK_RULES_m13) ? "" : " none");
	for (i = 0; i < 6; ++i)
		if (epoc->flags & (1 << i))
			printf_m13(" [%s]", flags[i]);
	printf_m13("\nScoring Rules: %s", (epoc->flags & REC_Epoc_v10_FLAG_RK_RULES_m13) ? "Rechtschaffen & Kales" : "AASM");
	printf_m13("\nInputs:%s", epoc->inputs ? "" : " none (a human score)");
	for (i = 0; i < 7; ++i)
		if (epoc->inputs & (1 << i))
			printf_m13(" [%s]", inputs[i]);
	printf_m13("\nScorer ID: %.*s\n", REC_Epoc_v10_SCORER_ID_BYTES_m13, epoc->scorer_id);

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//**************************   ESti: Electrical Stimulation   *************************//
//*************************************************************************************//


tern	REC_show_ESti_type_m13(REC_HDR_m13 *record_header)
{
	REC_ESti_v10_m13	*esti;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_ESti_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): ESti record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_ESti_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		esti = (REC_ESti_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		printf_m13("Amplitude: %lf ", esti->amplitude);
		switch (esti->amp_unit_code) {
			case REC_ESti_v10_AMP_UNIT_MA_m13:
				printf_m13("mA\n");
				break;
			case REC_ESti_v10_AMP_UNIT_V_m13:
				printf_m13("V\n");
				break;
			case REC_ESti_v10_AMP_UNIT_NO_ENTRY_m13:
				printf_m13("(units no entry)\n");
				break;
			case REC_ESti_v10_AMP_UNIT_UNKNOWN_m13:
				printf_m13("(units unknown)\n");
				break;
			default:
				printf_m13("(unrecognized units code: %d)\n", esti->amp_unit_code);
				break;
		}
		printf_m13("Frequency: %lf (Hz)\n", esti->frequency);
		printf_m13("Pulse Width: %ld (µS)\n", esti->pulse_width);
		printf_m13("Mode: ");
		switch (esti->mode_code) {
			case REC_ESti_v10_MODE_CURRENT_m13:
				printf_m13("constant current\n");
				break;
			case REC_ESti_v10_MODE_VOLTAGE_m13:
				printf_m13("constant voltage\n");
				break;
			case REC_ESti_v10_MODE_NO_ENTRY_m13:
				printf_m13("no entry\n");
				break;
			case REC_ESti_v10_MODE_UNKNOWN_m13:
				printf_m13("unknown\n");
				break;
			default:
				G_warning_message_m13("unrecognized mode code (%d)\n", esti->mode_code);
				break;
		}

		printf_m13("Waveform: %.*s\n", REC_ESti_v10_WAVEFORM_BYTES_m13, esti->waveform);
		printf_m13("Anode: %.*s\n", REC_ESti_v10_ANODE_BYTES_m13, esti->anode);
		printf_m13("Cathode: %.*s\n", REC_ESti_v10_CATHODE_BYTES_m13, esti->cathode);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized ESti Record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//****************   CSig: Cryptographic Signature (digest / signature)   *************//
//*************************************************************************************//

// the CSig record: version 1.0 unsigned, 1.1 signed (see the CSig section of medrec_m13.h)




tern	REC_show_CSig_type_m13(REC_HDR_m13 *record_header)
{
	ui1			*var;
	si1			hex_str[HEX_STR_BYTES_m13(SHA_HASH_BYTES_m13 * 2, 1)];
	si8			body_bytes;
	REC_CSig_v10_m13	*c10;
	REC_CSig_v11_m13	*c11;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	body_bytes = (si8) record_header->total_record_bytes - (si8) REC_HDR_BYTES_m13;
	*hex_str = 0;  // STR_hex_m13() tag-sniffs its output arg: uninitialized bytes can false-match a pstr (see PSTR_m13())

	// Version 1.0 - unsigned
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		c10 = (REC_CSig_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (body_bytes < (si8) REC_CSig_v10_BYTES_m13) {
			printf_m13("Body: %ld byte(s) - too short for a version 1.0 CSig (%d-byte fixed region)\n", (si8) body_bytes, REC_CSig_v10_BYTES_m13);
			return_m13(TRUE_m13);
		}
		printf_m13("Target File UID: 0x%016lx\n", c10->target_file_UID);
		REC_show_CSig_algorithms_m13(c10->digest_algorithm, c10->signature_algorithm, c10->digest_bytes, c10->signature_bytes, c10->public_key_bytes);
		var = (ui1 *) c10 + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13;
		if (c10->digest_algorithm == REC_CSig_DIGEST_SHA256_m13 && c10->digest_bytes == (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13 && body_bytes >= (si8) REC_CSig_v10_BODY_BYTES_m13) {
			STR_hex_m13(hex_str, var, (si8) DGST_BYTES_m13, "-", FALSE_m13);
			printf_m13("Digest (data region): %s\n", hex_str);
		} else if (c10->digest_bytes) {
			printf_m13("Digest: %hu bytes (not a layout this library reads for algorithm %u)\n", c10->digest_bytes, c10->digest_algorithm);
		} else {
			printf_m13("Digest: no entry\n");
		}
		REC_show_CSig_occasion_m13(c10->occasion);
	}
	// Version 1.1 - signed
	else if (record_header->version_major == 1 && record_header->version_minor == 1) {
		c11 = (REC_CSig_v11_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (body_bytes < (si8) REC_CSig_v11_BYTES_m13) {
			printf_m13("Body: %ld byte(s) - too short for a version 1.1 CSig (%d-byte fixed region)\n", (si8) body_bytes, REC_CSig_v11_BYTES_m13);
			return_m13(TRUE_m13);
		}
		printf_m13("Target File UID: 0x%016lx\n", c11->target_file_UID);
		REC_show_CSig_algorithms_m13(c11->digest_algorithm, c11->signature_algorithm, c11->digest_bytes, c11->signature_bytes, c11->public_key_bytes);
		REC_show_CSig_occasion_m13(c11->occasion);
		printf_m13("Flags: 0x%02hhx%s\n", c11->flags, (c11->flags & REC_CSig_FLAG_TIME_IS_PLACEMENT_m13) ? " (attest time is a placement, not the signer's clock)" : "");
		printf_m13("Attest Time: %ld (%s the record time)\n", (si8) c11->attest_time, (c11->attest_time == record_header->start_time) ? "==" : "!=");
		printf_m13("Sequence: %lu\n", (ui8) c11->sequence);
		printf_m13("Session UID: 0x%016lx\nChannel UID: 0x%016lx\nSegment UID: 0x%016lx\n", c11->session_UID, c11->channel_UID, c11->segment_UID);
		printf_m13("Target Type: \"%.4s\"  Segment Number: %d\n", (si1 *) &c11->target_type_code, c11->segment_number);
		printf_m13("Data Bytes Digested: %ld  (head digested last: %u byte(s))\n", (si8) c11->data_bytes, c11->digest_head_bytes);
		STR_hex_m13(hex_str, c11->identity_digest, (si8) REC_CSig_v11_IDENTITY_DIGEST_BYTES_m13, "-", FALSE_m13);
		printf_m13("Identity Digest (session & channel names): %s\n", hex_str);
		STR_hex_m13(hex_str, c11->key_handle, (si8) REC_CSig_v11_KEY_HANDLE_BYTES_m13, "-", FALSE_m13);
		printf_m13("Signer Key Handle (per session): %s\n", hex_str);
		if (G_all_zeros_m13(c11->reference, REC_CSig_v11_REFERENCE_BYTES_m13) != TRUE_m13) {
			STR_hex_m13(hex_str, c11->reference, (si8) REC_CSig_v11_REFERENCE_BYTES_m13, "-", FALSE_m13);
			printf_m13("Reference (countersigned / superseded record): %s\n", hex_str);
		}
		var = (ui1 *) c11 + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13;
		if (c11->digest_algorithm == REC_CSig_DIGEST_SHA256_m13 && c11->digest_bytes == (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13 && body_bytes >= (si8) REC_CSig_v11_BYTES_m13 + (si8) c11->digest_bytes) {
			STR_hex_m13(hex_str, var, (si8) DGST_BYTES_m13, "-", FALSE_m13);
			printf_m13("Digest (data region): %s\n", hex_str);
		} else if (c11->digest_algorithm == REC_CSig_DIGEST_SET_ROOT_m13 && c11->digest_bytes == (ui2) REC_CSig_DIGEST_SET_ROOT_BYTES_m13 && body_bytes >= (si8) REC_CSig_v11_BYTES_m13 + (si8) c11->digest_bytes) {
			ui8	count;

			STR_hex_m13(hex_str, var, (si8) REC_SEAL_ROOT_BYTES_m13, "-", FALSE_m13);
			memcpy((void *) &count, (void *) (var + REC_SEAL_ROOT_BYTES_m13), sizeof(ui8));
			printf_m13("Seal Root: %s\nRecords Before This Seal: %lu\n", hex_str, count);
		} else {
			printf_m13("Digest: %hu bytes (not a layout this library reads for algorithm %u)\n", c11->digest_bytes, c11->digest_algorithm);
		}
		if (c11->signature_algorithm == REC_CSig_SIG_ED25519_m13 && c11->signature_bytes == (ui2) REC_CSig_SIG_ED25519_BYTES_m13 && body_bytes >= (si8) REC_CSig_v11_BYTES_m13 + (si8) c11->digest_bytes + (si8) c11->signature_bytes) {
			STR_hex_m13(hex_str, var + c11->digest_bytes, (si8) 32, "-", FALSE_m13);
			printf_m13("Signature R: %s\n", hex_str);
			STR_hex_m13(hex_str, var + c11->digest_bytes + 32, (si8) 32, "-", FALSE_m13);
			printf_m13("Signature S: %s\n", hex_str);
		} else if (c11->signature_algorithm == REC_CSig_SIG_HYBRID_m13 && c11->signature_bytes == (ui2) REC_CSig_SIG_HYBRID_BYTES_m13 && body_bytes >= (si8) REC_CSig_v11_BYTES_m13 + (si8) c11->digest_bytes + (si8) c11->signature_bytes) {
			STR_hex_m13(hex_str, var + c11->digest_bytes, (si8) 32, "-", FALSE_m13);
			printf_m13("Ed25519 Signature R: %s\n", hex_str);
			STR_hex_m13(hex_str, var + c11->digest_bytes + 32, (si8) 32, "-", FALSE_m13);
			printf_m13("Ed25519 Signature S: %s\n", hex_str);
			STR_hex_m13(hex_str, var + c11->digest_bytes + HSIG_MLDSA_OFFSET_m13, (si8) 32, "-", FALSE_m13);
			printf_m13("ML-DSA-65 Signature (first 32 of %d bytes): %s\n", MLDSA_SIGNATURE_BYTES_m13, hex_str);
		}
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized CSig record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}


void	REC_show_CSig_algorithms_m13(ui4 digest_algorithm, ui4 signature_algorithm, ui2 digest_bytes, ui2 signature_bytes, ui2 public_key_bytes)
{
	if (digest_algorithm == REC_CSig_DIGEST_SHA256_m13)
		printf_m13("Digest Algorithm: SHA-256 of the data region (%hu bytes)\n", digest_bytes);
	else if (digest_algorithm == REC_CSig_DIGEST_SET_ROOT_m13)
		printf_m13("Digest Algorithm: attestation set root (%hu bytes)\n", digest_bytes);
	else if (digest_algorithm == REC_CSig_DIGEST_NONE_m13)
		printf_m13("Digest Algorithm: none\n");
	else
		printf_m13("Digest Algorithm: not known to this library (%u; %hu bytes)\n", digest_algorithm, digest_bytes);
	if (signature_algorithm == REC_CSig_SIG_ED25519_m13)
		printf_m13("Signature Algorithm: Ed25519 alone (%hu-byte signature, %hu-byte public key)\n", signature_bytes, public_key_bytes);
	else if (signature_algorithm == REC_CSig_SIG_HYBRID_m13)
		printf_m13("Signature Algorithm: Ed25519 + ML-DSA-65, both must verify (%hu-byte signature, %hu-byte public key)\n", signature_bytes, public_key_bytes);
	else if (signature_algorithm == REC_CSig_SIG_NONE_m13)
		printf_m13("Signature Algorithm: none (digest only)\n");
	else
		printf_m13("Signature Algorithm: not known to this library (%u; %hu-byte signature, %hu-byte public key)\n", signature_algorithm, signature_bytes, public_key_bytes);

	return;
}


void	REC_show_CSig_occasion_m13(ui1 occasion)
{
	switch (occasion) {
		case REC_CSig_OCCASION_UNSPECIFIED_m13:
			printf_m13("Occasion: unspecified\n");
			break;
		case REC_CSig_OCCASION_CLOSE_m13:
			printf_m13("Occasion: file close\n");
			break;
		case REC_CSig_OCCASION_CONVERSION_m13:
			printf_m13("Occasion: format conversion\n");
			break;
		case REC_CSig_OCCASION_TRANSFER_m13:
			printf_m13("Occasion: transfer hand-off\n");
			break;
		case REC_CSig_OCCASION_ARCHIVE_m13:
			printf_m13("Occasion: archive commit\n");
			break;
		case REC_CSig_OCCASION_REPAIR_m13:
			printf_m13("Occasion: post-repair\n");
			break;
		case REC_CSig_OCCASION_REKEY_m13:
			printf_m13("Occasion: post re-encryption\n");
			break;
		case REC_CSig_OCCASION_DEMAND_m13:
			printf_m13("Occasion: on demand\n");
			break;
		case REC_CSig_OCCASION_RELABEL_m13:
			printf_m13("Occasion: header relabel (rename)\n");
			break;
		case REC_CSig_OCCASION_INGEST_m13:
			printf_m13("Occasion: ingest countersignature\n");
			break;
		case REC_CSig_OCCASION_SEAL_m13:
			printf_m13("Occasion: attestation set seal\n");
			break;
		default:
			printf_m13("Occasion: not known to this library (%hhu)\n", occasion);
			break;
	}

	return;
}


si8	REC_build_CSig_body_m13(const REC_CSig_REQ_m13 *req, ui1 *body, ui1 *version_minor)
{
	ui1			message[REC_CSig_MESSAGE_MAX_BYTES_m13];
	tern			signing;
	HSIG_PUBLIC_KEY_m13	key;
	si8			m_bytes;
	const UH_m13		*uhp;
	UH_m13			uh;
	DGST_RESULT_m13		dg;
	const DGST_RESULT_m13	*dgst;
	REC_CSig_v10_m13	*c10;
	REC_CSig_v11_m13	*c11;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// fills a CSig body: SIGNED 1.1 when a signing key is registered (HSIG_set_signing_key_m13()), else UNSIGNED 1.0
	// (*version_minor says which). A signed one binds target UIDs, type code, segment number & header names. Never a
	// silent downgrade: a failing signer is FALSE_m13. Returns body bytes before padding (56 / 3629), or FALSE_m13

	if (req == NULL || body == NULL) {
		G_set_error_m13(E_REC_m13, "CSig build: NULL argument");
		return_m13(FALSE_m13);
	}
	if (version_minor != NULL)
		*version_minor = 0;

	// the digest
	dgst = req->dgst;
	if (dgst == NULL) {
		if (req->target_file_path == NULL) {
			G_set_error_m13(E_REC_m13, "CSig build: no digest & no file to digest");
			return_m13(FALSE_m13);
		}
		if (DGST_file_m13(req->target_file_path, &dg) != TRUE_m13)
			return_m13(FALSE_m13);  // error set by DGST_file_m13()
		dgst = &dg;
	}

	// the header
	uhp = req->target_uh;
	signing = HSIG_signing_hybrid_public_key_m13(&key);
	if (uhp == NULL && req->target_file_path != NULL && (signing == TRUE_m13 || req->target_file_UID == UID_NO_ENTRY_m13)) {
		if (G_read_universal_header_m13(req->target_file_path, &uh) == NULL)
			return_m13(FALSE_m13);
		uhp = &uh;
	}
	if (uhp != NULL && req->target_file_UID != UID_NO_ENTRY_m13 && uhp->file_UID != req->target_file_UID) {
		G_set_error_m13(E_REC_m13, "CSig build: the file UID given (0x%016lx) is not the header's (0x%016lx)", req->target_file_UID, uhp->file_UID);
		return_m13(FALSE_m13);
	}
	if (uhp == NULL && req->target_file_UID == UID_NO_ENTRY_m13) {
		G_set_error_m13(E_REC_m13, "CSig build: no file UID & no header to take it from");
		return_m13(FALSE_m13);
	}

	if (signing != TRUE_m13 && req->sequence != 0) {  // a sequence RESERVED for a signed attestation, key gone: never an unsigned record instead (the number stays a gap)
		G_set_error_m13(E_REC_m13, "CSig build: sequence %llu was reserved for a signed attestation but no signing key is registered now: not written unsigned", (unsigned long long) req->sequence);
		return_m13(FALSE_m13);
	}
	// version 1.0 - unsigned
	if (signing != TRUE_m13) {
		c10 = (REC_CSig_v10_m13 *) body;
		memset((void *) c10, 0, sizeof(REC_CSig_v10_m13));
		c10->target_file_UID = (uhp != NULL) ? uhp->file_UID : req->target_file_UID;
		c10->digest_algorithm = REC_CSig_DIGEST_SHA256_m13;
		c10->signature_algorithm = REC_CSig_SIG_NONE_m13;
		c10->digest_bytes = (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13;
		c10->signature_bytes = 0;
		c10->public_key_bytes = 0;
		c10->occasion = req->occasion;
		memcpy((void *) (body + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13), (void *) dgst->digest, (size_t) DGST_BYTES_m13);
		return_m13((si8) REC_CSig_v10_BODY_BYTES_m13);
	}

	// version 1.1 - signed
	if (uhp == NULL) {
		G_set_error_m13(E_REC_m13, "CSig build: a signed attestation needs the target's universal header (pass it, or the file's path)");
		return_m13(FALSE_m13);
	}
	if (req->sequence == 0) {
		G_set_error_m13(E_REC_m13, "CSig build: sequence 0 - the caller reserves the sequence (REC_CSig_next_sequence_m13(), or its own counter)");
		return_m13(FALSE_m13);
	}
	c11 = (REC_CSig_v11_m13 *) body;
	memset((void *) c11, 0, sizeof(REC_CSig_v11_m13));
	c11->target_file_UID = uhp->file_UID;
	c11->digest_algorithm = REC_CSig_DIGEST_SHA256_m13;
	c11->signature_algorithm = REC_CSig_SIG_HYBRID_m13;
	c11->digest_bytes = (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13;
	c11->signature_bytes = (ui2) REC_CSig_SIG_HYBRID_BYTES_m13;
	c11->public_key_bytes = 0;
	c11->occasion = req->occasion;
	c11->flags = req->flags;
	c11->attest_time = req->attest_time;
	c11->sequence = req->sequence;
	c11->session_UID = uhp->session_UID;
	c11->channel_UID = uhp->channel_UID;
	c11->segment_UID = uhp->segment_UID;
	c11->target_type_code = uhp->type_code;
	c11->segment_number = uhp->segment_number;
	if (req->reference != NULL)
		memcpy((void *) c11->reference, (void *) req->reference, (size_t) REC_CSig_v11_REFERENCE_BYTES_m13);
	if (REC_CSig_identity_digest_m13(uhp, c11->identity_digest) != TRUE_m13)
		return_m13(FALSE_m13);
	if (REC_CSig_key_handle_m13(c11->key_handle, REC_CSig_SIG_HYBRID_m13, uhp->session_UID, &key) != TRUE_m13)
		return_m13(FALSE_m13);
	c11->data_bytes = dgst->data_bytes;
	c11->digest_head_bytes = dgst->head_bytes;
	memcpy((void *) (body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13), (void *) dgst->digest, (size_t) DGST_BYTES_m13);

	// the signature, over M
	m_bytes = REC_CSig_message_m13(message, body, (si8) REC_CSig_v11_BYTES_m13 + (si8) REC_CSig_DIGEST_SHA256_BYTES_m13);
	if (m_bytes == FALSE_m13)
		return_m13(FALSE_m13);
	if (HSIG_sign_hybrid_m13(body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13 + REC_CSig_DIGEST_SHA256_BYTES_m13, HSIG_PURPOSE_ATTESTATION_m13, message, m_bytes) != TRUE_m13) {
		G_set_error_m13(E_REC_m13, "CSig build: the attestation could not be signed (a signing key is registered: not written unsigned)");
		return_m13(FALSE_m13);
	}
	if (version_minor != NULL)
		*version_minor = 1;

	return_m13((si8) REC_CSig_v11_BODY_BYTES_m13);
}


tern	REC_CSig_identity_digest_m13(const UH_m13 *uh, ui1 *digest)
{
	SHA_CTX_m13	ctx;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the identity a signature pins: SHA-256 over the universal header's session_name & channel_name AS STORED
	// (NAME_BYTES_m13 each, zero padded);
	// every other header field is outside the attestation

	if (uh == NULL || digest == NULL) {
		G_set_error_m13(E_REC_m13, "identity digest: NULL argument");
		return_m13(FALSE_m13);
	}
	SHA_init_tables_m13();  // self-guarding
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, (const ui1 *) uh->session_name, (si8) NAME_BYTES_m13);
	SHA_update_m13(&ctx, (const ui1 *) uh->channel_name, (si8) NAME_BYTES_m13);
	SHA_finalize_m13(&ctx, digest);

	return_m13(TRUE_m13);
}


tern	REC_CSig_key_handle_m13(ui1 *handle, ui4 signature_algorithm, ui8 session_UID, const HSIG_PUBLIC_KEY_m13 *key)
{
	ui1		hash[SHA_HASH_BYTES_m13], le[12];
	si4		i;
	SHA_CTX_m13	ctx;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// signer's key handle, PER SESSION: SHA-256(REC_CSig_KEY_HANDLE_PREFIX_m13 (with its zero) || signature_algorithm
	// (ui4 LE) || session_UID (ui8 LE) || Ed25519 public key (|| ML-DSA-65 key: hybrid))[0:16]. Differs per session
	// (no linking). A ROUTING HINT, never a credential: the signature must still verify

	if (handle == NULL || key == NULL) {
		G_set_error_m13(E_REC_m13, "key handle: NULL argument");
		return_m13(FALSE_m13);
	}
	if (key->algorithm != signature_algorithm || (signature_algorithm != REC_CSig_SIG_ED25519_m13 && signature_algorithm != REC_CSig_SIG_HYBRID_m13)) {
		G_set_error_m13(E_REC_m13, "key handle: a key of algorithm %u for signature algorithm %u", key->algorithm, signature_algorithm);
		return_m13(FALSE_m13);
	}
	for (i = 0; i < 4; ++i)
		le[i] = (ui1) (signature_algorithm >> (8 * i));
	for (i = 0; i < 8; ++i)
		le[4 + i] = (ui1) (session_UID >> (8 * i));
	SHA_init_tables_m13();  // self-guarding
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, (const ui1 *) REC_CSig_KEY_HANDLE_PREFIX_m13, (si8) REC_CSig_KEY_HANDLE_PREFIX_BYTES_m13);
	SHA_update_m13(&ctx, le, (si8) sizeof(le));
	SHA_update_m13(&ctx, key->ed25519, (si8) EDDSA_PUBLIC_KEY_BYTES_m13);
	if (signature_algorithm == REC_CSig_SIG_HYBRID_m13)
		SHA_update_m13(&ctx, key->mldsa65, (si8) MLDSA_PUBLIC_KEY_BYTES_m13);
	SHA_finalize_m13(&ctx, hash);
	memcpy((void *) handle, (void *) hash, (size_t) REC_CSig_v11_KEY_HANDLE_BYTES_m13);

	return_m13(TRUE_m13);
}


void	REC_CSig_level_dir_m13(const si1 *target_file_path, si1 *level_dir)
{
	si1	dir[PATH_BYTES_m13];
	si8	len;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// directory a file's attestations live in (target's CHANNEL directory, so channel subsets carry theirs); a segment
	// file's is the segment's parent;
	// a channel- or session-level file's is its own directory

	G_path_parts_m13(target_file_path, dir, NULL, NULL);
	len = (si8) strlen(dir);
	if (len > 5 && (strcmp(dir + len - 5, "." TS_SEG_TYPE_STR_m13) == 0 || strcmp(dir + len - 5, "." VID_SEG_TYPE_STR_m13) == 0))
		G_path_parts_m13(dir, level_dir, NULL, NULL);  // a segment file: its channel is the parent
	else
		strncpy_m13(level_dir, dir, PATH_BYTES_m13 - 1);

	return_void_m13;
}


si8	REC_CSig_message_m13(ui1 *message, const ui1 *body, si8 body_bytes)
{
	ui1			*p;
	si8			d;
	const REC_CSig_v11_m13	*c11;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// THE SIGNED MESSAGE of a 1.1 record: REC_CSig_MESSAGE_PREFIX_m13 (with its zero) || "CSig" || 0x01 0x01 || fixed
	// region AS STORED || digest element AS STORED (never re-serialized; signature need not be present). Returns
	// message bytes (REC_CSig_MESSAGE_BYTES_m13 for digest algorithm 1), or FALSE_m13: malformed (error set)

	if (message == NULL || body == NULL) {
		G_set_error_m13(E_REC_m13, "CSig message: NULL argument");
		return_m13(FALSE_m13);
	}
	if (body_bytes < (si8) REC_CSig_v11_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "CSig message: a %ld-byte body is shorter than the version 1.1 fixed region (%d)", body_bytes, REC_CSig_v11_BYTES_m13);
		return_m13(FALSE_m13);
	}
	c11 = (const REC_CSig_v11_m13 *) body;
	d = (si8) c11->digest_bytes;
	if (d <= 0 || d > (si8) REC_CSig_DIGEST_MAX_BYTES_m13 || body_bytes < (si8) REC_CSig_v11_BYTES_m13 + d) {
		G_set_error_m13(E_REC_m13, "CSig message: the digest element (%ld bytes declared) is not within the %ld-byte body", d, body_bytes);
		return_m13(FALSE_m13);
	}
	p = message;
	memcpy((void *) p, (void *) REC_CSig_MESSAGE_PREFIX_m13, (size_t) REC_CSig_MESSAGE_PREFIX_BYTES_m13);
	p += REC_CSig_MESSAGE_PREFIX_BYTES_m13;
	memcpy((void *) p, (void *) REC_CSig_TYPE_STRING_m13, (size_t) 4);
	p += 4;
	*p++ = 1;  // version_major
	*p++ = 1;  // version_minor
	memcpy((void *) p, (void *) body, (size_t) REC_CSig_v11_BYTES_m13);
	p += REC_CSig_v11_BYTES_m13;
	memcpy((void *) p, (void *) (body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13), (size_t) d);
	p += d;

	return_m13((si8) (p - message));
}


tern	REC_CSig_scan_m13(const si1 *level_path, tern (*visit)(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset), void *arg)
{
	ui1		body[REC_CSig_SCAN_BYTES_m13];
	si1		level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];
	si8		n_idx, i, body_bytes;
	REC_HDR_m13	rh;
	REC_IDX_m13	*inds;
	FILE_m13	*fp;

	if (level_path == NULL || visit == NULL) {
		G_set_error_m13(E_REC_m13, "NULL argument");
		return(FALSE_m13);
	}
	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);
	if (G_exists_m13(ri_path) != FILE_EXISTS_m13 || G_exists_m13(rd_path) != FILE_EXISTS_m13)
		return(UNKNOWN_m13);  // no record pair: nothing was ever attested here

	// the index, whole
	fp = fopen_m13(ri_path, "rf");
	if (fp == NULL)
		return(FALSE_m13);
	n_idx = (fp->len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
	if (n_idx <= 0) {
		fclose_m13(&fp);
		return(UNKNOWN_m13);
	}
	inds = (REC_IDX_m13 *) malloc_m13((size_t) (n_idx * (si8) INDEX_BYTES_m13));
	if (inds == NULL || fseek_m13(fp, (si8) UH_BYTES_m13, SEEK_SET) != 0 || fread_m13((void *) inds, INDEX_BYTES_m13, (size_t) n_idx, fp) != n_idx) {
		fclose_m13(&fp);
		if (inds != NULL)
			free_m13((void *) inds);
		G_set_error_m13(E_REC_m13, "could not read the records index \"%s\"", ri_path);
		return(FALSE_m13);
	}
	fclose_m13(&fp);

	// the CSig records (never encrypted: no password context needed); an index entry whose record cannot be read is an
	// ERROR, not a skip
	fp = fopen_m13(rd_path, "rf");
	if (fp == NULL) {
		free_m13((void *) inds);
		return(FALSE_m13);
	}
	for (i = 0; i < n_idx; ++i) {
		if (inds[i].type_code != REC_CSig_TYPE_CODE_m13)
			continue;
		if (fseek_m13(fp, inds[i].file_offset, SEEK_SET) != 0 || fread_m13((void *) &rh, REC_HDR_BYTES_m13, (size_t) 1, fp) != 1) {
			fclose_m13(&fp);
			free_m13((void *) inds);
			G_set_error_m13(E_REC_m13, "could not read the CSig record at offset %ld of \"%s\"", (si8) inds[i].file_offset, rd_path);
			return(FALSE_m13);
		}
		if (rh.type_code != REC_CSig_TYPE_CODE_m13 || rh.version_major != 1 || rh.encryption_level != NO_ENCRYPTION_m13)
			continue;  // not a CSig this library reads
		body_bytes = (si8) rh.total_record_bytes - (si8) REC_HDR_BYTES_m13;
		if (body_bytes <= 0)
			continue;
		if (body_bytes > (si8) REC_CSig_SCAN_BYTES_m13)
			body_bytes = (si8) REC_CSig_SCAN_BYTES_m13;
		if (fread_m13((void *) body, sizeof(ui1), (size_t) body_bytes, fp) != body_bytes) {
			fclose_m13(&fp);
			free_m13((void *) inds);
			G_set_error_m13(E_REC_m13, "could not read the CSig record at offset %ld of \"%s\"", (si8) inds[i].file_offset, rd_path);
			return(FALSE_m13);
		}
		if (visit(arg, &rh, body, body_bytes, inds[i].file_offset) != TRUE_m13)
			break;
	}
	fclose_m13(&fp);
	free_m13((void *) inds);

	return(TRUE_m13);
}


tern	REC_CSig_next_sequence_visit_m13(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset)
{
	REC_CSig_SEQ_SCAN_m13	*s = (REC_CSig_SEQ_SCAN_m13 *) arg;
	const REC_CSig_v11_m13	*c11;

	(void) offset;
	if (rh->version_minor != 1 || body_bytes < (si8) REC_CSig_v11_BYTES_m13)
		return(TRUE_m13);
	c11 = (const REC_CSig_v11_m13 *) body;
	if (c11->sequence > s->max_sequence)
		s->max_sequence = c11->sequence;

	return(TRUE_m13);
}


si8	REC_CSig_next_sequence_m13(const si1 *level_path)
{
	tern			r;
	REC_CSig_SEQ_SCAN_m13	s;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// next SIGNED attestation sequence of a level's pair: 1 + the highest present (a gap = an attestation that did not
	// land or was removed; a duplicate = writers that did not see each other); 1 when none; FALSE_m13: unreadable
	// (error set). A long-lived writer keeps its own counter, initialized from this

	s.max_sequence = 0;
	r = REC_CSig_scan_m13(level_path, REC_CSig_next_sequence_visit_m13, (void *) &s);
	if (r == FALSE_m13)
		return_m13(FALSE_m13);

	return_m13((si8) s.max_sequence + 1);
}


tern	REC_find_CSig_visit_m13(void *arg, const REC_HDR_m13 *rh, const ui1 *body, si8 body_bytes, si8 offset)
{
	ui8			uid, seq;
	ui1			occasion;
	si8			data_bytes;
	ui4			head_bytes;
	const ui1		*digest;
	REC_CSig_FIND_SCAN_m13	*s = (REC_CSig_FIND_SCAN_m13 *) arg;
	REC_CSig_FOUND_m13	*f = s->found;
	const REC_CSig_v10_m13	*c10;
	const REC_CSig_v11_m13	*c11;

	if (rh->version_minor == 1) {
		if (body_bytes < (si8) REC_CSig_v11_BYTES_m13 + (si8) REC_CSig_DIGEST_SHA256_BYTES_m13)
			return(TRUE_m13);
		c11 = (const REC_CSig_v11_m13 *) body;
		if (c11->digest_algorithm != REC_CSig_DIGEST_SHA256_m13 || c11->digest_bytes != (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13 || c11->sequence == 0)
			return(TRUE_m13);
		uid = c11->target_file_UID;
		seq = c11->sequence;
		occasion = c11->occasion;
		data_bytes = c11->data_bytes;
		head_bytes = c11->digest_head_bytes;
		digest = body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13;
	} else if (rh->version_minor == 0) {
		if (body_bytes < (si8) REC_CSig_v10_BODY_BYTES_m13)
			return(TRUE_m13);
		c10 = (const REC_CSig_v10_m13 *) body;
		if (c10->digest_algorithm != REC_CSig_DIGEST_SHA256_m13 || c10->digest_bytes != (ui2) REC_CSig_DIGEST_SHA256_BYTES_m13)
			return(TRUE_m13);
		uid = c10->target_file_UID;
		seq = 0;
		occasion = c10->occasion;
		data_bytes = 0;
		head_bytes = 0;
		digest = body + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13;
	} else {
		return(TRUE_m13);
	}
	if (uid != s->target_file_UID)
		return(TRUE_m13);
	if (s->have == TRUE_m13) {  // newest: a signed one by sequence; signed outranks unsigned; unsigned by time, a tie to the later record
		if (f->sequence != 0 || seq != 0) {
			if (seq <= f->sequence)
				return(TRUE_m13);
		} else if (rh->start_time < f->record_time || (rh->start_time == f->record_time && offset < f->offset)) {
			return(TRUE_m13);
		}
	}
	f->record_time = rh->start_time;
	f->offset = offset;
	f->sequence = seq;
	f->occasion = occasion;
	f->version_minor = rh->version_minor;
	memset((void *) &f->dgst, 0, sizeof(DGST_RESULT_m13));
	memcpy((void *) f->dgst.digest, (void *) digest, (size_t) DGST_BYTES_m13);
	f->dgst.data_bytes = data_bytes;
	f->dgst.head_bytes = head_bytes;
	s->have = TRUE_m13;

	return(TRUE_m13);
}


tern	REC_find_CSig_m13(const si1 *level_path, ui8 target_file_UID, REC_CSig_FOUND_m13 *found)
{
	tern			r;
	REC_CSig_FIND_SCAN_m13	s;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// a file's NEWEST attestation in a level's record pair: signed (1.1) by sequence, always outranking unsigned;
	// unsigned (1.0) by record time (tie: later). TRUE_m13 found (filled); UNKNOWN_m13 none; FALSE_m13 records
	// unreadable (error set)

	if (found == NULL) {
		G_set_error_m13(E_REC_m13, "NULL argument");
		return_m13(FALSE_m13);
	}
	memset((void *) found, 0, sizeof(REC_CSig_FOUND_m13));
	s.target_file_UID = target_file_UID;
	s.have = FALSE_m13;
	s.found = found;
	r = REC_CSig_scan_m13(level_path, REC_find_CSig_visit_m13, (void *) &s);
	if (r != TRUE_m13)
		return_m13(r);

	return_m13((s.have == TRUE_m13) ? TRUE_m13 : UNKNOWN_m13);
}


tern	REC_verify_CSig_m13(const ui1 *body, si8 body_bytes, const HSIG_PUBLIC_KEY_m13 *key)
{
	ui1			message[REC_CSig_MESSAGE_MAX_BYTES_m13];
	si8			m_bytes, d, sg;
	const ui1		*sig;
	const REC_CSig_v11_m13	*c11;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// a 1.1 body's signature under ONE trust-set entry of its own algorithm: TRUE_m13 valid, FALSE_m13 invalid;
	// UNKNOWN_m13 nothing claimed (malformed body, algorithm not verified here, or not the key's: a hybrid key never
	// verifies an Ed25519-only signature; a reader says "not trusted", not forgery)

	if (body == NULL || key == NULL || body_bytes < (si8) REC_CSig_v11_BYTES_m13)
		return_m13(UNKNOWN_m13);
	c11 = (const REC_CSig_v11_m13 *) body;
	if (c11->public_key_bytes != 0 || c11->signature_algorithm != key->algorithm)
		return_m13(UNKNOWN_m13);
	if (!(c11->signature_algorithm == REC_CSig_SIG_ED25519_m13 && c11->signature_bytes == (ui2) REC_CSig_SIG_ED25519_BYTES_m13) && \
	    !(c11->signature_algorithm == REC_CSig_SIG_HYBRID_m13 && c11->signature_bytes == (ui2) REC_CSig_SIG_HYBRID_BYTES_m13))
		return_m13(UNKNOWN_m13);
	d = (si8) c11->digest_bytes;
	sg = (si8) c11->signature_bytes;
	if (d <= 0 || d > (si8) REC_CSig_DIGEST_MAX_BYTES_m13 || body_bytes < (si8) REC_CSig_v11_BYTES_m13 + d + sg)
		return_m13(UNKNOWN_m13);
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	m_bytes = REC_CSig_message_m13(message, body, body_bytes);
	G_pop_behavior_m13();
	if (m_bytes == FALSE_m13) {
		G_clear_error_m13();
		return_m13(UNKNOWN_m13);
	}
	sig = body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13 + d;
	if (c11->signature_algorithm == REC_CSig_SIG_ED25519_m13)
		return_m13((EDDSA_verify_m13(sig, message, m_bytes, key->ed25519) == TRUE_m13) ? TRUE_m13 : FALSE_m13);

	return_m13((HSIG_verify_m13(sig, (c11->digest_algorithm == REC_CSig_DIGEST_SET_ROOT_m13) ? HSIG_PURPOSE_SEAL_m13 : HSIG_PURPOSE_ATTESTATION_m13, message, m_bytes, key) == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


// THE CUSTODY RULE, shared by writers: with a signing key *sequence = the level's next; without one, a target
// whose newest attestation here is SIGNED is refused ("custody broken"), never downgraded, & *sequence = 0.
// TRUE_m13 may write; FALSE_m13 refused or records unreadable (error set)
tern	REC_CSig_custody_ok_m13(const si1 *level_path, const si1 *target_file_path, ui8 target_file_UID, si8 *sequence)
{
	ui8			uid;
	UH_m13			uh;
	REC_CSig_FOUND_m13	found;

	*sequence = 0;
	if (HSIG_signing_public_key_m13(NULL) == TRUE_m13) {
		*sequence = REC_CSig_next_sequence_m13(level_path);
		if (*sequence == FALSE_m13)
			return(FALSE_m13);
		return(TRUE_m13);
	}
	uid = target_file_UID;
	if (uid == UID_NO_ENTRY_m13 && target_file_path != NULL) {
		if (G_read_universal_header_m13(target_file_path, &uh) == NULL)
			return(FALSE_m13);
		uid = uh.file_UID;
	}
	if (uid == UID_NO_ENTRY_m13)
		return(TRUE_m13);  // nothing to look up (the builder decides what it can do)
	if (REC_find_CSig_m13(level_path, uid, &found) == FALSE_m13)
		return(FALSE_m13);  // the record pair could not be read (error set)
	if (found.version_minor == 1) {
		G_set_error_m13(E_REC_m13, "\"%s\" carries a SIGNED attestation (sequence %lu) & no signing key is registered: an unsigned attestation would break its custody - not written (register the key, or export)", (target_file_path != NULL) ? target_file_path : "the target", found.sequence);
		return(FALSE_m13);
	}

	return(TRUE_m13);
}


tern	REC_write_CSig_m13(const si1 *level_path, si8 record_time, const si1 *target_file_path, ui8 target_file_UID, ui1 occasion, const DGST_RESULT_m13 *dgst)
{
	ui1		rec[REC_HDR_BYTES_m13 + REC_CSig_v11_BODY_BYTES_m13 + REC_BODY_ALIGNMENT_BYTES_m13], version_minor;
	tern		new_in_order, has_term;
	si1		level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];
	si8		body_bytes, rd_offset, n_tail, sequence;
	REC_HDR_m13	*rh;
	REC_IDX_m13	ri, tail[2], *last_real;
	REC_CSig_REQ_m13	req;
	FPS_m13		*fps;
	FILE_m13	*peek_fp;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// appends one CSig record to the level's records data file & one entry to its index. Pass the target's CHANNEL
	// directory (.ticd / .vicd) so a copied channel subset carries its attestations. Records & parity files are NOT valid
	// targets. record_time: oUTC; never encrypted. SIGNED (1.1) with a signing key, else UNSIGNED (1.0).

	// build the record; NEVER an unsigned attestation over a signed history (REC_CSig_custody_ok_m13())
	if (REC_CSig_custody_ok_m13(level_path, target_file_path, target_file_UID, &sequence) != TRUE_m13)
		return_m13(FALSE_m13);
	memset(rec, 0, sizeof(rec));
	memset((void *) &req, 0, sizeof(REC_CSig_REQ_m13));
	req.target_file_path = target_file_path;
	req.target_file_UID = target_file_UID;
	req.occasion = occasion;
	req.sequence = (ui8) sequence;
	req.attest_time = record_time;
	req.dgst = dgst;
	rh = (REC_HDR_m13 *) rec;
	body_bytes = REC_build_CSig_body_m13(&req, rec + REC_HDR_BYTES_m13, &version_minor);
	if (body_bytes == FALSE_m13)
		return_m13(FALSE_m13);
	rh->total_record_bytes = (ui4) (G_pad_m13(rec + REC_HDR_BYTES_m13, body_bytes, REC_BODY_ALIGNMENT_BYTES_m13) + REC_HDR_BYTES_m13);
	rh->start_time = record_time;
	rh->type_code = REC_CSig_TYPE_CODE_m13;
	rh->version_major = 1;
	rh->version_minor = version_minor;
	rh->encryption_level = NO_ENCRYPTION_m13;

	// level records paths
	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);

	// record order maintenance (see G_read_records_m13()): does this append keep the file temporally ordered?
	// lib_mod_time is DICTATED to the file system after the appends. A SETTLED index ends in a Term entry readers rely on
	// being LAST, so it is REFUSED here; emitters write attestations BEFORE settling the records files.
	new_in_order = TRUE_m13;
	has_term = FALSE_m13;
	n_tail = 0;
	peek_fp = fopen_m13(ri_path, "rf");
	if (peek_fp != NULL) {
		n_tail = (peek_fp->len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
		if (n_tail > 2)
			n_tail = 2;
		if (n_tail > 0) {
			if (fseek_m13(peek_fp, peek_fp->len - (n_tail * (si8) INDEX_BYTES_m13), SEEK_SET) == 0) {
				if (fread_m13(tail, INDEX_BYTES_m13, (size_t) n_tail, peek_fp) == n_tail) {  // fread_m13() returns si8, as n_tail is
					last_real = tail + (n_tail - 1);
					if (last_real->type_code == REC_Term_TYPE_CODE_m13) {
						has_term = TRUE_m13;
						last_real = (n_tail == 2) ? tail : NULL;  // the entry ahead of the Term, if any
					}
					if (last_real != NULL)
						if (record_time < last_real->start_time || last_real->start_time == TIME_NO_ENTRY_m13)
							new_in_order = FALSE_m13;
				}
			}
		}
		fclose_m13(peek_fp);
	}
	if (has_term == TRUE_m13) {
		G_set_error_m13(E_REC_m13, "records index \"%s\" is settled (terminal index entry present): attestations must be written before the terminal entry (write CSigs, then settle the records files; a post-hoc attestation: REC_write_CSig_settled_m13())", ri_path);
		return_m13(FALSE_m13);
	}

	// append record to records data
	fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, rd_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
	if (fps == NULL) {
		G_set_error_m13(E_REC_m13, "CSig could not open records data \"%s\"", rd_path);
		return_m13(FALSE_m13);
	}
	rd_offset = fps->params.fp->len;  // index entry points at the appended record
	if (FPS_realloc_m13(fps, (si8) rh->total_record_bytes) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	memcpy(fps->data_ptrs, rec, (size_t) rh->total_record_bytes);
	if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) rh->total_record_bytes, 1) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	fps->uh->ordered = (fps->uh->ordered == TRUE_m13 && new_in_order == TRUE_m13) ? TRUE_m13 : FALSE_m13;  // maintained, honestly (lib_mod_time stamped & dictated by FPS_close_m13())
	if (FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0) == FALSE_m13) {  // settle the universal header
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	FPS_free_m13(&fps);

	// append entry to records indices
	memset(&ri, 0, sizeof(REC_IDX_m13));
	ri.file_offset = rd_offset;
	ri.start_time = record_time;
	ri.type_code = REC_CSig_TYPE_CODE_m13;
	ri.version_major = 1;
	ri.version_minor = version_minor;
	ri.encryption_level = NO_ENCRYPTION_m13;
	fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
	if (fps == NULL) {
		G_set_error_m13(E_REC_m13, "CSig could not open records indices \"%s\"", ri_path);
		return_m13(FALSE_m13);
	}
	if (FPS_realloc_m13(fps, (si8) INDEX_BYTES_m13) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	memcpy(fps->data_ptrs, &ri, (size_t) INDEX_BYTES_m13);
	if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) INDEX_BYTES_m13, 1) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	fps->uh->ordered = (fps->uh->ordered == TRUE_m13 && new_in_order == TRUE_m13) ? TRUE_m13 : FALSE_m13;  // maintained, honestly (lib_mod_time stamped & dictated by FPS_close_m13())
	if (FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	FPS_free_m13(&fps);  // FPS_close_m13() (via the free) stamps lib_mod_time & dictates the file system mtime - the handshake

	return_m13(TRUE_m13);
}


tern	REC_write_CSig_settled_m13(const si1 *level_path, si8 record_time, const si1 *target_file_path, ui8 target_file_UID, ui1 occasion, const DGST_RESULT_m13 *dgst)
{
	tern		has_term, r;
	si1		level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];
	si8		n_idx, i, rd_len;
	crc4		body;
	REC_IDX_m13	term, *inds;
	FPS_m13		*fps;
	FILE_m13	*fp;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// POST-HOC attestation (REPAIR, REKEY, DEMAND, ARCHIVE, TRANSFER) on a level whose records files are SETTLED: the
	// deliberate UN-SETTLE / RE-TERMINATE path (REC_write_CSig_m13() refuses those). Term entry removed (body CRC
	// refolded), CSig appended, Term appended again, last. Unsigned over a signed history is refused.

	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);

	// the index, whole: is it settled?
	has_term = FALSE_m13;
	inds = NULL;
	fp = fopen_m13(ri_path, "rf");
	if (fp == NULL) {
		G_set_error_m13(E_REC_m13, "no records index at \"%s\"", ri_path);
		return_m13(FALSE_m13);
	}
	n_idx = (fp->len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
	if (n_idx > 0) {
		inds = (REC_IDX_m13 *) malloc_m13((size_t) (n_idx * (si8) INDEX_BYTES_m13));
		if (inds == NULL || fseek_m13(fp, (si8) UH_BYTES_m13, SEEK_SET) != 0 || fread_m13((void *) inds, INDEX_BYTES_m13, (size_t) n_idx, fp) != n_idx) {
			fclose_m13(fp);
			if (inds != NULL) free_m13((void *) inds);
			G_set_error_m13(E_REC_m13, "could not read the records index \"%s\"", ri_path);
			return_m13(FALSE_m13);
		}
		if (inds[n_idx - 1].type_code == REC_Term_TYPE_CODE_m13) {
			has_term = TRUE_m13;
			term = inds[n_idx - 1];
		}
	}
	fclose_m13(fp);
	if (has_term == FALSE_m13) {
		if (inds != NULL) free_m13((void *) inds);
		return_m13(REC_write_CSig_m13(level_path, record_time, target_file_path, target_file_UID, occasion, dgst));
	}
	// the custody rule BEFORE the un-settle: a refusal must leave the pair exactly as it was
	{
		si8	seq;

		if (REC_CSig_custody_ok_m13(level_path, target_file_path, target_file_UID, &seq) != TRUE_m13) {
			free_m13((void *) inds);
			return_m13(FALSE_m13);
		}
	}

	// UN-SETTLE: drop the Term entry, refold the body CRC over the entries that remain, count them
	body = CRC_START_VALUE_m13;
	for (i = 0; i < n_idx - 1; ++i)
		body = CRC_update_m13((ui1 *) (inds + i), INDEX_BYTES_m13, body);
	free_m13((void *) inds);
	fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
	if (fps == NULL) {
		G_set_error_m13(E_REC_m13, "could not open the records index \"%s\" to un-settle it", ri_path);
		return_m13(FALSE_m13);
	}
	if (ftruncate_m13(fps->params.fp, (si8) UH_BYTES_m13 + (n_idx - 1) * (si8) INDEX_BYTES_m13) != 0) {
		FPS_free_m13(&fps);
		G_set_error_m13(E_REC_m13, "could not un-settle the records index \"%s\"", ri_path);
		return_m13(FALSE_m13);
	}
	fps->uh->n_entries = n_idx - 1;
	fps->uh->body_CRC = body;
	r = FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0);
	FPS_free_m13(&fps);
	if (r == FALSE_m13)
		return_m13(FALSE_m13);

	// the attestation, through the ordinary writer (index is unsettled now); a failed append RE-TERMINATES all the
	// same: never leave the pair un-settled
	r = REC_write_CSig_m13(level_path, record_time, target_file_path, target_file_UID, occasion, dgst);

	// RE-TERMINATE: Term entry again, last, at the records data's new end (its time is the file's settled end + 1,
	// unchanged)
	rd_len = G_file_length_m13(NULL, rd_path);
	term.file_offset = rd_len;
	fps = FPS_read_m13(NULL, FPS_UH_ONLY_m13, 0, 0, ri_path, FPS_RP_OPEN_STR_m13, NULL, NULL, LH_NO_FLAGS_m13);
	if (fps == NULL) {
		G_set_error_m13(E_REC_m13, "could not open the records index \"%s\" to re-terminate it", ri_path);
		return_m13(FALSE_m13);
	}
	if (FPS_realloc_m13(fps, (si8) INDEX_BYTES_m13) == FALSE_m13) {
		FPS_free_m13(&fps);
		return_m13(FALSE_m13);
	}
	memcpy(fps->data_ptrs, &term, (size_t) INDEX_BYTES_m13);
	if (FPS_write_m13(fps, FPS_APPEND_m13, (si8) INDEX_BYTES_m13, 1) == FALSE_m13 || FPS_write_m13(fps, 0, FPS_UH_ONLY_m13, 0) == FALSE_m13)
		r = FALSE_m13;
	FPS_free_m13(&fps);
	if (r == TRUE_m13 && REC_level_seal_m13(level_path, record_time) == FALSE_m13)  // a settled pair: its writer seals it
		G_warning_message_m13("%s(): the attestation is written, but it could not be sealed - check_MED will say so\n", __FUNCTION__);

	return_m13((r == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}



//*************************************************************************************//
//*************   Seals & the session close record (Clos: Session Close)   ************//
//*************************************************************************************//


si4	REC_seal_chain_m13(const ui1 *rd, si8 rd_len, tern verify_links, REC_SEAL_LINK_m13 **links, REC_SEAL_TAIL_m13 *tail)
{
	ui1			prev_root[REC_SEAL_ROOT_BYTES_m13], root[REC_SEAL_ROOT_BYTES_m13];
	si4			n, alloc, i;
	si8			pos, prev_end, n_recs;
	SHA_CTX_m13		ctx;
	const REC_HDR_m13	*rh;
	const REC_CSig_v11_m13	*c11;
	REC_SEAL_LINK_m13	*l, *grown;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// a records data file's seals in file order, & its tail (what a seal written now would state); each link from the
	// PREVIOUS seal's STATED root, so one
	// changed stretch fails one link. rd: the whole file; rd_len: its logical length

	if (rd == NULL || links == NULL || tail == NULL) {
		G_set_error_m13(E_REC_m13, "seal chain: NULL argument");
		return_m13(-1);
	}
	*links = NULL;
	memset((void *) tail, 0, sizeof(REC_SEAL_TAIL_m13));
	tail->last_start_time = TIME_NO_ENTRY_m13;
	tail->broken = FALSE_m13;
	tail->provenance = FALSE_m13;
	if (rd_len < (si8) UH_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "seal chain: %ld bytes - shorter than a universal header", rd_len);
		return_m13(-1);
	}

	// the records, & the seals among them
	n = alloc = 0;
	n_recs = 0;
	for (pos = (si8) UH_BYTES_m13; pos + (si8) REC_HDR_BYTES_m13 <= rd_len; pos += (si8) rh->total_record_bytes) {
		rh = (const REC_HDR_m13 *) (rd + pos);
		if (rh->total_record_bytes < REC_HDR_BYTES_m13 || pos + (si8) rh->total_record_bytes > rd_len)
			break;
		if (rh->start_time != TIME_NO_ENTRY_m13 && (tail->last_start_time == TIME_NO_ENTRY_m13 || rh->start_time > tail->last_start_time))
			tail->last_start_time = rh->start_time;
		if (rh->type_code == REC_CSig_TYPE_CODE_m13 && rh->version_major == 1 && rh->version_minor == 1 && rh->total_record_bytes >= (ui4) (REC_HDR_BYTES_m13 + REC_CSig_v11_BYTES_m13)) {
			c11 = (const REC_CSig_v11_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
			if (c11->sequence > tail->max_sequence)
				tail->max_sequence = c11->sequence;
			if (c11->digest_algorithm == REC_CSig_DIGEST_SET_ROOT_m13) {
				if (n == alloc) {
					grown = (REC_SEAL_LINK_m13 *) realloc_m13((void *) *links, (size_t) (alloc + 16) * sizeof(REC_SEAL_LINK_m13));
					if (grown == NULL) {
						if (*links != NULL) free_m13((void *) *links);
						*links = NULL;
						return_m13(-1);
					}
					*links = grown;
					alloc += 16;
				}
				l = *links + n++;
				memset((void *) l, 0, sizeof(REC_SEAL_LINK_m13));
				l->offset = pos;
				l->index = n_recs;
				l->record_time = rh->start_time;
				l->sequence = c11->sequence;
				l->data_bytes = c11->data_bytes;
				l->body = (const ui1 *) c11;
				l->body_bytes = (si8) rh->total_record_bytes - (si8) REC_HDR_BYTES_m13;
				l->link_ok = UNKNOWN_m13;
				l->malformed = FALSE_m13;
				l->occasion = c11->occasion;
				if ((c11->occasion != REC_CSig_OCCASION_SEAL_m13 && c11->occasion != REC_CSig_OCCASION_REPAIR_m13 && c11->occasion != REC_CSig_OCCASION_REKEY_m13) ||
				    c11->digest_bytes != (ui2) REC_CSig_DIGEST_SET_ROOT_BYTES_m13 || l->body_bytes < (si8) (REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13) ||
				    c11->signature_algorithm != REC_CSig_SIG_HYBRID_m13 || c11->signature_bytes != (ui2) REC_CSig_SIG_HYBRID_BYTES_m13 ||
				    l->body_bytes < (si8) (REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13 + REC_CSig_SIG_HYBRID_BYTES_m13)) {  // (unsigned: never a seal)
					l->malformed = TRUE_m13;
				} else {
					if (c11->occasion != REC_CSig_OCCASION_SEAL_m13)
						memcpy((void *) l->reference, (const void *) c11->reference, (size_t) REC_SEAL_ROOT_BYTES_m13);
					memcpy((void *) l->root, (const void *) (l->body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13), (size_t) REC_SEAL_ROOT_BYTES_m13);
					memcpy((void *) &l->count, (const void *) (l->body + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13 + REC_SEAL_ROOT_BYTES_m13), sizeof(ui8));
				}
			}
		} else if (rh->type_code == REC_CSig_TYPE_CODE_m13 && rh->version_major == 1 && rh->version_minor == 0 && rh->total_record_bytes >= (ui4) (REC_HDR_BYTES_m13 + REC_CSig_v10_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13)) {
			const REC_CSig_v10_m13	*c10 = (const REC_CSig_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);

			if (c10->digest_algorithm == REC_CSig_DIGEST_SET_ROOT_m13 && c10->digest_bytes == (ui2) REC_CSig_DIGEST_SET_ROOT_BYTES_m13 && (c10->occasion == REC_CSig_OCCASION_REPAIR_m13 || c10->occasion == REC_CSig_OCCASION_REKEY_m13)) {
				tail->provenance = TRUE_m13;  // an unsigned repaired copy: the chain it replaced
				tail->provenance_occasion = c10->occasion;
				memcpy((void *) tail->provenance_root, (const void *) ((const ui1 *) c10 + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13), (size_t) REC_SEAL_ROOT_BYTES_m13);
				memcpy((void *) &tail->provenance_count, (const void *) ((const ui1 *) c10 + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13 + REC_SEAL_ROOT_BYTES_m13), sizeof(ui8));
			}
		}
		++n_recs;
	}
	if (pos != rd_len)
		tail->broken = TRUE_m13;
	tail->n_records = n_recs;
	tail->end = pos;

	// the links
	SHA_init_tables_m13();  // self-guarding
	memset((void *) prev_root, 0, sizeof(prev_root));
	prev_end = (si8) UH_BYTES_m13;
	for (i = 0; i < n; ++i) {
		l = *links + i;
		if (verify_links == TRUE_m13) {
			if (l->malformed == TRUE_m13) {
				l->link_ok = FALSE_m13;
			} else {
				SHA_init_m13(&ctx);
				SHA_update_m13(&ctx, prev_root, (si8) REC_SEAL_ROOT_BYTES_m13);
				SHA_update_m13(&ctx, rd + prev_end, l->offset - prev_end);
				SHA_finalize_m13(&ctx, root);
				l->link_ok = (memcmp((void *) root, (void *) l->root, (size_t) REC_SEAL_ROOT_BYTES_m13) == 0 && l->count == (ui8) l->index && l->data_bytes == l->offset - (si8) UH_BYTES_m13) ? TRUE_m13 : FALSE_m13;
			}
		}
		if (l->malformed == FALSE_m13) {  // (a malformed one's bytes are the next link's)
			memcpy((void *) prev_root, (void *) l->root, (size_t) REC_SEAL_ROOT_BYTES_m13);
			prev_end = l->offset + (si8) ((const REC_HDR_m13 *) (rd + l->offset))->total_record_bytes;
		}
	}

	// the tail
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, prev_root, (si8) REC_SEAL_ROOT_BYTES_m13);
	SHA_update_m13(&ctx, rd + prev_end, tail->end - prev_end);
	SHA_finalize_m13(&ctx, tail->root);
	for (i = n - 1; i >= 0 && (*links)[i].malformed == TRUE_m13; --i);  // sealed to the last well-formed seal
	tail->records_after = (i >= 0) ? n_recs - ((*links)[i].index + 1) : n_recs;

	return_m13(n);
}


tern	REC_write_seal_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, REC_Clos_v10_ENTRY_m13 *sealed)
{
	return(REC_write_seal_occasion_m13(rd_path, ri_path, record_time, REC_CSig_OCCASION_SEAL_m13, NULL, sealed));
}


tern	REC_write_seal_occasion_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, ui1 occasion, const ui1 *reference, REC_Clos_v10_ENTRY_m13 *sealed)
{
	ui1			*rd, message[REC_CSig_MESSAGE_MAX_BYTES_m13], *var;
	ui1			rec[REC_HDR_BYTES_m13 + REC_SEAL_BODY_BYTES_m13 + REC_BODY_ALIGNMENT_BYTES_m13];
	si4			n;
	si8			rd_len, m_bytes;
	tern			r;
	HSIG_PUBLIC_KEY_m13	key;
	REC_SEAL_LINK_m13	*links;
	REC_SEAL_TAIL_m13	tail;
	UH_m13			*uh;
	REC_HDR_m13		*rh;
	REC_CSig_v11_m13	*c11;
	FILE_m13		*fp;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the pair's next seal: root over what the records data file holds since its newest seal, signed (purpose "seal"),
	// appended to the pair (a settled pair is un-settled & re-terminated after). Its time is record_time, or the
	// newest record's when later (time order kept)

	if (sealed != NULL)
		memset((void *) sealed, 0, sizeof(REC_Clos_v10_ENTRY_m13));
	if (rd_path == NULL || ri_path == NULL) {
		G_set_error_m13(E_REC_m13, "seal: NULL argument");
		return_m13(FALSE_m13);
	}
	if (occasion != REC_CSig_OCCASION_SEAL_m13 && occasion != REC_CSig_OCCASION_REPAIR_m13 && occasion != REC_CSig_OCCASION_REKEY_m13) {
		G_set_error_m13(E_REC_m13, "seal: occasion %hhu is not a seal's (SEAL, REPAIR or REKEY)", occasion);
		return_m13(FALSE_m13);
	}
	if (HSIG_signing_hybrid_public_key_m13(&key) != TRUE_m13)
		return_m13(UNKNOWN_m13);  // a seal is signed: none without a signing key

	// the file, whole
	rd_len = PCRC_offset_m13(NULL, rd_path, NULL);
	if (rd_len < (si8) UH_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "seal: \"%s\" could not be read", rd_path);
		return_m13(FALSE_m13);
	}
	if (rd_len != G_file_length_m13(NULL, rd_path)) {
		G_set_error_m13(E_REC_m13, "seal: \"%s\" has bytes after its records (a trailer): not sealed", rd_path);
		return_m13(FALSE_m13);
	}
	rd = (ui1 *) malloc_m13((size_t) rd_len);
	fp = (rd != NULL) ? fopen_m13(rd_path, "rf") : NULL;
	if (fp == NULL || fread_m13((void *) rd, (si8) 1, (size_t) rd_len, fp) != rd_len) {
		if (fp != NULL) fclose_m13(fp);
		if (rd != NULL) free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "seal: \"%s\" could not be read", rd_path);
		return_m13(FALSE_m13);
	}
	fclose_m13(fp);
	uh = (UH_m13 *) rd;
	if (uh->type_code != REC_DATA_TYPE_CODE_m13) {
		free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "seal: \"%s\" is not a records data file", rd_path);
		return_m13(FALSE_m13);
	}
	n = REC_seal_chain_m13(rd, rd_len, FALSE_m13, &links, &tail);
	if (links != NULL)
		free_m13((void *) links);
	if (n < 0) {
		free_m13((void *) rd);
		return_m13(FALSE_m13);
	}
	if (tail.broken == TRUE_m13) {
		free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "seal: \"%s\": the records break at byte %ld - nothing sealed over damage (check_MED)", rd_path, tail.end);
		return_m13(FALSE_m13);
	}
	if (occasion != REC_CSig_OCCASION_SEAL_m13 && n > 0) {
		free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "seal: \"%s\" still holds %d seal(s) - a re-seal (REPAIR, REKEY) starts the chain: its old seals are dropped first (REC_drop_seals_m13())", rd_path, n);
		return_m13(FALSE_m13);
	}
	if (tail.n_records == 0 || (n > 0 && tail.records_after == 0)) {
		free_m13((void *) rd);
		return_m13(UNKNOWN_m13);  // nothing new to seal
	}
	if (tail.last_start_time != TIME_NO_ENTRY_m13 && record_time < tail.last_start_time)
		record_time = tail.last_start_time;

	// the record: a CSig version 1.1 over the file that holds it
	memset((void *) rec, 0, sizeof(rec));
	rh = (REC_HDR_m13 *) rec;
	c11 = (REC_CSig_v11_m13 *) (rec + REC_HDR_BYTES_m13);
	c11->target_file_UID = uh->file_UID;
	c11->digest_algorithm = REC_CSig_DIGEST_SET_ROOT_m13;
	c11->signature_algorithm = REC_CSig_SIG_HYBRID_m13;
	c11->digest_bytes = (ui2) REC_CSig_DIGEST_SET_ROOT_BYTES_m13;
	c11->signature_bytes = (ui2) REC_CSig_SIG_HYBRID_BYTES_m13;
	c11->public_key_bytes = 0;
	c11->occasion = occasion;
	c11->flags = 0;
	if (occasion != REC_CSig_OCCASION_SEAL_m13 && reference != NULL)
		memcpy((void *) c11->reference, (const void *) reference, (size_t) REC_SEAL_ROOT_BYTES_m13);
	c11->attest_time = record_time;
	c11->sequence = tail.max_sequence + 1;
	c11->session_UID = uh->session_UID;
	c11->channel_UID = uh->channel_UID;
	c11->segment_UID = uh->segment_UID;
	c11->target_type_code = uh->type_code;
	c11->segment_number = uh->segment_number;
	r = REC_CSig_identity_digest_m13(uh, c11->identity_digest);
	if (r == TRUE_m13)
		r = REC_CSig_key_handle_m13(c11->key_handle, REC_CSig_SIG_HYBRID_m13, uh->session_UID, &key);
	c11->data_bytes = tail.end - (si8) UH_BYTES_m13;
	c11->digest_head_bytes = 0;
	var = (ui1 *) c11 + REC_CSig_v11_VARIABLE_REGION_OFFSET_m13;
	memcpy((void *) var, (void *) tail.root, (size_t) REC_SEAL_ROOT_BYTES_m13);
	memcpy((void *) (var + REC_SEAL_ROOT_BYTES_m13), (void *) &tail.n_records, sizeof(ui8));
	m_bytes = (r == TRUE_m13) ? REC_CSig_message_m13(message, (ui1 *) c11, (si8) (REC_CSig_v11_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13)) : FALSE_m13;
	if (m_bytes == FALSE_m13 || HSIG_sign_hybrid_m13(var + REC_CSig_DIGEST_SET_ROOT_BYTES_m13, HSIG_PURPOSE_SEAL_m13, message, m_bytes) != TRUE_m13) {
		free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "seal: \"%s\" could not be signed", rd_path);
		return_m13(FALSE_m13);
	}
	rh->total_record_bytes = (ui4) (G_pad_m13(rec + REC_HDR_BYTES_m13, (si8) REC_SEAL_BODY_BYTES_m13, REC_BODY_ALIGNMENT_BYTES_m13) + REC_HDR_BYTES_m13);
	rh->start_time = record_time;
	rh->type_code = REC_CSig_TYPE_CODE_m13;
	rh->version_major = 1;
	rh->version_minor = 1;
	rh->encryption_level = NO_ENCRYPTION_m13;
	r = REC_pair_append_m13(rd_path, ri_path, rh);
	if (r == TRUE_m13 && sealed != NULL) {
		sealed->file_UID = uh->file_UID;
		sealed->channel_UID = uh->channel_UID;
		sealed->count = (ui8) tail.n_records;
		memcpy((void *) sealed->root, (void *) tail.root, (size_t) REC_SEAL_ROOT_BYTES_m13);
	}
	free_m13((void *) rd);

	return_m13((r == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


tern	REC_level_seal_m13(const si1 *level_path, si8 record_time)
{
	si1	level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];

	G_path_parts_m13(level_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", level_path, level_name, REC_INDS_TYPE_STR_m13);

	return(REC_write_seal_m13(rd_path, ri_path, record_time, NULL));
}


// a whole file read into memory (malloc'd); FALSE: absent or short (error set)
tern	REC_read_whole_m13(const si1 *path, ui1 **data, si8 *len)
{
	FILE_m13	*fp;

	*data = NULL;
	*len = G_file_length_m13(NULL, path);
	if (*len < (si8) UH_BYTES_m13 || (*data = (ui1 *) malloc_m13((size_t) *len)) == NULL || (fp = fopen_m13(path, "rf")) == NULL) {
		if (*data != NULL) free_m13((void *) *data);
		*data = NULL;
		G_set_error_m13(E_REC_m13, "\"%s\" could not be read", path);
		return(FALSE_m13);
	}
	if (fread_m13((void *) *data, (si8) 1, (size_t) *len, fp) != *len) {
		fclose_m13(fp);
		free_m13((void *) *data);
		*data = NULL;
		G_set_error_m13(E_REC_m13, "\"%s\" could not be read", path);
		return(FALSE_m13);
	}
	fclose_m13(fp);
	return(TRUE_m13);
}


// a whole file written over (r+, then truncated to len) through the library's file calls (parity kept coherent)
tern	REC_write_whole_m13(const si1 *path, const ui1 *data, si8 len)
{
	FILE_m13	*fp;
	tern		r;

	if ((fp = fopen_m13(path, "r+f")) == NULL)
		return(FALSE_m13);
	r = (fseek_m13(fp, 0, SEEK_SET) == 0 && fwrite_m13((void *) data, (si8) 1, (size_t) len, fp) == len && ftruncate_m13(fp, len) == 0) ? TRUE_m13 : FALSE_m13;
	fclose_m13(fp);
	if (r == FALSE_m13)
		G_set_error_m13(E_REC_m13, "\"%s\" could not be written", path);
	return(r);
}


tern	REC_drop_seals_m13(const si1 *rd_path, const si1 *ri_path, PASSWORD_DATA_m13 *pwd, ui1 *final_root, ui8 *final_count, si4 *n_dropped)
{
	ui1			*rd = NULL, *ri = NULL, *nrd = NULL, *nri = NULL;
	si4			n, j;
	si8			rd_len, ri_len, pos, npos, n_recs, n_idx, k, m, *old_off = NULL, *new_off = NULL, n_ent;
	ui4			max_bytes;
	tern			r = FALSE_m13;
	UH_m13			*uh, *nuh;
	REC_HDR_m13		*rh, *nrh;
	REC_IDX_m13		*inds, *ninds;
	REC_SEAL_LINK_m13	*links = NULL;
	REC_SEAL_TAIL_m13	tail;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// a records pair rewritten without its seal records (repair / re-key changed sealed records: the old chain no longer
	// holds). Records after a dropped seal move up, re-encrypted at their new offset (XTS tweak): needs its level's
	// access, else nothing is written. final_root & final_count: the newest seal's, as stated

	if (final_root != NULL) memset((void *) final_root, 0, (size_t) REC_SEAL_ROOT_BYTES_m13);
	if (final_count != NULL) *final_count = 0;
	if (n_dropped != NULL) *n_dropped = 0;
	if (rd_path == NULL || ri_path == NULL) {
		G_set_error_m13(E_REC_m13, "drop seals: NULL argument");
		return_m13(FALSE_m13);
	}
	if (REC_read_whole_m13(rd_path, &rd, &rd_len) == FALSE_m13)
		return_m13(FALSE_m13);
	uh = (UH_m13 *) rd;
	if (uh->type_code != REC_DATA_TYPE_CODE_m13 || MED_VER_1_0_m13(uh) == TRUE_m13 || PCRC_offset_m13(NULL, rd_path, NULL) != rd_len) {
		free_m13((void *) rd);
		G_set_error_m13(E_REC_m13, "drop seals: \"%s\" is not a MED 1.1 records data file without a trailer", rd_path);
		return_m13(FALSE_m13);
	}
	n = REC_seal_chain_m13(rd, rd_len, FALSE_m13, &links, &tail);
	if (n < 0 || tail.broken == TRUE_m13) {
		if (links != NULL) free_m13((void *) links);
		free_m13((void *) rd);
		if (n >= 0) G_set_error_m13(E_REC_m13, "drop seals: \"%s\": the records break at byte %ld", rd_path, (long) tail.end);
		return_m13(FALSE_m13);
	}
	if (n == 0) {  // nothing to drop
		free_m13((void *) rd);
		return_m13(TRUE_m13);
	}
	if (final_root != NULL) memcpy((void *) final_root, (void *) links[n - 1].root, (size_t) REC_SEAL_ROOT_BYTES_m13);
	if (final_count != NULL) *final_count = links[n - 1].count;
	if (REC_read_whole_m13(ri_path, &ri, &ri_len) == FALSE_m13 || ri_len < (si8) UH_BYTES_m13 || (ri_len - (si8) UH_BYTES_m13) % (si8) INDEX_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "drop seals: the records index \"%s\" could not be read", ri_path);
		goto REC_DROP_SEALS_DONE_m13;
	}

	// the data: every record but the seals, in file order
	n_recs = tail.n_records;
	nrd = (ui1 *) malloc_m13((size_t) rd_len);
	old_off = (si8 *) malloc_m13((size_t) (n_recs + 1) * sizeof(si8));
	new_off = (si8 *) malloc_m13((size_t) (n_recs + 1) * sizeof(si8));
	if (nrd == NULL || old_off == NULL || new_off == NULL)
		goto REC_DROP_SEALS_DONE_m13;
	memcpy((void *) nrd, (void *) rd, (size_t) UH_BYTES_m13);
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	for (pos = npos = (si8) UH_BYTES_m13, m = 0, j = 0, max_bytes = 0; pos < tail.end; pos += (si8) rh->total_record_bytes) {
		rh = (REC_HDR_m13 *) (rd + pos);
		if (j < n && links[j].offset == pos) {  // a seal: dropped
			++j;
			continue;
		}
		nrh = (REC_HDR_m13 *) (nrd + npos);
		memcpy((void *) nrh, (void *) rh, (size_t) rh->total_record_bytes);
		if (npos != pos && rh->encryption_level > NO_ENCRYPTION_m13) {
			if (pwd == NULL || pwd->access_level < rh->encryption_level ||
			    AES_crypt_unit_m13(uh, pwd, rh->encryption_level, (ui1 *) nrh + REC_HDR_BYTES_m13, (si8) rh->total_record_bytes - (si8) REC_HDR_BYTES_m13, FALSE_m13, XTS_DOMAIN_RECORD_m13, uh->file_UID, (ui8) pos) == FALSE_m13 ||
			    AES_crypt_unit_m13(uh, pwd, rh->encryption_level, (ui1 *) nrh + REC_HDR_BYTES_m13, (si8) rh->total_record_bytes - (si8) REC_HDR_BYTES_m13, TRUE_m13, XTS_DOMAIN_RECORD_m13, uh->file_UID, (ui8) npos) == FALSE_m13) {
				G_pop_behavior_m13();
				G_set_error_m13(E_REC_m13, "drop seals: \"%s\": the record at byte %ld is encrypted at level %hhd & must move (a seal before it is dropped): it needs level %hhd access - nothing written", rd_path, (long) pos, rh->encryption_level, rh->encryption_level);
				goto REC_DROP_SEALS_DONE_m13;
			}
			if (CRC_judge_m13(CRC_validate_m13, (ui1 *) rh + REC_HDR_CRC_START_OFFSET_m13, (si8) rh->total_record_bytes - REC_HDR_CRC_START_OFFSET_m13, rh->record_CRC) != UNKNOWN_m13)  // it had one
				nrh->record_CRC = CRC_calculate_m13((ui1 *) nrh + REC_HDR_CRC_START_OFFSET_m13, (si8) nrh->total_record_bytes - REC_HDR_CRC_START_OFFSET_m13);
		}
		if (rh->total_record_bytes > max_bytes)
			max_bytes = rh->total_record_bytes;
		old_off[m] = pos;
		new_off[m++] = npos;
		npos += (si8) rh->total_record_bytes;
	}
	G_pop_behavior_m13();
	G_clear_error_m13();
	nuh = (UH_m13 *) nrd;
	nuh->n_entries = m;
	nuh->maximum_entry_size = max_bytes;
	nuh->body_CRC = CRC_calculate_m13(nrd + UH_BYTES_m13, npos - (si8) UH_BYTES_m13);
	nuh->header_CRC = CRC_calculate_m13(nrd + UH_HEADER_CRC_START_OFFSET_m13, UH_BYTES_m13 - UH_HEADER_CRC_START_OFFSET_m13);

	// the index: the seals' entries out, every other's offset moved; the Term entry (if any) at the new end
	n_idx = (ri_len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
	inds = (REC_IDX_m13 *) (ri + UH_BYTES_m13);
	nri = (ui1 *) malloc_m13((size_t) ri_len);
	if (nri == NULL)
		goto REC_DROP_SEALS_DONE_m13;
	memcpy((void *) nri, (void *) ri, (size_t) UH_BYTES_m13);
	ninds = (REC_IDX_m13 *) (nri + UH_BYTES_m13);
	for (k = n_ent = 0; k < n_idx; ++k) {
		if (inds[k].type_code == REC_Term_TYPE_CODE_m13) {
			ninds[n_ent] = inds[k];
			ninds[n_ent++].file_offset = npos;
			continue;
		}
		for (j = 0; j < n && links[j].offset != inds[k].file_offset; ++j);
		if (j < n)
			continue;  // a dropped seal's entry
		{	si8	lo = 0, hi = m - 1, mid;  // the record's new offset (old offsets ascend)

			while (lo <= hi) {
				mid = (lo + hi) / 2;
				if (old_off[mid] == inds[k].file_offset) break;
				if (old_off[mid] < inds[k].file_offset) lo = mid + 1; else hi = mid - 1;
			}
			if (lo > hi) {
				G_set_error_m13(E_REC_m13, "drop seals: \"%s\" indexes a record at byte %ld its data file does not hold - repair the pair first", ri_path, (long) inds[k].file_offset);
				goto REC_DROP_SEALS_DONE_m13;
			}
			ninds[n_ent] = inds[k];
			ninds[n_ent++].file_offset = new_off[mid];
		}
	}
	nuh = (UH_m13 *) nri;
	nuh->n_entries = n_ent;
	nuh->body_CRC = CRC_calculate_m13(nri + UH_BYTES_m13, n_ent * (si8) INDEX_BYTES_m13);
	nuh->header_CRC = CRC_calculate_m13(nri + UH_HEADER_CRC_START_OFFSET_m13, UH_BYTES_m13 - UH_HEADER_CRC_START_OFFSET_m13);

	// written: the data, then the index
	if (REC_write_whole_m13(rd_path, nrd, npos) == FALSE_m13 || REC_write_whole_m13(ri_path, nri, (si8) UH_BYTES_m13 + n_ent * (si8) INDEX_BYTES_m13) == FALSE_m13)
		goto REC_DROP_SEALS_DONE_m13;
	if (n_dropped != NULL) *n_dropped = n;
	r = TRUE_m13;

REC_DROP_SEALS_DONE_m13:
	if (links != NULL) free_m13((void *) links);
	if (rd != NULL) free_m13((void *) rd);
	if (ri != NULL) free_m13((void *) ri);
	if (nrd != NULL) free_m13((void *) nrd);
	if (nri != NULL) free_m13((void *) nri);
	if (old_off != NULL) free_m13((void *) old_off);
	if (new_off != NULL) free_m13((void *) new_off);

	return_m13(r);
}


tern	REC_write_repair_provenance_m13(const si1 *rd_path, const si1 *ri_path, si8 record_time, ui1 occasion, const ui1 *replaced_root, ui8 replaced_count)
{
	ui1			*rd, rec[REC_HDR_BYTES_m13 + REC_CSig_v10_BYTES_m13 + REC_CSig_DIGEST_SET_ROOT_BYTES_m13];
	si4			n;
	si8			rd_len;
	tern			r;
	REC_HDR_m13		*rh;
	REC_CSig_v10_m13	*c10;
	REC_SEAL_LINK_m13	*links = NULL;  // (REC_seal_chain_m13() sets it past its NULL check; zeroed for gcc's flow analysis)
	REC_SEAL_TAIL_m13	tail;

	// an unsigned repaired copy's record (repair without a signing key leaves a COPY, unsealed, naming the chain it
	// replaced): CSig 1.0, occasion REPAIR / REKEY, digest algorithm 2 (SET_ROOT: replaced chain's final root || its
	// count), target the file itself

	if (rd_path == NULL || ri_path == NULL || replaced_root == NULL || (occasion != REC_CSig_OCCASION_REPAIR_m13 && occasion != REC_CSig_OCCASION_REKEY_m13)) {
		G_set_error_m13(E_REC_m13, "repair provenance: a NULL argument, or occasion %hhu (REPAIR or REKEY)", occasion);
		return(FALSE_m13);
	}
	if (REC_read_whole_m13(rd_path, &rd, &rd_len) == FALSE_m13)
		return(FALSE_m13);
	n = REC_seal_chain_m13(rd, rd_len, FALSE_m13, &links, &tail);
	if (links != NULL) free_m13((void *) links);
	if (n != 0) {
		free_m13((void *) rd);
		if (n > 0) G_set_error_m13(E_REC_m13, "repair provenance: \"%s\" holds %d seal(s): an unsigned copy holds none (REC_drop_seals_m13() first)", rd_path, n);
		return(FALSE_m13);
	}
	if (tail.last_start_time != TIME_NO_ENTRY_m13 && record_time < tail.last_start_time)
		record_time = tail.last_start_time;
	memset((void *) rec, 0, sizeof(rec));
	rh = (REC_HDR_m13 *) rec;
	c10 = (REC_CSig_v10_m13 *) (rec + REC_HDR_BYTES_m13);
	c10->target_file_UID = ((UH_m13 *) rd)->file_UID;
	c10->digest_algorithm = REC_CSig_DIGEST_SET_ROOT_m13;
	c10->signature_algorithm = REC_CSig_SIG_NONE_m13;
	c10->digest_bytes = (ui2) REC_CSig_DIGEST_SET_ROOT_BYTES_m13;
	c10->occasion = occasion;
	memcpy((void *) ((ui1 *) c10 + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13), (const void *) replaced_root, (size_t) REC_SEAL_ROOT_BYTES_m13);
	memcpy((void *) ((ui1 *) c10 + REC_CSig_v10_VARIABLE_REGION_OFFSET_m13 + REC_SEAL_ROOT_BYTES_m13), (const void *) &replaced_count, sizeof(ui8));
	rh->total_record_bytes = (ui4) sizeof(rec);
	rh->start_time = record_time;
	rh->type_code = REC_CSig_TYPE_CODE_m13;
	rh->version_major = 1;
	rh->version_minor = 0;
	rh->encryption_level = NO_ENCRYPTION_m13;
	free_m13((void *) rd);
	r = REC_pair_append_m13(rd_path, ri_path, rh);

	return((r == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


tern	REC_records_sealed_m13(const si1 *rd_path)
{
	si1		ri_path[PATH_BYTES_m13], *ext;
	si8		n_idx, i;
	ui4		alg;
	tern		sealed;
	REC_IDX_m13	*inds;
	FILE_m13	*ifp, *dfp;

	// through the index, newest first (a seal is normally the last record)
	if (rd_path == NULL)
		return(FALSE_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s", rd_path);
	ext = strrchr(ri_path, '.');
	if (ext == NULL || strcmp(ext + 1, REC_DATA_TYPE_STR_m13) != 0)
		return(FALSE_m13);
	snprintf_m13(ext + 1, (si4) (PATH_BYTES_m13 - (ext + 1 - ri_path)), "%s", REC_INDS_TYPE_STR_m13);
	sealed = FALSE_m13;
	inds = NULL;
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	ifp = fopen_m13(ri_path, "rf");
	dfp = (ifp != NULL) ? fopen_m13(rd_path, "rf") : NULL;
	if (ifp != NULL && dfp != NULL) {
		n_idx = (ifp->len - (si8) UH_BYTES_m13) / (si8) INDEX_BYTES_m13;
		if (n_idx > 0)
			inds = (REC_IDX_m13 *) malloc_m13(n_idx * (si8) INDEX_BYTES_m13);
		if (inds != NULL && fseek_m13(ifp, (si8) UH_BYTES_m13, SEEK_SET) == 0 && fread_m13((void *) inds, INDEX_BYTES_m13, (size_t) n_idx, ifp) == n_idx) {
			for (i = n_idx - 1; i >= 0; --i) {
				if (inds[i].type_code != REC_CSig_TYPE_CODE_m13 || inds[i].version_major != 1 || inds[i].version_minor != 1)
					continue;
				if (fseek_m13(dfp, inds[i].file_offset + (si8) (REC_HDR_BYTES_m13 + REC_CSig_v11_DIGEST_ALGORITHM_OFFSET_m13), SEEK_SET) != 0 || fread_m13((void *) &alg, sizeof(ui4), (size_t) 1, dfp) != 1) {
					sealed = UNKNOWN_m13;  // (a seal's field not read: cannot tell)
					break;
				}
				if (alg == REC_CSig_DIGEST_SET_ROOT_m13) {
					sealed = TRUE_m13;
					break;
				}
			}
		} else if (n_idx > 0) {
			sealed = UNKNOWN_m13;  // (the index not allocated or not read: cannot tell - a caller treats it as sealed)
		}
	}
	if ((ifp == NULL || dfp == NULL) && (G_exists_m13(ri_path) == FILE_EXISTS_m13 || G_exists_m13(rd_path) == FILE_EXISTS_m13))
		sealed = UNKNOWN_m13;  // (a records file there but not opened: cannot tell)
	if (inds != NULL) free_m13((void *) inds);
	if (dfp != NULL) fclose_m13(dfp);
	if (ifp != NULL) fclose_m13(ifp);
	G_pop_behavior_m13();

	return(sealed);
}


si8	REC_Clos_record_bytes_m13(si4 n_files)
{
	si8	body;

	body = (si8) REC_Clos_v10_BYTES_m13 + (si8) n_files * (si8) REC_Clos_v10_ENTRY_BYTES_m13 + (si8) HSIG_SIGNATURE_BYTES_m13;
	body = ((body + REC_BODY_ALIGNMENT_BYTES_m13 - 1) / REC_BODY_ALIGNMENT_BYTES_m13) * REC_BODY_ALIGNMENT_BYTES_m13;

	return((si8) REC_HDR_BYTES_m13 + body);
}


const si1	*REC_Clos_malformed_m13(const REC_HDR_m13 *rh)
{
	si8			body_bytes;
	const REC_Clos_v10_m13	*c;

	if (rh == NULL)
		return("no record");
	if (rh->version_major != 1 || rh->version_minor != 0)
		return("a version this library does not read");
	if (rh->encryption_level != NO_ENCRYPTION_m13)
		return("encrypted (a close record is never encrypted)");
	body_bytes = (si8) rh->total_record_bytes - (si8) REC_HDR_BYTES_m13;
	if (body_bytes < (si8) REC_Clos_v10_BYTES_m13)
		return("shorter than its main structure");
	c = (const REC_Clos_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (c->number_of_files < 0)
		return("a negative number of files");
	if ((si8) REC_Clos_v10_BYTES_m13 + (si8) c->number_of_files * (si8) REC_Clos_v10_ENTRY_BYTES_m13 + (si8) HSIG_SIGNATURE_BYTES_m13 > body_bytes)
		return("too short for its files & its signature");
	if (c->signature_algorithm != REC_CSig_SIG_HYBRID_m13)
		return("a signature algorithm this library does not verify");
	if (c->sequence == 0)
		return("sequence 0");

	return(NULL);
}


si8	REC_Clos_message_m13(ui1 *message, const REC_HDR_m13 *rh)
{
	ui1			*p;
	const si1		*why;
	const REC_Clos_v10_m13	*c;

	// "MED Clos signature" 0x00 || record header's start time, type code, version & encryption level || main structure
	// || entries, all as stored
	why = REC_Clos_malformed_m13(rh);
	if (message == NULL || why != NULL) {
		G_set_error_m13(E_REC_m13, "close record message: %s", (why == NULL) ? "NULL argument" : why);
		return(FALSE_m13);
	}
	c = (const REC_Clos_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	p = message;
	memcpy((void *) p, (const void *) REC_Clos_MESSAGE_PREFIX_m13, (size_t) REC_Clos_MESSAGE_PREFIX_BYTES_m13);
	p += REC_Clos_MESSAGE_PREFIX_BYTES_m13;
	memcpy((void *) p, (const void *) &rh->start_time, sizeof(si8));
	p += sizeof(si8);
	memcpy((void *) p, (const void *) &rh->type_code, sizeof(ui4));
	p += sizeof(ui4);
	*p++ = (ui1) rh->version_major;
	*p++ = (ui1) rh->version_minor;
	*p++ = (ui1) rh->encryption_level;
	memcpy((void *) p, (const void *) c, (size_t) (REC_Clos_v10_BYTES_m13 + (si8) c->number_of_files * REC_Clos_v10_ENTRY_BYTES_m13));
	p += REC_Clos_v10_BYTES_m13 + (si8) c->number_of_files * REC_Clos_v10_ENTRY_BYTES_m13;

	return((si8) (p - message));
}


tern	REC_Clos_digest_m13(const REC_HDR_m13 *rh, ui1 *digest)
{
	ui1			*message;
	si8			m_bytes;
	SHA_CTX_m13		ctx;
	const REC_Clos_v10_m13	*c;

	// SHA-256(M || the signature): the next close record's previous digest
	if (rh == NULL || digest == NULL || REC_Clos_malformed_m13(rh) != NULL)
		return(FALSE_m13);
	c = (const REC_Clos_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	message = (ui1 *) malloc_m13(REC_Clos_MESSAGE_BYTES_m13(c->number_of_files));
	if (message == NULL)
		return(FALSE_m13);
	m_bytes = REC_Clos_message_m13(message, rh);
	if (m_bytes == FALSE_m13) {
		free_m13((void *) message);
		return(FALSE_m13);
	}
	SHA_init_tables_m13();  // self-guarding
	SHA_init_m13(&ctx);
	SHA_update_m13(&ctx, message, m_bytes);
	SHA_update_m13(&ctx, (const ui1 *) c + REC_Clos_v10_BYTES_m13 + (si8) c->number_of_files * REC_Clos_v10_ENTRY_BYTES_m13, (si8) HSIG_SIGNATURE_BYTES_m13);
	SHA_finalize_m13(&ctx, digest);
	free_m13((void *) message);

	return(TRUE_m13);
}


tern	REC_verify_Clos_m13(const REC_HDR_m13 *rh, const HSIG_PUBLIC_KEY_m13 *key)
{
	ui1			*message;
	si8			m_bytes;
	tern			r;
	const REC_Clos_v10_m13	*c;

	if (rh == NULL || key == NULL || REC_Clos_malformed_m13(rh) != NULL)
		return(UNKNOWN_m13);
	c = (const REC_Clos_v10_m13 *) ((const ui1 *) rh + REC_HDR_BYTES_m13);
	if (key->algorithm != c->signature_algorithm)
		return(UNKNOWN_m13);
	message = (ui1 *) malloc_m13(REC_Clos_MESSAGE_BYTES_m13(c->number_of_files));
	if (message == NULL)
		return(UNKNOWN_m13);
	G_push_behavior_m13(RETURN_QUIETLY_m13);
	m_bytes = REC_Clos_message_m13(message, rh);
	G_pop_behavior_m13();
	if (m_bytes == FALSE_m13) {
		G_clear_error_m13();
		free_m13((void *) message);
		return(UNKNOWN_m13);
	}
	r = HSIG_verify_m13((const ui1 *) c + REC_Clos_v10_BYTES_m13 + (si8) c->number_of_files * REC_Clos_v10_ENTRY_BYTES_m13, HSIG_PURPOSE_SEAL_m13, message, m_bytes, key);
	free_m13((void *) message);

	return((r == TRUE_m13) ? TRUE_m13 : FALSE_m13);
}


tern	REC_write_Clos_m13(const si1 *session_path, si8 record_time, const REC_Clos_v10_ENTRY_m13 *entries, si4 n_entries)
{
	ui1			*buf, *message, digest[REC_Clos_DIGEST_BYTES_m13];
	ui8			uid, seq;
	si4			n, i;
	si8			total, m_bytes;
	si1			level_name[SEG_NAME_BYTES_m13], rd_path[PATH_BYTES_m13], ri_path[PATH_BYTES_m13];
	tern			r;
	HSIG_PUBLIC_KEY_m13	key;
	REC_HDR_m13		**recs, *newest, *rh;
	REC_Clos_v10_m13	*cl;
	const REC_Clos_v10_m13	*c;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// the session's next close record (sequence: newest + 1; previous digest: newest's), signed with the registered
	// key (purpose "seal"),
	// appended to the session records before their own seal, which then covers it

	if (session_path == NULL || n_entries < 0 || (n_entries > 0 && entries == NULL)) {
		G_set_error_m13(E_REC_m13, "close record: bad argument");
		return_m13(FALSE_m13);
	}
	if (HSIG_signing_hybrid_public_key_m13(&key) != TRUE_m13)
		return_m13(UNKNOWN_m13);  // signed only: none without a signing key
	n = REC_session_collect_m13(session_path, REC_Clos_TYPE_CODE_m13, &buf, &recs, &uid);
	if (n < 0) {
		if (recs != NULL) free_m13((void *) recs);
		if (buf != NULL) free_m13((void *) buf);
		return_m13(FALSE_m13);
	}
	newest = NULL;
	seq = 0;
	for (i = 0; i < n; ++i) {
		if (REC_Clos_malformed_m13(recs[i]) != NULL)
			continue;
		c = (const REC_Clos_v10_m13 *) ((const ui1 *) recs[i] + REC_HDR_BYTES_m13);
		if (c->sequence > seq) {
			seq = c->sequence;
			newest = recs[i];
		}
	}
	memset((void *) digest, 0, sizeof(digest));
	r = (newest == NULL) ? TRUE_m13 : REC_Clos_digest_m13(newest, digest);
	if (recs != NULL) free_m13((void *) recs);
	if (buf != NULL) free_m13((void *) buf);
	if (r != TRUE_m13) {
		G_set_error_m13(E_REC_m13, "the session's newest close record is unreadable: no close record can follow it (check_MED)");
		return_m13(FALSE_m13);
	}

	total = REC_Clos_record_bytes_m13(n_entries);
	rh = (REC_HDR_m13 *) calloc_m13((size_t) total, sizeof(ui1));
	message = (ui1 *) malloc_m13(REC_Clos_MESSAGE_BYTES_m13(n_entries));
	if (rh == NULL || message == NULL) {
		if (rh != NULL) free_m13((void *) rh);
		if (message != NULL) free_m13((void *) message);
		return_m13(FALSE_m13);
	}
	rh->total_record_bytes = (ui4) total;
	rh->start_time = record_time;
	rh->type_code = REC_Clos_TYPE_CODE_m13;
	rh->version_major = 1;
	rh->version_minor = 0;
	rh->encryption_level = NO_ENCRYPTION_m13;
	cl = (REC_Clos_v10_m13 *) ((ui1 *) rh + REC_HDR_BYTES_m13);
	cl->sequence = seq + 1;
	cl->session_UID = uid;
	cl->number_of_files = n_entries;
	cl->signature_algorithm = REC_CSig_SIG_HYBRID_m13;
	memcpy((void *) cl->previous_digest, (void *) digest, (size_t) REC_Clos_DIGEST_BYTES_m13);
	r = REC_CSig_key_handle_m13(cl->key_handle, REC_CSig_SIG_HYBRID_m13, uid, &key);
	if (n_entries > 0)
		memcpy((void *) ((ui1 *) cl + REC_Clos_v10_BYTES_m13), (const void *) entries, (size_t) n_entries * REC_Clos_v10_ENTRY_BYTES_m13);
	m_bytes = (r == TRUE_m13) ? REC_Clos_message_m13(message, rh) : FALSE_m13;
	if (m_bytes == FALSE_m13 || HSIG_sign_hybrid_m13((ui1 *) cl + REC_Clos_v10_BYTES_m13 + (si8) n_entries * REC_Clos_v10_ENTRY_BYTES_m13, HSIG_PURPOSE_SEAL_m13, message, m_bytes) != TRUE_m13) {
		free_m13((void *) message);
		free_m13((void *) rh);
		G_set_error_m13(E_REC_m13, "the session's close record could not be signed");
		return_m13(FALSE_m13);
	}
	free_m13((void *) message);
	G_path_parts_m13(session_path, NULL, level_name, NULL);
	snprintf_m13(rd_path, PATH_BYTES_m13, "%s/%s.%s", session_path, level_name, REC_DATA_TYPE_STR_m13);
	snprintf_m13(ri_path, PATH_BYTES_m13, "%s/%s.%s", session_path, level_name, REC_INDS_TYPE_STR_m13);
	r = REC_pair_append_m13(rd_path, ri_path, rh);
	free_m13((void *) rh);

	return_m13(r);
}


tern	REC_show_Clos_type_m13(REC_HDR_m13 *record_header)
{
	si4				i;
	si1				hex_str[HEX_STR_BYTES_m13(REC_Clos_DIGEST_BYTES_m13, 1)];
	const si1			*why;
	REC_Clos_v10_m13		*c;
	REC_Clos_v10_ENTRY_m13		*e;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	why = REC_Clos_malformed_m13(record_header);
	if (why != NULL) {
		printf_m13("Malformed session close record: %s\n", why);
		return_m13(TRUE_m13);
	}
	c = (REC_Clos_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
	printf_m13("Sequence: %lu\nSession UID: 0x%016lx\nRecords Files Listed: %d\n", (ui8) c->sequence, c->session_UID, c->number_of_files);
	printf_m13("Signature Algorithm: Ed25519 + ML-DSA-65, both must verify\n");
	if (G_all_zeros_m13(c->previous_digest, REC_Clos_DIGEST_BYTES_m13) == TRUE_m13) {
		printf_m13("Previous Close Record: none (the first)\n");
	} else {
		STR_hex_m13(hex_str, c->previous_digest, (si8) REC_Clos_DIGEST_BYTES_m13, "-", FALSE_m13);
		printf_m13("Previous Close Record Digest: %s\n", hex_str);
	}
	STR_hex_m13(hex_str, c->key_handle, (si8) REC_Clos_v10_KEY_HANDLE_BYTES_m13, "-", FALSE_m13);
	printf_m13("Signer Key Handle (per session): %s\n", hex_str);
	e = (REC_Clos_v10_ENTRY_m13 *) ((ui1 *) c + REC_Clos_v10_BYTES_m13);
	for (i = 0; i < c->number_of_files; ++i) {
		STR_hex_m13(hex_str, e[i].root, (si8) REC_SEAL_ROOT_BYTES_m13, "-", FALSE_m13);
		printf_m13("File %d: UID 0x%016lx, channel UID 0x%016lx, %lu records sealed, root %s\n", i + 1, e[i].file_UID, e[i].channel_UID, (ui8) e[i].count, hex_str);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//**************************   CSti: Cognitive Stimulation   **************************//
//*************************************************************************************//


tern    REC_show_CSti_type_m13(REC_HDR_m13 *record_header)
{
	REC_CSti_v10_m13	*csti;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_CSti_v10_BYTES_m13)) {  // a short body: never read past it
			G_warning_message_m13("%s(): CSti record of %u bytes - version 1.0 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_CSti_v10_BYTES_m13));
			return_m13(TRUE_m13);
		}
		csti = (REC_CSti_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		printf_m13("Stimulus Duration: %ld (usecs)\n", csti->stimulus_duration);
		printf_m13("Task Type: %.*s\n", REC_CSti_v10_TASK_TYPE_BYTES_m13, csti->task_type);
		printf_m13("Stimulus Type: %.*s\n", REC_CSti_v10_STIMULUS_TYPE_BYTES_m13, csti->stimulus_type);
		printf_m13("Patient Response: %.*s\n", REC_CSti_v10_PATIENT_RESPONSE_BYTES_m13, csti->patient_response);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized CSti record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}



//*************************************************************************************//
//*****************************   HFOc: CS HFO Detection   ****************************//
//*************************************************************************************//


void    REC_show_HFOc_type_m13(REC_HDR_m13 *record_header)
{
	REC_HFOc_v11_m13	*hfoc_1;
	REC_HFOc_v12_m13	*hfoc_2;
	REC_HFOc_v13_m13	*hfoc_3;

#ifdef FT_DEBUG_m13
	G_message_m13("%s()\n", __FUNCTION__);
#endif
	
	// Versions 1.0 - 1.3
	if (record_header->version_major == 1 && record_header->version_minor <= 3) {
		switch (record_header->version_minor) {
			case 0:
				break;
			case 1:
				if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_HFOc_v11_BYTES_m13)) {  // a short body: never read past it
					G_warning_message_m13("%s(): HFOc record of %u bytes - version 1.1 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_HFOc_v11_BYTES_m13));
					return;
				}
				hfoc_1 = (REC_HFOc_v11_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
				printf_m13("End Time: %ld\n", hfoc_1->end_time);
				printf_m13("Start Frequency: %f\n", hfoc_1->start_frequency);
				printf_m13("End Frequency: %f\n", hfoc_1->end_frequency);
				break;
			case 2:
				if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_HFOc_v12_BYTES_m13)) {  // a short body: never read past it
					G_warning_message_m13("%s(): HFOc record of %u bytes - version 1.2 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_HFOc_v12_BYTES_m13));
					return;
				}
				hfoc_2 = (REC_HFOc_v12_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
				printf_m13("End Time: %ld\n", hfoc_2->end_time);
				printf_m13("Start Frequency: %f\n", hfoc_2->start_frequency);
				printf_m13("End Frequency: %f\n", hfoc_2->end_frequency);
				printf_m13("Start Times: %ld, %ld, %ld, %ld\n", hfoc_2->start_times[0], hfoc_2->start_times[1], hfoc_2->start_times[2], hfoc_2->start_times[3]);
				printf_m13("End Times: %ld, %ld, %ld, %ld\n", hfoc_2->end_times[0], hfoc_2->end_times[1], hfoc_2->end_times[2], hfoc_2->end_times[3]);
				printf_m13("Combinations: %f, %f, %f, %f\n", hfoc_2->combinations[0], hfoc_2->combinations[1], hfoc_2->combinations[2], hfoc_2->combinations[3]);
				break;
			case 3:
				if (record_header->total_record_bytes < (ui4) (REC_HDR_BYTES_m13 + REC_HFOc_v13_BYTES_m13)) {  // a short body: never read past it
					G_warning_message_m13("%s(): HFOc record of %u bytes - version 1.3 needs %d\n", __FUNCTION__, record_header->total_record_bytes, (si4) (REC_HDR_BYTES_m13 + REC_HFOc_v13_BYTES_m13));
					return;
				}
				hfoc_3 = (REC_HFOc_v13_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
				printf_m13("End Time: %ld\n", hfoc_3->end_time);
				printf_m13("Start Frequency: %f\n", hfoc_3->start_frequency);
				printf_m13("End Frequency: %f\n", hfoc_3->end_frequency);
				printf_m13("Start Times: %ld, %ld, %ld, %ld\n", hfoc_3->start_times[0], hfoc_3->start_times[1], hfoc_3->start_times[2], hfoc_3->start_times[3]);
				printf_m13("End Times: %ld, %ld, %ld, %ld\n", hfoc_3->end_times[0], hfoc_3->end_times[1], hfoc_3->end_times[2], hfoc_3->end_times[3]);
				printf_m13("Combinations: %f, %f, %f, %f\n", hfoc_3->combinations[0], hfoc_3->combinations[1], hfoc_3->combinations[2], hfoc_3->combinations[3]);
				printf_m13("Amplitudes: %f, %f, %f, %f\n", hfoc_3->amplitudes[0], hfoc_3->amplitudes[1], hfoc_3->amplitudes[2], hfoc_3->amplitudes[3]);
				printf_m13("Frequency Dominances: %f, %f, %f, %f\n", hfoc_3->frequency_dominances[0], hfoc_3->frequency_dominances[1], hfoc_3->frequency_dominances[2], hfoc_3->frequency_dominances[3]);
				printf_m13("Products: %f, %f, %f, %f\n", hfoc_3->products[0], hfoc_3->products[1], hfoc_3->products[2], hfoc_3->products[3]);
				printf_m13("Cycles: %f, %f, %f, %f\n", hfoc_3->cycles[0], hfoc_3->cycles[1], hfoc_3->cycles[2], hfoc_3->cycles[3]);
				break;
		}

	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized HFOc Record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return;
}



//*************************************************************************************//
//*************************   PSti: Phase-locked Stimulation   ************************//
//*************************************************************************************//






tern	REC_show_PSti_type_m13(REC_HDR_m13 *record_header)
{
	si8			body_bytes;
	REC_PSti_v10_m13	*ps10;
	REC_PSti_v11_m13	*ps11;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	body_bytes = (si8) record_header->total_record_bytes - (si8) REC_HDR_BYTES_m13;

	// Version 1.0
	if (record_header->version_major == 1 && record_header->version_minor == 0) {
		ps10 = (REC_PSti_v10_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (body_bytes < (si8) REC_PSti_v10_BYTES_m13) {
			printf_m13("Body: %ld byte(s) - too short for a version 1.0 PSti (%d-byte fixed part)\n", body_bytes, REC_PSti_v10_BYTES_m13);
			return_m13(TRUE_m13);
		}
		REC_show_PSti_common_m13(ps10);
		REC_show_PSti_channels_m13((ui1 *) ps10 + REC_PSti_v10_CHANNEL_UIDS_OFFSET_m13, body_bytes, REC_PSti_v10_BODY_BYTES_m13(ps10->n_channels, ps10->source_config), ps10->n_channels, ps10->source_config);
	}
	// Version 1.1
	else if (record_header->version_major == 1 && record_header->version_minor == 1) {
		ps11 = (REC_PSti_v11_m13 *) ((ui1 *) record_header + REC_HDR_BYTES_m13);
		if (body_bytes < (si8) REC_PSti_v11_BYTES_m13) {
			printf_m13("Body: %ld byte(s) - too short for a version 1.1 PSti (%d-byte fixed part)\n", body_bytes, REC_PSti_v11_BYTES_m13);
			return_m13(TRUE_m13);
		}
		REC_show_PSti_common_m13((REC_PSti_v10_m13 *) ps11);  // (1.1 begins with 1.0's fixed part)
		printf_m13("Horizon: %d (usecs)\n", ps11->horizon_us);
		REC_show_PSti_float_m13("Predicted Phase", ps11->predicted_deg, "degrees");
		REC_show_PSti_float_m13("Amplitude", ps11->amplitude_uv, "uV");
		REC_show_PSti_float_m13("Confidence", ps11->confidence, NULL);
		REC_show_PSti_float_m13("Threshold", ps11->threshold, NULL);
		REC_show_PSti_float_m13("Floor", ps11->floor_uv, "uV");
		REC_show_PSti_float_m13("Agreement (FIR minus ecHT)", ps11->agree_deg, "degrees");
		REC_show_PSti_float_m13("FIR Error", ps11->fir_err_deg, "degrees");
		printf_m13("Flags: 0x%08x (%s%s, gate rules passed 0x%06x)\n", ps11->flags, (ps11->flags & REC_PSti_v11_FLAG_PASSED_m13) ? "passed" : "refused",
			   (ps11->flags & REC_PSti_v11_FLAG_LATE_m13) ? ", late" : "", ps11->flags >> REC_PSti_v11_FLAG_GATE_RULES_SHIFT_m13);
		printf_m13("FIR Refits: %d\n", ps11->fir_refits);
		printf_m13("Confidence Refits: %d\n", ps11->conf_refits);
		REC_show_PSti_float_m13("Period CV", ps11->period_cv, NULL);
		REC_show_PSti_float_m13("Background Excess", ps11->bg_excess_db, "dB");
		REC_show_PSti_float_m13("EKG Coherence", ps11->ekg_coherence, NULL);
		REC_show_PSti_channels_m13((ui1 *) ps11 + REC_PSti_v11_CHANNEL_UIDS_OFFSET_m13, body_bytes, REC_PSti_v11_BODY_BYTES_m13(ps11->n_channels, ps11->source_config), ps11->n_channels, ps11->source_config);
	}
	// Unrecognized record version
	else {
		G_set_error_m13(E_REC_m13, "unrecognized PSti record version (%hhd.%hhd)", record_header->version_major, record_header->version_minor);
	}

	return_m13(TRUE_m13);
}


// the fields versions 1.0 & 1.1 share (the first 48 bytes)
void	REC_show_PSti_common_m13(const REC_PSti_v10_m13 *ps)
{
	si4	k;

	if (ps->output_lines == REC_PSti_v10_OUTPUT_LINES_NO_ENTRY_m13) {
		printf_m13("Output Lines: no entry\n");
	} else if (ps->output_lines == REC_PSti_v10_OUTPUT_LINES_NONE_m13) {
		printf_m13("Output Lines: none\n");
	} else {
		printf_m13("Output Lines: 0x%016lx (line(s)", ps->output_lines);
		for (k = 0; k < 64; ++k)
			if (ps->output_lines & ((ui8) 1 << k))
				printf_m13(" %d", k + 1);
		printf_m13(")\n");
	}
	REC_show_PSti_float_m13("Band Low Cutoff", ps->band_lo_hz, "Hz");
	REC_show_PSti_float_m13("Band High Cutoff", ps->band_hi_hz, "Hz");
	REC_show_PSti_float_m13("Target Phase", ps->target_deg, "degrees");
	REC_show_PSti_float_m13("Actual Phase", ps->actual_deg, "degrees");
	REC_show_PSti_float_m13("Frequency", ps->frequency_hz, "Hz");
	printf_m13("Source Configuration: ");
	switch (ps->source_config) {
		case REC_PSti_v10_SOURCE_NO_ENTRY_m13:
			printf_m13("no entry\n");
			break;
		case REC_PSti_v10_SOURCE_UNKNOWN_m13:
			printf_m13("unknown\n");
			break;
		case REC_PSti_v10_SOURCE_SINGLE_m13:
			printf_m13("single (the channel as recorded)\n");
			break;
		case REC_PSti_v10_SOURCE_BIPOLAR_m13:
			printf_m13("bipolar (UID[0] - UID[1])\n");
			break;
		case REC_PSti_v10_SOURCE_LAPLACIAN_m13:
			printf_m13("Laplacian (UID[0] - the mean of the rest)\n");
			break;
		case REC_PSti_v10_SOURCE_COMMON_AVERAGE_m13:
			printf_m13("common average (UID[0] - the mean of all listed)\n");
			break;
		case REC_PSti_v10_SOURCE_AVERAGE_m13:
			printf_m13("average (the mean of the listed channels)\n");
			break;
		case REC_PSti_v10_SOURCE_WEIGHTED_m13:
			printf_m13("weighted (the sum of weight[k] x UID[k])\n");
			break;
		default:
			printf_m13("unrecognized code (%d)\n", ps->source_config);
			break;
	}
	printf_m13("Number of Channels: %d\n", ps->n_channels);
	printf_m13("Output Type: ");
	switch (ps->output_type) {
		case REC_PSti_v10_OUTPUT_NO_ENTRY_m13:
			printf_m13("no entry\n");
			break;
		case REC_PSti_v10_OUTPUT_NONE_m13:
			printf_m13("none (nothing delivered)\n");
			break;
		case REC_PSti_v10_OUTPUT_UNSPECIFIED_m13:
			printf_m13("unspecified (lines fired; see output lines)\n");
			break;
		default:
			printf_m13("unrecognized code (%d)\n", ps->output_type);
			break;
	}
	REC_show_PSti_float_m13("Duration", ps->duration_s, "seconds");

	return;
}


// the channel UIDs (& weights) - only when the body holds all of them
void	REC_show_PSti_channels_m13(const ui1 *uids_start, si8 body_bytes, si8 need_bytes, si4 n_channels, si4 source_config)
{
	si4		i;
	const ui8	*uids;
	const sf4	*weights;

	if (n_channels < 0) {
		printf_m13("Channel UIDs: not read (the number of channels is negative)\n");
		return;
	}
	if (need_bytes > body_bytes) {
		printf_m13("Channel UIDs: not read (%d channel(s) need a %ld-byte body; this one is %ld bytes)\n", n_channels, need_bytes, body_bytes);
		return;
	}
	uids = (const ui8 *) uids_start;
	weights = (const sf4 *) (uids_start + ((si8) n_channels * REC_PSti_v10_CHANNEL_UID_BYTES_m13));
	for (i = 0; i < n_channels; ++i) {
		if (uids[i] == UID_NO_ENTRY_m13)
			printf_m13("Channel UID[%d]: no entry", i);
		else
			printf_m13("Channel UID[%d]: 0x%016lx", i, uids[i]);
		if (source_config == REC_PSti_v10_SOURCE_WEIGHTED_m13) {
			if (isnan(weights[i]))
				printf_m13("  (weight: no entry)");
			else
				printf_m13("  (weight %f)", weights[i]);
		}
		printf_m13("\n");
	}

	return;
}


void	REC_show_PSti_float_m13(const si1 *label, sf4 value, const si1 *units)
{
	if (isnan(value))
		printf_m13("%s: no entry\n", label);
	else if (units != NULL)
		printf_m13("%s: %f %s\n", label, value, units);
	else
		printf_m13("%s: %f\n", label, value);

	return;
}



//*************************************************************************************//
//****************   Generic record WRITER (the type-opaque interface)   **************//
//*************************************************************************************//
// REC_write_m13() is the agnostic handler (a bit like a class);
// the type-aware writers below are siblings of their show/read functions. New record types: add a
// case (alphabetical, as in REC_show_record_m13()) - until then the RAW fallback writes req->body
// verbatim, so a new type WORKS before it gets a bespoke writer.


// finish a record body: pad it & set total_record_bytes; every type writer ends here. Alignment is 8 but never
// shorter than one AES block: ciphertext stealing has no block below that & the failure was silent (stamped
// encrypted, written in the CLEAR). A body of length ZERO stays zero (nothing to encrypt)
void	REC_finish_body_m13(REC_HDR_m13 *rh, si8 content_bytes)
{
	ui4	alignment;

	if (content_bytes <= 0) {
		rh->total_record_bytes = REC_HDR_BYTES_m13;
		return;
	}
	alignment = (content_bytes < (si8) ENCRYPTION_BLOCK_BYTES_m13) ? (ui4) ENCRYPTION_BLOCK_BYTES_m13 : (ui4) REC_BODY_ALIGNMENT_BYTES_m13;
	rh->total_record_bytes = (ui4) (G_pad_m13((ui1 *) rh + REC_HDR_BYTES_m13, content_bytes, alignment) + REC_HDR_BYTES_m13);

	return;
}


tern	REC_write_Note_type_m13(REC_HDR_m13 *rh, const void *body, const si1 *text)
{
	// the RECORD version is the caller's to choose, independent of the MED version: Note 1.0 is text only, 1.1 adds an
	// end time (not stored unless asked: notes run to large counts), 1.2 is the SIGNED note (seal, end time, signator
	// & role before the text; medrec_m13.h): body is a REC_Note_v12_m13 whose digest this computes
	si8			len, text_bytes, body_bytes;
	si1			*note_text;
	REC_Note_v11_m13	*note;
	REC_Note_v12_m13	*note12;

	// the text is ALWAYS terminated, even when empty: readers take it as a C string from a fixed offset, so an
	// unterminated body runs into the next record
	if (text == NULL)
		text = "";
	// refused before the copy: the records buffer holds one record of REC_LARGEST_RECORD_BYTES_m13
	text_bytes = (si8) strlen(text);
	body_bytes = text_bytes + 1;
	if (rh->version_major == 1 && rh->version_minor == 1)
		body_bytes += (si8) REC_Note_v11_TEXT_OFFSET_m13;
	else if (rh->version_major == 1 && rh->version_minor == 2)
		body_bytes += (si8) REC_Note_v12_TEXT_OFFSET_m13;
	if (body_bytes > (si8) REC_LARGEST_BODY_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "a Note %hhu.%hhu text of %ld bytes makes a %ld-byte record body; a record body holds %ld bytes at most => refused, nothing written",
				rh->version_major, rh->version_minor, text_bytes, body_bytes, (si8) REC_LARGEST_BODY_BYTES_m13);
		return(FALSE_m13);
	}

	// Version 1.0: text only
	if (rh->version_major == 1 && rh->version_minor == 0) {
		note_text = (si1 *) rh + REC_HDR_BYTES_m13;
		len = (si8) strcpy_m13(note_text + REC_Note_v10_TEXT_OFFSET_m13, text);
		REC_finish_body_m13(rh, len + 1);
	}
	// Version 1.1: end time, then text
	else if (rh->version_major == 1 && rh->version_minor == 1) {
		note = (REC_Note_v11_m13 *) ((ui1 *) rh + REC_HDR_BYTES_m13);
		note->end_time = (body != NULL) ? ((const REC_Note_v11_m13 *) body)->end_time : UUTC_NO_ENTRY_m13;
		len = (si8) strcpy_m13((si1 *) note + REC_Note_v11_TEXT_OFFSET_m13, text);
		REC_finish_body_m13(rh, len + REC_Note_v11_BYTES_m13 + 1);
	}
	// Version 1.2: seal, end time, signator, role, then text
	else if (rh->version_major == 1 && rh->version_minor == 2) {
		const REC_Note_v12_m13	*in = (const REC_Note_v12_m13 *) body;

		note12 = (REC_Note_v12_m13 *) ((ui1 *) rh + REC_HDR_BYTES_m13);
		memset((void *) note12, 0, (size_t) REC_Note_v12_BYTES_m13);  // the strings are zero-filled past their terminators (readers compare whole fields)
		note12->end_time = (in != NULL) ? in->end_time : UUTC_NO_ENTRY_m13;
		if (in != NULL) {  // copied as TERMINATED strings: a caller's unterminated 64 bytes would otherwise run into the role
			memcpy(note12->signator, in->signator, strnlen(in->signator, (size_t) (REC_Note_v12_SIGNATOR_BYTES_m13 - 1)));  // (strncpy()'s bytes: the record is zeroed above)
			memcpy(note12->role, in->role, strnlen(in->role, (size_t) (REC_Note_v12_ROLE_BYTES_m13 - 1)));
		}
		len = (si8) strcpy_m13((si1 *) note12 + REC_Note_v12_TEXT_OFFSET_m13, text);
		if (REC_Note_v12_digest_m13(rh->start_time, (const ui1 *) note12, (si8) REC_Note_v12_BYTES_m13 + len + 1, note12->digest) == FALSE_m13)
			return(FALSE_m13);
		REC_finish_body_m13(rh, len + REC_Note_v12_BYTES_m13 + 1);
	}
	// Unrecognized record version (same contract as REC_show_Note_type_m13())
	else {
		G_set_error_m13(E_REC_m13, "unrecognized Note record version (%hhd.%hhd)", rh->version_major, rh->version_minor);
		return(FALSE_m13);
	}

	return(TRUE_m13);
}


tern	REC_write_SyLg_type_m13(REC_HDR_m13 *rh, const si1 *text)
{
	si8	len;
	si1	*body;

	body = (si1 *) rh + REC_HDR_BYTES_m13;
	if (text == NULL)
		text = "";
	len = (si8) strlen(text);  // refused before the copy: the records buffer holds one record of REC_LARGEST_RECORD_BYTES_m13
	if (len + 1 > (si8) REC_LARGEST_BODY_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "a SyLg text of %ld bytes makes a %ld-byte record body; a record body holds %ld bytes at most => refused, nothing written",
				len, len + 1, (si8) REC_LARGEST_BODY_BYTES_m13);
		return(FALSE_m13);
	}
	len = (si8) strcpy_m13(body + REC_SyLg_v10_TEXT_OFFSET_m13, text);
	REC_finish_body_m13(rh, len + 1);  // a short log line is under one AES block

	return(TRUE_m13);
}


tern	REC_write_Sgmt_type_m13(REC_HDR_m13 *rh, const void *body, const si1 *text)
{
	si8			len;
	REC_Sgmt_v11_m13	*Sgmt;

	if (body == NULL) {
		G_set_error_m13(E_GEN_m13, "Sgmt records need a REC_Sgmt_v11_m13 body");
		return(FALSE_m13);
	}
	Sgmt = (REC_Sgmt_v11_m13 *) ((ui1 *) rh + REC_HDR_BYTES_m13);
	memcpy((void *) Sgmt, body, REC_Sgmt_v11_BYTES_m13);
	// description optional but always TERMINATED: readers take it as a C string from a fixed offset
	if (text == NULL)
		text = "";
	len = (si8) strlen(text);  // refused before the copy: the records buffer holds one record of REC_LARGEST_RECORD_BYTES_m13
	if ((si8) REC_Sgmt_v11_DESCRIPTION_OFFSET_m13 + len + 1 > (si8) REC_LARGEST_BODY_BYTES_m13) {
		G_set_error_m13(E_REC_m13, "a Sgmt description of %ld bytes makes a %ld-byte record body; a record body holds %ld bytes at most => refused, nothing written",
				len, (si8) REC_Sgmt_v11_DESCRIPTION_OFFSET_m13 + len + 1, (si8) REC_LARGEST_BODY_BYTES_m13);
		return(FALSE_m13);
	}
	len = (si8) strcpy_m13((si1 *) Sgmt + REC_Sgmt_v11_DESCRIPTION_OFFSET_m13, text);
	REC_finish_body_m13(rh, len + REC_Sgmt_v11_BYTES_m13 + 1);

	return(TRUE_m13);
}


tern	REC_write_Epoc_type_m13(REC_HDR_m13 *rh, const void *body)
{
	const REC_Epoc_v10_m13	*epoc = (const REC_Epoc_v10_m13 *) body;
	REC_Epoc_v10_m13	*stored;
	static _Atomic si4	warned = 0;
	si4			expected = 0;

	if (body == NULL) {
		G_set_error_m13(E_GEN_m13, "Epoc records need a REC_Epoc_v10_m13 body");
		return(FALSE_m13);
	}
	if (rh->version_major != 1 || rh->version_minor != 0) {
		G_set_error_m13(E_REC_m13, "Epoc records are version 1.0 (%hhu.%hhu asked) => refused, nothing written", rh->version_major, rh->version_minor);
		return(FALSE_m13);
	}
	if (epoc->stage_code > REC_Epoc_v10_STAGE_REM_m13 && epoc->stage_code != REC_Epoc_v10_STAGE_UNKNOWN_m13) {
		G_set_error_m13(E_REC_m13, "Epoc stage code %hhu is not a stage => refused, nothing written", epoc->stage_code);
		return(FALSE_m13);
	}
	if ((epoc->flags & REC_Epoc_v10_FLAGS_RESERVED_m13) || (epoc->inputs & REC_Epoc_v10_INPUTS_RESERVED_m13)) {
		G_set_error_m13(E_REC_m13, "Epoc reserved bits set (flags 0x%02hhx, inputs 0x%02hhx) => refused, nothing written", epoc->flags, epoc->inputs);
		return(FALSE_m13);
	}
	memcpy((void *) ((ui1 *) rh + REC_HDR_BYTES_m13), body, REC_Epoc_v10_BYTES_m13);
	stored = (REC_Epoc_v10_m13 *) ((ui1 *) rh + REC_HDR_BYTES_m13);
	if (!(stored->flags & REC_Epoc_v10_FLAG_RK_RULES_m13) && stored->stage_code == REC_Epoc_v10_STAGE_NREM_4_m13) {  // AASM
		stored->stage_code = REC_Epoc_v10_STAGE_NREM_3_m13;
		if (atomic_compare_exchange_strong(&warned, &expected, 1))
			G_warning_message_m13("%s(): stage 4 under AASM rules written as N3 (AASM merged stages 3 & 4)\n", __FUNCTION__);
	}
	REC_finish_body_m13(rh, (si8) REC_Epoc_v10_BYTES_m13);

	return(TRUE_m13);
}


tern	REC_write_NlxP_type_m13(REC_HDR_m13 *rh, const void *body)
{
	if (body == NULL) {
		G_set_error_m13(E_GEN_m13, "NlxP records need a REC_NlxP_v10_m13 body");
		return(FALSE_m13);
	}
	memcpy((void *) ((ui1 *) rh + REC_HDR_BYTES_m13), body, REC_NlxP_v10_BYTES_m13);
	REC_finish_body_m13(rh, (si8) REC_NlxP_v10_BYTES_m13);  // already exactly one block; routed here for uniformity

	return(TRUE_m13);
}


// build one record in place in rd_fps->rec_data; shared by REC_write_m13() & REC_rewrite_m13()
tern	REC_build_record_m13(FPS_m13 *rd_fps, REC_WRITE_m13 *req)
{
	tern		ok;
	si8		len;
	REC_HDR_m13	*rh;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	// refuse a record at a level the writer has no password for, before any byte is written (the encryptor
	// fails later, after the INDEX entry is written, leaving an entry with no record)
	if (req->encryption_level != NO_ENCRYPTION_m13) {
		PASSWORD_DATA_m13	*pwd = &G_proc_globs_m13(rd_fps)->password_data;

		if (req->encryption_level < NO_ENCRYPTION_m13 || req->encryption_level > LEVEL_2_ENCRYPTION_m13 || pwd->access_level < req->encryption_level) {
			G_set_error_m13(E_CRYP_m13, "a record (type 0x%08x) was requested at encryption level %hhd, but the writer's access level is %hhd => refused before anything was written",
				req->type_code, req->encryption_level, pwd->access_level);
			return_m13(FALSE_m13);
		}
	}

	// header (body writers set total_record_bytes)
	rh = (REC_HDR_m13 *) rd_fps->rec_data;
	rh->type_code = req->type_code;
	rh->version_major = req->version_major;
	rh->version_minor = req->version_minor;
	rh->encryption_level = (si1) -req->encryption_level;  // negative: currently unencrypted (encrypted at settle)
	rh->start_time = req->start_time;

	// distribute to the type-aware writer (new types: add a case, alphabetical)
	switch (req->type_code) {
		case REC_Epoc_TYPE_CODE_m13:
			ok = REC_write_Epoc_type_m13(rh, req->body);
			break;
		case REC_NlxP_TYPE_CODE_m13:
			ok = REC_write_NlxP_type_m13(rh, req->body);
			break;
		case REC_Note_TYPE_CODE_m13:
			ok = REC_write_Note_type_m13(rh, req->body, req->text);
			break;
		case REC_Sgmt_TYPE_CODE_m13:
			ok = REC_write_Sgmt_type_m13(rh, req->body, req->text);
			break;
		case REC_SyLg_TYPE_CODE_m13:
			ok = REC_write_SyLg_type_m13(rh, req->text);
			break;
		default:  // RAW fallback: unknown types write body verbatim - functional before bespoke
			if (req->body == NULL || req->body_bytes < 1) {
				G_set_error_m13(E_GEN_m13, "unrecognized record type with no raw body");
				return_m13(FALSE_m13);
			}
			len = (req->text != NULL && *req->text) ? (si8) strlen(req->text) + 1 : 0;  // refused before the copy: the records buffer holds one record
			if (req->body_bytes > (si8) REC_LARGEST_BODY_BYTES_m13 || req->body_bytes + len > (si8) REC_LARGEST_BODY_BYTES_m13) {
				G_set_error_m13(E_REC_m13, "a record (type 0x%08x) body of %ld bytes with %ld of text exceeds a record body's %ld bytes at most => refused, nothing written",
						req->type_code, req->body_bytes, len, (si8) REC_LARGEST_BODY_BYTES_m13);
				return_m13(FALSE_m13);
			}
			memcpy((void *) ((ui1 *) rh + REC_HDR_BYTES_m13), req->body, (size_t) req->body_bytes);
			len = req->body_bytes;
			if (req->text != NULL && *req->text)
				len += (si8) strcpy_m13((si1 *) rh + REC_HDR_BYTES_m13 + req->body_bytes, req->text) + 1;
			REC_finish_body_m13(rh, len);  // unknown types get the same body rules
			ok = TRUE_m13;
			break;
	}

	return_m13(ok);
}


// append a STUB record & capture its slot; unknown fields NO_ENTRY (a crash leaves an open stub)
tern	REC_reserve_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req, REC_SLOT_m13 *slot)
{
#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (rd_fps == NULL || ri_fps == NULL || req == NULL || slot == NULL) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return_m13(FALSE_m13);
	}

	// capture BEFORE the append - REC_write_m13() stamps the index entry from these same lengths
	slot->file_offset = rd_fps->params.fp->len;
	slot->idx_offset = ri_fps->params.fp->len;
	if (REC_write_m13(rd_fps, ri_fps, req) == FALSE_m13)
		return_m13(FALSE_m13);
	slot->reserved_bytes = (si8) ((REC_HDR_m13 *) rd_fps->rec_data)->total_record_bytes;

	return_m13(TRUE_m13);
}


// overwrite a reserved slot in place; no new index entry, uh->ordered & last_rec_time untouched
// same length as the slot (checked vs reserved_bytes); the corrected start_time only moves earlier
// invalidates the file body CRC: the caller MUST carry a running CRC & stamp it at session end
si8	REC_built_bytes_m13(FPS_m13 *rd_fps, REC_WRITE_m13 *req)
{
	// byte count the record req would build (built in rd_fps->rec_data, not written), for the settle's check
	if (rd_fps == NULL || req == NULL || req->type_code == 0) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return((si8) -1);
	}
	if (REC_build_record_m13(rd_fps, req) == FALSE_m13)
		return((si8) -1);

	return((si8) ((REC_HDR_m13 *) rd_fps->rec_data)->total_record_bytes);
}


tern	REC_settle_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req, const REC_SLOT_m13 *slot)
{
	REC_HDR_m13	*rh;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (rd_fps == NULL || ri_fps == NULL || req == NULL || req->type_code == 0 || slot == NULL ||
	    slot->file_offset < (si8) UH_BYTES_m13 || slot->idx_offset < (si8) UH_BYTES_m13 || slot->reserved_bytes < 1) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return_m13(FALSE_m13);
	}

	// record
	if (REC_build_record_m13(rd_fps, req) == FALSE_m13)
		return_m13(FALSE_m13);
	rh = (REC_HDR_m13 *) rd_fps->rec_data;
	if ((si8) rh->total_record_bytes != slot->reserved_bytes) {
		G_set_error_m13(E_REC_m13, "settled record is %ld bytes but the reserved slot is %ld: refusing to write past it",
				(si8) rh->total_record_bytes, (si8) slot->reserved_bytes);
		return_m13(FALSE_m13);
	}
	if (FPS_write_m13(rd_fps, slot->file_offset, (si8) rh->total_record_bytes, 1) == FALSE_m13)
		return_m13(FALSE_m13);

	// index entry not rewritten: already right from the reserve, & a write would invalidate its CRC
	(void) ri_fps;  // kept for the pairing contract; a variable-length settle would need it

	return_m13(TRUE_m13);
}


tern	REC_write_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, REC_WRITE_m13 *req)
{
	REC_HDR_m13	*rh;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (rd_fps == NULL || ri_fps == NULL || req == NULL || req->type_code == 0) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return_m13(FALSE_m13);
	}

	// header + type-dispatched body (shared with REC_rewrite_m13()), built in place in rd_fps->rec_data
	if (REC_build_record_m13(rd_fps, req) == FALSE_m13)
		return_m13(FALSE_m13);
	rh = (REC_HDR_m13 *) rd_fps->rec_data;

	return_m13(REC_append_built_m13(rd_fps, ri_fps, rh));
}


tern	REC_append_built_m13(FPS_m13 *rd_fps, FPS_m13 *ri_fps, const REC_HDR_m13 *rec)
{
	// append an ALREADY BUILT record (REC_write_m13()'s second half); rec may be rd_fps->rec_data
	REC_IDX_m13	*ri;

#ifdef FT_DEBUG_m13
	G_push_function_m13();
#endif

	if (rd_fps == NULL || ri_fps == NULL || rec == NULL || rec->type_code == 0 || rec->total_record_bytes < REC_HDR_BYTES_m13) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return_m13(FALSE_m13);
	}

	// index entry (the header carries -level while the record is unencrypted: the index gets +level)
	ri = ri_fps->rec_inds;
	ri->type_code = rec->type_code;
	ri->version_major = rec->version_major;
	ri->version_minor = rec->version_minor;
	ri->encryption_level = (rec->encryption_level < 0) ? (si1) -rec->encryption_level : rec->encryption_level;
	ri->start_time = rec->start_time;
	ri->file_offset = rd_fps->params.fp->len;

	// keep uh->ordered honest: readers trust TRUE & skip the sort, so a stale TRUE returns file order
	// UNKNOWN on first append to a non-empty file (predecessor unknown): the reader establishes it
	if (ri_fps->params.rec_appended != TRUE_m13) {
		if (ri_fps->uh->n_entries > 0)
			ri_fps->uh->ordered = rd_fps->uh->ordered = UNKNOWN_m13;
		ri_fps->params.rec_appended = TRUE_m13;
	} else if (rec->start_time < ri_fps->params.last_rec_time) {
		ri_fps->uh->ordered = rd_fps->uh->ordered = FALSE_m13;  // time went backwards
	}
	ri_fps->params.last_rec_time = rec->start_time;

	// the record, then its index entry (a failed record write leaves no entry behind)
	if ((const void *) rec != (const void *) rd_fps->rec_data)
		memmove((void *) rd_fps->rec_data, (const void *) rec, (size_t) rec->total_record_bytes);
	if (FPS_write_m13(rd_fps, FPS_APPEND_m13, ((REC_HDR_m13 *) rd_fps->rec_data)->total_record_bytes, 1) == FALSE_m13)
		return_m13(FALSE_m13);
	if (FPS_write_m13(ri_fps, FPS_APPEND_m13, INDEX_BYTES_m13, 1) == FALSE_m13)  // returns a TERN (the harness trap list)
		return_m13(FALSE_m13);

	return_m13(TRUE_m13);
}


tern	REC_build_m13(FPS_m13 *rd_fps, REC_WRITE_m13 *req)
{
	// build a record in rd_fps->rec_data WITHOUT appending (for REC_append_built_m13() later)
	if (rd_fps == NULL || req == NULL || req->type_code == 0) {
		G_set_error_m13(E_GEN_m13, "bad arguments");
		return(FALSE_m13);
	}

	return(REC_build_record_m13(rd_fps, req));
}



//*************************************************************************************//
//********************************   New Record Type   ********************************//
//*************************************************************************************//
