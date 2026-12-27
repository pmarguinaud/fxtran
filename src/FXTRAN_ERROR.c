/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#include "FXTRAN_ERROR.h"
#include "FXTRAN_ENCODING.h"
#include "FXTRAN_FBUFFER.h"
#include "FXTRAN_MASK.h"

#define EXTRACT_NLINES 3   /* Lines printed before and after the error */
#define EXTRACT_LENGTH 512 /* Longer lines are cut (in characters) */

/* Beginning of the line (from 1) of a text, or NULL */
static const char * text_line (const char * t, int line)
{
  for (; line > 1; line--)
    {
      t = strchr (t, '\n');
      if (t == NULL)
        return NULL;
      t++;
    }
  return *t ? t : NULL;
}

/* Go back from a position in the text which is parsed to a position in the source code */
int FXTRAN_error_locate (FXTRAN_xmlctx * ctx, int pos, FXTRAN_error_position * ep)
{
  FXTRAN_cpp2loc * Loc;
  const char * t;
  int i, column;

  memset (ep, '\0', sizeof (*ep));

  if ((ctx->text == NULL) || (ctx->ci == NULL) || (ctx->c2l == NULL) || (pos < 0))
    return 0;

  /* The end of the file has no line: use the last one */
  if (ctx->text[pos] == '\0')
    pos--;

  if (pos < 0)
    return 0;

  for (i = 0, Loc = ctx->c2l; Loc->file && (i < ctx->ci[pos].line); i++, Loc++);

  if (Loc->file == NULL)
    return 0;

  /* In bytes, from 0 */
  column = ctx->ci[pos].column;

  if (Loc->xcp_mask && (column <= Loc->xcp_mask->ncode))
    {
      FXTRAN_xcp_mask_item * code = &Loc->xcp_mask->code[column];
      if (code->id) /* Expansion of a macro: use the position of the macro */
        column = code->c1 - 1;
      else if (code->c > 0)
        column = code->c - 1;
    }

  ep->file = Loc->file;
  ep->line = Loc->line + 1;

  t = text_line (Loc->file->text, ep->line);

  /* A line which was preprocessed may cover several lines of the source code */
  for (i = 0; t && t[i] && (i < column); i++)
    if ((t[i] == '\n') && (Loc->nline > 1) && t[i+1])
      {
        ep->line++;
        t += i + 1;
        column -= i + 1;
        i = -1;
      }
    else if (t[i] == '\n')
      {
        break;
      }

  ep->column = t ? FXTRAN_utf8_count (t, i) + 1 : 1;

  return 1;
}

/* Position of the error in the text which is parsed: what was already written in the XML has been parsed, and
 * the error is in the current statement */
int FXTRAN_error_pos (FXTRAN_xmlctx * ctx)
{
  int pos = ctx->pos, i;

  if (ctx->err_pos >= 0)
    return ctx->err_pos;

  if (ctx->stmt_pos2 < 0)
    return pos;

  if (pos < ctx->stmt_pos1)
    pos = ctx->stmt_pos1;

  if (pos > ctx->stmt_pos2)
    return ctx->stmt_pos2;

  for (i = pos; i <= ctx->stmt_pos2; i++)
    switch (ctx->ci[i].mask)
      {
        case FXTRAN_SPC: case FXTRAN_COM: case FXTRAN_CO1: case FXTRAN_CO2: case FXTRAN_MAL: case FXTRAN_MAR:
          break;
        default:
          return i;
      }

  return pos;
}

