/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : program units, interfaces, USE and IMPORT */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"

def_extra_proto (INTERFACE)
{
  int k;
  if (zstrcmp ("ABSTRACT", t))
    {
      XST (_T(_S(ATTRIBUTE)));
      XST (_T(_S(ATTRIBUTE) H _S(NAME)));
      XAD(8);
      XET ();
      XET ();
      XSP ();
    }

  XAD(9);

  if (t[0])
    {
      XST (_T(_S(GENERIC)) H _T(_S(SPEC)));
      k = FXTRAN_generic_spec (t, ci, ctx);
      XAD(k);
      XET ();
    }
}

def_extra_proto (ENDINTERFACE)
{
  int k;

  XAD(12);

  if (t[0])
    {
      XST (_T(_S(NAME)));
      k = FXTRAN_generic_spec (t, ci, ctx);
      XAD(k);
      XET ();
    }
}


static void suffix (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, 
		    int func, FXTRAN_stmt_stack * stack)
{

  while (t[0])
    {
      if (zstrcmp ("BIND(C)", t))
        {
          FXTRAN_xml_word_tag (_T(_S(BIND) H _S(SPEC)), ci->offset, ci->offset+7, ctx);
          XAD(7);
        }
      else if (zstrcmp ("BIND(C,NAME=", t))
        {
          int k;
          XST (_T(_S(BIND) H _S(SPEC)));
	  XAD(12);
          k = FXTRAN_str_at_level (t, ci, ")", 0);
          FXTRAN_expr (t, ci, k-1, ctx);
          XAD(k);
          XET ();
        }
     else if (func && zstrcmp ("RESULT(", t))
       {
          int k;
          XST (_T(_S(RESULT) H _S(SPEC)));
	  XAD(7);
          if ((k = FXTRAN_str_at_level (t, ci, ")", 0)))
            {
	      XNT (_T(_S(NAME)), k-1);
	      XAD(k);
	    }
	  else
            {
              FXTRAN_THROW ("Missing closing `)'");
            }
          XET ();
       }
     else
       {
         FXTRAN_THROW ("Unexpected suffix : `%s'\n", t);
       }
    }
}

def_extra_proto (FUNCTION)
{
  int k2;
  int k3;
  const char * prefix[] = { "MODULE", "RECURSIVE", "NON_RECURSIVE", "IMPURE", "PURE", "ELEMENTAL", NULL };
  int seen_ts = 0;
  int seen_prefix = 0;
  int seen_attr = 0;

 
#define skip_comma \
  do {               \
    if (t[0] == ',') \
      {              \
        XAD(1);       \
      }              \
  } while (0)

  while (1)
    {
      int k;
      int i;
      int ad = 0;
      for (i = 0; prefix[i]; i++)
        if (zstrcmp (prefix[i], t))
          {
            int len = strlen (prefix[i]);
	    FXTRAN_xml_word_tag (_T(_S(PREFIX)), ci->offset, ci[len-1].offset+1, ctx);
	    XAD(len);
	    ad++;
	    prefix[i] = "!";
            seen_prefix++;
          }
      if (!seen_ts && (k = FXTRAN_typespec (t, ci, ctx)))
        {
          seen_ts = 1;
	  XAD(k);
	  ad++;
	  skip_comma;
        }

      if (zstrcmp ("FUNCTION", t))
        break;

      if (ad == 0)
        {
          if ((k = FXTRAN_attr0 (t, ci, ctx, NULL)))
            {
              XAD(k);
	      skip_comma;
              seen_attr++;
            }
	  else
            break;
	}
    }
#undef skip_comma

  if (seen_prefix || seen_ts || seen_attr)
    XSP ();

  k2 = stmt_unit_name (t, ci, "FUNCTION", _T(_S(FUNCTION) H _S(NAME)), ctx);
  XAD(k2);
  k3 = stmt_unit_dummy_args (t, ci, ctx, stack);
  XAD(k3);

  suffix (t, ci, ctx, 1, stack);
}

