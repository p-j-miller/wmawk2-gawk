
/********************************************
init.c
copyright 1991,2014-2016 Michael D. Brennan

This is a source file for mawk, an implementation of
the AWK programming language.

Mawk is distributed without warranty under the terms of
the GNU General Public License, version 3, 2007.

If you import elements of this code into another product,
you agree to not name that product mawk.

This version Peter Miller 23-11-2026 for wmakw2-gawk
Based on init.c from wmawk2 3v0

********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "unicode.h"

#define _VERSION "1v0"
#define GAWK_NAME "gawk" /* name of gawk executable - will search PATH */
#define GAWK_FIXED_ARGS "-b" /* args always supplied to gawk */
#ifdef _WIN32
 #define USE_BINMODE /* if defined allow files to be opened in binary mode rather than text mode */
 #define DEFAULT_BINMODE 1 /* specify default value for BINMODE, 1 means we use it for input setting RS="\r?\n" sothat reads for "DOS" and UNIX format files both still work as previoulsy */
#endif

#define MAXLINE (10*1024) /* should be OK? for max line length its fixed (sorry!) */

/* macro gives a protected version of strcat() - assumes 1st arg is an array of a fixed size */
#define Zstrcat(a,b) {if(strlen(a)+strlen(b)+1>=sizeof(a)) {fprintf(stderr,"Zstrcat: buffer overflow\n"); exit(1);} else strcat((a),(b));}

static bool debug_printf= false; // set to 1 for debugging prints

/* nodes to link file names for multiple
   -f option */

typedef struct pfile {
struct pfile *link ;
char *fname ;
} PFILE ;

PFILE *pfile_list=NULL,*gfile_list=NULL ;
const char *pfile_name=NULL,*gfile_name=NULL;/* name of 1st filename, any more go into pfile_list */

static void  process_cmdline(int,int, char **) ;
static void  set_ARGV(int, char **, int) ;
static void  bad_option(const char *) ;
static void  no_program(void) ;
static void  print_help(void) ;
static void  set_binmode(int);
static void  scan_init(char *f); // called with NULL if filenames found, or pointer to string if program on command line 
void process_file(FILE *fpi,FILE *fpo);

void  print_version(void) ;
int  is_cmdline_assign(char *) ;


const char *progname ;
int interactive_flag = 0 ;
int traditional_flag = 0 ; /* set to 1 by -W traditional */
int posix_repl_scan_flag=0;

char flagsbuf[MAXLINE]; // string to store flags etc

#ifndef	 SET_PROGNAME
#define	 SET_PROGNAME() \
   {char *p = strrchr(argv[0],'/') ;\
    progname = p ? p+1 : argv[0] ; }
#endif

#define errmsg(v,...) fprintf(stderr,__VA_ARGS__)

#ifdef USE_BINMODE
int binmode=DEFAULT_BINMODE;
static void set_binmode(int m)
{binmode=m;
}
#endif

void
initialize(int argc, char** argv)
{

   SET_PROGNAME() ;


   process_cmdline(1,argc, argv) ;// 1st pass of command line - this mainly just deals with the traditional flag

#ifdef USE_BINMODE
   {
      char *p = getenv("WMAWK2BINMODE") ;

      if (p)  set_binmode(atoi(p)) ;
 #ifdef DEFAULT_BINMODE      
      else set_binmode(DEFAULT_BINMODE);// if user has not set from enviroment variable, then use default value from config.h 
 #endif      
   }
#endif


   process_cmdline(2,argc, argv) ;// 2nd pass of command line - this does most of the work 


}

int dump_code_flag ;		 /* if on dump internal code (-Wd) */
int posix_space_flag ;



static void
bad_option(const char* s)
{
   errmsg(0, "not an option: %s", s) ; exit(2) ;
}

static void
no_program(void)
{
   exit(0) ;
}

#define optarg optarg_			/* remove conflict with optarg in <getopt.h> */

