/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "FXTRAN_FIXED.h"
#include "FXTRAN_FREE.h"
#include "FXTRAN_NAMELIST.h"
#include "FXTRAN_FILE_FUNC.h"
#include "FXTRAN_FBUFFER.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_OPTS.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_LOAD.h"
#include "FXTRAN_STMT.h"
#include "FXTRAN_NS.h"
#include "FXTRAN/RUN.h"
#include "FXTRAN/VERSION.h"

static const char * form_str (int form)
{
  switch (form)
    {
      case FXTRAN_FORM_FREE:
        return "FREE";
      case FXTRAN_FORM_FIXED:
        return "FIXED";
      default:
        return "UNKNOWN";
    }
  return NULL;
}

static void fb2xml (FXTRAN_FBUFFER * fb, char ** Xml)
{
  int len = FXTRAN_FBUFFER_len (fb);
  char * buf = FXTRAN_FBUFFER_str (fb);
  *Xml = (char *)malloc (len + 1);
  memcpy (*Xml, buf, len);
  (*Xml)[len] = '\0';
}

int FXTRAN_RUN_error (int argc, char * argv[], char * Text, char ** Xml, FXTRAN_error * Error)
{
  int err;
  FXTRAN_xmlctx * ctx = FXTRAN_xmlctx_new ();

  memset (Error, '\0', sizeof (*Error));

  if (FXTRAN_xmlctx_eval (ctx))
    goto cleanup;

  FXTRAN_parse_opts (ctx, argc, argv);

  ctx->verbose = Xml == NULL;

  if (ctx->opts.dump_stmt_list)
    {
      FXTRAN_dump_stmt_list ();
      goto cleanup;
    }

  if (ctx->opts.version)
    {
      FXTRAN_FBUFFER_printf (&ctx->fb, "fxtran " FXTRAN_VERSION "\n");
      if (Xml)
        fb2xml (&ctx->fb, Xml);
      else
        printf ("%s", FXTRAN_FBUFFER_str (&ctx->fb));
      goto cleanup;
    }

  if (ctx->opts.help || ctx->opts.help_xml || ctx->opts.help_pod)
    {
      FXTRAN_help_opts (ctx);
      if (Xml)
        fb2xml (&ctx->fb, Xml);
      else
        printf ("%s", ctx->fb.str);
      goto cleanup;
    }

  if (Text)
    ctx->text = FXTRAN_load_text (Text, ctx);
  else if (ctx->opts.cpp)
    ctx->text = FXTRAN_load_cpp (ctx->opts.ffile, ctx);
  else
    ctx->text = FXTRAN_load_nocpp (ctx->opts.ffile, ctx);

  FXTRAN_FBUFFER_printf (&ctx->fb, "<?xml version=\"1.0\"?>");

  if (ctx->opts.xml_stylesheet)
    FXTRAN_FBUFFER_printf (&ctx->fb, "<?xml-stylesheet type=\"text/xsl\" href=\"%s\"?>", ctx->opts.xml_stylesheet);

  if (ctx->opts.namelist)
    FXTRAN_FBUFFER_printf (&ctx->fb, "<namelist xmlns=\"" FXT_NS_NAM "\" fxtran-version=\"" FXTRAN_VERSION "\">");
  else
    FXTRAN_FBUFFER_printf (&ctx->fb, "<object xmlns=\"" FXT_NS_SYN "\" fxtran-version=\"" FXTRAN_VERSION "\" source-form=\"%s\""
             " source-width=\"%d\" openmp=\"%d\" openacc=\"%d\" openmp-target=\"%d\">",
             form_str (ctx->opts.form), ctx->opts.line_length, ctx->opts.openmp, ctx->opts.openacc, ctx->opts.openmp_target);

  ctx->fb.len0 = FXTRAN_FBUFFER_len (&ctx->fb);

  if (ctx->opts.namelist)
    FXTRAN_NAMELIST_decode (ctx);
  else
    switch (ctx->opts.form)
      {
        case FXTRAN_FORM_FREE:
          FXTRAN_FREE_decode (ctx);
          break;
        case FXTRAN_FORM_FIXED:
          FXTRAN_FIXED_decode (ctx);
          break;
        default:
          FXTRAN_THROW ("Unknown source code form");
          break;
      }

  if (ctx->opts.dump_mask && ! ctx->opts.namelist)
    goto cleanup;

  FXTRAN_xml_finish_doc (ctx);

  if (ctx->opts.namelist)
    FXTRAN_FBUFFER_printf (&ctx->fb, "</namelist>");
  else
    FXTRAN_FBUFFER_printf (&ctx->fb, "</object>");

  FXTRAN_FBUFFER_printf (&ctx->fb, "\n");

  if (Xml)
    {
      fb2xml (&ctx->fb, Xml);
    }
  else
    {
      FILE * fpx = NULL;

      if (strcmp (ctx->opts.xfile, "-") == 0)
        fpx = stdout;
      else
        fpx = fopen (ctx->opts.xfile, "w");

      if (fpx == NULL)
        FXTRAN_THROW ("Cannot open output file `%s'\n", ctx->opts.xfile);

      size_t len = FXTRAN_FBUFFER_len (&ctx->fb);
      int ok = fwrite (FXTRAN_FBUFFER_str (&ctx->fb), 1, len, fpx) == len;

      /* Errors may be reported only when buffers are flushed */
      if (fpx == stdout)
        ok = (fflush (fpx) == 0) && ok;
      else
        ok = (fclose (fpx) == 0) && ok;

      if (! ok)
        FXTRAN_THROW ("Cannot write output file `%s'\n", ctx->opts.xfile);
    }

cleanup:

  err = ctx->error.message != NULL;

  /* The error now belongs to the caller */
  *Error = ctx->error;
  memset (&ctx->error, '\0', sizeof (ctx->error));

  FXTRAN_free_opts (ctx);
  FXTRAN_xmlctx_free (ctx);

  return err;
}

int FXTRAN_RUN (int argc, char * argv[], char * Text, char ** Xml, char ** Err)
{
  FXTRAN_error error;
  int err = FXTRAN_RUN_error (argc, argv, Text, Xml, &error);

  if (err && Err)
    {
      *Err = error.text;
      error.text = NULL;
    }
  else if (err)
    {
      fprintf (stderr, "%s", error.text);
    }

  FXTRAN_error_free (&error);

  return err;
}

