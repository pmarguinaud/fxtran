/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : stack of program units and constructs */

#include <stdlib.h>
#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"

static int stmt_is_unit (FXTRAN_stmt_type type)
{
  switch (type)
    {
      case FXTRAN_PROGRAM:   case FXTRAN_SUBROUTINE: case FXTRAN_FUNCTION: case FXTRAN_MODULE:
      case FXTRAN_SUBMODULE: case FXTRAN_PROCEDURE:  case FXTRAN_BLOCKDATA:
        return 1;
      default:
        return 0;
    }
}

/* -keep-going : the end of a program unit closes the constructs which are still open in this unit.
 * The end of an unknown unit (its first statement was not recognised) closes a main program 
 * without PROGRAM statement. Other mismatched statements are errors. */
static void stmt_stack_recover (FXTRAN_stmt_type TFO, FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu)
{
  int lev, unit;

  if (! stmt_is_unit (TFO))
    return;

  for (unit = stack->lev; unit >= 0; unit--)
    if (stmt_is_unit (stack->state[unit].type))
      break;

  for (lev = stack->lev; lev >= 0; lev--)
    if (stack->state[lev].type == TFO)
      break;

  if ((lev < 0) && (unit >= 0) && stack->state[unit].implicit)
    lev = unit;

  if (lev < 0)
    return;

  while (stack->lev > lev)
    {
      FXTRAN_stmt_stack_state * sts = FXTRAN_stmt_stack_curr (stack); 
      if (ctx->recover == 1)
        stmt_report (ctx, ctx->stmt_pos1, "Missing end of %s", stmt_as_str (sts->type));
      if (ctx->opts.construct_tag)
        tu->xml_ctu1 += sts->ntag;
      FXTRAN_stmt_stack_decr (stack);
    }
}

static void def_construct_end_ (FXTRAN_stmt_type TFO, FXTRAN_stmt_type TF, int blk, 
		                FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu) 
{
  FXTRAN_stmt_stack_state * sts = FXTRAN_stmt_stack_curr (stack); 
  if (ctx->opts.keep_going)
    {
      stmt_stack_recover (TFO, stack, ctx, tu);
      sts = FXTRAN_stmt_stack_curr (stack); 
    }
  if (sts == NULL)
    FXTRAN_ABORT ("Unexpected %s statement", stmt_as_str (TF));               
  if ((sts->type != TFO) && ! (sts->implicit && stmt_is_unit (TFO)))                                  
    FXTRAN_ABORT ("Unexpected %s statement", stmt_as_str (TF));               
  if (ctx->opts.construct_tag)                                    
    tu->xml_ctu2 = blk ? 2 : 1;                                  
  FXTRAN_stmt_stack_decr (stack);                                 
}

static void def_construct_alt_ (FXTRAN_stmt_type TFO, FXTRAN_stmt_type TF, const char * ss,
		                FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu) 
{
  FXTRAN_stmt_stack_state * sts = FXTRAN_stmt_stack_curr (stack); 
  if ((sts == NULL) || (sts->type != TFO))                                  
    FXTRAN_ABORT ("Unexpected %s statement", stmt_as_str (TF));               
  if (ctx->opts.construct_tag)                                    
    {                                                             
      tu->xml_ctu1 = 1;                                          
      tu->xml_otu1[0] = ss;                                      
      tu->xml_otu1[1] = NULL;                                    
    }                                                             
}

static void def_construct_opn_ (FXTRAN_stmt_type TF, int blk, const char * ss1, const char * ss2,
		                FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu) 
{
  FXTRAN_stmt_stack_state * sts;
  if (ctx->opts.construct_tag)                                      
    {                                                               
      tu->xml_otu1[0] = NULL;                                      
      tu->xml_otu1[1] = NULL;                                      
      tu->xml_otu1[2] = NULL;                                      
      tu->xml_otu1[0] = ss1;                                       
      if (blk)                                                      
        tu->xml_otu1[1] = ss2;                                     
    }                                                               
  FXTRAN_stmt_stack_incr (stack, TF, ctx);                      
  if ((sts = FXTRAN_stmt_stack_curr (stack)))
    sts->ntag = blk ? 2 : 1;
}

