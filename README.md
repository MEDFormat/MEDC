
MED Format C library and documentation

For more information about MED, see medformat.org

m13: build the library with build_medlib.sh (macOS, Linux) or build_medlib.bat (Windows); BUILD.md says how.

Documentation: MED 1.1 Format Specification.pdf (the format) and medlib_m13 API Reference.pdf (the m13 library, for programmers).

Edit targets_m12.h to set the target operating system, and if appropriate, target application.
Currently, Postgres & Matlab are the only supported target applications.

MED2RAW.c is example code for converting MED files to a series of 4-byte integer files, one per channel.
These can be read into Matlab as follows:
fp = fopen('<channel_name>.raw', 'r');
<channel_name> = fread(fp, 'int32=>double');
fclose(fp);

The API documentation is currently being updated for m12 libraries.  
New record types may be added to the medrec_m12 prior to their appearance in the MED Records documentation.
