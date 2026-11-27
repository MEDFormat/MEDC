
// MED2DAT.c
// Written by Matt Stead
// Copyright Dark Horse Neuro Inc, 2020

// A second program with the MED library (m13), after MED2RAW.c. It writes a session's time series channels over a slice to one file,
// <output_directory>/<session name>.dat: 2-byte signed integers (machine byte order), interleaved - every channel's first sample, then
// every channel's second sample, and so on. Each value is the stored sample x UV_DAT_CONVERSION_FACTOR, rounded, held to +-32767.
// Where MED2RAW walks segments itself, MED2DAT lets the library's data matrix do the work: it reads, interleaves, scales, converts to
// 2-byte integers, resamples channels to one rate when their rates differ, and filters if asked.
//
// Build: as MED2RAW (README.md): the "link:" line build_medlib prints, with MED2DAT.c in place of your_program.c.
//
// Usage: MED2DAT MED_directory [output_directory] [start_time] [end_time] [start_samp_num] [end_samp_num] [password] [samp_num_ref_chan] [highpass_cutoff (Hz)]
//   the first 8 arguments as for MED2RAW (samp_num_ref_chan = the index channel); highpass_cutoff: a highpass filter at that
//   frequency (0 or not given: none)


#include "medlib_m13.h"

#define UV_DAT_CONVERSION_FACTOR	((sf8) 5.128205316306578)  // uV to DAT native amplitude
#define MED2DAT_VER_MAJOR		((ui1) 1)
#define MED2DAT_VER_MINOR		((ui1) 2)
#ifndef WINDOW_SECONDS
	#define WINDOW_SECONDS		60  // the session is read a window at a time: memory stays small whatever its length
#endif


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
	printf_m13("MED2DAT: %s %s: %s\n", what, path, err.message);
	G_clear_error_m13();  // reported: without this the library would report it again at exit
	G_free_globals_m13(TRUE_m13);
	return(1);
}