/* Type of the construct closed by a single END. With -keep-going, look for the current program unit */
FXTRAN_stmt_type stmt_end_unit (FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx)
{
  int lev = stack->lev;

  if (ctx->opts.keep_going)
    for (; lev > 0; lev--)
      if (stmt_is_unit (stack->state[lev].type))
        break;

  return stack->state[lev].type;
}

int seen_contains (FXTRAN_stmt_stack * stack)
{
  FXTRAN_stmt_stack_state * st = FXTRAN_stmt_stack_curr(stack);
  if (st == NULL)
    return 0;
  return st->seen_contains;
}

static int get_do_label (const char * t)
{
  int i;
  int do_label = 0;
  int k = FXTRAN_eat_word (t);
  if (t[k] == ':')
    t = &t[k+1];
  for (i = 2; FXTRAN_isdigit (t[i]); i++)
    if (do_label < 100000000) /* Same limit as for the label of a statement, in FXTRAN_FREE.c */
      do_label = do_label * 10 + (t[i] - '0');
  return do_label;
}

void stmt_block_handle (const char * t, FXTRAN_stmt_type Type, int expect_pu, int label,
                        FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu)
{

#define def_construct_end__(TFO,TF,blk) \
      case FXTRAN_##TF:                                                      \
        def_construct_end_ (FXTRAN_##TFO,FXTRAN_##TF,blk,stack,ctx,tu);      \
      break;

#define def_construct_alt__(TFO,TF,ss) \
      case FXTRAN_##TF:                                                      \
        def_construct_alt_ (FXTRAN_##TFO,FXTRAN_##TF,ss,stack,ctx,tu);       \
      break;

#define def_construct_opn__(TF,blk,ss1,ss2) \
      case FXTRAN_##TF:                                                      \
        def_construct_opn_ (FXTRAN_##TF,blk,ss1,ss2,stack,ctx,tu);           \
      break;

#define def_compound_block_construct_opn(TF,TS) \
  def_construct_opn__(TF,1,_T(_S(TS) H _S(CONSTRUCT)),_T(_S(TS) H _S(BLOCK)))
#define def_compound_block_construct_alt(TFO,TS,TF) \
  def_construct_alt__(TFO,TF,_T(_S(TS) H _S(BLOCK)))
#define def_compound_block_construct_end(TFO,TS,TF) \
  def_construct_end__(TFO,TF,1)

#define def_simple_block_construct_opn(TF,TS) \
  def_construct_opn__(TF,0,_T(_S(TS) H _S(CONSTRUCT)),NULL)
#define def_simple_block_construct_end(TFO,TS,TF) \
  def_construct_end__(TFO,TF,0)

#define def_program_construct_opn(TF) \
  def_construct_opn__(TF,0,_T(_S(PROGRAM) H _S(UNIT)),NULL)
#define def_program_construct_end(TFO,TF) \
  def_construct_end__(TFO,TF,0) 


  /* Particular case of a program made of a single END statement after another program unit */
  if ((!FXTRAN_stmt_stack_curr(stack)) && (Type == FXTRAN_ENDPROGRAM))
    def_construct_opn_ (FXTRAN_PROGRAM, 0, _T(_S(PROGRAM) H _S(UNIT)), NULL, stack, ctx, tu);

  /* program unit */
  switch (Type)
    {

def_program_construct_opn (BLOCKDATA)
def_program_construct_end (BLOCKDATA, ENDBLOCKDATA)

def_program_construct_opn (PROGRAM)
def_program_construct_end (PROGRAM, ENDPROGRAM)

def_program_construct_opn (SUBROUTINE)
def_program_construct_end (SUBROUTINE, ENDSUBROUTINE)

def_program_construct_opn (FUNCTION)
def_program_construct_end (FUNCTION, ENDFUNCTION)

def_program_construct_opn (MODULE)
def_program_construct_end (MODULE, ENDMODULE)

def_program_construct_opn (SUBMODULE)
def_program_construct_end (SUBMODULE, ENDSUBMODULE)

def_program_construct_end (PROCEDURE, ENDPROCEDURE)

      case FXTRAN_CONTAINS:
        if (! FXTRAN_stmt_stack_curr(stack))
          FXTRAN_ABORT ("Unexpected CONTAINS statement");
        FXTRAN_stmt_stack_curr(stack)->seen_contains = 1;
      break;
      default:
        if ((!FXTRAN_stmt_stack_curr(stack)) && (FXTRAN_stmt_stack_ok(stack)))
          {
	    expect_pu = 0;
            def_construct_opn_ (FXTRAN_PROGRAM, 0, _T(_S(PROGRAM) H _S(UNIT)), NULL, stack, ctx, tu);
            FXTRAN_stmt_stack_curr (stack)->implicit = ctx->opts.keep_going;
	  }
	if (expect_pu)
          switch (Type)
            {
def_program_construct_opn (PROCEDURE)
	      case FXTRAN_INCLUDE:
	      break;
              default:
              FXTRAN_ABORT ("Expected program unit statement", ctx);
            }
          
      break;
    }

  /* The weird case of the end of do label statements */
  {
    int k = 0;
    while (1)
      {
        FXTRAN_stmt_stack_state * sts = FXTRAN_stmt_stack_curr (stack); 
        if (sts == NULL)
          break;
        if ((sts->type == FXTRAN_DOLABEL) && (sts->do_label == label))
          {
            if (ctx->opts.construct_tag)                                    
              tu->xml_ctu2++;
            FXTRAN_stmt_stack_decr (stack);                                 
	    k++;
          }
        else
          {
            break;
          }
      }
    if (k > 0)
      goto end;
  }

  /* Other block statements */
  switch (Type)
    {

def_compound_block_construct_opn (IFTHEN, IF)
def_compound_block_construct_alt (IFTHEN, IF, ELSEIF)
def_compound_block_construct_alt (IFTHEN, IF, ELSE)
def_compound_block_construct_end (IFTHEN, IF, ENDIF)

def_compound_block_construct_opn (WHERECONSTRUCT, WHERE)
def_compound_block_construct_alt (WHERECONSTRUCT, WHERE, ELSEWHERE)
def_compound_block_construct_end (WHERECONSTRUCT, WHERE, ENDWHERE)

def_compound_block_construct_opn (SELECTCASE, SELECTCASE)
def_compound_block_construct_alt (SELECTCASE, SELECTCASE, CASE)
def_compound_block_construct_end (SELECTCASE, SELECTCASE, ENDSELECTCASE)

def_compound_block_construct_opn (SELECTRANK, SELECTRANK)
def_compound_block_construct_alt (SELECTRANK, SELECTRANK, SELECTRANKCASE)
def_compound_block_construct_end (SELECTRANK, SELECTRANK, ENDSELECTRANK)

def_compound_block_construct_opn (SELECTTYPE, SELECTTYPE)
def_compound_block_construct_alt (SELECTTYPE, SELECTTYPE, TYPEIS)
def_compound_block_construct_alt (SELECTTYPE, SELECTTYPE, CLASSIS)
def_compound_block_construct_end (SELECTTYPE, SELECTTYPE, ENDSELECTTYPE)

def_simple_block_construct_opn (BLOCK, BLOCK)
def_simple_block_construct_end (BLOCK, BLOCK, ENDBLOCK)

def_simple_block_construct_opn (CRITICAL, CRITICAL)
def_simple_block_construct_end (CRITICAL, CRITICAL, ENDCRITICAL)

def_construct_opn__(CHANGETEAM,0,_T(_S(CHANGE) H _S(TEAM) H _S(CONSTRUCT)),NULL)
def_construct_end__(CHANGETEAM,ENDCHANGETEAM,0)

def_simple_block_construct_opn (CLASS, CLASS)
def_simple_block_construct_end (CLASS, CLASS, ENDCLASS)

def_simple_block_construct_opn (ENUM, ENUM)
def_simple_block_construct_end (ENUM, ENUM, ENDENUM)

def_simple_block_construct_opn (TYPE, TYPE)
def_simple_block_construct_end (TYPE, TYPE, ENDTYPE)

def_simple_block_construct_opn (FORALLCONSTRUCT, FORALL)
def_simple_block_construct_end (FORALLCONSTRUCT, FORALL, ENDFORALL)

def_simple_block_construct_opn (INTERFACE, INTERFACE)
def_simple_block_construct_end (INTERFACE, INTERFACE, ENDINTERFACE)

def_simple_block_construct_opn (ASSOCIATE, ASSOCIATE)
def_simple_block_construct_end (ASSOCIATE, ASSOCIATE, ENDASSOCIATE)

def_construct_opn__ (DOLABEL, 0, _T(_S(DO) H _S(LABEL) H _S(CONSTRUCT)), NULL)

def_simple_block_construct_opn (DO, DO)
def_simple_block_construct_end (DO, DO, ENDDO)

      default:
      break;

    }

  /* Record the do label of do label statements */
  if (Type == FXTRAN_DOLABEL)
    FXTRAN_stmt_stack_curr(stack)->do_label = get_do_label (t);

end:
  return;

#undef def_construct_end__
#undef def_construct_alt__
#undef def_construct_opn__
#undef def_compound_block_construct_opn
#undef def_compound_block_construct_alt
#undef def_compound_block_construct_end
#undef def_simple_block_construct_opn
#undef def_simple_block_construct_end
#undef def_program_construct_opn
#undef def_program_construct_end

}


void FXTRAN_stmt_stack_init (FXTRAN_stmt_stack * stack) 
{
  memset (stack, 0, sizeof (*stack)); 
  stack->lev = -1; 
}

FXTRAN_stmt_stack_state * FXTRAN_stmt_stack_curr (FXTRAN_stmt_stack * stack) 
{
  return ((stack->lev >= 0) && FXTRAN_stmt_stack_ok(stack)) 
       ? &((stack)->state[(stack)->lev]) : NULL;
}

void FXTRAN_stmt_stack_incr (FXTRAN_stmt_stack * stack, FXTRAN_stmt_type t, FXTRAN_xmlctx * ctx)
{

  if (FXTRAN_stmt_stack_ok(stack)) 
    {           
      if ((stack)->lev + 1 >= FXTRAN_STMT_MAXLEV)
        FXTRAN_THROW ("Exceeded number of nested constructs : %d", FXTRAN_STMT_MAXLEV);
      ++(stack)->lev;                            
      memset (&((stack)->state[(stack)->lev]), '\0', sizeof (FXTRAN_stmt_stack_state));   
      (stack)->state[(stack)->lev].type = t;     
    }                                            
}

void FXTRAN_stmt_stack_decr (FXTRAN_stmt_stack * stack) 
{
  if (FXTRAN_stmt_stack_ok(stack))   
    {                               
#ifdef UNDEF
      FXTRAN_stmt_stack_state * sts = FXTRAN_stmt_stack_curr (stack); 
      FXTRAN_stmt_dummy_arg_name * d, * e;
      for (d = sts->dumarglst; d; d = e)
        {
          e = d->next;
          free (d->name);
          free (d);
        }
#endif
      (stack)->lev--;                
    }                               
}

void FXTRAN_stmt_stack_break (FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx)
{
  (stack)->broken = 1;                   
  FXTRAN_THROW ("Unexpected statement"); 
}

int FXTRAN_stmt_stack_ok (FXTRAN_stmt_stack * stack) 
{
  return stack->broken == 0;
}

int FXTRAN_stmt_in (FXTRAN_stmt_stack * stack, FXTRAN_stmt_type t)
{
  return FXTRAN_stmt_stack_curr (stack) 
       ? FXTRAN_stmt_stack_curr (stack)->type == t : 0;
}

void FXTRAN_final_check_stack_empty (FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack)
{
  if (ctx->opts.keep_going)
    {
      while (FXTRAN_stmt_stack_curr (stack))
        {
          stmt_report (ctx, ctx->stmt_pos1, "Missing end of %s", stmt_as_str (FXTRAN_stmt_stack_curr (stack)->type));
          FXTRAN_stmt_stack_decr (stack);
        }
      while (ctx->lev >= 0)
        FXTRAN_xml_end_tag (-1, ctx);
    }

  if (FXTRAN_stmt_stack_curr (stack))
    FXTRAN_ABORT ("Malformed Fortran program");

}
