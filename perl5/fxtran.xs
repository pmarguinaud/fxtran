#define PERL_NO_GET_CONTEXT
#include "EXTERN.h"
#include "perl.h"
#include "XSUB.h"

#include "ppport.h"

#include "FXTRAN/RUN.h"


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
   
        char * Xml = NULL, * Err = NULL;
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

        FXTRAN_RUN (argc, argv, Text, &Xml, &Err);
 
        if (Err)
          {
            /* croak_sv does not return: copy, then free what fxtran allocated */
            SV * err = sv_2mortal (newSVpv (Err, 0));
            sv_utf8_decode (err); /* The source code is quoted */
            free (Err);
            free (Xml);
            croak_sv (err);
          }
        else
          {
            EXTEND (SP, 1);
            PUSHs (sv_2mortal (newSVpv (Xml, 0)));
            free (Xml);
          }
        