si4	main(si4 argc, si1 **argv)
{
	const si1		*session_path, *out_dir, *password;
	si1			app_name[NAME_BYTES_m13], idx_chan_name[NAME_BYTES_m13], out_file[PATH_BYTES_m13];
	tern			by_time;
	ui8			dm_flags;
	si8			first, last, step, w, w_end, total_samps;
	sf8			highpass_cutoff, out_fs, progress;
	FILE			*out_fp;
	SESS_m13		*sess;
	SLICE_m13		slice, window;
	ACTIVE_CHANNELS_m13	*active;
	DATA_MATRIX_m13		*dm, *result;
	PASSWORD_INFO_m13	pw_info;

	// "-command_format": the argument list, for a program that launches this one (the library is not started yet: plain fprintf())
	if (argc == 2 && strcmp(argv[1], "-command_format") == 0) {
		fprintf(stderr, "arg: MED_directory (dir) (it)\narg: output_directory (dir) (opt)\narg: start_time (int) (opt)\narg: end_time (int) (opt)\narg: start_samp_num (int) (opt)\narg: end_samp_num (int) (opt)\narg: password (str) (opt)\narg: samp_num_ref_chan (str) (opt)\narg: highpass_cutoff (float) (opt)\nver: %hhu.%hhu\n", MED2DAT_VER_MAJOR, MED2DAT_VER_MINOR);
		return(0);
	}

	// 1. Start the library (see MED2RAW.c: by default a failed call returns its failure value and stores an error)
	if (G_init_medlib_m13(FALSE_m13, argv[0], MED2DAT_VER_MAJOR, MED2DAT_VER_MINOR) != TRUE_m13)
		return(1);
	if (argc < 2 || argc > 10) {
		G_path_parts_m13(argv[0], NULL, app_name, NULL);
		printf_m13("\n\t%s version %hhu.%hhu\n\n\tUSAGE: %s MED_directory (several, or a regex) [output_directory] [start_time] [end_time] [start_samp_num] [end_samp_num] [password] [samp_num_ref_chan] [highpass_cutoff (Hz)]\n\n", app_name, MED2DAT_VER_MAJOR, MED2DAT_VER_MINOR, app_name);
		G_free_globals_m13(TRUE_m13);
		return(0);
	}

	// optional: a higher priority for this process (capped by the rc file's "Priority Ceiling"; on macOS a raise needs root)
	PROC_set_process_priority_m13(PROC_HIGH_PRIORITY_m13);

	// 2. The arguments
	session_path = argv[1];
	out_dir = (argc > 2 && *argv[2]) ? argv[2] : ".";
	password = (argc > 7 && *argv[7]) ? argv[7] : NULL;
	*idx_chan_name = 0;
	if (argc > 8 && *argv[8])
		G_path_parts_m13(argv[8], NULL, idx_chan_name, NULL);
	highpass_cutoff = (argc > 9) ? strtod(argv[9], NULL) : (sf8) 0.0;
	if (highpass_cutoff < (sf8) 0.0)
		highpass_cutoff = (sf8) 0.0;

	// 3. The slice (as in MED2RAW.c: all "no entry" is the whole session; a time pair or a sample-number pair narrows it)
	G_init_slice_m13(&slice);
	slice.start_time = slice_arg(argc, argv, 3, "start", BEGINNING_OF_TIME_m13, UUTC_NO_ENTRY_m13);
	slice.end_time = slice_arg(argc, argv, 4, "end", END_OF_TIME_m13, UUTC_NO_ENTRY_m13);
	slice.start_samp_num = slice_arg(argc, argv, 5, "start", BEGINNING_OF_SAMPLE_NUMBERS_m13, SAMPLE_NUMBER_NO_ENTRY_m13);
	slice.end_samp_num = slice_arg(argc, argv, 6, "end", END_OF_SAMPLE_NUMBERS_m13, SAMPLE_NUMBER_NO_ENTRY_m13);

	// 4. A password? (as in MED2RAW.c)
	if (password == NULL && G_password_info_m13(session_path, NULL, &pw_info) == TRUE_m13 && pw_info.encrypted == TRUE_m13) {
		printf_m13("MED2DAT: %s is password protected: give the password as the 7th argument\n", session_path);
		if (*pw_info.level_1_password_hint)
			printf_m13("password hint: %s\n", pw_info.level_1_password_hint);
		G_free_globals_m13(TRUE_m13);
		return(1);
	}
	G_clear_error_m13();

	// 5. Open the session: its channels and the segments in the slice, but no samples yet (the data matrix reads them, window by
	//    window). Video channels are left out. The open fills in the slice in the kind it was given: times, or sample numbers
	//    (both for the whole session).
	sess = G_open_session_m13(NULL, &slice, (void *) session_path, 0, LH_EXCLUDE_VID_CHANS_m13 | LH_READ_SLICE_SEG_DATA_m13, password, idx_chan_name);
	if (sess == NULL)
		return(stop("cannot open", session_path));
	if (sess->slice.start_seg_num < 1) {  // a part of the session with no data: the session comes back empty
		printf_m13("MED2DAT: no samples in that part of %s\n", session_path);
		G_free_session_m13((void *) &sess);
		G_free_globals_m13(TRUE_m13);
		return(0);
	}

	// 6. The output rate: the highest of the channels' rates. G_rates_vary_m13() finds the active channels' rates (a read does this
	//    itself; an open does not) and keeps them in the session's process globals, with the index channel's rate.
	if (G_rates_vary_m13(sess) == TRUE_m13)
		printf_m13("MED2DAT: sampling frequencies vary: every channel is resampled to the highest\n");
	active = &G_proc_globs_m13(sess)->active_channels;
	out_fs = active->maximum_sampling_frequency;

	// 7. The output file, named for the session's directory (a channel list may be a subset of the session: e.g. just the micros)
	snprintf_m13(out_file, PATH_BYTES_m13, "%s/%s.dat", out_dir, G_proc_globs_m13(sess)->current_session.fs_name);
	out_fp = fopen_m13(out_file, "w");
	if (out_fp == NULL)
		return(stop("cannot open", out_file));

	// 8. Read & write a window at a time, the window in the slice's own kind: WINDOW_SECONDS of time, or that span in samples of
	//    the index channel. Each call gives one window as a matrix of 2-byte integers in sample-major order (all channels' first
	//    sample, then all channels' second ...) - the .dat layout - scaled by UV_DAT_CONVERSION_FACTOR, at out_fs. The varargs:
	//    sample count (0: set by the rate), rate, flags, scale, highpass cutoff, (unused) second cutoff - exactly these types.
	by_time = (sess->slice.start_time != UUTC_NO_ENTRY_m13) ? TRUE_m13 : FALSE_m13;
	if (by_time == TRUE_m13) {
		first = sess->slice.start_time;
		last = sess->slice.end_time;
		step = (si8) WINDOW_SECONDS * (si8) 1000000;  // microseconds
	} else {
		first = sess->slice.start_samp_num;
		last = sess->slice.end_samp_num;
		step = (si8) round((sf8) WINDOW_SECONDS * active->index_channel_rate);
	}
	if (highpass_cutoff > (sf8) 0.0)  // a filter needs the samples on both sides of each one: filter the whole slice as one window,
		step = last - first + 1;  // so no window edge shows in the output (it needs memory for the whole slice: ~ channels x samples x 8 bytes)
	dm_flags = DM_TYPE_SI2_m13 | DM_FMT_SAMPLE_MAJOR_m13 | DM_EXTMD_SAMP_FREQ_m13 | DM_EXTMD_ABSOLUTE_LIMITS_m13 | DM_SCALE_m13 | DM_INTRP_UP_MAKIMA_DN_LINEAR_m13;
	if (highpass_cutoff > (sf8) 0.0)
		dm_flags |= DM_FILT_HIGHPASS_m13;
	dm = NULL;  // the first call allocates the matrix; later calls reuse it
	total_samps = 0;
	for (w = first; w <= last; w += step) {
		w_end = w + step - 1;  // inclusive, like every slice end
		if (w_end > last)
			w_end = last;
		G_init_slice_m13(&window);
		if (by_time == TRUE_m13) {
			window.start_time = w;
			window.end_time = w_end;
		} else {
			window.start_samp_num = w;
			window.end_samp_num = w_end;
		}
		result = DM_get_matrix_m13(dm, sess, &window, (si4) TRUE_m13, (si8) 0, out_fs, dm_flags, UV_DAT_CONVERSION_FACTOR, highpass_cutoff, (sf8) 0.0);
		if (result == NULL) {
			if (G_error_report_m13(NULL) == E_NONE_m13)  // NULL with no error: no samples in this window (a gap in the recording)
				continue;
			fclose_m13(out_fp);
			return(stop("cannot read", session_path));
		}
		dm = result;
		if (fwrite_m13(dm->data, (si8) sizeof(si2), (ui8) (dm->channel_count * dm->sample_count), out_fp) != dm->channel_count * dm->sample_count) {
			fclose_m13(out_fp);
			return(stop("cannot write", out_file));
		}
		total_samps += dm->sample_count;
		progress = (sf8) (w_end - first + 1) * 100.0 / (sf8) (last - first + 1);
		printf_m13("\rProgress: %5.1f%%", progress);
	}
	fclose_m13(out_fp);
	printf_m13("\n\nnumber of channels: %d\nsampling frequency: %.1f Hz\noutput samples: %ld\n\n", sess->n_ts_chans, out_fs, total_samps);

	// 9. Free the matrix, the session, then the library
	if (dm != NULL)
		DM_free_matrix_m13(&dm, TRUE_m13);  // TRUE_m13: the matrix itself too (a DM_get_matrix_m13() allocation); sets dm to NULL
	G_free_session_m13((void *) &sess);
	G_free_globals_m13(TRUE_m13);
	return(0);
}
