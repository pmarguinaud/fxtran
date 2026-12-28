/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include "FXTRAN_LOAD.h"
#include "FXTRAN_CPP_INTF.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_FBUFFER.h"
#include "FXTRAN_FILE.h"
#include "FXTRAN_FILE_FUNC.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_XCP.h"

#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>


static void FXTRAN_cpp_helper_append (void * obj, char * text, int len)
{
  FXTRAN_FBUFFER * fb = (FXTRAN_FBUFFER*)obj;
  FXTRAN_FBUFFER_ncat (fb, len, text);
  FXTRAN_FBUFFER_ncat (fb, 1, "\n");
}

/* Take the text which was loaded; it does not belong to load_fb any more */
static char * take_text (FXTRAN_xmlctx * ctx)
{
  char * text;
  FXTRAN_FBUFFER_take (&ctx->load_fb, &text);
  memset (&ctx->load_fb, '\0', sizeof (ctx->load_fb));
  return text;
}

/* Copy a string into the work area and free it, so that it is not lost after an error */
static char * to_work_area (FXTRAN_xmlctx * ctx, char * str)
{
  size_t len = strlen (str);
  alloc (char, copy, len+1);
  memcpy (copy, str, len+1);
  free (str);
  return copy;
}

static void text_cleanup (FXTRAN_xmlctx * ctx, char ** ptext)
{
  FXTRAN_file * f;

  for (f = ctx->root; f; f = f->next)
    FXTRAN_file_reset (f);

  if (ctx->opts.cpp)
    {
      FXTRAN_cpp2loc * Loc;
      for (Loc = ctx->c2l; Loc->file; Loc++)
        /* TODO : deallocate cpp_mask & xcp_list */
        Loc->xcp_mask = Loc->xcp_list ?  
                        FXTRAN_delta_back (Loc->xcp_list, Loc->len, ctx) : NULL;
    }

  /* Tabs are kept : FXTRAN_FIXED_decode knows the column they lead to */
  FXTRAN_remove_cr (ptext);

}

char * FXTRAN_load_cpp (const char * f, FXTRAN_xmlctx * ctx)
{
  char * text;
  int ret;
  char * bad;    /* File which is not valid UTF-8 */
  int bad_line;


  FXTRAN_FBUFFER_init (&ctx->load_fb);

  ret = FXTRAN_cpp_intf (f, &ctx->root, &ctx->c2l, &ctx->opts,
		         (void*)&ctx->load_fb, FXTRAN_cpp_helper_append, &bad, &bad_line);

  if (bad)
    {
      char name[FXTRAN_XML_MAXERR / 4];
      snprintf (name, sizeof (name), "%s", bad);
      FXTRAN_error_set_line (ctx, bad, bad_line);
      free (bad);
      FXTRAN_THROW ("`%s' is not valid UTF-8 (line %d)", name, bad_line);
    }

  if (ret < 0)
    FXTRAN_ABORT ("Cannot cpp %s", f);

  /* cpp has printed the name of these files */
  if ((ret > 0) && ctx->opts.check_include)
    FXTRAN_ABORT ("Cannot read %d included file(s)", ret);

  text = take_text (ctx);

  text_cleanup (ctx, &text);

  return text;
}

/* Return the path of filename (to be freed by the caller), or NULL if it is not found. An included file is searched in the
 * directory of the file which includes it (from), in the include directories, and then in the current directory; from is
 * NULL for the main file, which is not searched. */
static char * resolve_filename0 (const char * filename, const char * from, char ** includes)
{
  char ** inc;
  struct stat stbuf;

  if ((from == NULL) || (filename[0] == '/'))
    return stat (filename, &stbuf) == 0 ? strdup (filename) : NULL;

  const char * slash = strrchr (from, '/');
  size_t len = slash ? slash - from + 1 : 0;
  char * path = (char*)malloc (len + strlen (filename) + 1);

  if (path == NULL)
    return NULL;
  memcpy (path, from, len);
  strcpy (path + len, filename);
  if (stat (path, &stbuf) == 0)
    return path;
  free (path);

  for (inc = includes; *inc; inc++)
    {
      char * path = (char*)malloc (strlen (*inc) + strlen (filename) + 2);
      if (path == NULL)
        return NULL;
      strcpy (path, *inc);
      strcat (path, "/");
      strcat (path, filename);
      if (stat (path, &stbuf) == 0)
        return path;
      free (path);
    }

  if (stat (filename, &stbuf) == 0)
    return strdup (filename);

  return NULL;
}

static char * resolve_filename (const char * filename, const char * from, char ** includes)
{
  char * path = resolve_filename0 (filename, from, includes);

  /* The name was converted to UTF-8 with the source code: the file may have a Latin-1 name */
  if (path == NULL)
    {
      char * latin1 = FXTRAN_latin1_filename (filename);
      if (latin1)
        path = resolve_filename0 (latin1, from, includes);
      free (latin1);
    }

  return path;
}

