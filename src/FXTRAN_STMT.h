/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_STMT_H
#define _FXTRAN_STMT_H

#include <string.h>
#include <stdio.h>

#include "FXTRAN_XML.h"
#include "FXTRAN_DIRECTIVE.h"
#include "FXTRAN_CHARINFO.h"

extern const char * FXTRAN_ops[];
extern const char * FXTRAN_types[];
extern const int FXTRAN_types_with_kind[];
extern const int FXTRAN_types_with_leng[];
extern const int FXTRAN_types_with_name[];
extern const int FXTRAN_types_with_parm[];
extern const int FXTRAN_types_intrinsic[];


/*
 * Table of statements. Columns: type, 1 if the statement is executable, year of the standard, 1 if it is also an
 * attribute, how the statement is recognised in the text without blanks (get_FXTRAN_stmt_type):
 *
 *   KEYWORD ("...") : the statement begins with this keyword
 *   WHOLE ("...")   : this keyword is the whole statement
 *   UNIT ("...")    : the statement begins with this keyword, only where a program unit is expected
 *   BY_CODE         : the first word is not enough, get_FXTRAN_stmt_type has special code
 *
 * Several keywords may be given. The longest one which matches is taken, so the order does not matter.
 */
#define FXTRAN_statement_list(macro) \
      macro(ARITHMETICIF      , 1,   77,  0, BY_CODE) \
      macro(ASSIGNEDGOTO      , 1,   77,  0, BY_CODE) \
      macro(COMPONENTDECL     , 0,   90,  0, BY_CODE) \
      macro(POINTERASSIGNMENT , 1,   90,  0, BY_CODE) \
      macro(ASSIGNMENT        , 1,   77,  0, BY_CODE) \
      macro(ASSOCIATE         , 1,    3,  0, KEYWORD ("ASSOCIATE")) \
      macro(ASYNCHRONOUS      , 1,    3,  1, KEYWORD ("ASYNCHRONOUS")) \
      macro(IF                , 1,   77,  0, BY_CODE) \
      macro(FORALL            , 1,   95,  0, BY_CODE) \
      macro(ALLOCATABLE       , 0,   90,  1, KEYWORD ("ALLOCATABLE")) \
      macro(ALLOCATE          , 1,   90,  0, KEYWORD ("ALLOCATE")) \
      macro(ASSIGN            , 1,   77,  0, KEYWORD ("ASSIGN")) \
      macro(BACKSPACE         , 1,   77,  0, KEYWORD ("BACKSPACE")) \
      macro(BIND              , 0,    3,  1, KEYWORD ("BIND")) \
      macro(BLOCK             , 1,    8,  0, WHOLE ("BLOCK")) \
      macro(BLOCKDATA         , 0,   77,  0, UNIT ("BLOCKDATA")) \
      macro(CALL              , 1,   77,  0, KEYWORD ("CALL")) \
      macro(CASE              , 1,   90,  0, KEYWORD ("CASE")) \
      macro(CHANGETEAM        , 1,    8,  0, KEYWORD ("CHANGETEAM")) \
      macro(CLASS             , 0,    3,  0, BY_CODE) \
      macro(CLASSIS           , 1,    3,  0, KEYWORD ("CLASSIS(") KEYWORD ("CLASSDEFAULT")) \
      macro(CLOSE             , 1,   77,  0, KEYWORD ("CLOSE")) \
      macro(CRITICAL          , 1,    8,  0, KEYWORD ("CRITICAL")) \
      macro(CODIMENSION       , 0,    8,  1, KEYWORD ("CODIMENSION")) \
      macro(COMMON            , 0,   77,  0, KEYWORD ("COMMON")) \
      macro(COMPUTEDGOTO      , 0,   77,  0, BY_CODE) \
      macro(CONTAINS          , 0,   90,  0, WHOLE ("CONTAINS")) \
      macro(CONTIGUOUS        , 1,    8,  0, KEYWORD ("CONTIGUOUS")) \
      macro(CONTINUE          , 1,   77,  0, KEYWORD ("CONTINUE")) \
      macro(CYCLE             , 1,   90,  0, KEYWORD ("CYCLE")) \
      macro(TYPEDECL          , 0,   77,  0, KEYWORD ("INTEGER") KEYWORD ("REAL") KEYWORD ("COMPLEX") \
                                             KEYWORD ("LOGICAL") KEYWORD ("CHARACTER") \
                                             KEYWORD ("DOUBLEPRECISION") KEYWORD ("DOUBLECOMPLEX") \
                                             KEYWORD ("TYPE(") KEYWORD ("CLASS(") \
                                             KEYWORD ("PROCEDURE(") KEYWORD ("PROCEDURE,")) \
      macro(DATA              , 0,   77,  0, KEYWORD ("DATA")) \
      macro(DEALLOCATE        , 1,   90,  0, KEYWORD ("DEALLOCATE")) \
      macro(DIMENSION         , 0,   77,  1, KEYWORD ("DIMENSION")) \
      macro(DO                , 1,   77,  0, BY_CODE) \
      macro(DOLABEL           , 1,   77,  0, BY_CODE) \
      macro(ENDASSOCIATE      , 1,    3,  0, KEYWORD ("ENDASSOCIATE")) \
      macro(ENDBLOCK          , 1,    8,  0, KEYWORD ("ENDBLOCK")) \
      macro(ENDBLOCKDATA      , 0,   77,  0, KEYWORD ("ENDBLOCKDATA")) \
      macro(ENDCHANGETEAM     , 1,    8,  0, KEYWORD ("ENDTEAM")) \
      macro(ENDCLASS          , 0,    3,  0, KEYWORD ("ENDCLASS")) \
      macro(ENDCRITICAL       , 1,    8,  0, KEYWORD ("ENDCRITICAL")) \
      macro(ENDDO             , 1,   77,  0, KEYWORD ("ENDDO")) \
      macro(ENDFORALL         , 1,   95,  0, KEYWORD ("ENDFORALL")) \
      macro(ENDFUNCTION       , 0,   77,  0, KEYWORD ("ENDFUNCTION")) \
      macro(ENDINTERFACE      , 0,   90,  0, KEYWORD ("ENDINTERFACE")) \
      macro(ENDMODULE         , 0,   90,  0, KEYWORD ("ENDMODULE")) \
      macro(ENDPROCEDURE      , 0,    8,  0, KEYWORD ("ENDPROCEDURE")) \
      macro(ENDPROGRAM        , 0,   77,  0, KEYWORD ("ENDPROGRAM")) \
      macro(ENDSELECTCASE     , 1,   90,  0, BY_CODE) \
      macro(ENDSELECTRANK     , 1,   18,  0, BY_CODE) \
      macro(ENDSELECTTYPE     , 1,    3,  0, BY_CODE) \
      macro(ENDSUBMODULE      , 0,    8,  0, KEYWORD ("ENDSUBMODULE")) \
      macro(ENDSUBROUTINE     , 0,   77,  0, KEYWORD ("ENDSUBROUTINE")) \
      macro(ENDTYPE           , 0,   90,  0, KEYWORD ("ENDTYPE")) \
      macro(ENDWHERE          , 1,   95,  0, KEYWORD ("ENDWHERE")) \
      macro(ENDFILE           , 1,   77,  0, KEYWORD ("ENDFILE")) \
      macro(ELSEIF            , 1,   77,  0, KEYWORD ("ELSEIF(")) \
      macro(ELSE              , 1,   77,  0, KEYWORD ("ELSE")) \
      macro(ELSEWHERE         , 1,   95,  0, BY_CODE) \
      macro(ENDIF             , 1,   77,  0, KEYWORD ("ENDIF")) \
      macro(ENTRY             , 0,   77,  0, KEYWORD ("ENTRY")) \
      macro(ENDENUM           , 0,    3,  0, KEYWORD ("ENDENUM")) \
      macro(ENUM              , 0,    3,  0, KEYWORD ("ENUM")) \
      macro(ENUMERATOR        , 0,    3,  0, KEYWORD ("ENUMERATOR")) \
      macro(EQUIVALENCE       , 0,   77,  0, KEYWORD ("EQUIVALENCE")) \
      macro(EVENTPOST         , 1,    8,  0, KEYWORD ("EVENTPOST(")) \
      macro(EVENTWAIT         , 1,    8,  0, KEYWORD ("EVENTWAIT(")) \
      macro(ERRORSTOP         , 0,    3,  0, KEYWORD ("ERRORSTOP")) \
      macro(EXIT              , 1,   90,  0, KEYWORD ("EXIT")) \
      macro(EXTERNAL          , 0,   77,  1, KEYWORD ("EXTERNAL")) \
      macro(FAILIMAGE         , 1,   18,  0, WHOLE ("FAILIMAGE")) \
      macro(FINAL             , 0,    3,  0, KEYWORD ("FINAL")) \
      macro(FLUSH             , 1,    3,  0, KEYWORD ("FLUSH")) \
      macro(FORALLCONSTRUCT   , 1,   95,  0, BY_CODE) \
      macro(FORMAT            , 0,   77,  0, KEYWORD ("FORMAT")) \
      macro(FORMTEAM          , 1,    8,  0, KEYWORD ("FORMTEAM")) \
      macro(FUNCTION          , 0,   77,  0, BY_CODE) \
      macro(GENERIC           , 0,    3,  0, KEYWORD ("GENERIC")) \
      macro(GOTO              , 1,   77,  0, BY_CODE) \
      macro(IFTHEN            , 1,   77,  0, BY_CODE) \
      macro(IMPLICITNONE      , 0,   77,  0, KEYWORD ("IMPLICITNONE")) \
      macro(IMPLICIT          , 0,   77,  0, KEYWORD ("IMPLICIT")) \
      macro(IMPORT            , 0,    3,  0, KEYWORD ("IMPORT")) \
      macro(INCLUDE           , 0,   77,  0, KEYWORD ("INCLUDE")) \
      macro(INQUIRE           , 1,   90,  0, KEYWORD ("INQUIRE")) \
      macro(INTENT            , 0,   90,  1, KEYWORD ("INTENT")) \
      macro(INTERFACE         , 0,   90,  0, KEYWORD ("INTERFACE") WHOLE ("ABSTRACTINTERFACE")) \
      macro(INTRINSIC         , 0,   77,  1, KEYWORD ("INTRINSIC")) \
      macro(LOCK              , 1,    8,  0, KEYWORD ("LOCK")) \
      macro(PROCEDURE         , 0,   90,  0, BY_CODE) \
      macro(MODULE            , 0,   90,  0, UNIT ("MODULE")) \
      macro(NAMELIST          , 0,   77,  0, KEYWORD ("NAMELIST")) \
      macro(NULLIFY           , 1,   90,  0, KEYWORD ("NULLIFY")) \
      macro(OPEN              , 1,   77,  0, KEYWORD ("OPEN")) \
      macro(OPTIONAL          , 0,   90,  1, KEYWORD ("OPTIONAL")) \
      macro(PAUSE             , 1,   77,  0, KEYWORD ("PAUSE")) \
      macro(PARAMETER         , 0,   77,  1, KEYWORD ("PARAMETER")) \
      macro(CRAYPOINTER       , 0,   90,  1, BY_CODE) \
      macro(POINTER           , 0,   90,  1, KEYWORD ("POINTER")) \
      macro(PROGRAM           , 0,   77,  0, UNIT ("PROGRAM")) \
      macro(PRINT             , 1,   77,  0, KEYWORD ("PRINT")) \
      macro(PRIVATE           , 0,   90,  1, KEYWORD ("PRIVATE")) \
      macro(PROTECTED         , 0,    3,  1, KEYWORD ("PROTECTED")) \
      macro(PUBLIC            , 0,   90,  1, KEYWORD ("PUBLIC")) \
      macro(SELECTRANKCASE    , 1,   18,  0, KEYWORD ("RANK")) \
      macro(READ              , 1,   77,  0, KEYWORD ("READ")) \
      macro(RETURN            , 1,   77,  0, KEYWORD ("RETURN")) \
      macro(REWIND            , 1,   77,  0, KEYWORD ("REWIND")) \
      macro(SAVE              , 0,   77,  1, KEYWORD ("SAVE")) \
      macro(SELECTCASE        , 1,   90,  0, KEYWORD ("SELECTCASE")) \
      macro(SELECTRANK        , 1,   18,  0, KEYWORD ("SELECTRANK")) \
      macro(SELECTTYPE        , 1,    3,  0, KEYWORD ("SELECTTYPE")) \
      macro(SEQUENCE          , 0,   90,  0, KEYWORD ("SEQUENCE")) \
      macro(STOP              , 1,   77,  0, KEYWORD ("STOP")) \
      macro(SUBMODULE         , 0,    8,  0, UNIT ("SUBMODULE")) \
      macro(SUBROUTINE        , 0,   77,  0, BY_CODE) \
      macro(SYNCALL           , 1,    8,  0, KEYWORD ("SYNCALL")) \
      macro(SYNCIMAGES        , 1,    8,  0, KEYWORD ("SYNCIMAGES")) \
      macro(SYNCMEMORY        , 1,    8,  0, KEYWORD ("SYNCMEMORY")) \
      macro(SYNCTEAM          , 1,    8,  0, KEYWORD ("SYNCTEAM")) \
      macro(TARGET            , 0,   90,  1, KEYWORD ("TARGET")) \
      macro(TYPE              , 0,   90,  0, KEYWORD ("TYPE")) \
      macro(TYPEIS            , 1,    3,  0, KEYWORD ("TYPEIS(")) \
      macro(UNLOCK            , 1,    8,  0, KEYWORD ("UNLOCK")) \
      macro(USE               , 0,   90,  0, KEYWORD ("USE")) \
      macro(VALUE             , 0,    3,  1, KEYWORD ("VALUE")) \
      macro(VOLATILE          , 0,    3,  1, KEYWORD ("VOLATILE")) \
      macro(WAIT              , 1,    3,  0, KEYWORD ("WAIT")) \
      macro(WHERE             , 1,   95,  0, BY_CODE) \
      macro(WHERECONSTRUCT    , 1,   95,  0, BY_CODE) \
      macro(WRITE             , 1,   77,  0, KEYWORD ("WRITE"))


