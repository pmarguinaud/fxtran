/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_ERROR_H
#define _FXTRAN_ERROR_H

#include <stdio.h>
#include "FXTRAN_XML.h"
#include "FXTRAN_GDB.h"

/* Record the error in the context, and go back to FXTRAN_RUN (or to the beginning of the statement with -keep-going) */
void FXTRAN_ERROR (FXTRAN_xmlctx *, const char *, 
                   const int, const char *, ...) __attribute__ ((noreturn));

#define FXTRAN_THROW(...) FXTRAN_ERROR (ctx, __FILE__, __LINE__, __VA_ARGS__)

#define FXTRAN_ABORT(...) FXTRAN_THROW(__VA_ARGS__)

/* Position in the source code */
typedef struct FXTRAN_error_position
{
  FXTRAN_file * file;
  int line;   /* From 1 */
  int column; /* In characters, from 1 */
} FXTRAN_error_position;

/* Position in the source code of a position in the text which is parsed; return 0 if it is unknown */
int FXTRAN_error_locate (FXTRAN_xmlctx *, int, FXTRAN_error_position *);

/* Position of the current error in the text which is parsed */
int FXTRAN_error_pos (FXTRAN_xmlctx *);

/* Position of an error in a file which is not loaded */
void FXTRAN_error_set_line (FXTRAN_xmlctx *, const char *, int);

#endif