/* 1st pass of command line is done very early and basically just looks for traditional flag, 2nd pass does the real work 
   Added Peter Miller for 3v0 as previously setting veriables from the command line was broken 
*/
static void
process_cmdline(int pass, int argc, char** argv)
{
   int i, nextarg ;
   char *optarg ;
   PFILE dummy ;		 /* starts linked list of filenames */
   PFILE *tail = &dummy ;
   flagsbuf[0]=0; // string to store additional flags - initialised to zero length string
   for (i = 1; i < argc && argv[i][0] == '-'; i = nextarg)
   {
      if (argv[i][1] == 0)	/* -  alone */
	      {
		 	if (!pfile_name && pass==2) no_program() ;
		 	break ;		 /* the for loop */
	      }
      /* safe to look at argv[i][2] */

      /* handle two arguments that are now widely supported in most free and open-source software  */
      if (strncmp(argv[i], "--v", 3) == 0 ||
          strncmp(argv[i], "--V", 3) == 0)
	      {
	          /* --version  - done on pass 1 */
		   print_version();
		   /* no return */
	      }

      if (strncmp(argv[i], "--h", 3) == 0 ||
          strncmp(argv[i], "--H", 3) == 0)
	      {
	          /* --help  - done on pass 1 */
		   print_help();
		   /* no return */
	      }

      if (argv[i][2] == 0)
      {
		 if (i == argc - 1 && argv[i][1] != '-')
		 {
		    if (strchr("WFvf", argv[i][1]))
		    {
		       errmsg(0, "option %s lacks argument", argv[i]) ;
		       exit(2) ;
		    }
		    bad_option(argv[i]) ;
		 }
	
		 optarg = argv[i + 1] ;
		 nextarg = i + 2 ;
      }
      else  /* argument glued to option */
      {
		 optarg = &argv[i][2] ;
		 nextarg = i + 1 ;
      }

      switch (argv[i][1])
      {
	 case 'W':

	    if (optarg[0] >= 'a' && optarg[0] <= 'z')
	       optarg[0] += 'A' - 'a' ;
	    if (optarg[0] == 'V')  print_version() ;
	    if (optarg[0] == 'H')  print_help() ;
	    else if (pass==2 && optarg[0] == 'D')
	    {
	       dump_code_flag = 1 ;
	    }
	    else if (optarg[0] == 'S')
	    {
	       /* obsolete, silently ignore */
	    }
#ifdef USE_BINMODE
	    else if (pass==2 && optarg[0] == 'B')
	    {
	       char *p = strchr(optarg, '=') ;
	       int x = p ? atoi(p + 1) : 0 ;
	       set_binmode(x) ;
	    }
#endif
	    else if (pass==2 && optarg[0] == 'P')
	    {
	       posix_space_flag = 1 ;
	       posix_repl_scan_flag = 1 ;
	    }
	    else if (optarg[0] == 'E')
	    {  if(pass==1) goto no_more_opts ;
	       if ( pfile_name )
	       {
			  errmsg(0, "-W exec is incompatible with -f") ;
			  exit(2) ;
	       }
	       else if ( nextarg == argc ) no_program() ;

	       pfile_name = argv[nextarg] ;
	       i = nextarg + 1 ;
	       goto no_more_opts ;
	    }
	    else if (pass==2 && optarg[0] == 'I')
	    {
	       interactive_flag = 1 ;
	       setbuf(stdout,(char*)0) ;
	    }
	    else if (optarg[0] == 'T') /* added 15-9-2024 PJM */
	    {  
	       traditional_flag = 1 ; // must do this in pass 1
	    }	    
	    else if(pass==2) errmsg(0, "unknown option: -W %s", optarg) ;


	    break ;

	 case 'v': // -v var=value
	 	if(pass==2)
	 		{
		     if (!is_cmdline_assign(optarg))
			    {
			       errmsg(0, "improper assignment: -v %s", optarg) ;
			       exit(2) ;
			    }
			 // setting BINMODE is a special case   
			 char *cp1=NULL;
			 char *token="BINMODE=";
			 cp1=strstr(optarg,token );
			 if(cp1==optarg)
			 	{// found token at start of string
				 set_binmode(atoi(optarg+strlen(token)));
			 	}
			 else // normal case, just collect arg and pass it over to gawk unchanged
			 	snprintf(flagsbuf,MAXLINE,"-v %s ",optarg);
			}			    
	    break ;

	 case 'F':
	    if(pass==2) 
			{// -F value - sets FS 
			 snprintf(flagsbuf,MAXLINE,"-F %s ",optarg);
	    	}
	    break ;

	 case '-':
	    if (pass==2 && argv[i][2] != 0)  bad_option(argv[i]) ;
	    i++ ;
	    goto no_more_opts ;

	 case 'f':
	    /* first file goes in pfile_name ; any more go
	       on a list */
	    if(pass==2)
	    	{
		     if (!pfile_name)  pfile_name = optarg ;
		     else
		    	{
		       	 tail = tail->link = malloc(sizeof(PFILE)) ;
		       	 tail->fname = optarg ;
		    	}
		    }
	    break ;

	 default:
	    if(pass==2) bad_option(argv[i]) ;
      }
   }

 no_more_opts:
   if(pass==1) return;
#if 0 /* up to 2.5 initialisation was done here - but that meant setting variables from command line was broken */
   /* now do initialisations that may have been impacted by command line arguments - in particular -W traditional */
   bi_vars_init() ;		 /* load the builtin variables */
   bi_funct_init() ;		 /* load the builtin functions */
   kw_init() ;			 /* load the keywords */
   field_init() ;
#endif   
   tail->link = (PFILE *) 0 ;
   pfile_list = dummy.link ;

   if (pfile_name)
   {
      set_ARGV(argc, argv, i) ;
      scan_init((char *) 0) ;
   }
   else	 /* program on command line */
   {
      if (i == argc)  no_program() ;
      set_ARGV(argc, argv, i + 1) ;

#if  MSDOS && ! HAVE_REARGV	/* reversed quotes */
      {
	 char *p ;

	 for (p = argv[i]; *p; p++)
	    if (*p == '\'')  *p = '\"' ;
      }
#endif
      scan_init(argv[i]) ;
/* #endif  */
   }
}