static void print_extract (FXTRAN_FBUFFER * fb, const FXTRAN_error_position * ep)
{
  int line = ep->line > EXTRACT_NLINES ? ep->line - EXTRACT_NLINES : 1;
  const char * t = text_line (ep->file->text, line);
  int i;

  if (t == NULL)
    return;

  FXTRAN_FBUFFER_printf (fb, "\n      | ");
  for (i = 0; i < 80; i++)
    if (i % 10 == 0)
      FXTRAN_FBUFFER_printf (fb, "%d", i / 10);
    else
      FXTRAN_FBUFFER_printf (fb, " ");
  FXTRAN_FBUFFER_printf (fb, "\n");

  for (; *t && (line <= ep->line + EXTRACT_NLINES); line++)
    {
      int n; /* In characters */

      FXTRAN_FBUFFER_printf (fb, "%5d | ", line);

      for (i = 0, n = 0; t[i] && (t[i] != '\n'); i++)
        {
          if (! FXTRAN_is_continuation_byte (t[i]))
            n++;
          if (n > EXTRACT_LENGTH)
            break;
          /* Keep the columns, whatever the terminal */
          FXTRAN_FBUFFER_putc (fb, (t[i] == '\t') || (t[i] == '\r') ? ' ' : t[i]);
        }
      FXTRAN_FBUFFER_printf (fb, "\n");

      if ((line == ep->line) && (ep->column <= EXTRACT_LENGTH + 1))
        {
          for (i = 0; i < 8 + ep->column - 1; i++)
            FXTRAN_FBUFFER_putc (fb, ' ');
          FXTRAN_FBUFFER_printf (fb, "^\n");
        }

      t = strchr (t, '\n');
      if (t == NULL)
        break;
      t++;
    }
}

/* The error has a position which cannot be found from the text which is parsed (the file could not be loaded) */
void FXTRAN_error_set_line (FXTRAN_xmlctx * ctx, const char * file, int line)
{
  free (ctx->error.file);
  ctx->error.file = strdup (file);
  ctx->error.line = line;
}

void FXTRAN_error_free (FXTRAN_error * error)
{
  free (error->file);
  free (error->message);
  free (error->text);
  memset (error, '\0', sizeof (*error));
}

void FXTRAN_ERROR (FXTRAN_xmlctx * ctx, const char * file, 
                   const int line, const char * fmt, ...) 
{                                                           
  FXTRAN_error * error = &ctx->error;
  FXTRAN_error_position ep;
  FXTRAN_FBUFFER fb;
  va_list ap;
  int len;

  /* __FILE__ may be a full path */
  if (strrchr (file, '/'))
    file = strrchr (file, '/') + 1;

  va_start (ap, fmt);
  FXTRAN_vsnprintf (ctx->err, FXTRAN_XML_MAXERR, fmt, ap);
  va_end (ap);

  for (len = strlen (ctx->err); (len > 0) && (ctx->err[len-1] == '\n'); len--)
    ctx->err[len-1] = '\0';

  if (ctx->recover) /* -keep-going : the error is printed by the caller */
    longjmp (ctx->env_buf, 1);

  memset (&ep, '\0', sizeof (ep));

  if ((error->file == NULL) && FXTRAN_error_locate (ctx, FXTRAN_error_pos (ctx), &ep))
    {
      error->file   = strdup (ep.file->name);
      error->line   = ep.line;
      error->column = ep.column;
    }

  error->message = strdup (ctx->err);

  FXTRAN_FBUFFER_init (&fb);

  if (error->file && error->column)
    FXTRAN_FBUFFER_printf (&fb, "%s:%d:%d: ", error->file, error->line, error->column);
  else if (error->file)
    FXTRAN_FBUFFER_printf (&fb, "%s:%d: ", error->file, error->line);

  FXTRAN_FBUFFER_printf (&fb, "%s\n", ctx->err);

  if (ep.file)
    print_extract (&fb, &ep);

  /* For the developers of fxtran */
  FXTRAN_FBUFFER_printf (&fb, "\nAt %s:%d\n", file, line);

  error->text = strdup (FXTRAN_FBUFFER_str (&fb));
  FXTRAN_FBUFFER_free (&fb);

  if (ctx->opts.gdb)
    FXTRAN_save_where (ctx->opts.argc, ctx->opts.argv, file, line);

  longjmp (ctx->env_buf, 1);                                   
}

