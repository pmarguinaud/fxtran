#ifndef _FXTRAN_RUN
#define _FXTRAN_RUN

/* Run fxtran with some arguments (argv[0] is ignored). Text is the source code, or NULL to read the file given
 * in the arguments; the XML is returned in the string Xml, or written in a file if Xml is NULL.
 * Return 0, or 1 after an error. The error is returned in the string Err, or printed if Err is NULL. The strings
 * are to be freed by the caller */
int FXTRAN_RUN (int argc, char * argv[], char * Text, char ** Xml, char ** Err);

typedef struct FXTRAN_error
{
  char * file;     /* Name of the file ("string" for a text), or NULL if the error has no position */
  int line;        /* From 1, or 0 if unknown */
  int column;      /* In characters, from 1, or 0 if unknown */
  char * message;  /* NULL if there is no error */
  char * text;     /* Full text of the error: position, message, extract of the source code */
} FXTRAN_error;

/* Same as FXTRAN_RUN, but the error is returned in a structure, to be released with FXTRAN_error_free */
int FXTRAN_RUN_error (int argc, char * argv[], char * Text, char ** Xml, FXTRAN_error *);
void FXTRAN_error_free (FXTRAN_error *);

#endif

