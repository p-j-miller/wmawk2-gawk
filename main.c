#include <stdio.h>
#include <stdlib.h>

/* 
	mawk2-gawk
	==========
  Takes the same command line as wmawk2, converts arguments to a format that is valid for gawk and then runs gawk.
  Most of this involves changing command line flags, but the awk script is also changed so systime(expression) is changed to systime().
  This systime conversion assumes the expression is all on one line
  BINMODE is made to work in the same way as wmawk2 (with the same default) - including using it being set via the enviroment varriable WMAWK2BINMODE
  Its main function is to allow the test programs run by wmawk2test.bat to be run using gawk (use wmawk2test -d ..\..\wmawk2-gawk\wmawk2-gawk )
  
  Written by Peter Miller 23-11-2026
*/
#if defined(__MINGW64__) || defined(__MINGW32__)
int _dowildcard =-1;  /* for MINGW runtime - force command line expansion as this is not done by the windows cmd.exe shell. */
#endif

char **umain_environ ;/* used by load_environ() in init.c, set by umain() in this file */

extern void initialize(int argc, char** argv);// in init.c

int
 umain(int argc, char **argv,char **envp) 
{ umain_environ=envp;/* make environment variables global */
 
   initialize(argc, argv) ;

   return 0 ;
}

