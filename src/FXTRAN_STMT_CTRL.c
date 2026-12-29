/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : blocks, loops, IF, WHERE, SELECT and other constructs */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"

def_extra_proto (BLOCK)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(5);
}

def_extra_proto (CHANGETEAM)
{
  int kp;
  int k;
  int seen_assoc;
  int seen_sync;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);
  XAD(6);
  XSP();
  XAD(4);
  if (t[0] != '(')
    FXTRAN_ABORT ("Expected '('");
  XAD (1);
  
  k = FXTRAN_str_at_level (t, ci, ",", ci->parens);
  if (k == 0)
    k = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);

  XST (_T(_S(TEAM) H _S(VALUE)));
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD (k-1);
  XET ();


  seen_assoc = 0;
  seen_sync = 0;
  while (t[0] && (t[0] != ')'))
    {
      if (t[0] != ',')
        FXTRAN_ABORT ("Expected ','");

      /* The following will be valid AFTER XAD(1) */
      k = FXTRAN_str_at_level (t+1, ci+1, ",", ci->parens);
      if (k == 0)
        k = FXTRAN_str_at_level (t+1, ci+1, ")", ci->parens-1);
      kp = FXTRAN_str_at_level (t+1, ci+1, "=>", ci->parens);

      if (kp > 0)
        {
          if (seen_sync > 0)
            FXTRAN_ABORT ("Malformed statement");

          XAD (1); /* Skip ',' */

          if (! seen_assoc)
            XST (_T (_S(COARRAY) H _S(ASSOCIATION) H _S(LIST)));
          seen_assoc = 1;

          XST (_T(_S(COARRAY) H _S(ASSOCIATION)));

          XST (_T(_S(CODIMENSION) H _S(DECL)));
          FXTRAN_expr (t, ci, kp-1, ctx);
          XAD (kp-1);
          XET ();
  
          XAD (2);
  
          XST (_T(_S(SELECTOR)));
          FXTRAN_expr (t, ci, k-kp-2, ctx);
          XAD (k-kp-2);
          XET ();
  
          XET ();
        }
      else
        {
          if (seen_assoc && (! seen_sync))
            XET ();

          XAD (1); /* Skip ',' */

          if (! seen_sync)
            XST (_T(_S(SYNC) H _S(STAT) H _S(LIST)));
          seen_sync = 1;

          XST (_T(_S(ARG)));

          kp = FXTRAN_str_at_level (t, ci, "=", ci->parens);

          if ((kp > 0) && (kp < k))
            {
              int kw = FXTRAN_eat_word (t);
              XNW (_T(_S(ARG) H _S(NAME)), kw); 
              XAD(kw);
              if (t[0] != '=')
                FXTRAN_ABORT ("Expected '='");
              XAD (1);
              FXTRAN_expr (t, ci, k-kp-1, ctx);
              XAD (k-kp-1);
            }
          else
            {
              FXTRAN_expr (t, ci, k-1, ctx);
              XAD (k-1);
            }

          XET ();
        }
    }

  if (seen_sync || seen_assoc)
    XET ();

  if (t[0] != ')')
    FXTRAN_ABORT ("Expected ')'");
}

def_extra_proto (ENDCHANGETEAM)
{
  int k;
  XAD(7);
  if (t[0] == '(')
    {
      k = stmt_actual_args (t, ci, ctx, &saap_sync);
      XAD (k);
    }
  if (t[0])                              
    stmt_eos_named_label (t, ci, ctx);  
}

def_extra_proto (CRITICAL)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);
  XAD(8);
  if (t[0] == '(')
    stmt_actual_args (t, ci, ctx, &saap_sync);
}

def_extra_proto (SELECTTYPE)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(11);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  if (k == 0)
    return;

  k = FXTRAN_str_at_level (t, ci, "=>", ci[0].parens);

  if (k)
    {
      XNT (_T(_S(ASSOCIATE) H _S(NAME)), k-1);
      XAD(k-1);
      XAD(2);
    }

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (_T(_S(SELECTOR)));

  FXTRAN_expr (t, ci, k-1, ctx);

  XAD(k-1);

  XET ();
  
}

