#define PERL_NO_GET_CONTEXT
#include "EXTERN.h"
#include "perl.h"
#include "XSUB.h"

#include "ppport.h"

#include "FXTRAN/RUN.h"

/* A string of characters, or undef */
static SV * new_string (pTHX_ const char * str)
{
  SV * sv = newSV (0);
  if (str)
    {
      sv_setpv (sv, str);
      sv_utf8_decode (sv); /* The source code is quoted */
    }
  return sv;
}


MODULE = fxtran		PACKAGE = fxtran		

void
run (...)
PPCODE:
        int i;
        int argc = items+1;
        char * argv[items+4];
        if (items < 1)
          croak ("Usage: fxtran::run (option, ..., text)");
        argv[0] = "";
        for (i = 0; i < argc-2; i++)
          argv[i+1] = SvPV_nolen (ST (i));
   
        char * Xml = NULL;
        FXTRAN_error error;
        char * Text = SvPV_nolen (ST (items-1));

        /* A string of characters is held in UTF-8; otherwise it holds bytes, and
           the options tell the encoding */
        argc = items;
        if (SvUTF8 (ST (items-1)))
          {
            argv[argc++] = "-encoding";
            argv[argc++] = "utf-8";
          }
        argv[argc++] = "_.F90";

        FXTRAN_RUN_error (argc, argv, Text, &Xml, &error);
 
        if (error.message)
          {
            /* croak_sv does not return: copy, then free what fxtran allocated */
            HV * hv = newHV ();
            SV * err = sv_2mortal (newRV_noinc ((SV *)hv));

            hv_stores (hv, "file",    new_string (aTHX_ error.file));
            hv_stores (hv, "line",    error.line   > 0 ? newSViv (error.line)   : newSV (0));
            hv_stores (hv, "column",  error.column > 0 ? newSViv (error.column) : newSV (0));
            hv_stores (hv, "message", new_string (aTHX_ error.message));
            hv_stores (hv, "text",    new_string (aTHX_ error.text));
            sv_bless (err, gv_stashpv ("fxtran::error", GV_ADD));

            FXTRAN_error_free (&error);
            free (Xml);
            croak_sv (err);
          }
        else
          {
            EXTEND (SP, 1);
            PUSHs (sv_2mortal (newSVpv (Xml, 0)));
            free (Xml);
          }
        
