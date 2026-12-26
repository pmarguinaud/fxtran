/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : other executable statements (assignment, CALL, ALLOCATE, GOTO, STOP, images...) */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"

def_extra_proto (DEALLOCATE)
{
  XAD(10);
  stmt_actual_args (t, ci, ctx, &saap_actual);
}

def_extra_proto (ALLOCATE)
{
  XAD(8);
  stmt_actual_args (t, ci, ctx, &saap_allocate);
}

def_extra_proto (NULLIFY)
{
  XAD(7);
  stmt_actual_args (t, ci, ctx, &saap_actual);
}

def_extra_proto (CALL)
{
  int k;
  int kargs = -1;

  XAD(4);
  k = strlen (t);
  if (t[k-1] == ')')
    {
      for (kargs = k-1; kargs >= 0; kargs--)
        if ((t[kargs] == '(') && (ci[kargs].parens == 0))
          break;
    }

  if (kargs >= 0)
    k = kargs;
    
  XST (_T(_S(PROCEDURE) H _S(DESIGNATOR)));
  FXTRAN_expr (t, ci, k, ctx);
  XAD(k);
  XET ();

  if (kargs >= 0)
    stmt_actual_args (t, ci, ctx, &saap_actual);
}

static void stmt_assignment_extra (const char * t, const FXTRAN_char_info * ci, 
		                   FXTRAN_xmlctx * ctx, const char * op)
{
  int k = FXTRAN_str_at_level (t, ci, op, 0);

  if (k == 0)
    FXTRAN_THROW ("Expected `%s'", op);

  if (k == 1)
    FXTRAN_THROW ("Expected a variable");

  XST (_T(_S(EXPR) H "1"));
  FXTRAN_expr (t, ci, k-1, ctx);

  XAD(k-1);
  XET ();

  k = strlen (op);
  FXTRAN_xml_word_tag (_T(_S(ASSIGNMENT)), ci->offset, ci[k-1].offset+1, ctx);

  XAD(k);

  k = strlen (t);

  XST (_T(_S(EXPR) H "2"));
  FXTRAN_expr (t, ci, k, ctx);
  XAD(k);
  XET ();
}

def_extra_proto (POINTERASSIGNMENT)
{
  return stmt_assignment_extra (t, ci, ctx, "=>");
}

def_extra_proto (ASSIGNMENT)
{
  return stmt_assignment_extra (t, ci, ctx, "=");
}

def_process_list_elt_proto (arithmetic_if_label)
{
  XST (_T(_S(LABEL)));
  XAD(kmax);
  XET ();
  return 1;
}

def_extra_proto (ARITHMETICIF)
{
  int k;
  XAD(3);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (_T(_S(NUMERIC) H _S(EXPR)));
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD(k-1);

  XET ();

  XAD(1);

  k = strlen (t);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(LABEL) H _S(LIST)), 
		       k, arithmetic_if_label, NULL);
  
}

def_extra_proto (ASSIGN)
{
  int k;
  XAD(6);
  k = FXTRAN_str_at_level (t, ci, "TO", 0);

  if (k == 0)
    FXTRAN_THROW ("Expected `TO'");

  XST (_T(_S(LABEL)));

  XAD(k-1);
  XET ();

  XAD(2);

  k = strlen (t);

  XNT (_T(_S(NAME)), k);

  XST (_T(_S(VARIABLE)));
  XAD(k);
  XET ();

}

def_extra_proto (GOTO)
{                                                                  
  int k;
  XAD(4);
  k = strlen (t);
  XST (_T(_S(LABEL)));
  XAD(k);
  XET ();
}

def_process_list_elt_proto (assigned_goto_label)
{
  XST (_T(_S(LABEL)));
  XAD(kmax);
  XET ();
  return 1;
}

def_extra_proto (ASSIGNEDGOTO)
{
  int kc, kp, k;
  XAD(4);
  kp = FXTRAN_str_at_level (t, ci, "(", 0);
  kc = FXTRAN_str_at_level (t, ci, ",", 0);
 
  k = 0;
  if (kc > 0)
    k = kc;
  if ((kp > 0) && ((kp < k) || (k == 0)))
    k = kp;

  XST (_T(_S(TEST) H _S(EXPR)));
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD(k-1);
  XET ();

  if (t[0] == ',')
    XAD(1);

  XAD(1);

  k = strlen (t);

  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(LABEL) H _S(LIST)), 
		       k, assigned_goto_label, NULL);

}

def_extra_proto (COMPUTEDGOTO)
{
  int k;
  XAD(5);
  k = FXTRAN_str_at_level (t, ci, ")", 0);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(LABEL) H _S(LIST)), 
		       k, assigned_goto_label, NULL);
  XAD(k);

  if (t[0] == ',')
    XAD(1);

  k = strlen (t);
  XST (_T(_S(TEST) H _S(EXPR)));
  FXTRAN_expr (t, ci, k, ctx);
  XAD(k);
  XET ();
}

def_extra_proto (RETURN)
{
  int k;
  XAD(6);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_xml_word_tag (_T(_S(RETURN) H _S(CODE)), 
		           ci->offset, ci[k-1].offset+1, ctx);
    }
}

def_extra_proto (ERRORSTOP)
{
  int k;
  XAD(9);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_xml_word_tag (_T(_S(STOP) H _S(CODE)), 
		           ci->offset, ci[k-1].offset+1, ctx);
    }
}

def_extra_proto (STOP)
{
  int k;
  XAD(4);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_xml_word_tag (_T(_S(STOP) H _S(CODE)), 
		           ci->offset, ci[k-1].offset+1, ctx);
    }
}

def_extra_proto (SYNCALL)
{
  XAD(4);
  XSP();
  XAD(3);
  if (t[0] == '(')
    stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (SYNCIMAGES)
{
  XAD(4);
  XSP();
  XAD(6);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (SYNCMEMORY)
{
  XAD(4);
  XSP();
  XAD(6);
  if (t[0])
    stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (SYNCTEAM)
{
  XAD(4);
  XSP();
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (FORMTEAM)
{
  XAD(4);
  XSP();
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (EVENTPOST)
{
  XAD(5);
  XSP();
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (EVENTWAIT)
{
  XAD(5);
  XSP();
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (FAILIMAGE)
{
  XAD(4);
  XSP();
  XAD(5);
}

def_extra_proto (LOCK)
{
  XAD(4);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (UNLOCK)
{
  XAD(6);
  stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (PAUSE)
{
  int k;
  XAD(5);

  if (t[0])
    {
      k = strlen (t);
      FXTRAN_xml_word_tag (_T(_S(STOP) H _S(CODE)), 
		           ci->offset, ci[k-1].offset+1, ctx);
    }
}
