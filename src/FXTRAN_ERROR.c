#include <stdio.h>
#include <stdarg.h>

#include "FXTRAN_ERROR.h"

void FXTRAN_ERROR (FXTRAN_xmlctx * ctx, const char * file, 
                   const int line, const char * fmt, ...) 
{                                                           
  va_list ap;
  char * err, * errmin, * errmax;
  int size = FXTRAN_XML_MAXERR;

  err = errmin = &ctx->err[0];
  errmax = errmin + size;
  err[0] = '\0';

  if (ctx->recover) /* -keep-going : the location is added by the caller */
    {
      va_start (ap, fmt);
      err += FXTRAN_vsnprintf (err, size, fmt, ap);
      va_end (ap);
      while ((err > errmin) && (err[-1] == '\n'))
        *--err = '\0';
      longjmp (ctx->env_buf, 1);
    }


  err += FXTRAN_snprintf (err, errmax - err, "\n%s\n", ctx->fb.cur - ctx->fb.str > 100   
      	          ? ctx->fb.cur - 100 : ctx->fb.str); 
  err += FXTRAN_snprintf (err, errmax - err, "At %s:%d\n", file, line);            
  va_start (ap, fmt);
  err += FXTRAN_vsnprintf (err, errmax - err, fmt, ap);                               
  va_end (ap);
  err += FXTRAN_snprintf (err, errmax - err, "\n");                                      
  err += FXTRAN_XML_print_section (err, errmax - err, ctx->text, ctx->ci, ctx->pos, 3);  
  longjmp (ctx->env_buf, 1);                                   
}