def_extra_proto (SELECTRANK)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(11);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  if (k == 0)
    return;

  k = FXTRAN_str_at_level (t, ci, "=>", ci[0].parens);

  if (k)
    {
      XNT (_T(_S(ASSOCIATE) H _S(NAME)), k-1);
      XAD(k-1);
      XAD(2);
    }

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (_T(_S(SELECTOR)));

  FXTRAN_expr (t, ci, k-1, ctx);

  XAD(k-1);

  XET ();
  
}

def_extra_proto (SELECTCASE)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(11);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  if (k == 0)
    return;
  XST (_T(_S(CASE) H _S(EXPR)));

  FXTRAN_expr (t, ci, k-1, ctx);

  XAD(k-1);

  XET ();
}

def_process_list_elt_proto (association)
{
  const char * T = t;
  int k = FXTRAN_eat_word (t);

  XST (_T(_S(ASSOCIATE)));

  XNT (_T(_S(ASSOCIATE) H _S(NAME)), k);
  XAD(k);
  if (!zstrcmp ("=>", t))
    FXTRAN_THROW ("Expected `=>'"); 
  XAD(2);

  XST (_T(_S(SELECTOR)));

  k = kmax - (t - T);

  FXTRAN_expr (t, ci, k, ctx);

  XAD(k);

  XET ();
  XET ();

  return 1;
}

def_extra_proto (ASSOCIATE)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(9);
  if (t[0] != '(')
    FXTRAN_THROW ("Expected `('");
  XAD(1);
  k = strlen (t);

  FXTRAN_process_list (t, ci, ctx, ",",
	                _T(_S(ASSOCIATE) H _S(LIST)), k,
		        association, NULL);


}

def_process_list_elt_proto (forall_triplet_spec)
{
  int k;
  const char * T = t;
  const char * tag;
  k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax);

  if (k == 0)
    return -1;

  XST (_T(_S(FORALL) H _S(TRIPLET) H _S(SPEC)));

  k = FXTRAN_eat_word (t);

  XST (_T(_S(VARIABLE)));
  FXTRAN_expr_required (t, ci, k, ctx);
  XAD(k);
  XET ();

  XAD(1);
  k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax-(t-T));

  if (k == 0)
    FXTRAN_THROW ("Expected `:'");

  XST (_T(_S(LOWER) H _S(BOUND)));
  FXTRAN_expr_required (t, ci, k-1, ctx);
  XAD(k-1);
  XET ();
  XAD(1);

  k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax-(t-T));

  if (k)
    {
      XST (_T(_S(UPPER) H _S(BOUND)));
      FXTRAN_expr_required (t, ci, k-1, ctx);
      XAD(k-1);
      XET ();
      XAD(1);
      tag = _T(_S(STEP));
    }
  else
    {
      tag = _T(_S(UPPER) H _S(BOUND));
    }

  XST (tag);
  FXTRAN_expr_required (t, ci, kmax-(t-T), ctx);

  XAD(kmax-(t-T));
  XET ();

  XET ();

  return 1;
}

static int forall_header (const char * t, const FXTRAN_char_info * ci, FXTRAN_stmt_stack * stack, 
		          FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int k;

  if (t[0] != '(')
    FXTRAN_THROW ("Expected FORALL header");

  XAD(1);

  k = FXTRAN_str_at_level (t, ci, "::", 1);

  if (k > 0)
    {
      k = FXTRAN_typespec (t, ci, ctx);
      XAD (k);
      if (! zstrcmp ("::", t))
        FXTRAN_THROW ("Malformed FORALL header");
      XAD (2);
    }

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  k = FXTRAN_process_list (t, ci, ctx, ",", 
	          	   _T(_S(FORALL) H _S(TRIPLET) H _S(SPEC) H _S(LIST)), 
			   k-1, forall_triplet_spec, NULL);

  XAD(k);

  if (t[0] == ',')
    {
      XAD(1);
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      XST (_T(_S(MASK) H _S(EXPR)));
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k-1);
      XET ();
    }

  if (t[0] != ')')
    FXTRAN_THROW ("Malformed FORALL header");

  XAD(1);

  return t - T;
}

def_process_list_elt_proto (locality_variable)
{
  int k = FXTRAN_eat_word (t);

  if ((k == 0) || (k != kmax))
    FXTRAN_THROW ("Expected a variable name");

  XST (_T(_S(VARIABLE)));
  XNT (_T(_S(NAME)), k);
  XAD(k);
  XET ();

  return 1;
}

