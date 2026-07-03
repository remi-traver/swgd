
/* Dump the muds helpfiles into a manageable web directory for online viewing.
 * The concept is simple, all the helpfiles are linked, and therefore you can redump
 * the current helpfiles from the mud into a database. Its a fairly simple idea. Some
 * concepts have been taken from the webwho.c snippet available for download.
 * Due to very little changing, instead of being an automatic procedure, the command
 * must be used to update the webfiles. Please note that this module was designed to
 * strip all background characters ^, as well as use the & as the foreground color.
 * Update to your hearts content.
 * -Lajos
 */

#if defined(macintosh)
#include <types.h>
#else
#include <sys/types.h>
#endif
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <malloc.h>
#include "mud.h"

#if !defined(macintosh)
extern  int     _filbuf         args( (FILE *) );
#endif

extern int html_colour args (( char type, char *string ));
extern void html_colourconv args (( char *buffer, const char *txt, CHAR_DATA *ch ));
/* These functions are modified versions from the webwho snippet available for download.
 * If you do not have this function it has been included in the webcolor.c file for
 * convenience.
 * -Lajos
 */
void fix_linebreaks     args(( char *buffer, const char *txt) ); 
void fix_amperstands    args(( char *buffer, const char *txt) );

void do_makehelp( CHAR_DATA *ch, char *argument )
{
   FILE *fp;
   HELP_DATA *pHelp;
   char buf[MAX_INPUT_LENGTH];
   char buf2[MAX_STRING_LENGTH];
   char buf3[MAX_STRING_LENGTH*2];

   char keyword[MAX_STRING_LENGTH];

   sh_int number = 0; /* Which helpfile we're on, allows me to link up the helpfiles by a number. */
   fclose(fpReserve);

   if ( (fp = fopen("../../../public_html/helps/index.html", "w") ) == NULL)
   {
      bug("helps: fopen", 0);
      perror( "index.html");
      fpReserve = fopen( NULL_FILE, "r" );
      return;
   }
   else
   {
      fprintf(fp, "<!DOCTYPE html>\n");
      fprintf(fp, "<html>\n");
      fprintf(fp, "\t<head>\n");
      fprintf(fp, "\t\t<title>");
      fprintf(fp, "\t\t\tStar Wars Galactic Dominion Helpfile Database");
      fprintf(fp, "\t\t</title>\n");
      fprintf(fp, "\t\t<meta name=\"generator\" content=\"Star Wars Galactic Dominion\" />\n");
      fprintf(fp, "\t\t<meta charset=\"UTF-8\" />\n");     
      fprintf(fp, "\t\t<link href=\"../swgd_styles.css\" type=\"text/css\" rel=\"stylesheet\" />\n" );
      fprintf(fp, "\t</head>\n");
      fprintf(fp, "\t<body>\n");

      /* Header */
      fprintf(fp, "\t\t<header><!-- Put in the banner -->\n" );
      fprintf(fp, "\t\t\t<img src=\"../images/banner.gif\" usemap=\"#banner\" alt=\"Star Wars Galactic Dominion Banner\" />\n" );
      fprintf(fp, "\t\t\t<map name=\"banner\">\n");
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"38,46,72,60\" href=\"../index.html\" alt=\"MOTD\" />\n" );
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"76,46,124,60\" href=\"../policy.html\" alt=\"Policy\" />\n" );
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"128,46,198,60\" href=\"../helps/index.html\" alt=\"Helpfiles\" />\n");
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"202,46,284,60\" href=\"../downloads.html\" alt=\"Downloads\" />\n");
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"288,46,360,60\" href=\"../snippets.html\" alt=\"Snippets\" />\n" );
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"364,46,410,60\" href=\"../online.html\" alt=\"Online Now\" />\n" );
      fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"414,46,450,60\" href=\"../links.html\" alt=\"Links\" /> \n" );
      fprintf(fp, "\t\t\t</map>\n" );
      fprintf(fp, "\t\t</header>\n\n");
      /* Navbar */
 
      fprintf(fp, "\t\t<nav> <!--Setup Navigation Bar -->\n" );
      fprintf(fp, "\t\t\t<ul>\n" );
      fprintf(fp, "\t\t\t<li><a href=\"../index.html\">MOTD</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../policy.html\">Policy</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../helps/index.html\">Helpfiles</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../downloads.html\">Downloads</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../snippets.html\">Snippets</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../online.html\">Online Now</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"../links.html\">Links</a></li>\n");
      fprintf(fp, "\t\t\t<li><a href=\"http://www.mudconnect.com/cgi-bin/vote_rank.cgi?mud=Star+Wars+Galactic+Dominion\" target=\"_blank\">\n");
      fprintf(fp, "\t\t\t<img src=\"http://www.mudconnect.com/cgi-bin/get_rank_button.cgi?mud=Star+Wars+Galactic+Dominion\" alt=\"Vote for Our Mud on TMC!\" /></a></li> \n");
      fprintf(fp, "\t\t\t</ul>\n" );
      fprintf(fp, "\t\t</nav> \n");
      /* Footer */
      fprintf(fp, "\t\t<footer><!-- Setup footer -->\n" );
      fprintf(fp, "\t\t\t<address class=\"telnet\">\n" );
      fprintf(fp, "\t\t\t\t<a href=\"telnet://swgd.genesismuds.com:2400\">telnet://swgd.genesismuds.com:2400</a>\n" );
      fprintf(fp, "\t\t\t</address>\n" );
      fprintf(fp, "\t\t</footer>\n" );

      fprintf(fp, "\t\t<section>\n" );
      fprintf(fp, "\t\t\t<article class=\"imperial\" id=\"terminal\">\n" );
            
      fprintf(fp, "\t\t\t\t<h1>Star Wars Galactic Dominion Helpfiles</h1>");
      fprintf(fp, "\t\t\t\t<hr />\n");
      fprintf(fp, "\t\t\t\t<table>\n");
      fprintf(fp, "\t\t\t\t<tr><td class=\"level\">Level</td><td>Keyword</td></tr>\n");

      /* Create a sample table page to link up the helpfiles to. */
      for ( pHelp = first_help; pHelp; pHelp = pHelp->next )
      {
         if( pHelp->level > LEVEL_AVATAR ) /* To keep immortal only helpfiles from the database */
            continue;
         fix_amperstands( keyword, pHelp->keyword );
         number++;
         fprintf(fp, "\n\t\t\t\t<tr id=\"%d\"><td class=\"level\"> %d </td>\n", number, pHelp->level);
         fprintf(fp, "\t\t\t\t<td><a href=\"%d.html\">%s</a></td>\n", number, keyword);
         fprintf(fp, "\t\t\t\t</tr>\n");
      }
      fprintf(fp, "\t\t\t\t</table>\n");
      fprintf(fp, "\t\t\t\t<p>\n");
      fprintf(fp, "\t\t\t\tThis database was last updated: %s\n", (char *) ctime( &current_time) );
      fprintf(fp, "\t\t\t\t</p>\n\t\t\t</article>\n\t\t</section>\n\t</BODY>\n</HTML>\n");
      fclose(fp);
      number = 0;
      /* Now create the actual helpfiles. */
      for( pHelp = first_help; pHelp; pHelp = pHelp->next )
      {
         if( pHelp->level > LEVEL_AVATAR ) /* To keep immortal only helpfiles from the database */
            continue;
         number++;
         sprintf(buf, "../../../public_html/helps/%d.html", number);
         if ( (fp = fopen(buf, "w") ) == NULL)
         {
            bug("helps: fopen", 0);
         }
         else
         {
             fix_amperstands( keyword, pHelp->keyword );
             fprintf(fp, "<!DOCTYPE html>\n");
             fprintf(fp, "<html>\n");
             fprintf(fp, "\t<head>\n");
             fprintf(fp, "\t\t<title>");
             fprintf(fp, "\t\t\tStar Wars Galactic Dominion Helpfile: %s", keyword );
             fprintf(fp, "\t\t</title>\n");
             fprintf(fp, "\t\t<meta name=\"generator\" content=\"Star Wars Galactic Dominion\" />\n");
             fprintf(fp, "\t\t<meta charset=\"UTF-8\" />\n");     
             fprintf(fp, "\t\t<link href=\"../swgd_styles.css\" type=\"text/css\" rel=\"stylesheet\" />\n" );
             fprintf(fp, "\t</head>\n");
             fprintf(fp, "\t<body>\n");

             /* Header */
             fprintf(fp, "\t\t<header><!-- Put in the banner -->\n" );
             fprintf(fp, "\t\t\t<img src=\"../images/banner.gif\" usemap=\"#banner\" alt=\"Star Wars Galactic Dominion Banner\" />\n" );
             fprintf(fp, "\t\t\t<map name=\"banner\">\n");
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"38,46,72,60\" href=\"../index.html\" alt=\"MOTD\" />\n" );
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"76,46,124,60\" href=\"../policy.html\" alt=\"Policy\" />\n" );
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"128,46,198,60\" href=\"../helps/index.html\" alt=\"Helpfiles\" />\n");
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"202,46,284,60\" href=\"../downloads.html\" alt=\"Downloads\" />\n");
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"288,46,360,60\" href=\"../snippets.html\" alt=\"Snippets\" />\n" );
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"364,46,410,60\" href=\"../online.html\" alt=\"Online Now\" />\n" );
             fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"414,46,450,60\" href=\"../links.html\" alt=\"Links\" /> \n" );
             fprintf(fp, "\t\t\t</map>\n" );
             fprintf(fp, "\t\t</header>\n\n");
             /* Navbar */
 
             fprintf(fp, "\t\t<nav> <!--Setup Navigation Bar -->\n" );
             fprintf(fp, "\t\t\t<ul>\n" );
             fprintf(fp, "\t\t\t<li><a href=\"../index.html\">MOTD</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../policy.html\">Policy</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../helps/index.html\">Helpfiles</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../downloads.html\">Downloads</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../snippets.html\">Snippets</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../online.html\">Online Now</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"../links.html\">Links</a></li>\n");
             fprintf(fp, "\t\t\t<li><a href=\"http://www.mudconnect.com/cgi-bin/vote_rank.cgi?mud=Star+Wars+Galactic+Dominion\" target=\"_blank\">\n");
             fprintf(fp, "\t\t\t<img src=\"http://www.mudconnect.com/cgi-bin/get_rank_button.cgi?mud=Star+Wars+Galactic+Dominion\" alt=\"Vote for Our Mud on TMC!\" /></a></li> \n");
             fprintf(fp, "\t\t\t</ul>\n" );
             fprintf(fp, "\t\t</nav> \n");
             /* Footer */
             fprintf(fp, "\t\t<footer><!-- Setup footer -->\n" );
             fprintf(fp, "\t\t\t<address class=\"telnet\">\n" );
             fprintf(fp, "\t\t\t\t<a href=\"telnet://swgd.genesismuds.com:2400\">telnet://swgd.genesismuds.com:2400</a>\n" );
             fprintf(fp, "\t\t\t</address>\n" );
             fprintf(fp, "\t\t</footer>\n" );

             fprintf(fp, "\t\t<section>\n" );
             if( number % 2 == 0 )
                 fprintf(fp, "\t\t\t<article class=\"imperial\" id=\"terminal\">\n" );
             else
                 fprintf(fp, "\t\t\t<article class=\"rebel\" id=\"terminal\">\n" );
             fprintf(fp, "<h1>%s</h1>\n", keyword );
            
             html_colourconv(buf2, pHelp->text, ch);
             fix_linebreaks( buf3, buf2 );
             fprintf(fp, "<pre>%s</pre>", buf3);
             fprintf(fp, "<p><a href=\"index.html#%d\">Back to Database</a></p>\n", number);
             fprintf(fp, "\t\t\t</article>\n\t\t</section>\n\t</body>\n\t</html>\n" );
             fclose(fp);
         }
      }
   }
   fpReserve = fopen( NULL_FILE, "r" );
}

/* Helpfiles tend to have \r in them, we don't want that here. */
void fix_linebreaks( char *buffer, const char *txt )
{
   const char *i;
   for( i = txt; *i; *i++)
   {
      if( *i == '\r' )
         continue;
      *buffer = *i;
      *++buffer = '\0';
    }
    *buffer = '\0';
    return;
}

void fix_amperstands( char *buffer, const char *txt )
{
   const char *i;

   for( i = txt; *i; *i++ )
   {
       if( *i == '&' )
       {
           *i++;
           if( *i == '&' ) /* Got an amperstand */
           {
              *buffer = '&';
              *++buffer = 'a';
              *++buffer = 'm';
              *++buffer = 'p';
              *++buffer = ';';
              *++buffer = '\0';
           }
           continue; /* This one removes only amperstands so, color codes are out */
       }
       *buffer   = *i;
       *++buffer ='\0';
   }
   *buffer = '\0';
   return;
}
