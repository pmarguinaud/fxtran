/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_ENCODING_H
#define _FXTRAN_ENCODING_H

#include <stddef.h>

/* The source code is converted to UTF-8 when it is read, and characters are written as
 * references (&#233;) in the XML, which is pure ASCII */

typedef enum
{
  FXTRAN_ENCODING_LATIN1 = 0,
  FXTRAN_ENCODING_UTF8,
  FXTRAN_ENCODING_AUTO     /* UTF-8 if the text is valid UTF-8, otherwise Latin-1 */
} FXTRAN_encoding;

/* What was found in a file */
typedef struct FXTRAN_text_encoding
{
  FXTRAN_encoding encoding; /* Latin-1 or UTF-8 */
  int ascii;                /* Only ASCII characters */
  int bom;                  /* A byte order mark was removed */
} FXTRAN_text_encoding;

/* Following bytes of a character in UTF-8 */
#define FXTRAN_is_continuation_byte(c) (((unsigned char)(c) & 0xC0) == 0x80)

/* Return -1 if the name is unknown */
int FXTRAN_encoding_from_name (const char *);

/* Name of the encoding in the XML */
const char * FXTRAN_encoding_name (FXTRAN_encoding);

/* Length of the UTF-8 character at the beginning of a text, and its code; 0 if it is not valid */
int FXTRAN_utf8_char (const char *, size_t, unsigned int *);

/* Number of characters in some bytes */
int FXTRAN_utf8_count (const char *, int);

/* Convert to UTF-8 a text allocated with malloc; it is followed by at least two free bytes.
 * Return 0, or the number of the first line which is not valid UTF-8, or -1 (no memory).
 * The text is unchanged after an error */
int FXTRAN_decode_text (char **, size_t *, FXTRAN_encoding, FXTRAN_text_encoding *);

/* Name of a file in Latin-1 (to be freed by the caller), or NULL if this makes no difference */
char * FXTRAN_latin1_filename (const char *);

#endif