/* DO CONCURRENT (...) LOCAL (x) LOCAL_INIT (y) SHARED (z) DEFAULT (NONE) REDUCE (+:s) */
static void do_concurrent_locality (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * specs[] = { "LOCAL_INIT(", "LOCAL(", "SHARED(", "REDUCE(", "DEFAULT(NONE)", NULL };

  if (t[0] == '\0')
    return;

  XST (_T(_S(LOCALITY) H _S(SPEC) H _S(LIST)));

  while (t[0])
    {
      int i, k, kp;

      for (i = 0; specs[i]; i++)
        if (zstrcmp (specs[i], t))
          break;

      if (specs[i] == NULL)
        FXTRAN_THROW ("Unexpected locality specification");

      XST (_T(_S(LOCALITY) H _S(SPEC)));

      k = FXTRAN_eat_word (t);
      XNT (_T(_S(NAME)), k);
      XAD(k);
      XAD(1);

      kp = FXTRAN_str_at_level (t, ci, ")", ci[0].parens-1);

      if (kp == 0)
        FXTRAN_THROW ("Expected `)'");

      if (specs[i][0] == 'R') /* REDUCE : operator or function name */
        {
          k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kp);

          if (k < 2)
            FXTRAN_THROW ("Expected a reduction operator");

          if (FXTRAN_eat_word (t) == k-1)
            XNT (_T(_S(OPERATOR)), k-1);
          else
            XNO (_T(_S(OPERATOR)), k-1);

          XAD(k);
          kp = kp - k;
        }

      if (specs[i][0] != 'D')
        FXTRAN_process_list (t, ci, ctx, ",", _T(_S(VARIABLE) H _S(LIST)), 
                             kp-1, locality_variable, NULL);

      XAD(kp);
      XET ();
    }

  XET ();
}

def_extra_proto (DO)
{
  int k;
  k = stmt_bos_named_label (t, ci, ctx);

  XAD(k);
  XAD(2);

  if (FXTRAN_isdigit (t[0]))
    {
      XST (_T(_S(LABEL)));
      for (k = 0; FXTRAN_isdigit (t[k]); k++);
      XAD(k);
      XET ();
    }
  
  if (t[0] == '\0')
    return;

  if (t[0] == ',')
    XAD(1);

  if (zstrcmp ("WHILE(", t))
    {
      int k;
      XSP ();
      XAD(6);
      XST (_T(_S(TEST) H _S(EXPR)));
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k-1);
      XET ();
    }
  else
    {
      int k = FXTRAN_str_at_level (t, ci, "=", 0);
      if (k)
        {
          k = FXTRAN_eat_word (t);
          XST (_T(_S(DO) H _S(VARIABLE)));
          FXTRAN_expr (t, ci, k, ctx);
          XAD(k);
          XET ();
          if (t[0] != '=')
            FXTRAN_THROW ("Expected `='"); 
          XAD(1);

          k = FXTRAN_str_at_level (t, ci, ",", 0);
          if (k == 0)
            FXTRAN_THROW ("Expected `,'"); 

          XST (_T(_S(LOWER) H _S(BOUND)));
          FXTRAN_expr_required (t, ci, k-1, ctx);
          XAD(k-1);
          XET ();
          XAD(1);

          k = FXTRAN_str_at_level (t, ci, ",", 0);
          if (k == 0)
            k = strlen (t);
          else
            k = k - 1;

          XST (_T(_S(UPPER) H _S(BOUND)));
          FXTRAN_expr_required (t, ci, k, ctx);
          XAD(k);
          XET ();

          if (t[0] == '\0')
            return;

          XAD(1);
            
          k = strlen (t);

          XST (_T(_S(STEP)));
          FXTRAN_expr_required (t, ci, k, ctx);
          XAD(k);
          XET ();
        }
      else if (zstrcmp ("CONCURRENT", t))
        {
          XAD(10);
          if (t[0] == '(')
            {
              int k = forall_header (t, ci, stack, ctx);
              XAD(k);
              do_concurrent_locality (t, ci, ctx);
            }
        }
    }
}

def_extra_proto (DOLABEL)
{
  stmt_DO_extra (t, ci, stack, ctx);
}

