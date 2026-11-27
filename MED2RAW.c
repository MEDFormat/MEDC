
// MED2RAW.c
// Written by Matt Stead
// Copyright Dark Horse Neuro Inc, 2020

// A first program with the MED library (m13). It reads the time series channels of a MED session over a part of the session (a
// "slice") and writes each channel's samples to <output_directory>/<channel name>.raw as 4-byte signed integers in the machine's
// byte order. Matlab reads one with:  fp = fopen('<channel name>.raw', 'r');  x = fread(fp, 'int32=>double');  fclose(fp);
//
// Build: build the library with build_medlib.sh (macOS, Linux) or build_medlib.bat (Windows), then run the "link:" line the script
// prints, with MED2RAW.c in place of your_program.c (see BUILD.md; on macOS & Linux add -o MED2RAW).
//
// Usage: MED2RAW MED_directory [output_directory] [start_time] [end_time] [start_index] [end_index] [password] [index_channel]
//   MED_directory: a session (.medd), a channel (.ticd), or a regular expression of channel directories
//   times: microseconds; negative = from the session start, positive = an offset or absolute time; "start" / "end" = the session's ends
//   indices: sample numbers of the index channel; "start" / "end" as for times
//   "" leaves an argument out (e.g. MED2RAW sess.medd out "" "" 0 999 reads the first 1000 samples)


#include "medlib_m13.h"  // the whole library (it includes medrec_m13.h)

#define MED2RAW_VER_MAJOR	((ui1) 1)
#define MED2RAW_VER_MINOR	((ui1) 4)


// one slice argument: not given or "" -> no_entry; the word ("start" / "end") -> word_value; else the number it holds
static si8	slice_arg(si4 argc, si1 **argv, si4 i, const si1 *word, si8 word_value, si8 no_entry)
{
	si1	*end;
	si8	value;

	if (i >= argc || *argv[i] == 0)
		return(no_entry);
	if (strcmp(argv[i], word) == 0)
		return(word_value);
	value = (si8) strtoll(argv[i], &end, 10);  // strtoll(): times need 64 bits (a long has 32 on Windows)
	return((end == argv[i]) ? no_entry : value);
}

// on a failure: print the error the library stored, then stop (the operating system frees what is left)
static si4	stop(const si1 *what, const si1 *path)
{
	E_REPORT_m13	err;

	G_error_report_m13(&err);
	printf_m13("MED2RAW: %s %s: %s\n", what, path, err.message);
	G_clear_error_m13();  // reported: without this the library would report it again at exit
	G_free_globals_m13(TRUE_m13);
	return(1);
}


