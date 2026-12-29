/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : input and output */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"

def_extra_proto (CLOSE)
{
  XAD(5);
  stmt_actual_args (t, ci, ctx, &saap_close);
}

def_extra_proto (OPEN)
{
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_open);
}

def_extra_proto (FLUSH)
{
  XAD(5);
  if (t[0] == '(')
    {
      stmt_actual_args (t, ci, ctx, &saap_flush);
    }
  else
    {
      int k;
      XST (_T(_S(EXTERNAL) H _S(FILE) H _S(UNIT)));
      k = strlen (t);
      FXTRAN_expr (t, ci, k, ctx);
      XAD(k);
      XET ();
    }

}

static void stmt_filepos_extra (const char * t, const FXTRAN_char_info * ci, 
		                FXTRAN_xmlctx * ctx, const char * T)
{
  int k = strlen (T);
  XAD(k);
  if (t[0] == '(')
    {
      stmt_actual_args (t, ci, ctx, &saap_filepos);
    }
  else
    {
      int k;
      XST (_T(_S(EXTERNAL) H _S(FILE) H _S(UNIT)));
      k = strlen (t);
      FXTRAN_expr (t, ci, k, ctx);
      XAD(k);
      XET ();
    }

}

#define def_filepos_func_extra(T) \
def_extra_proto (T)                            \
{                                              \
  return stmt_filepos_extra (t, ci, ctx, #T);  \
}

def_filepos_func_extra (BACKSPACE)
def_filepos_func_extra (ENDFILE)
def_filepos_func_extra (REWIND)

#undef def_filepos_func_extra

def_extra_proto (FORMAT)
{
  int k;
  XAD(6);
  k = strlen (t);

  FXTRAN_xml_word_tag (_T(_S(FORMAT) H _S(SPEC)), 
		       ci->offset, ci[k-1].offset+1, ctx);
}

def_process_list_elt_proto (output_item)
{
  XST (_T(_S(OUTPUT) H _S(ITEM)));
  FXTRAN_expr (t, ci, kmax, ctx);
  XAD(kmax);
  XET ();
  return 1;
}

def_extra_proto (WAIT)
{
  XAD(4);

  stmt_actual_args (t, ci, ctx, &saap_wait);

}

def_extra_proto (INQUIRE)
{
  int k;
  XAD(7);

  k = stmt_actual_args (t, ci, ctx, &saap_inquiry);
  XAD(k);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_process_list (t, ci, ctx, ",",
                    	   _T(_S(OUTPUT) H _S(ITEM) H _S(LIST)), 
			   k, output_item, NULL);
    }
}

def_process_list_elt_proto (input_item)
{
  XST (_T(_S(INPUT) H _S(ITEM)));
  FXTRAN_expr (t, ci, kmax, ctx);
  XAD(kmax);
  XET ();
  return 1;
}

def_extra_proto (READ)
{
  int k;
  XAD(4);

  k = stmt_actual_args (t, ci, ctx, &saap_io);
  XAD(k);

  /* Extension accepted by compilers : READ (*,*), X */
  if ((k > 0) && (t[0] == ',') && t[1])
    XAD(1);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_process_list (t, ci, ctx, ",",
                    	   _T(_S(INPUT) H _S(ITEM) H _S(LIST)), 
			   k, input_item, NULL);
    }
}

def_extra_proto (WRITE)
{
  int k;
  XAD(5);

  k = stmt_actual_args (t, ci, ctx, &saap_io);
  XAD(k);

  /* Extension accepted by compilers : WRITE (*,*), X */
  if ((k > 0) && (t[0] == ',') && t[1])
    XAD(1);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_process_list (t, ci, ctx, ",",
                    	   _T(_S(OUTPUT) H _S(ITEM) H _S(LIST)), 
			   k, output_item, NULL);
    }
}


def_extra_proto (PRINT)
{
  int k;
  XAD(5);

  k = FXTRAN_str_at_level (t, ci, ",", 0);
  if (k == 0)
    k = strlen (t);
  else
    k = k - 1;

  XST (_T(_S(FORMAT)));
  if (t[0] != '*')
    FXTRAN_expr (t, ci, k, ctx);
  XAD(k);
  XET ();

  if (t[0])
    {
      if (t[0] != ',')
        FXTRAN_THROW ("Expected `,'");
      XAD(1);
      if (t[0] == '\0')
        FXTRAN_THROW ("Expected an expression");
      k = strlen (t);
      FXTRAN_process_list (t, ci, ctx, ",",
                    	   _T(_S(OUTPUT) H _S(ITEM) H _S(LIST)), 
			   k, output_item, NULL);
    }


}