def_process_list_elt_proto (case_value_range)
{
  int k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax);

  XST (_T(_S(CASE) H _S(VALUE) H _S(RANGE)));

  if ((k != 0) && (k <= kmax))
    {
      /* One of the bounds may be missing, but not both */
      if (kmax == 1)
        FXTRAN_THROW ("Expected an expression");

      XST (_T(_S(CASE) H _S(VALUE)));
      if (k > 1)
        FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k-1);
      XET ();
      XAD(1);
      kmax = kmax - k;
    }
  else
    {
      k = 0;
    }

  XST (_T(_S(CASE) H _S(VALUE)));
  if ((k == 0) || (kmax > 0))
    FXTRAN_expr (t, ci, kmax, ctx);
  XAD(kmax);
  XET ();

  XET ();

  return 1;
}


static void stmt_cltpis_extra (const char * t, const FXTRAN_char_info * ci, 
		               FXTRAN_xmlctx * ctx, const char * N)
{
  int k;

  XST (_T(_S(TYPE) H _S (SELECTOR)));

  switch (t[0])
    {
      case '(':
        XAD(1);
        k = ts_with_args (t, ci, ctx);
	XAD (k);
	XAD (1);
      break;
      case 'D':
        if (zstrcmp ("DEFAULT", t))
          XAD(7);
	else
          FXTRAN_THROW ("Expected `DEFAULT'"); 
      break;
      default:
        FXTRAN_THROW ("Malformed case"); 
        return;
      break;
    }

  XET ();

  if (t[0])
    stmt_unit_name (t, ci, "", N, ctx);
}

def_extra_proto (CLASSIS)
{
  if (zstrcmp ("CLASSDEFAULT",t))
    {
      XAD(5);
    }
  else
    {
      XAD(7);
    }
  return stmt_cltpis_extra (t, ci, ctx, _T(_S(NAMED) H _S(LABEL)));
}

def_extra_proto (TYPEIS)
{
  if (zstrcmp ("TYPEDEFAULT",t))
    {
      XAD(4);
    }
  else
    {
      XAD(6);
    }
  return stmt_cltpis_extra (t, ci, ctx, _T(_S(NAMED) H _S(LABEL)));
}

def_extra_proto (CASE)
{
  int k;
  XAD(4);
  XST (_T(_S(CASE) H _S(SELECTOR)));

  switch (t[0])
    {
      case '(':
        XAD(1);
        k = FXTRAN_str_at_level (t, ci, ")", 0);
        if (k == 1)
          FXTRAN_THROW ("Expected an expression");
        FXTRAN_process_list (t, ci, ctx, ",", 
	        	     _T(_S(CASE) H _S(VALUE) H _S(RANGE) H _S(LIST)), 
			     k-1, case_value_range, NULL);
        XAD(k);
      break;
      case 'D':
        if (zstrcmp ("DEFAULT", t))
          XAD(7);
	else
          FXTRAN_THROW ("Expected `DEFAULT'"); 
      break;
      default:
        FXTRAN_THROW ("Malformed case"); 
      break;
    }


  XET ();

  if (t[0])
    stmt_unit_name (t, ci, "", _T(_S(NAMED) H _S(LABEL)), ctx);
}

def_extra_proto (SELECTRANKCASE)
{
  int k;
  XAD(4);
  XST (_T(_S(RANK) H _S(SELECTOR)));

  switch (t[0])
    {
      case '(':
        XAD(1);
        k = FXTRAN_str_at_level (t, ci, ")", 0);
        if (k == 1)
          FXTRAN_THROW ("Expected an expression");
        FXTRAN_process_list (t, ci, ctx, ",", 
	        	     _T(_S(RANK) H _S(VALUE) H _S(RANGE) H _S(LIST)), 
			     k-1, case_value_range, NULL);
        XAD(k);
      break;
      case 'D':
        if (zstrcmp ("DEFAULT", t))
          XAD(7);
	else
          FXTRAN_THROW ("Expected `DEFAULT'"); 
      break;
      default:
        FXTRAN_THROW ("Malformed case"); 
      break;
    }


  XET ();

  if (t[0])
    stmt_unit_name (t, ci, "", _T(_S(NAMED) H _S(LABEL)), ctx);
}