si4	main(si4 argc, si1 **argv)
{
	const si1		*session_path, *out_dir, *password;
	si1			app_name[NAME_BYTES_m13], idx_chan_name[NAME_BYTES_m13], out_file[PATH_BYTES_m13];
	si4			i, seg_num;
	si8			n_samps;
	FILE			*out_fp;
	SESS_m13		*sess;
	CHAN_m13		*chan;
	SEG_m13			*seg;
	SLICE_m13		slice;
	PASSWORD_INFO_m13	pw_info;

	// "-command_format": the argument list, for a program that launches this one (the library is not started yet: plain fprintf())
	if (argc == 2 && strcmp(argv[1], "-command_format") == 0) {
		fprintf(stderr, "arg: MED_directory (dir) (it)\narg: output_directory (dir) (opt)\narg: start_time (int) (opt)\narg: end_time (int) (opt)\narg: start_index (int) (opt)\narg: end_index (int) (opt)\narg: password (str) (opt)\narg: index_channel (str) (opt)\nver: %hhu.%hhu\n", MED2RAW_VER_MAJOR, MED2RAW_VER_MINOR);
		return(0);
	}

	// 1. Start the library: the first library call of any program. By default a library function that fails returns its
	//    failure value (NULL, FALSE_m13, -1 ...) and stores an error, which G_error_report_m13() reads (see stop() above).
	if (G_init_medlib_m13(FALSE_m13, argv[0], MED2RAW_VER_MAJOR, MED2RAW_VER_MINOR) != TRUE_m13)
		return(1);
	if (argc < 2 || argc > 9) {
		G_path_parts_m13(argv[0], NULL, app_name, NULL);  // the program's name without its directory
		printf_m13("\n\t%s version %hhu.%hhu\n\n\tUSAGE: %s MED_directory (several, or a regex) [output_directory] [start_time] [end_time] [start_index] [end_index] [password] [index_channel]\n\n", app_name, MED2RAW_VER_MAJOR, MED2RAW_VER_MINOR, app_name);
		G_free_globals_m13(TRUE_m13);
		return(0);
	}

	// optional: a higher priority for this process (capped by the rc file's "Priority Ceiling"; on macOS a raise needs root)
	PROC_set_process_priority_m13(PROC_HIGH_PRIORITY_m13);

	// 2. The arguments
	session_path = argv[1];
	out_dir = (argc > 2 && *argv[2]) ? argv[2] : ".";  // fopen_m13() makes the directory when it writes the first file
	password = (argc > 7 && *argv[7]) ? argv[7] : NULL;
	*idx_chan_name = 0;
	if (argc > 8 && *argv[8])
		G_path_parts_m13(argv[8], NULL, idx_chan_name, NULL);  // the channel's name, given a name or a path

	// 3. The slice: what part of the session to read. G_init_slice_m13() sets every field to "no entry", which means the whole
	//    session; a time pair or a sample-number pair narrows it (a time pair wins if both are given).
	G_init_slice_m13(&slice);
	slice.start_time = slice_arg(argc, argv, 3, "start", BEGINNING_OF_TIME_m13, UUTC_NO_ENTRY_m13);
	slice.end_time = slice_arg(argc, argv, 4, "end", END_OF_TIME_m13, UUTC_NO_ENTRY_m13);
	slice.start_samp_num = slice_arg(argc, argv, 5, "start", BEGINNING_OF_SAMPLE_NUMBERS_m13, SAMPLE_NUMBER_NO_ENTRY_m13);
	slice.end_samp_num = slice_arg(argc, argv, 6, "end", END_OF_SAMPLE_NUMBERS_m13, SAMPLE_NUMBER_NO_ENTRY_m13);

	// 4. Does it need a password? G_password_info_m13() reads one metadata file's header (no open, no key work), so the program
	//    can say so, with the session's hint, before trying. (It reads a session, channel or segment directory, not a regular
	//    expression: then the open below says what is wrong.)
	if (password == NULL && G_password_info_m13(session_path, NULL, &pw_info) == TRUE_m13 && pw_info.encrypted == TRUE_m13) {
		printf_m13("MED2RAW: %s is password protected: give the password as the 7th argument\n", session_path);
		if (*pw_info.level_1_password_hint)
			printf_m13("password hint: %s\n", pw_info.level_1_password_hint);
		G_free_globals_m13(TRUE_m13);
		return(1);
	}
	G_clear_error_m13();

	// Opening may write to a session: record files found out of order are rewritten sorted, a renamed directory's new name goes
	// into the names & headers inside it. To leave a session byte for byte as it is, set globals_m13->miscellaneous's
	// write_sorted_records, update_file_system_names and update_header_names to FALSE_m13 here.

	// 5. Open the session and read its time series channels over the slice. After the slice come varargs, so give exactly these
	//    types: the path (void *), the list length (si4: 0 = one path string), the flags (ui8: time series only, read the data
	//    in the slice), the password (NULL = none) and the index channel's name ("" = the library's choice).
	sess = G_read_session_m13(NULL, &slice, (void *) session_path, (si4) 0, (ui8) (LH_EXCLUDE_VID_CHANS_m13 | LH_READ_SLICE_SEG_DATA_m13), password, idx_chan_name);
	if (sess == NULL)
		return(stop("cannot read", session_path));
	slice = sess->slice;  // the slice as read: its segment range & sample numbers now filled in
	if (slice.start_seg_num < 1) {  // a part of the session with no data: the session comes back empty
		printf_m13("MED2RAW: no samples in that part of %s\n", session_path);
		G_free_session_m13((void *) &sess);
		G_free_globals_m13(TRUE_m13);
		return(0);
	}

	// 6. Write each channel. Its segments are in chan->segs[], indexed by segment number - 1. Each segment read holds its samples
	//    for the slice, decoded (si4), in its compression processing struct: seg->ts_data_fps->params.cps->decompressed_data.
	for (i = 0; i < sess->n_ts_chans; ++i) {
		chan = sess->ts_chans[i];
		if (!(chan->flags & LH_CHAN_ACTIVE_m13))  // opened but not read (e.g. not in a regular expression's set)
			continue;
		snprintf_m13(out_file, PATH_BYTES_m13, "%s/%s.raw", out_dir, chan->name);
		out_fp = fopen_m13(out_file, "w");  // "w": a plain FILE *, as fopen() gives
		if (out_fp == NULL)
			return(stop("cannot open", out_file));
		for (seg_num = slice.start_seg_num; seg_num <= slice.end_seg_num; ++seg_num) {
			seg = chan->segs[seg_num - 1];
			if (seg == NULL)  // a segment not on this volume: nothing to write
				continue;
			n_samps = SLICE_IDX_COUNT_m13(&seg->slice);
			if (fwrite_m13(seg->ts_data_fps->params.cps->decompressed_data, (si8) sizeof(si4), (ui8) n_samps, out_fp) != n_samps) {
				fclose_m13(out_fp);
				return(stop("cannot write", out_file));
			}
		}
		fclose_m13(out_fp);
	}

	// 7. Free the session, then the library: its last call (on Windows it also puts the terminal back as it was).
	G_free_session_m13((void *) &sess);  // given the pointer's address, it also sets sess to NULL
	G_free_globals_m13(TRUE_m13);

	// Next steps: DM_get_matrix_m13() gives a slice as one channel x sample matrix (any type, resampled or filtered if asked);
	// G_read_records_m13() reads a slice's records. Both are in the API reference.
	return(0);
}