#define macro_enum(t,x,nn,isatt,keywords) \
  FXTRAN_##t,

typedef enum
{
 FXTRAN_NONE,
 FXTRAN_statement_list(macro_enum)
 FXTRAN_LAST
} FXTRAN_stmt_type;

#undef macro_enum

extern const char FXTRAN_stmt_exec[];
extern const int FXTRAN_stmt_std[];
extern const char FXTRAN_stmt_attr[];
extern const char * FXTRAN_stmt_name[];

#define FXTRAN_attr_list(macro) \
  macro(BIND               ,   3 ) \
  macro(PASS               ,   3 ) \
  macro(NOPASS             ,   3 ) \
  macro(EXTENDS            ,   3 ) \
  macro(CONTIGUOUS         ,   3 ) \
  macro(ABSTRACT           ,   3 ) \
  macro(NON_OVERRIDABLE    ,   3 ) \
  macro(KIND               ,   3 ) \
  macro(LEN                ,   3 ) \
  macro(DEFERRED           ,   3 ) 

extern const char * FXTRAN_attr_name[];

#ifdef UNDEF
typedef struct FXTRAN_stmt_dummy_arg_name
{
  struct FXTRAN_stmt_dummy_arg_name * next;
  char * name;
} FXTRAN_stmt_dummy_arg_name;
#endif