#define def_endblock_extra_func(T) \
def_extra_proto (T)                      \
{                                        \
  int k;                                 \
  k = strlen (#T);                       \
  XAD(k);                                \
  if (t[0])                              \
    stmt_eos_named_label (t, ci, ctx);   \
}

def_endblock_extra_func (ELSE)
def_endblock_extra_func (ENDBLOCK)
def_endblock_extra_func (ENDCRITICAL)
def_endblock_extra_func (ENDIF)
def_endblock_extra_func (ENDWHERE)
def_endblock_extra_func (ENDASSOCIATE)
def_endblock_extra_func (ENDDO)
def_endblock_extra_func (ENDFORALL)
def_endblock_extra_func (EXIT)
def_endblock_extra_func (CYCLE)

#undef def_endblock_extra_func

def_extra_proto (ENDSELECTTYPE)
{
  XAD(9);                               
  if (t[0])                             
    stmt_eos_named_label (t, ci, ctx);  
}

def_extra_proto (ENDSELECTCASE)
{
  XAD(9);                               
  if (t[0])                             
    stmt_eos_named_label (t, ci, ctx);  
}

def_extra_proto (ENDSELECTRANK)
{
  XAD(9);                               
  if (t[0])                             
    stmt_eos_named_label (t, ci, ctx);  
}

def_extra_proto (ELSEIF)
{
  int k;
  XAD(7);

  XST (_T(_S(CONDITION) H _S(EXPR)));
  k = FXTRAN_str_at_level (t, ci, ")", 0);
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD(k-1);
  XET ();

  XAD(5);

  if (t[0])
    stmt_eos_named_label (t, ci, ctx);
}

def_extra_proto (ELSEWHERE)
{
  int k;
  XAD(9);

  if (t[0] == '(')
    {
      XAD(1);
      XST (_T(_S(MASK) H _S(EXPR)));
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k-1);
      XET ();
      XAD(1);
    }

  if (t[0])
    stmt_eos_named_label (t, ci, ctx);
}


static void stmt_simple_extra (const char * t, const FXTRAN_char_info * ci, 
		               FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx,
			       const char * expr_name)
{
  int k = FXTRAN_str_at_level (t, ci, "(", 0);

  XAD(k);

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (expr_name);
  FXTRAN_expr (t, ci, k-1, ctx);

  XAD(k-1);

  XET ();

  XAD(1);

  XST (_T(_S(ACTION) H _S(STMT)));
  k = strlen (t);

  FXTRAN_stmt (t, ci, stack, ctx, NULL, 0);

  XAD(k);
  XET ();
}

#define def_stmt_simple_extra(T, exn) \
def_extra_proto (T)                                                               \
{                                                                                 \
  return stmt_simple_extra (t, ci, stack, ctx, exn);                              \
}

def_stmt_simple_extra(IF, _T(_S(CONDITION) H _S(EXPR)))
def_stmt_simple_extra(WHERE, _T(_S(MASK) H _S(EXPR)))

#undef def_stmt_simple_extra

def_extra_proto (IFTHEN)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(3);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (_T(_S(CONDITION) H _S(EXPR)));
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD(k-1);
  XET ();
}

def_extra_proto (WHERECONSTRUCT)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(6);
  k = FXTRAN_str_at_level (t, ci, ")", 0);

  XST (_T(_S(MASK) H _S(EXPR)));
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD(k-1);
  XET ();
}

static void stmt_forall_extra (const char * t, const FXTRAN_char_info * ci, FXTRAN_stmt_stack * stack, 
		               FXTRAN_xmlctx * ctx, int simple)
{
  int k;

  k = stmt_bos_named_label (t, ci, ctx);
  XAD(k);

  XAD(6);

  k = forall_header (t, ci, stack, ctx);

  XAD (k);
   
  if (simple)
    {
      XST (_T(_S(ACTION) H _S(STMT)));
      k = strlen (t);
     
      FXTRAN_stmt (t, ci, stack, ctx, NULL, 0);
     
      XAD(k);
      XET ();
    }
}

def_extra_proto (FORALLCONSTRUCT)
{
  return stmt_forall_extra (t, ci, stack, ctx, 0);

}

def_extra_proto (FORALL)
{                                                                  
  return stmt_forall_extra (t, ci, stack, ctx, 1);
}

def_stmt_empty (CONTINUE)
