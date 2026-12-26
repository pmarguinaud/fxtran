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

#define ystrcmp(x,y) \
  (!strcmp (x,y))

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

#define tt(x) \
  do { if (zstrcmp(#x,t)) ret(FXTRAN_##x); } while (0)

#define tt0(x) \
  do { if (ystrcmp(#x,t)) ret(FXTRAN_##x); } while (0)

#define tt2(x) \
  do { tt(END##x); } while (0)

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
          tt(MODULE);
          tt(SUBMODULE);
          tt(BLOCKDATA);
          tt(PROGRAM);        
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
  /* Speed up search; look at first letter to reduce the number of strcmp */
  switch (t[0])
    {
	case 'A':
       
        if (ystrcmp("ABSTRACTINTERFACE", t))
          ret(FXTRAN_INTERFACE);
        tt(ALLOCATABLE);    tt(ALLOCATE);       tt(ASSIGN);         tt(ASSOCIATE);
	tt(ASYNCHRONOUS);

	break;
       
	case 'B':
       
        tt(BACKSPACE);      
        tt0(BLOCK);
        tt(BIND);      

	break;
       
        case 'C':
       
        if (zstrcmp ("CLASSIS(",t))
          ret(FXTRAN_CLASSIS);
       
        if (zstrcmp ("CLASSDEFAULT",t))
          ret(FXTRAN_CLASSIS);
       
        if (zstrcmp ("CLASS(",t))
          ret(FXTRAN_TYPEDECL);
       
        if (zstrcmp ("CHARACTER",t))
          ret(FXTRAN_TYPEDECL);

        if (zstrcmp ("COMPLEX",t))
          ret(FXTRAN_TYPEDECL);

        tt(CALL);           tt(CASE);           tt(CHANGETEAM);     tt(CLOSE);          
        tt(COMMON);         tt0(CONTAINS);      tt(CONTIGUOUS);     tt(CONTINUE);       
        tt(CYCLE);          tt(CODIMENSION);    tt(CRITICAL);

	break;
       
	case 'D':
       
        if (zstrcmp ("DOUBLEPRECISION",t))
          ret(FXTRAN_TYPEDECL);
        if (zstrcmp ("DOUBLECOMPLEX",t))
          ret(FXTRAN_TYPEDECL);
        tt(DATA);           tt(DEALLOCATE);     tt(DIMENSION);      
	
	if (zstrcmp ("DO", t))
          {
            if (FXTRAN_isdigit (t[2]))
              ret(FXTRAN_DOLABEL);
            else
	      ret(FXTRAN_DO);
	  }

	break;
       
	case 'E':

        tt(ENUMERATOR);
        tt(ENUM);
       
	if ((t[1] == 'N') && (t[2] == 'D'))
          {
            tt2(ASSOCIATE);     tt2(BLOCKDATA);     tt2(BLOCK);         
            tt2(CLASS);         tt2(DO);            tt2(FORALL);        tt2(FUNCTION);      
            tt2(IF);            tt2(INTERFACE);     tt2(MODULE);        tt2(PROGRAM);       
            tt2(SUBROUTINE);    tt2(TYPE);          tt2(WHERE);         tt(ENDFILE);        
            tt2(ENUM);          tt2(SUBMODULE);     tt2(PROCEDURE);     tt2(CRITICAL);

            if (zstrcmp("ENDTEAM",t)) 
              ret(FXTRAN_ENDCHANGETEAM); 

            if (FXTRAN_stmt_stack_ok (stack)) /* here we need context data */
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
                        switch (FXTRAN_stmt_stack_curr(stack)->type)
                          {
                            csss(SELECTCASE);
                            csss(SELECTRANK);
                            csss(SELECTTYPE);
                            default:
                              break;
                          }
                      }
                  }
              }
#undef csss
	  }

	if (zstrcmp ("ELSEIF(", t))
          ret(FXTRAN_ELSEIF);

	if (FXTRAN_stmt_in (stack, FXTRAN_WHERECONSTRUCT))
	  if (zstrcmp ("ELSEWHERE", t))
            return FXTRAN_ELSEWHERE;

        tt(ELSE);           tt(ENDIF);          tt(ENTRY);          tt(EQUIVALENCE);    
	tt(ERRORSTOP);      tt(EXIT);           tt(EXTERNAL);

	if (zstrcmp ("EVENTPOST(", t))
          ret(FXTRAN_EVENTPOST);
	if (zstrcmp ("EVENTWAIT(", t))
          ret(FXTRAN_EVENTWAIT);

	break;
       
	case 'F':
       
        if (strcmp ("FAILIMAGE", t) == 0)
          ret(FXTRAN_FAILIMAGE);

        tt(FINAL);          tt(FLUSH);          tt(FORMTEAM);

	if (zstrcmp("FORALL",t))
          {
	    int k = FXTRAN_str_at_level (t, ci, ")", 0);
	    int len = strlen (t);
	    if (k != len)
              ret(FXTRAN_FORALL);
	    else
	      ret(FXTRAN_FORALLCONSTRUCT);
          }

        tt(FORMAT);         

	break;

	case 'G':

        tt(GENERIC);        
	
	if (zstrcmp ("GOTO(", t))
          ret(FXTRAN_COMPUTEDGOTO);

	if (zstrcmp ("GOTO", t))
          {
            if (FXTRAN_str_at_level (t, ci, "(", 0))
              ret(FXTRAN_ASSIGNEDGOTO);
	    ret(FXTRAN_GOTO);
          }

	break;
       
	case 'I':
       
        if (zstrcmp ("INTEGER",t))
          ret(FXTRAN_TYPEDECL);
        if (zstrcmp("IF(",t))
          {
            int k;
            if ((len > 5) && zstrcmp(")THEN",&t[len-5]))
              ret(FXTRAN_IFTHEN);
            k = FXTRAN_str_at_level (t, ci, ")", ci[0].parens);
	    if (k == 0)
              ret(FXTRAN_NONE);
	    if (FXTRAN_isdigit (t[k]))
              ret(FXTRAN_ARITHMETICIF);
	    ret(FXTRAN_IF);
	  }


	tt(IMPLICITNONE);   tt(IMPLICIT);       tt(IMPORT);         tt(INCLUDE);        
	tt(INQUIRE);        tt(INTENT);         tt(INTERFACE);      tt(INTRINSIC);

	break;

	case 'L':

        if (zstrcmp ("LOGICAL",t))
          ret(FXTRAN_TYPEDECL);
        
        tt(LOCK);

	break;
       
	case 'N':
       
        tt(NAMELIST);       tt(NULLIFY);

	break;
       
	case 'O':
       
        tt(OPEN);           tt(OPTIONAL);

	break;
       
	case 'P':
       
        if (zstrcmp ("PROCEDURE(",t))
          ret(FXTRAN_TYPEDECL);

        if (zstrcmp ("PROCEDURE,",t))
          ret(FXTRAN_TYPEDECL);

        if (ctx->opts.cray_pointer)                                    
          if (zstrcmp ("POINTER(",t))
            ret(FXTRAN_CRAYPOINTER);

        tt(PAUSE);          tt(PARAMETER);      tt(POINTER);        tt(PRINT);          
	tt(PRIVATE);        tt(PROTECTED);      tt(PUBLIC);

	break;
       
	case 'R':

        if (zstrcmp ("RANK",t))
          ret(FXTRAN_SELECTRANKCASE);           
	tt(READ);

        if (zstrcmp ("REAL",t))
          ret(FXTRAN_TYPEDECL);

	tt(RETURN);         tt(REWIND);

        break;

	case 'S':
       
        tt(SAVE);           tt(SELECTTYPE);     tt(SELECTRANK);     tt(SELECTCASE);     
        tt(SEQUENCE);       tt(STOP);           tt(SYNCALL);        tt(SYNCIMAGES);     
	tt(SYNCMEMORY); tt(SYNCTEAM);
       
        break;

	case 'T':
       
        tt(TARGET);
       
        if (zstrcmp ("TYPE(",t))
          ret(FXTRAN_TYPEDECL);

	/* TODO : remove possible confusion with TYPE IS(KIND,LEN) */
	if (zstrcmp ("TYPEIS(",t))
          ret(FXTRAN_TYPEIS);
       
        tt(TYPE);

	break;
       
	case 'U':
       
        tt(UNLOCK);         tt(USE);

	break;

	case 'V':

	tt(VOLATILE);       tt(VALUE);

	break;
       
	case 'W':
       
	tt(WAIT);           tt(WRITE);

	if (zstrcmp("WHERE",t))
          {
	    int k = FXTRAN_str_at_level (t, ci, ")", 0);
	    int len = strlen (t);
	    if (k != len)
              ret(FXTRAN_WHERE);
	    else
	      ret(FXTRAN_WHERECONSTRUCT);
          }


	break;

    }


done:

  stack->seen_stmt = 1;

  return Type;

#undef ystrcmp
#undef tt
#undef tt0
#undef tt2
#undef ret

}
