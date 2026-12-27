/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : recognition of the type of a statement */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"

/* Tests generated from the keywords of FXTRAN_statement_list; t is the text, without blanks. The compiler
 * reduces most of them to the comparison of the first letter. The longest keyword is taken, for instance
 * IMPLICITNONE and not IMPLICIT. */

#define kw_test(k,cond) \
  if ((t[0] == (k)[0]) && (sizeof (k) - 1 > len) && (cond)) \
    {                                                       \
      type = kw_type;                                       \
      len = sizeof (k) - 1;                                 \
    }

#define kw_begins(k) kw_test (k, zstrcmp (k, t))
#define kw_equals(k) kw_test (k, ! strcmp (k, t))

#define macro_kw(s,x,nn,isatt,keywords) \
  { enum { kw_type = FXTRAN_##s }; keywords }

#define BY_CODE

/* Program units */

static FXTRAN_stmt_type unit_keyword (const char * t)
{
  FXTRAN_stmt_type type = FXTRAN_NONE;
  size_t len = 0;

#define KEYWORD(k)
#define WHOLE(k)
#define UNIT(k) kw_begins (k)

  FXTRAN_statement_list (macro_kw)

#undef KEYWORD
#undef WHOLE
#undef UNIT

  return type;
}

/* Other statements */

static FXTRAN_stmt_type stmt_keyword (const char * t)
{
  FXTRAN_stmt_type type = FXTRAN_NONE;
  size_t len = 0;

#define KEYWORD(k) kw_begins (k)
#define WHOLE(k) kw_equals (k)
#define UNIT(k)

  FXTRAN_statement_list (macro_kw)

#undef KEYWORD
#undef WHOLE
#undef UNIT

  return type;
}

#undef BY_CODE
#undef macro_kw
#undef kw_equals
#undef kw_begins
#undef kw_test

static int stmt_prog_unit_expected (FXTRAN_stmt_stack * stack)
{
  FXTRAN_stmt_stack_state * st = FXTRAN_stmt_stack_curr(stack);
  if (st == NULL)
    return 1;
  if ((st->seen_contains) && (st->type != FXTRAN_TYPE) && (st->type != FXTRAN_CLASS))
    return 1;
  return 0;
}

static FXTRAN_stmt_type grok_fs (const char * t, const FXTRAN_char_info * ci)
{
/* we need to distinguish between SUBROUTINE and FUNCTION */
  int k = 0;
  int i;
  const char * prefix[] = { "MODULE", "NON_RECURSIVE", "RECURSIVE", "ELEMENTAL", "IMPURE", "PURE", NULL };

  if (zstrcmp ("MODULEPROCEDURE", t))
    return FXTRAN_PROCEDURE;
  while (1)
    {
      int k1 = k;
      for (i = 0; prefix[i]; i++)
        if (zstrcmp(prefix[i], &t[k]))
          {
  	    k += strlen (prefix[i]);
            prefix[i] = "!";
          }
      if (k1 == k)
        break;
    }
  if (zstrcmp ("SUBROUTINE", &t[k]))
    return FXTRAN_SUBROUTINE;
/* At this point, we know it MUST be a function; perform a basic check */
  if ((k = FXTRAN_str_at_level (t, ci, "FUNCTION", 0))) 
    {
      int j;
     
      if ((j = FXTRAN_eat_word (&t[k])) == 0)
        return FXTRAN_NONE;

      k += j;

      if ((t[k] == '(') && ((t[k+1] == ')') || FXTRAN_isalpha(t[k+1])))
        return FXTRAN_FUNCTION;
      
      return FXTRAN_NONE;
    }
  return FXTRAN_NONE;
}


#define ret(x) \
  do { Type = x;                                   \
       if ((Type == FXTRAN_TYPEDECL) &&            \
           (FXTRAN_stmt_in(stack,FXTRAN_TYPE) ||   \
            FXTRAN_stmt_in(stack,FXTRAN_CLASS)))   \
	  Type = FXTRAN_COMPONENTDECL;             \
       goto done; } while (0)

FXTRAN_stmt_type get_FXTRAN_stmt_type (const char * t, const FXTRAN_char_info * ci, 
                                       FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, 
                                       int * pexpect_pu, xml_tu * tu)
{
  int len;
  FXTRAN_stmt_type Type = FXTRAN_NONE;

  *pexpect_pu = 0;
  len = strlen (t);

  if ((!stmt_prog_unit_expected (stack)) || (!stack->seen_stmt))
  if (!FXTRAN_str_at_level (t, ci, "::", 0)) 
    {
      int k;
      if (!FXTRAN_str_at_level (t, ci, ",", 0))
        {
          FXTRAN_stmt_type tt = FXTRAN_NONE;
          if (FXTRAN_str_at_level (t, ci, "=>", 0))
            tt = FXTRAN_POINTERASSIGNMENT;
          else if (FXTRAN_str_at_level (t, ci, "=", 0))
            tt = FXTRAN_ASSIGNMENT;

	  if (tt)
            {
#define tother(T) \
  do {                                              \
  if (zstrcmp(#T"(",t))                             \
    {                                               \
      if ((k = FXTRAN_str_at_level (t, ci, ")", 0)))\
        if (FXTRAN_isalpha (t[k]))                         \
          goto other;                               \
    }                                               \
  } while (0)

              tother(IF);
              tother(WHERE);
              tother(FORALL);
#undef tother
              ret(tt);
	    }
        }
      if ((k = FXTRAN_str_at_level (t, ci, ":", 0))) /* we may have a named label here */
        {
	  if (FXTRAN_eat_word (t) != k-1)
            goto other;
          return get_FXTRAN_stmt_type (&t[k], &ci[k], stack, ctx, pexpect_pu, tu);
	}
    }

  if (stmt_prog_unit_expected (stack))
    {
      FXTRAN_stmt_type type;

      if (! seen_contains (stack))
        {
          if ((type = unit_keyword (t)) != FXTRAN_NONE)
            ret(type);
        }
      
      type = grok_fs (t, ci);

      if (type == FXTRAN_NONE)
        {
          if (!stack->seen_stmt)
            {
              /* At this point, nothing was found, hence we 
	       * must have entered a nameless program unit */
              FXTRAN_stmt_stack_incr (stack, FXTRAN_PROGRAM, ctx);
              FXTRAN_stmt_stack_curr (stack)->ntag = 1;
              FXTRAN_stmt_stack_curr (stack)->implicit = ctx->opts.keep_going;
              if (ctx->opts.construct_tag)
                {
	          tu->xml_otu1[0] = _T(_S(PROGRAM) H _S(UNIT));
	          tu->xml_otu1[1] = NULL;
                }
            }
	  else
            {
              *pexpect_pu = 1;
            }
	}
      else
        {
          if (seen_contains (stack))
            *pexpect_pu = 1;
          ret(type);
	}
    }
  else if (FXTRAN_stmt_in(stack,FXTRAN_INTERFACE))
    {
      FXTRAN_stmt_type type;

      if (zstrcmp ("MODULEPROCEDURE", t))
        ret(FXTRAN_PROCEDURE);
      else if (zstrcmp ("PROCEDURE", t))
        ret(FXTRAN_PROCEDURE);

      type = grok_fs (t, ci);

      if (type == FXTRAN_NONE)
        goto other;       /* Skip assignment & typedecl checks */
      else
        ret(type);
    }
  else if ((FXTRAN_stmt_in(stack,FXTRAN_TYPE) || FXTRAN_stmt_in(stack,FXTRAN_CLASS))
       && (FXTRAN_stmt_stack_curr(stack)->seen_contains))
    {
      if (zstrcmp ("PROCEDURE(", t) || zstrcmp("PROCEDURE,", t))
        goto other;
      if (zstrcmp ("PROCEDURE", t))
        ret(FXTRAN_PROCEDURE);
      else
        goto other;       /* Skip assignment & typedecl checks */
    }

 
other:

  /* These statements depend on the context, and begin with the keyword of another statement (ELSE, POINTER) */

  if (zstrcmp ("ELSEWHERE", t) && FXTRAN_stmt_in (stack, FXTRAN_WHERECONSTRUCT))
    ret(FXTRAN_ELSEWHERE);

  if (ctx->opts.cray_pointer && zstrcmp ("POINTER(", t))
    ret(FXTRAN_CRAYPOINTER);

  /* Keywords of FXTRAN_statement_list */
  {
    FXTRAN_stmt_type type = stmt_keyword (t);
    if (type != FXTRAN_NONE)
      ret(type);
  }

  /* Statements marked BY_CODE in FXTRAN_statement_list: the first word is not enough */

  if (zstrcmp ("DO", t))
    ret(FXTRAN_isdigit (t[2]) ? FXTRAN_DOLABEL : FXTRAN_DO);

  if (zstrcmp ("FORALL", t))
    ret(FXTRAN_str_at_level (t, ci, ")", 0) == len ? FXTRAN_FORALLCONSTRUCT : FXTRAN_FORALL);

  if (zstrcmp ("WHERE", t))
    ret(FXTRAN_str_at_level (t, ci, ")", 0) == len ? FXTRAN_WHERECONSTRUCT : FXTRAN_WHERE);

  if (zstrcmp ("GOTO(", t))
    ret(FXTRAN_COMPUTEDGOTO);

  if (zstrcmp ("GOTO", t))
    ret(FXTRAN_str_at_level (t, ci, "(", 0) ? FXTRAN_ASSIGNEDGOTO : FXTRAN_GOTO);

  if (zstrcmp ("IF(", t))
    {
      int k;
      if ((len > 5) && zstrcmp (")THEN", &t[len-5]))
        ret(FXTRAN_IFTHEN);
      k = FXTRAN_str_at_level (t, ci, ")", ci[0].parens);
      if (k == 0)
        ret(FXTRAN_NONE);
      ret(FXTRAN_isdigit (t[k]) ? FXTRAN_ARITHMETICIF : FXTRAN_IF);
    }

  /* END alone and END SELECT: the type is given by the program unit or the construct */

  if (zstrcmp ("END", t) && FXTRAN_stmt_stack_ok (stack))
    {
#define csss(T) case FXTRAN_##T: ret(FXTRAN_END##T)
      FXTRAN_stmt_stack_state * st = FXTRAN_stmt_stack_curr(stack);
      if (t[3] == '\0')
        {
          if (st)
            switch (stmt_end_unit (stack, ctx))
              {
                csss(MODULE);
                csss(SUBMODULE);
                csss(PROGRAM);
                csss(FUNCTION);
                csss(SUBROUTINE);
                csss(BLOCKDATA);
                default:
                  FXTRAN_stmt_stack_break (stack, ctx);
              }
          else
            ret(FXTRAN_ENDPROGRAM);
        }
      else if (zstrcmp ("ENDSELECT", t) && st)
        {
          int labok = 1;
          const char * s = t + 9;
          for (; *s; s++) 
            labok = labok && (FXTRAN_isalnum (*s) || *s == '_');
          if (labok)
            {
              switch (st->type)
                {
                  csss(SELECTCASE);
                  csss(SELECTRANK);
                  csss(SELECTTYPE);
                  default:
                    break;
                }
            }
        }
#undef csss
    }

done:

  stack->seen_stmt = 1;

  return Type;

#undef ret

}