def_extra_proto (BLOCKDATA)
{
  if (t[9])
    stmt_unit_name (t, ci, "BLOCKDATA", _T(_S(BLOCK) H _S(DATA) H _S(NAME)), ctx);
}

def_extra_proto (SUBMODULE)
{
  int k;

  XAD (9);

  if (t[0] != '(')
    FXTRAN_THROW ("Malformed SUBMODULE statement");

  XAD (1);

  k = FXTRAN_eat_word (t);
  XST (_T(_S(PARENT) H _S(IDENTIFIER)));
  XNT (_T(_S(ANCESTOR) H _S(MODULE) H _S(NAME)), k);
  XAD (k); 

  if (t[0] == ':')
    {
      XAD (1);
      k = FXTRAN_eat_word (t);
      XNT (_T(_S(PARENT) H _S(MODULE) H _S(NAME)), k);
      XAD (k); 
    }

  XET ();

  if (t[0] != ')')
    FXTRAN_THROW ("Malformed SUBMODULE statement");
  XAD (1);

  k = FXTRAN_eat_word (t);

  XNT (_T(_S(SUBMODULE) H _S(MODULE) H _S(NAME)), k);
}

#define def_simple_unit(T) \
def_extra_proto (T)                                        \
{                                                          \
  stmt_unit_name (t, ci, #T, _T(_S(T) H _S(NAME)), ctx);   \
}

def_simple_unit(MODULE);
def_simple_unit(PROGRAM);

#undef def_simple_unit

#define def_simple_endunit(T) \
def_extra_proto (END##T)                                         \
{                                                                \
  stmt_endunit_name (t, ci, "END"#T, _T(_S(T) H _S(NAME)), ctx); \
}

def_simple_endunit(PROGRAM);
def_simple_endunit(SUBMODULE);
def_simple_endunit(MODULE);
def_simple_endunit(FUNCTION);
def_simple_endunit(SUBROUTINE);
def_simple_endunit(PROCEDURE);

def_extra_proto (ENDBLOCKDATA)
{
  stmt_endunit_name (t, ci, "ENDBLOCKDATA", _T(_S(BLOCK) H _S(DATA) H _S(NAME)), ctx); 
}

#undef def_simple_endunit

def_extra_proto (USE)
{
  int k;

  XAD(3);

  if (t[0] == ',')
    {
      XAD(1);
      k = FXTRAN_eat_word (t);
      XST (_T(_S(MODULE) H _S(NATURE)));
      XAD(k);
      XET ();
    }

  skip_dc ();

  k = FXTRAN_eat_word (t);

  XST (_T(_S(MODULE) H _S(NAME)));
  XNT (_T(_S(NAME)), k);
  XAD(k);
  XET ();

   
  if (t[0] == 0)
    return;

  if (t[0] == ',')
    XAD(1);


  if (zstrcmp ("ONLY:", t))
    XAD(5);

  XST (_T(_S(RENAME) H _S(LIST)));

  while (t[0])
    {
      int first = 1;
      XST (_T(_S(RENAME)));
      XST (_T(_S(USE) H _S(NAME)));
again:

      k = FXTRAN_generic_spec (t, ci, ctx);
      XAD(k);

      XET ();

      if (zstrcmp ("=>", t) && first)
        {
          first = 0;
	  XAD(2);
          XST (_T(_S(NAME)));
          goto again;
	}

      XET ();
      if (t[0] == ',')
        XAD(1);
      else
        break;
    }

  XET ();
}


def_extra_proto (ENTRY)
{
  int k = stmt_unit_name (t, ci, "ENTRY", _T(_S(ENTRY) H _S(NAME)), ctx);
  XAD(k);

  k = stmt_unit_dummy_args (t, ci, ctx, stack);
  XAD(k);
    
  suffix (t, ci, ctx, 1, stack);
}

def_extra_proto (SUBROUTINE)
{
  int seen_prefix = 0;
  int k2;
  int k3;
  const char * prefix[] = { "MODULE", "RECURSIVE", "NON_RECURSIVE", "IMPURE", "PURE", "ELEMENTAL", NULL };

  while (1)
    {
      int i;
      int ad = 0;

      for (i = 0; prefix[i]; i++)
        if (zstrcmp (prefix[i], t))
          {
            int len = strlen (prefix[i]);
            FXTRAN_xml_word_tag (_T(_S(PREFIX)), ci[0].offset, ci[len-1].offset+1, ctx);
	    XAD(len);
	    ad++;
	    prefix[i] = "!";
            seen_prefix++;
          }

      if (zstrcmp ("SUBROUTINE", t))
        break;

      if (ad == 0)
        break;

    }

  if (seen_prefix)
    XSP ();

  k2 = stmt_unit_name (t, ci, "SUBROUTINE", _T(_S(SUBROUTINE) H _S(NAME)), ctx);
  XAD(k2);
  k3 = stmt_unit_dummy_args (t, ci, ctx, stack);
  XAD(k3);

  suffix (t, ci, ctx, 0, stack);
}

def_process_list_elt_proto (module_procedure_rename)
{
  int k = FXTRAN_eat_word (t);

  XST (_T (_S (RENAME)));
  XNT (_T(_S (USE) H _S(NAME)), k);
  XAD(k);
  
  if (zstrcmp ("=>", t))
    {
      XAD(2);
      k = FXTRAN_eat_word (t);
      XNT (_T(_S (NAME)), k);
    }

  XET ();

  return 1;
}

def_process_list_elt_proto (module_procedure_name)
{
  int k = FXTRAN_eat_word (t);

  XNT (_T(_S(NAME)), k);
  XAD(k);
  
  return 1;
}

def_extra_proto (PROCEDURE)
{
  int k;
  int module;
  int cont = seen_contains (stack);
  int type = FXTRAN_stmt_in (stack, FXTRAN_TYPE) 
          || FXTRAN_stmt_in (stack, FXTRAN_CLASS);

  if (zstrcmp ("MODULEPROCEDURE", t))
    {
      XAD(15);
      if (cont)
        module = 0;
      else
        module = 1;
    }
  else if (zstrcmp ("PROCEDURE", t))
    {
      XAD(9);
      module = 0;
    }
  else
    {
      FXTRAN_THROW ("Expected `MODULEPROCEDURE' or `PROCEDURE'"); 
    }


  while (t[0] == ',')
    {
      XAD(1);
      k = FXTRAN_attr (t, ci, ctx);
      XAD(k);
    }

  skip_dc ();

  k = strlen (t);

  FXTRAN_process_list (t, ci, ctx, ",",
                      module 
                      ? _T(_S(MODULE) H _S(PROCEDURE) H _S(NAME) H _S(LIST)) 
	              : _T(_S(PROCEDURE) H _S(NAME) H _S(LIST)), 
		      k, 
                      type ? module_procedure_rename : module_procedure_name, 
                      NULL);

}

def_process_list_elt_proto (import_name)
{
  XNT (_T(_S(NAME)), kmax);
  return 1;
}

def_extra_proto (IMPORT)
{
  int k;
  XAD(6);

  if (t[0] == 0)
    return;

  /* Fortran 2018 : IMPORT, ONLY : list, IMPORT, NONE and IMPORT, ALL */
  if (t[0] == ',')
    {
      XAD(1);
      if (zstrcmp ("ONLY:", t))
        XAD(5);
      else if ((strcmp ("NONE", t) == 0) || (strcmp ("ALL", t) == 0))
        return;
      else
        FXTRAN_THROW ("Expected `ONLY:', `NONE' or `ALL'");
    }
  else
    {
      skip_dc ();
    }

  k = strlen (t);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(IMPORT) H _S(NAME) H _S(LIST)), 
		       k, import_name, NULL);

}

def_extra_proto (INCLUDE)
{
  int k;
  XAD(7);
  k = strlen (t);
  FXTRAN_xml_word_tag (_T(_S(FILENAME)), 
		       ci->offset, ci[k-1].offset+1, ctx);

}

def_stmt_empty (CONTAINS)