char argbuf[MAXLINE]; // string to store additional args (input files etc )

static void
set_ARGV(int argc, char** argv, int i)
   	 /* save remaining commands line args for later */
{
 argbuf[0]=0; // make sure its null terminated
 for(;i < argc; i++)
 	{Zstrcat(argbuf," "); // space between args
	 Zstrcat(argbuf,argv[i]);
	}
}



/*   HELP  */

/* to change this
   edit help.txt
   run $ mawk -f help.awk help.txt > out
   with an editor put out into help[]
*/

static const char* const help[] = {
"Usage:",
"\twmawk2-gawk [--help]",
"\twmawk2-gawk [--version]",
"\twmawk2-gawk [-W option] [-F value] [-v var=value] [--] 'program text' file(s)",
"\twmawk2-gawk [-W option] [-F value] [-v var=value] [-f program-file] [--] file(s)",
"",
"Generic options:",
"",
"\t--help         displays this help message and exits 0.",
"",
"\t--version      displays wmawk2 version and exits 0.",
"",
"Normal awk-implementation options:",
"",
"\t-F value       sets the field separator, FS, to value.",
"",
"\t-f file        program text is read from file instead of from the",
"\t               command line.  Multiple -f options are allowed.",
"",
"\t-v var=value   assigns value to program variable var.",
"",
"\t--             indicates the unambiguous end of options.",
"",
"The above options are available with any IEEE 1003 POSIX-compatible",
"implementation of AWK.  wmawk2-specific options are prefaced with -W.",
"",
"\t-W dump        writes an assembler-like listing of the internal",
"\t               representation of the program to stdout and exits 0 (on",
"\t               successful compilation).",
"",
"\t-W exec file   program text is read from file and this is the last",
"\t               option.  It is useful on systems that support the",
"\t               #! \"magic number\" convention for executable scripts.",
"",
"\t-W help        displays this help message and exits 0.",
"",
"\t-W interactive sets unbuffered writes to stdout and line buffered reads",
"\t               from stdin.  Records from stdin are lines regardless of",
"\t               the value of RS.",
"",
"\t-W posix       forces wmawk2 not to consider '\\n' to be space and \\\\",
"\t               is always \\ on the second scan of a replacement string.",
"",
"\t-W traditional disables new functions added to original wmawk2, e.g. systime().",
"",
"\t-W binmode=n   sets BINMODE to n, 0 gives text mode for i/o,",
"\t               1 binary in/text out, 2 text in/binary out, 3=binary i/o - see manual for more details",
"",
"",
"\t-W version     displays wmawk2 version and exits 0.",
"",
"Just the first letter for each option is enough.  For example, -Wv, -W v ",
"and --v are equivalent to -W version or --version.",
0 } ;

