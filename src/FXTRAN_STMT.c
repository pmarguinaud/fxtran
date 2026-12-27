/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : tables, dispatch, recovery after an error (-keep-going) */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MASK.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"
#include "FXTRAN_OMP.h"
#include "FXTRAN_ACC.h"
#include "FXTRAN_OMP_TARGET.h"
#include "FXTRAN_DDD.h"

const char * FXTRAN_ops[] = { "+",  "-", "**", "*", "//", "/=", "/",
                              "==", ">=", ">", "<=", "<",  NULL };

const char * FXTRAN_types[] = { "LOGICAL", "REAL", "COMPLEX", "INTEGER", "CHARACTER",
                                "DOUBLEPRECISION", "DOUBLECOMPLEX", "TYPE", "CLASS",
                                "PROCEDURE", NULL };
const int FXTRAN_types_with_kind[] = { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
const int FXTRAN_types_with_leng[] = { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 };
const int FXTRAN_types_with_name[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0 };
const int FXTRAN_types_with_parm[] = { 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0 };
const int FXTRAN_types_intrinsic[] = { 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };


#define macro_name(x,n) \
  #x,
const char * FXTRAN_attr_name[] = {
  FXTRAN_attr_list(macro_name)
  NULL
};
#undef macro_name


#define macro_exec(t,x,nn,isatt,keywords) \
  x,
const char FXTRAN_stmt_exec[] = {
  0,
  FXTRAN_statement_list(macro_exec)
  0
};
#undef macro_exec


#define macro_std(t,x,nn,isatt,keywords) \
  (nn < 50 ? 2000+nn : 1900+nn),
const int FXTRAN_stmt_std[] = {
  0,
  FXTRAN_statement_list(macro_std)
  0
};
#undef macro_std


#define macro_attr(t,x,nn,isatt,keywords) \
 isatt,
const char FXTRAN_stmt_attr[] = {
  0,
  FXTRAN_statement_list(macro_attr)
  -1
};
#undef macro_attr


#define macro_name(t,x,nn,isatt,keywords) \
  #t,
const char * FXTRAN_stmt_name[] = {
  NULL,
  FXTRAN_statement_list(macro_name)
  NULL
};
#undef macro_name

const char * stmt_as_str (FXTRAN_stmt_type type)
{

  switch (type) 
    {
      case FXTRAN_ARITHMETICIF                      :  return _T(_S(ARITHMETIC) H _S(IF)              H _S(STMT));
      case FXTRAN_ASSIGNEDGOTO                      :  return _T(_S(ASSIGNED) H _S(GOTO)              H _S(STMT));
      case FXTRAN_COMPONENTDECL                     :  return _T(_S(COMPONENT) H _S(DECL)             H _S(STMT));
      case FXTRAN_POINTERASSIGNMENT                 :  return _T(_S(POINTER) H _S(ASSIGNMENT)         H _S(STMT));
      case FXTRAN_ASSIGNMENT                        :  return _T(_S(ASSIGNMENT)                       H _S(STMT));
      case FXTRAN_ASSOCIATE                         :  return _T(_S(ASSOCIATE)                        H _S(STMT));
      case FXTRAN_ASYNCHRONOUS                      :  return _T(_S(ASYNCHRONOUS)                     H _S(STMT));
      case FXTRAN_IF                                :  return _T(_S(IF)                               H _S(STMT));
      case FXTRAN_FORALL                            :  return _T(_S(FORALL)                           H _S(STMT));
      case FXTRAN_ALLOCATABLE                       :  return _T(_S(ALLOCATABLE)                      H _S(STMT));
      case FXTRAN_ALLOCATE                          :  return _T(_S(ALLOCATE)                         H _S(STMT));
      case FXTRAN_ASSIGN                            :  return _T(_S(ASSIGN)                           H _S(STMT));
      case FXTRAN_BACKSPACE                         :  return _T(_S(BACKSPACE)                        H _S(STMT));
      case FXTRAN_BIND                              :  return _T(_S(BIND)                             H _S(STMT));
      case FXTRAN_BLOCK                             :  return _T(_S(BLOCK)                            H _S(STMT));
      case FXTRAN_BLOCKDATA                         :  return _T(_S(BLOCK) H _S(DATA)                 H _S(STMT));
      case FXTRAN_CALL                              :  return _T(_S(CALL)                             H _S(STMT));
      case FXTRAN_CASE                              :  return _T(_S(CASE)                             H _S(STMT));
      case FXTRAN_CHANGETEAM                        :  return _T(_S(CHANGE) H _S(TEAM)                H _S(STMT));
      case FXTRAN_SELECTRANKCASE                    :  return _T(_S(SELECT) H _S(RANK) H _S(CASE)     H _S(STMT));
      case FXTRAN_CLASS                             :  return _T(_S(CLASS)                            H _S(STMT));
      case FXTRAN_CLASSIS                           :  return _T(_S(CLASS) H _S(IS)                   H _S(STMT));
      case FXTRAN_CLOSE                             :  return _T(_S(CLOSE)                            H _S(STMT));
      case FXTRAN_CODIMENSION                       :  return _T(_S(CODIMENSION)                      H _S(STMT));
      case FXTRAN_COMMON                            :  return _T(_S(COMMON)                           H _S(STMT));
      case FXTRAN_COMPUTEDGOTO                      :  return _T(_S(COMPUTED) H _S(GOTO)              H _S(STMT));
      case FXTRAN_CONTAINS                          :  return _T(_S(CONTAINS)                         H _S(STMT));
      case FXTRAN_CONTIGUOUS                        :  return _T(_S(CONTIGUOUS)                       H _S(STMT));
      case FXTRAN_CONTINUE                          :  return _T(_S(CONTINUE)                         H _S(STMT));
      case FXTRAN_CRAYPOINTER                       :  return _T(_S(CRAY) H _S(POINTER)               H _S(STMT));
      case FXTRAN_CRITICAL                          :  return _T(_S(CRITICAL)                         H _S(STMT));
      case FXTRAN_CYCLE                             :  return _T(_S(CYCLE)                            H _S(STMT));
      case FXTRAN_TYPEDECL                          :  return _T(_S(TYPE) H _S(DECL)                  H _S(STMT));
      case FXTRAN_DATA                              :  return _T(_S(DATA)                             H _S(STMT));
      case FXTRAN_DEALLOCATE                        :  return _T(_S(DEALLOCATE)                       H _S(STMT));
      case FXTRAN_DIMENSION                         :  return _T(_S(DIMENSION)                        H _S(STMT));
      case FXTRAN_DO                                :  return _T(_S(DO)                               H _S(STMT));
      case FXTRAN_DOLABEL                           :  return _T(_S(DO) H _S(LABEL)                   H _S(STMT));
      case FXTRAN_ENDASSOCIATE                      :  return _T(_S(END) H _S(ASSOCIATE)              H _S(STMT));
      case FXTRAN_ENDBLOCK                          :  return _T(_S(END) H _S(BLOCK)                  H _S(STMT));
      case FXTRAN_ENDBLOCKDATA                      :  return _T(_S(END) H _S(BLOCK) H _S(DATA)       H _S(STMT));
      case FXTRAN_ENDCHANGETEAM                     :  return _T(_S(END) H _S(CHANGE) H _S(TEAM)      H _S(STMT));
      case FXTRAN_ENDCLASS                          :  return _T(_S(END) H _S(CLASS)                  H _S(STMT));
      case FXTRAN_ENDCRITICAL                       :  return _T(_S(END) H _S(CRITICAL)               H _S(STMT));
      case FXTRAN_ENDDO                             :  return _T(_S(END) H _S(DO)                     H _S(STMT));
      case FXTRAN_ENDFORALL                         :  return _T(_S(END) H _S(FORALL)                 H _S(STMT));
      case FXTRAN_ENDFUNCTION                       :  return _T(_S(END) H _S(FUNCTION)               H _S(STMT));
      case FXTRAN_ENDINTERFACE                      :  return _T(_S(END) H _S(INTERFACE)              H _S(STMT));
      case FXTRAN_ENDMODULE                         :  return _T(_S(END) H _S(MODULE)                 H _S(STMT));
      case FXTRAN_ENDPROCEDURE                      :  return _T(_S(END) H _S(PROCEDURE)              H _S(STMT));
      case FXTRAN_ENDPROGRAM                        :  return _T(_S(END) H _S(PROGRAM)                H _S(STMT));
      case FXTRAN_ENDSELECTCASE                     :  return _T(_S(END) H _S(SELECT) H _S(CASE)      H _S(STMT));
      case FXTRAN_ENDSELECTRANK                     :  return _T(_S(END) H _S(SELECT) H _S(RANK)      H _S(STMT));
      case FXTRAN_ENDSELECTTYPE                     :  return _T(_S(END) H _S(SELECT) H _S(TYPE)      H _S(STMT));
      case FXTRAN_ENDSUBMODULE                      :  return _T(_S(END) H _S(SUBMODULE)              H _S(STMT));
      case FXTRAN_ENDSUBROUTINE                     :  return _T(_S(END) H _S(SUBROUTINE)             H _S(STMT));
      case FXTRAN_ENDTYPE                           :  return _T(_S(END) H _S(TYPE)                   H _S(STMT));
      case FXTRAN_ENDWHERE                          :  return _T(_S(END) H _S(WHERE)                  H _S(STMT));
      case FXTRAN_ENDFILE                           :  return _T(_S(END) H _S(FILE)                   H _S(STMT));
      case FXTRAN_ELSEIF                            :  return _T(_S(ELSE) H _S(IF)                    H _S(STMT));
      case FXTRAN_ELSE                              :  return _T(_S(ELSE)                             H _S(STMT));
      case FXTRAN_ELSEWHERE                         :  return _T(_S(ELSE) H _S(WHERE)                 H _S(STMT));
      case FXTRAN_ENDIF                             :  return _T(_S(END) H _S(IF)                     H _S(STMT));
      case FXTRAN_ENTRY                             :  return _T(_S(ENTRY)                            H _S(STMT));
      case FXTRAN_ENDENUM                           :  return _T(_S(END) H _S(ENUM)                   H _S(STMT));
      case FXTRAN_ENUM                              :  return _T(_S(ENUM)                             H _S(STMT));
      case FXTRAN_ENUMERATOR                        :  return _T(_S(ENUMERATOR)                       H _S(STMT));
      case FXTRAN_EQUIVALENCE                       :  return _T(_S(EQUIVALENCE)                      H _S(STMT));
      case FXTRAN_EXIT                              :  return _T(_S(EXIT)                             H _S(STMT));
      case FXTRAN_EXTERNAL                          :  return _T(_S(EXTERNAL)                         H _S(STMT));
      case FXTRAN_EVENTPOST                         :  return _T(_S(EVENT) H _S(POST)                 H _S(STMT));
      case FXTRAN_EVENTWAIT                         :  return _T(_S(EVENT) H _S(WAIT)                 H _S(STMT));
      case FXTRAN_FAILIMAGE                         :  return _T(_S(FAIL) H _S(IMAGE)                 H _S(STMT));
      case FXTRAN_FINAL                             :  return _T(_S(FINAL)                            H _S(STMT));
      case FXTRAN_FLUSH                             :  return _T(_S(FLUSH)                            H _S(STMT));
      case FXTRAN_FORALLCONSTRUCT                   :  return _T(_S(FORALL) H _S(CONSTRUCT)           H _S(STMT));
      case FXTRAN_FORMTEAM                          :  return _T(_S(FORM) H _S(TEAM)                  H _S(STMT));
      case FXTRAN_FORMAT                            :  return _T(_S(FORMAT)                           H _S(STMT));
      case FXTRAN_FUNCTION                          :  return _T(_S(FUNCTION)                         H _S(STMT));
      case FXTRAN_GENERIC                           :  return _T(_S(GENERIC)                          H _S(STMT));
      case FXTRAN_GOTO                              :  return _T(_S(GOTO)                             H _S(STMT));
      case FXTRAN_IFTHEN                            :  return _T(_S(IF) H _S(THEN)                    H _S(STMT));
      case FXTRAN_IMPLICITNONE                      :  return _T(_S(IMPLICIT) H _S(NONE)              H _S(STMT));
      case FXTRAN_IMPLICIT                          :  return _T(_S(IMPLICIT)                         H _S(STMT));
      case FXTRAN_IMPORT                            :  return _T(_S(IMPORT)                           H _S(STMT));
      case FXTRAN_INCLUDE                           :  return _T(_S(INCLUDE)                          H _S(STMT));
      case FXTRAN_INQUIRE                           :  return _T(_S(INQUIRE)                          H _S(STMT));
      case FXTRAN_INTENT                            :  return _T(_S(INTENT)                           H _S(STMT));
      case FXTRAN_INTERFACE                         :  return _T(_S(INTERFACE)                        H _S(STMT));
      case FXTRAN_INTRINSIC                         :  return _T(_S(INTRINSIC)                        H _S(STMT));
      case FXTRAN_LOCK                              :  return _T(_S(LOCK)                             H _S(STMT));
      case FXTRAN_PROCEDURE                         :  return _T(_S(PROCEDURE)                        H _S(STMT));
      case FXTRAN_MODULE                            :  return _T(_S(MODULE)                           H _S(STMT));
      case FXTRAN_NAMELIST                          :  return _T(_S(NAMELIST)                         H _S(STMT));
      case FXTRAN_NULLIFY                           :  return _T(_S(NULLIFY)                          H _S(STMT));
      case FXTRAN_OPEN                              :  return _T(_S(OPEN)                             H _S(STMT));
      case FXTRAN_OPTIONAL                          :  return _T(_S(OPTIONAL)                         H _S(STMT));
      case FXTRAN_PAUSE                             :  return _T(_S(PAUSE)                            H _S(STMT));
      case FXTRAN_PARAMETER                         :  return _T(_S(PARAMETER)                        H _S(STMT));
      case FXTRAN_POINTER                           :  return _T(_S(POINTER)                          H _S(STMT));
      case FXTRAN_PROGRAM                           :  return _T(_S(PROGRAM)                          H _S(STMT));
      case FXTRAN_PRINT                             :  return _T(_S(PRINT)                            H _S(STMT));
      case FXTRAN_PRIVATE                           :  return _T(_S(PRIVATE)                          H _S(STMT));
      case FXTRAN_PROTECTED                         :  return _T(_S(PROTECTED)                        H _S(STMT));
      case FXTRAN_PUBLIC                            :  return _T(_S(PUBLIC)                           H _S(STMT));
      case FXTRAN_READ                              :  return _T(_S(READ)                             H _S(STMT));
      case FXTRAN_RETURN                            :  return _T(_S(RETURN)                           H _S(STMT));
      case FXTRAN_REWIND                            :  return _T(_S(REWIND)                           H _S(STMT));
      case FXTRAN_SAVE                              :  return _T(_S(SAVE)                             H _S(STMT));
      case FXTRAN_SELECTCASE                        :  return _T(_S(SELECT) H _S(CASE)                H _S(STMT));
      case FXTRAN_SELECTRANK                        :  return _T(_S(SELECT) H _S(RANK)                H _S(STMT));
      case FXTRAN_SELECTTYPE                        :  return _T(_S(SELECT) H _S(TYPE)                H _S(STMT));
      case FXTRAN_SEQUENCE                          :  return _T(_S(SEQUENCE)                         H _S(STMT));
      case FXTRAN_STOP                              :  return _T(_S(STOP)                             H _S(STMT));
      case FXTRAN_ERRORSTOP                         :  return _T(_S(ERROR) H _S(STOP)                 H _S(STMT));
      case FXTRAN_SUBMODULE                         :  return _T(_S(SUBMODULE)                        H _S(STMT));
      case FXTRAN_SUBROUTINE                        :  return _T(_S(SUBROUTINE)                       H _S(STMT));
      case FXTRAN_SYNCALL                           :  return _T(_S(SYNC) H _S(ALL)                   H _S(STMT));
      case FXTRAN_SYNCIMAGES                        :  return _T(_S(SYNC) H _S(IMAGES)                H _S(STMT));
      case FXTRAN_SYNCMEMORY                        :  return _T(_S(SYNC) H _S(MEMORY)                H _S(STMT));
      case FXTRAN_SYNCTEAM                          :  return _T(_S(SYNC) H _S(TEAM)                  H _S(STMT));
      case FXTRAN_TARGET                            :  return _T(_S(TARGET)                           H _S(STMT));
      case FXTRAN_TYPE                              :  return _T(_S(TYPE)                             H _S(STMT));
      case FXTRAN_TYPEIS                            :  return _T(_S(TYPE) H _S(IS)                    H _S(STMT));
      case FXTRAN_UNLOCK                            :  return _T(_S(UNLOCK)                           H _S(STMT));
      case FXTRAN_USE                               :  return _T(_S(USE)                              H _S(STMT));
      case FXTRAN_VALUE                             :  return _T(_S(VALUE)                            H _S(STMT));
      case FXTRAN_VOLATILE                          :  return _T(_S(VOLATILE)                         H _S(STMT));
      case FXTRAN_WAIT                              :  return _T(_S(WAIT)                             H _S(STMT));
      case FXTRAN_WHERE                             :  return _T(_S(WHERE)                            H _S(STMT));
      case FXTRAN_WHERECONSTRUCT                    :  return _T(_S(WHERE) H _S(CONSTRUCT)            H _S(STMT));
      case FXTRAN_WRITE                             :  return _T(_S(WRITE)                            H _S(STMT));
      case FXTRAN_NONE:
      case FXTRAN_LAST:
      break;
   }
  return NULL;
}

/* -keep-going : report an error for the current statement and continue */
void stmt_report (FXTRAN_xmlctx * ctx, int pos, const char * fmt, ...)
{
  FXTRAN_error_position ep;
  va_list ap;

  if (! ctx->verbose)
    return;

  if (FXTRAN_error_locate (ctx, pos, &ep))
    fprintf (stderr, "%s:%d:%d: ", ep.file->name, ep.line, ep.column);

  va_start (ap, fmt);
  vfprintf (stderr, fmt, ap);
  va_end (ap);

  fprintf (stderr, "\n");
}

static void dump_ctu (int * ctu, int offset, FXTRAN_xmlctx * ctx)
{
  while ((*ctu) > 0)
    {
      FXTRAN_xml_end_tag_unsafe (offset, ctx);
      (*ctu)--;
    }
}

static void dump_otu (const char ** otu, int offset, FXTRAN_xmlctx * ctx)
{
  int i;
  for (i = 0; otu[i]; i++)
    {
      FXTRAN_xml_start_tag (otu[i], offset, ctx);
      otu[i] = NULL;
    }
}

void FXTRAN_stmt (const char * text, const FXTRAN_char_info * ci,
		  FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx,
		  int omp, int acc, int ddd, int otd, int label)
{
  int len = strlen (text);
  int skip = ctx->recover == 2; /* the content of this statement is broken */
  const int ncharmargin = 32;
  alloc (FXTRAN_char_info, ci1, len+1);
  alloc (char, text1, len+1+ncharmargin);

  FXTRAN_char_info_init (ci1, len);
  memset (&text1[len], '\0', ncharmargin);

  len = FXTRAN_restrict_tci (text1, ci1, text, ci, len);

  /* IF (...) or WHERE (...) without action statement */
  if (len == 0)
    FXTRAN_THROW ("Expected statement");
  
  /* we compute dots and parens on a per statement basis, so that
   * we be able to parse all statements even though one of them is broken 
   */
  FXTRAN_set_char_info_dop (text1, ci1);

  /* check that dots and parens are balanced */

  if (skip && ((otd == 2) || (omp == 2) || (acc == 2) || (ddd == 2)))
    FXTRAN_THROW ("Broken directive");

  if ((! skip) && FXTRAN_check_dpb (text1, ci1, len))
    FXTRAN_THROW ("Unbalanced parens or dots in `%s'\n", text);
    
  if (otd == 2)
    {
      FXTRAN_dump_omptd (text1, ci1, ctx);
    }
  else if (omp == 2)
    {
      FXTRAN_dump_ompd (text1, ci1, ctx);
    }
  else if (acc == 2)
    {
      FXTRAN_dump_accd (text1, ci1, ctx);
    }
  else if (ddd == 2)
    {
      FXTRAN_dump_dddd (text1, ci1, ctx);
    }
  else
    {
      FXTRAN_stmt_type type;
      int expect_pu = 0;
      const char * str;
      xml_tu tu;
      int broken = 0, strip = 0;
   
      memset (&tu, '\0', sizeof (tu));
   
      type = get_FXTRAN_stmt_type (text1, ci1, stack, ctx, &expect_pu, &tu);

      if (type == FXTRAN_NONE)
        {
          broken = 1;
        }
      if (FXTRAN_stmt_exec[type] && ctx->opts.strip_exec)
        { 
          strip = 1;
          type = FXTRAN_NONE;
        }

      if (strip)
        {
          FXTRAN_xml_advance (ctx, ci1->offset);
          FXTRAN_xml_skip (ctx, ci1[len-1].offset+1);
        }
      else
        {
          stmt_block_handle (text1, type, expect_pu, label, stack, ctx, &tu);

          if (skip)
            {
              broken = 1;
              type = FXTRAN_NONE;
            }

          if (broken)
            str = _T(_S(BROKEN) H _S(STMT));
          else
            str = stmt_as_str (type);

          if (tu.xml_ctu1)
            dump_ctu (&tu.xml_ctu1, ci1->offset, ctx);

          dump_otu (tu.xml_otu1, ci1->offset, ctx);

          FXTRAN_xml_start_tag (str, ci1->offset, ctx);
          ctx->in_stmt++;
   
          switch (type)
            {
#define macro_cextra(t,x,nn,isatt,keywords) \
case FXTRAN_##t: stmt_##t##_extra(text1, ci1, stack, ctx); break;

                FXTRAN_statement_list(macro_cextra)

#undef macro_cextra
         
              default:
              break;
            }

          FXTRAN_xml_end_tag (ci1[len-1].offset+1, ctx);
          ctx->in_stmt--;

          if (tu.xml_ctu2)
            dump_ctu (&tu.xml_ctu2, ci1[len-1].offset+1, ctx);
          dump_otu (tu.xml_otu2, ci1[len-1].offset+1, ctx);
        }

    }
}

static void dump_fc_stmt (const char * text, const FXTRAN_char_info * ci, int i1, int i2, 
		          FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack, int label)
{
  int len = i2-i1+1;

  /* The arrays of the previous statement are not used anymore */
  FXTRAN_alloc_release (ctx);

  alloc (char, t, len+1);
  alloc (FXTRAN_char_info, ci1, len+1);
  int i, j;
  int I1 = -1, I2 = -1;  /* actual bounds */
  int omp, acc, ddd, otd;


  FXTRAN_char_info_init (ci1, len);

  for (i = i1, j = 0; i < i2+1; i++)
    if ((ci[i].mask == FXTRAN_COD) || (ci[i].mask == FXTRAN_STR))
      {
        if (I1 < 0)
          I1 = i;
	I2 = i;

        ci1[j] = ci[i];
        t[j] = text[i];
	j++;
      }

  if (I1 < 0)
    FXTRAN_ABORT ("Label without statement");

  t[j] = 0;

  omp = FXTRAN_check_omp (text, ci, I1, I2, ctx);
  acc = FXTRAN_check_acc (text, ci, I1, I2, ctx);
  ddd = FXTRAN_check_ddd (text, ci, I1, I2, ctx);
  otd = FXTRAN_check_omp_target (text, ci, I1, I2, ctx);

  FXTRAN_stmt (t, ci1, stack, ctx, omp, acc, ddd, otd, label);

}

/* State of the parser at the beginning of a statement (-keep-going) */
typedef struct stmt_state
{
  int fblen, pos0oflaststr, pos1oflaststr;
  int ntail;
  char * tail;                      /* end of the output : -strip and -canonic may remove characters */
  int pos, line, lev, in_stmt;
  FXTRAN_xmlctx_stack_elt * tags;
  char * mask;
  FXTRAN_file * files;              /* only line and text_cur are used */
  int seen_stmt, broken, stack_lev;
  FXTRAN_stmt_stack_state * state;
} stmt_state;

static void * stmt_state_dup (const void * p, size_t size, FXTRAN_xmlctx * ctx)
{
  void * q = malloc (size + 1);
  if (q == NULL)
    FXTRAN_THROW ("Cannot allocate memory");
  memcpy (q, p, size);
  return q;
}

static void stmt_state_save (stmt_state * s, const FXTRAN_char_info * ci, int i1, int i2, 
                             FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack)
{
  FXTRAN_file * f;
  int i, n;

  s->fblen = FXTRAN_FBUFFER_len (&ctx->fb);
  s->pos0oflaststr = ctx->fb.pos0oflaststr;
  s->pos1oflaststr = ctx->fb.pos1oflaststr;

  for (n = 0; (n < s->fblen) && FXTRAN_isspace (ctx->fb.str[s->fblen-1-n]); n++);
  s->ntail = n + 256 < s->fblen ? n + 256 : s->fblen;
  s->tail = (char*)stmt_state_dup (&ctx->fb.str[s->fblen-s->ntail], s->ntail, ctx);

  s->pos = ctx->pos;
  s->line = ctx->line;
  s->lev = ctx->lev;
  s->in_stmt = ctx->in_stmt;
  s->tags = (FXTRAN_xmlctx_stack_elt*)stmt_state_dup (ctx->stack, (ctx->lev+1) * sizeof (ctx->stack[0]), ctx);

  s->mask = (char*)malloc (i2-i1+1);
  if (s->mask == NULL)
    FXTRAN_THROW ("Cannot allocate memory");
  for (i = i1; i <= i2; i++)
    s->mask[i-i1] = ci[i].mask;

  for (n = 0, f = ctx->root; f; f = f->next)
    n++;
  s->files = (FXTRAN_file*)calloc (n+1, sizeof (FXTRAN_file));
  if (s->files == NULL)
    FXTRAN_THROW ("Cannot allocate memory");
  for (n = 0, f = ctx->root; f; f = f->next)
    s->files[n++] = *f;

  s->seen_stmt = stack->seen_stmt;
  s->broken = stack->broken;
  s->stack_lev = stack->lev;
  s->state = (FXTRAN_stmt_stack_state*)stmt_state_dup (stack->state, (stack->lev+1) * sizeof (stack->state[0]), ctx);
}

static void stmt_state_restore (const stmt_state * s, FXTRAN_char_info * ci, int i1, int i2, 
                                FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack)
{
  FXTRAN_file * f;
  int i, n;

  memcpy (&ctx->fb.str[s->fblen-s->ntail], s->tail, s->ntail);
  ctx->fb.cur = ctx->fb.str + s->fblen;
  ctx->fb.cur[0] = '\0';
  ctx->fb.pos0oflaststr = s->pos0oflaststr;
  ctx->fb.pos1oflaststr = s->pos1oflaststr;

  ctx->pos = s->pos;
  ctx->line = s->line;
  ctx->lev = s->lev;
  ctx->in_stmt = s->in_stmt;
  ctx->dump = 1;
  memcpy (ctx->stack, s->tags, (s->lev+1) * sizeof (ctx->stack[0]));

  for (i = i1; i <= i2; i++)
    ci[i].mask = s->mask[i-i1];

  for (n = 0, f = ctx->root; f; f = f->next, n++)
    {
      f->line = s->files[n].line;
      f->text_cur = s->files[n].text_cur;
    }

  stack->seen_stmt = s->seen_stmt;
  stack->broken = s->broken;
  stack->lev = s->stack_lev;
  memcpy (stack->state, s->state, (s->stack_lev+1) * sizeof (stack->state[0]));
}

static void stmt_state_free (stmt_state * s)
{
  free (s->tail);
  free (s->tags);
  free (s->mask);
  free (s->files);
  free (s->state);
}

/* Emit a statement without looking at its content; it has no effect on constructs */
static void dump_fc_stmt_broken (const char * text, const FXTRAN_char_info * ci, int i1, int i2, 
                                 FXTRAN_xmlctx * ctx)
{
  int i, I1 = -1, I2 = -1;
  const char * str = _T(_S(BROKEN) H _S(STMT));

  for (i = i1; i <= i2; i++)
    if ((ci[i].mask == FXTRAN_COD) || (ci[i].mask == FXTRAN_STR))
      {
        if (I1 < 0)
          I1 = i;
        I2 = i;
      }

  if (I1 < 0)
    return;

  if ((FXTRAN_check_omp (text, ci, I1, I2, ctx) == 2) || (FXTRAN_check_omp_target (text, ci, I1, I2, ctx) == 2))
    str = _T(_S(BROKEN) H _S(OPENMP));
  else if (FXTRAN_check_acc (text, ci, I1, I2, ctx) == 2)
    str = _T(_S(BROKEN) H _S(OPENACC));

  FXTRAN_xml_start_tag (str, ci[I1].offset, ctx);
  ctx->in_stmt++;
  FXTRAN_xml_end_tag (ci[I2].offset+1, ctx);
  ctx->in_stmt--;
}

/* -keep-going : when an error is raised in a statement, go back to the beginning of this statement and
 * try again without parsing its content (recover = 2), so that a broken DO or SUBROUTINE statement still 
 * opens a construct; if this fails too, ignore its type. */
static void dump_fc_stmt_keep_going (const char * text, const FXTRAN_char_info * ci, int i1, int i2, 
                                     FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack, int label)
{
  stmt_state s;
  jmp_buf env;
  volatile int ok = 0;
  volatile int recover;

  stmt_state_save (&s, ci, i1, i2, ctx, stack);
  memcpy (&env, &ctx->env_buf, sizeof (env));

  for (recover = 1; (recover <= 2) && (! ok); recover++)
    {
      ctx->recover = recover;
      if (setjmp (ctx->env_buf) == 0)
        {
          dump_fc_stmt (text, ci, i1, i2, ctx, stack, label);
          ok = 1;
        }
      else
        {
          if (recover == 1)
            stmt_report (ctx, FXTRAN_error_pos (ctx), "%s", ctx->err);
          ctx->err[0] = '\0';
          stmt_state_restore (&s, ctx->ci, i1, i2, ctx, stack);
        }
    }

  ctx->recover = 0;
  memcpy (&ctx->env_buf, &env, sizeof (env));
  stmt_state_free (&s);

  if (! ok)
    dump_fc_stmt_broken (text, ci, i1, i2, ctx);
}

void FXTRAN_dump_fc_stmt (const char * text, const FXTRAN_char_info * ci, int i1, int i2, 
		          FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack, int label)
{
  ctx->stmt_pos1 = i1;
  ctx->stmt_pos2 = i2;

  if (ctx->opts.keep_going)
    dump_fc_stmt_keep_going (text, ci, i1, i2, ctx, stack, label);
  else
    dump_fc_stmt (text, ci, i1, i2, ctx, stack, label);
}

void FXTRAN_dump_stmt_list ()
{
  int i;

#define macro_print_stmt(t,x,nn,isatt,keywords) \
  do {                                                              \
    const char * str = stmt_as_str (FXTRAN_##t);                    \
    int len  = strlen (str);                                        \
    printf ("\"%s\"", str);                                         \
    for (i = len; i < 50; i++)                                      \
      printf (" ");                                                 \
    printf (", %4.4d, %d,\n", nn > 50 ? nn + 1900 : nn + 2000, x);  \
  } while (0);

FXTRAN_statement_list(macro_print_stmt)

#undef macro_print_stmt
}