static void FXTRAN_load_nocpp0 (FXTRAN_FBUFFER * fb, const char * filename, char * text,
                                FXTRAN_xmlctx * ctx, FXTRAN_cpp2loc_array * pcla, 
                                FXTRAN_file ** pcurrent, FXTRAN_file ** proot)
{
  char * t0;
  const char * t0bol;
  FXTRAN_text_encoding te;

  if (filename)
    {
      char * filename_r = resolve_filename (filename, *pcurrent ? (*pcurrent)->name : NULL, ctx->opts.includes);
      if (filename_r == NULL)
        {
          if (*pcurrent == NULL)
            FXTRAN_ABORT ("Cannot find file `%s'", filename);
          FXTRAN_error_set_line (ctx, (*pcurrent)->name, (*pcurrent)->line);
          FXTRAN_ABORT ("Cannot find included file `%s'", filename);
        }
      filename_r = to_work_area (ctx, filename_r);
      t0 = FXTRAN_slurp (ctx, filename_r, &te);
      FXTRAN_remove_cr (&t0);
      FXTRAN_file_enter (filename_r, t0, &te, pcurrent, proot);
    }
  else if (text)
    {
      /* As FXTRAN_slurp: the loop below expects a final newline */
      size_t len = strlen (text);
      t0 = (char*)malloc (len + 3);
      if (t0 == NULL)
        FXTRAN_ABORT ("Cannot allocate memory");
      memcpy (t0, text, len);
      if ((len == 0) || (t0[len-1] != '\n'))
        t0[len++] = '\n';
      FXTRAN_decode (ctx, "string", &t0, &len, &te);
      t0[len] = '\0';
      FXTRAN_remove_cr (&t0);
      FXTRAN_file_enter ("string", t0, &te, pcurrent, proot);
    }
  else
    {
      FXTRAN_ABORT ("Expected filename or text");
    }


  /* The file has its own copy */
  free (t0);

  for (t0bol = (*pcurrent)->text; *t0bol; t0bol++)
    {
      char * inc;
      int ll;

      (*pcurrent)->line++;
      FXTRAN_grow_cpp2loc_array (pcla, 1);

      for (ll = 0; t0bol[ll] && (t0bol[ll] != '\n'); ll++);

      FXTRAN_curr_cpp2loc_array (pcla)->line     = (*pcurrent)->line-1;
      FXTRAN_curr_cpp2loc_array (pcla)->nline    = 1;
      FXTRAN_curr_cpp2loc_array (pcla)->file     = (*pcurrent);
      FXTRAN_curr_cpp2loc_array (pcla)->len      = ll+1;
      FXTRAN_curr_cpp2loc_array (pcla)->xcp_list = NULL;
      FXTRAN_curr_cpp2loc_array (pcla)->xcp_mask = NULL;

      if ((inc = FXTRAN_grok_fortran_include (t0bol, ll, &ctx->opts)) != NULL)
        {
          inc = to_work_area (ctx, inc);
          if (ctx->opts.noinclude)
            {
              FXTRAN_FBUFFER_ncat (fb, ll+1, t0bol);
	      FXTRAN_incr_cpp2loc_array (pcla);
            }
	  else
            {
              FXTRAN_load_nocpp0 (fb, inc, NULL, ctx, pcla, pcurrent, proot);
	    }
        }
      else
        {
          FXTRAN_FBUFFER_ncat (fb, ll+1, t0bol);
	  FXTRAN_incr_cpp2loc_array (pcla);
        }

      t0bol += ll;
    }

  FXTRAN_file_leave (pcurrent, proot);
}

char * FXTRAN_load_nocpp (const char * f, FXTRAN_xmlctx * ctx)
{
  FXTRAN_file * current = NULL;
  char * text;

  FXTRAN_init_cpp2loc_array (&ctx->load_c2l);
  FXTRAN_FBUFFER_init (&ctx->load_fb);

  FXTRAN_load_nocpp0 (&ctx->load_fb, f, NULL, ctx, &ctx->load_c2l, &current, &ctx->root);

  text = take_text (ctx);
  FXTRAN_take_cpp2loc_array (&ctx->load_c2l, &ctx->c2l);

  text_cleanup (ctx, &text);

  return text;
}

char * FXTRAN_load_text (char * text, FXTRAN_xmlctx * ctx)
{
  FXTRAN_file * current = NULL;

  FXTRAN_init_cpp2loc_array (&ctx->load_c2l);
  FXTRAN_FBUFFER_init (&ctx->load_fb);

  FXTRAN_load_nocpp0 (&ctx->load_fb, NULL, text, ctx, &ctx->load_c2l, &current, &ctx->root);

  text = take_text (ctx);
  FXTRAN_take_cpp2loc_array (&ctx->load_c2l, &ctx->c2l);

  text_cleanup (ctx, &text);

  return text;
}