static void
print_help()
{
    int i = 0 ;
    while(help[i]) {
        printf("%s\n", help[i]) ;
	i++ ;
    }
    exit(0) ;
}

void  print_version(void) 
{printf("wmawk2-gawk version %s - executable created at %s on %s\n",_VERSION,__TIME__,__DATE__);
 printf("(C) Peter Miller 2026\nWill run gawk version:\n");
 system("gawk --version"); // also get gawk version
 exit(0);
}

int is_cmdline_assign(char* s) /* deal with command line assign var=value returns 1 if valid, 0 if invalid */
{
 return 1;// assume its valid
}

char clinefile[L_tmpnam],gawkfile[L_tmpnam];/* file to put program into if its supplied on the command line, and output file for processed awk scripts */

char linebuf[MAXLINE];
 
static void  scan_init(char *f) // called with NULL if filenames found, or pointer to string if program on command line 
{if(f)
	{if(debug_printf) printf("program on command line = \"%s\"\n",f);
	 tmpnam(clinefile);
	 FILE *fp;
	 fp=fopen(clinefile,"w");
	 if(fp==NULL) 
	 	{fprintf(stderr,"Error cannot open file %s for writing\n",clinefile);
	 	 exit(1);
	 	}
	 fprintf(fp,"%s\n",f); // write program to file
	 fclose(fp);
	 pfile_name=clinefile; // save filename for processing below
	}
 // we now hopefuly have a program filename to process
 if(pfile_name==NULL)
	{fprintf(stderr,"No filenames found\n");
	 exit(1);
	}
 tmpnam(gawkfile);// file to hold converted scripts
 FILE *fpi,*fpo;
 fpo=fopen(gawkfile,"w");
 if(fpo==NULL) 
 	{fprintf(stderr,"Error cannot open file %s for writing\n",gawkfile);
 	 exit(1);
 	}
	
 int i=1;
 // process all files
 while(pfile_name!=NULL)
 	{if(debug_printf) printf("File %d=\"%s\"\n",i++,pfile_name);
	 fpi=fopen(pfile_name,"r");
	 if(fpi==NULL) 
	 	{fprintf(stderr,"Error cannot open file %s for reading\n",pfile_name);
	 	 if(f) remove(clinefile); // remove tmp file if it was created
	 	 fclose(fpo);
	 	 remove(gawkfile);// remove 2nd tmp file
	 	 exit(1);
	 	} 
	 process_file(fpi,fpo); // actually do conversion  
	 fclose(fpi); // finished with input file	 
 	 if(pfile_list==NULL) break;// stop if end of linked list of extra filenames
 	 pfile_name=pfile_list->fname;// get next filename
 	 pfile_list=pfile_list->link;
 	}
 fclose(fpo); // finished with output file
 if(f) remove(clinefile); // remove tmp file used for scripts on command line if it was created
 if(dump_code_flag)
 	{// -Wd has no gawk equivalent
 	 fprintf(stderr,"Error: -Wd [dump assembler version of program] not supported by gawk\n");
 	}
 else
 	{
	 // can now use linebuf to build up a command line for system command
	 char binmode_str[100];
	 int change=((binmode & 4) == 0);// same as wmawk2 set_binmode()
	 snprintf(binmode_str,sizeof(binmode_str),"-v BINMODE=%d ",binmode&3);// only 0-3 can be set this way
	 Zstrcat(flagsbuf,binmode_str);
	 snprintf(binmode_str,sizeof(binmode_str),"-v RS=\"%s\" ",(change && (binmode & 1)) ? "\\r?\\n" : "\\n");
	 Zstrcat(flagsbuf,binmode_str);
	 snprintf(binmode_str,sizeof(binmode_str),"-v ORS=\"%s\" ",(change && (binmode & 2)) ? "\\r\\n" : "\\n");
	 Zstrcat(flagsbuf,binmode_str);
	 if(traditional_flag)
	 	Zstrcat(flagsbuf,"-W traditional ") ; // traditional mode - all extensions disabled
	 /* stop gcc warning - note that snprintf means array size is limited, so the worse case here is that we will get a truncated command line which is trapped already - but arrays are big so very unlikely 
	  	D:\dev-cpp-files\wmawk2-gawk\init.c	In function 'scan_init':
		497	42	D:\dev-cpp-files\wmawk2-gawk\init.c	[Warning] '%s' directive output may be truncated writing up to 10239 bytes into a region of size 10232 [-Wformat-truncation=]
		497	10	D:\dev-cpp-files\wmawk2-gawk\init.c	[Note] 'snprintf' output between 14 and 20751 bytes into a destination of size 10240
	 */
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wformat-truncation="
	 int nchrs=snprintf(linebuf,MAXLINE,"%s %s %s -f %s %s",GAWK_NAME,GAWK_FIXED_ARGS,flagsbuf,gawkfile,argbuf);
 #pragma GCC diagnostic pop	 
 	 if(nchrs>=MAXLINE-1)
 	 	{fprintf(stderr," Error: gawk command line overflow - command line truncated to %d characters\n",nchrs);
 	 	}
 	 else
 	 	{// run gawk
	 	 if(debug_printf) printf(" About to execute \"%s\"\n",linebuf);
	 	 system(linebuf); // actually execute file
	 	}
	}
 remove(gawkfile);// remove 2nd tmp file
}