typedef struct FXTRAN_stmt_stack_state
{
  FXTRAN_stmt_type type;
  int seen_contains;
  int do_label;
  int nstmt;
  int ntag;     /* number of tags opened with -construct-tag */
  int implicit; /* main program without PROGRAM statement */
#ifdef UNDEF
  FXTRAN_stmt_dummy_arg_name * dumarglst;
#endif
} FXTRAN_stmt_stack_state;

#define FXTRAN_STMT_MAXLEV 1024

typedef struct FXTRAN_stmt_stack
{
  int seen_stmt;
  int broken;
  int lev;
  FXTRAN_stmt_stack_state state[FXTRAN_STMT_MAXLEV];
} FXTRAN_stmt_stack;

void FXTRAN_stmt_stack_init (FXTRAN_stmt_stack *);
FXTRAN_stmt_stack_state * FXTRAN_stmt_stack_curr (FXTRAN_stmt_stack *);
void FXTRAN_stmt_stack_incr (FXTRAN_stmt_stack *, FXTRAN_stmt_type, FXTRAN_xmlctx *);
void FXTRAN_stmt_stack_decr (FXTRAN_stmt_stack *);
void FXTRAN_stmt_stack_break (FXTRAN_stmt_stack *, FXTRAN_xmlctx *);
int FXTRAN_stmt_stack_ok (FXTRAN_stmt_stack *);
int FXTRAN_stmt_in (FXTRAN_stmt_stack *, FXTRAN_stmt_type);


void FXTRAN_stmt (const char *, const FXTRAN_char_info *, FXTRAN_stmt_stack *, FXTRAN_xmlctx *,
                  const FXTRAN_directive_lang *, int);
int FXTRAN_typespec (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *);

#define def_process_list_elt_proto(f) \
static int f (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int kmax, void * data)


int FXTRAN_process_list (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *, const char *, 
		          const char *, int, 
		          int (*)(const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *, int, void *),
			  void * data);

int FXTRAN_actual_args (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *);

void FXTRAN_dump_fc_stmt (const char *, const FXTRAN_char_info *, int, int, 
		          FXTRAN_xmlctx *, FXTRAN_stmt_stack *, int);

void FXTRAN_final_check_stack_empty (FXTRAN_xmlctx *, FXTRAN_stmt_stack *);

void FXTRAN_dump_stmt_list ();

#endif
