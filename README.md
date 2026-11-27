
MED Format C library and documentation

For more information about MED, see medformat.org

m13: build the library with build_medlib.sh (macOS, Linux) or build_medlib.bat (Windows); BUILD.md says how.

Documentation: MED 1.1 Format Specification.pdf (the format), MED 1.1 Records Specification.pdf (its record types) and medlib_m13 API Reference.pdf (the m13 library, for programmers).

Edit targets_m12.h to set the target operating system, and if appropriate, target application.
Currently, Postgres & Matlab are the only supported target applications.

MED2RAW.c is example code for converting MED files to a series of 4-byte integer files, one per channel.
These can be read into Matlab as follows:
fp = fopen('<channel_name>.raw', 'r');
<channel_name> = fread(fp, 'int32=>double');
fclose(fp);

To build MED2RAW or MED2DAT: run build_medlib.sh (macOS, Linux) or build_medlib.bat (Windows), then the link: line it prints, with MED2RAW.c or MED2DAT.c in place of your_program.c (on macOS & Linux add -o MED2RAW or -o MED2DAT).

The API documentation is currently being updated for m12 libraries.  
New record types may be added to the medrec_m12 prior to their appearance in the MED Records documentation.