/* do required conversion on wmawk2 script to make it OK for gawk
   Note we want to change systime(expr) to systime() [ assuming expr has no side effects ]
   to do this we need to make sure this is a function call rather than text inside a regex or string
   Regex is /..../ where \/ is special
   string is "..." where \" is special
   We also need to keep track of the level of brackets when processing the expression (and the expression might contain strings and regex's)
   
    "BEGIN{if(\"systime(12)\" ~ /systime(.*)/) print \"systime(/sss/)\"}"  => should print systime(/sss/)
    "BEGIN{print systime(/sss/)}" => should print time
    "BEGIN{print systime(\"zzz\")}" => should print time
    "BEGIN{print systime(cos())}" => should print time
    "BEGIN{print systime()}" => should print time
    
    Note systime(systime()) gets converted to systime() as well which is sensible
*/

void process_file(FILE *fpi,FILE *fpo)
{char *s;
 while(1)
 	{s=fgets(linebuf,MAXLINE,fpi);// leaves \n on end of line if it was present originally
 	 if(s==NULL) return; // all done
	  // process line
 	  char *cp=linebuf,*cp1;
 	  char *token="systime(";/* change systime(expression) => systime() - note expression may include () , ".." and \x but must terminate on the same line as it started */
#if 1 /* full conversion - process 1 character at a time so we can keep track if we are in a regex or string */
	  int nos_br=0;// count ('s after systime
 	  bool indquote=false;/* inside "..." , note awk does not have '.' type quotes */	
	  bool inregex=false;/* inside /.../  */ 
	  bool sarg=false; /* processing arg after systime  i.e. (...) */ 
	  cp1=cp;
	  while(*cp1)
	  	{if(*cp1=='\\') {cp1++;} // need to skip \ and following character, deals with "...\"..."
	  	 else if(indquote) {if(*cp1=='"') {indquote=false;}}// end of ".."
		 else if(*cp1=='"') {indquote=true;}// start of "..
	  	 else if(inregex) {if(*cp1=='/') inregex=false;}// end of ".."
		 else if(*cp1=='/') {inregex=true;}// start of "..		 
		 else if(!sarg && strstr(cp1,token )==cp1) 
		 	{nos_br=1;/* token ends with "(" */ 
		 	 fprintf(fpo,"%.*s%s",(int)(cp1-cp),cp,token);/* line up to token, then token */
		 	 // fprintf(stderr,"%.*s%s",(int)(cp1-cp),cp,token);
		 	 cp1+=strlen(token);// move over token 
		 	 cp=cp1;// we have printed to here
		 	 cp1--; // -1 as we always cp1++
		 	 sarg=true;
		 	}
		 else if(sarg && *cp1=='(') {nos_br++; } // another bracket while processing systime(...
		 else if(sarg && *cp1==')') 
		 	{nos_br--; 
			 if(nos_br==0) {sarg=false;cp=cp1;}// we have found the end of the args - we need ) in buffer to be printed, but rest of chars are skipped
			}
			
		 if(*cp1) cp1++; // make sure we keep moving forward at least 1 character
		}
	  if(cp!=cp1) 
	  	{fprintf(fpo,"%.*s",(int)(cp1-cp),cp);/* end of line */
	  	 // fprintf(stderr,"%.*s",(int)(cp1-cp),cp);
	  	}
#else 	/* this ignores regex's, and assumes any "systime(" are function calls (even if they are in a regex or string) - but is good enough for the test programs */ 
 	  // e.g ..\..\wmawk2-gawk\wmawk2-gawk "BEGIN{print systime(cos(1)),systime(\")\"),systime(\".\\\".\")}" 
 	  while((cp1=strstr(cp,token ))!=NULL)
 	  	{// found token 
 	  	 fprintf(fpo,"%.*s%s",cp1-cp,cp,token);/* line up to token, then token */
 	  	 cp1+=strlen(token);
 	  	 int nos_br=1;// already have one "("
 	  	 bool indquote=false;/* inside "..." , note awk does not have '.' type quotes */
 	  	 while(*cp1 && *cp1!='\n'&& nos_br>0) 
			{if(*cp1=='\\') cp1++; // need to skip \ and following character [ by ++cp1 later ], deals with "...\"..."
			 else if(indquote) {if(*cp1=='"') indquote=false;}// end of ".."
			 else if(*cp1=='"') indquote=true;// start of "..
			 else if(*cp1=='(') nos_br++;// start of (...
			 else if(*cp1==')') nos_br--;// end of (...)
			 if(nos_br>0 && *cp1 && *cp1!='\n') ++cp1;/* skip chars between brackets (unless at end of line or we have final ) */
			}
 	  	 // we leave ")" (& \n) as we want that in output
 	  	 // if the above parses the line incorrectly then we would expect gawk to flag the error - normally is systime(1) or systime(2) which is simple to parse! 
 	  	 cp=cp1;// ready to carry on 
 	  	}
	  // write rest of line to output file
	  fputs(cp,fpo); 	  	
#endif 	  	 
	}
}