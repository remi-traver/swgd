/*
 *  Original Header
 *  ---------------
 *
 *  This Code originally created by Matthew Peck, aka Valatar
 *              sauron@digital-genesis.com
 *  Modified by Nebseni of Clandestine MUD
 *              http://clandestine.mudnet.net
 *
 *  Created so that I wouldn't have to make a CGI script that would update
 *  the page everytime you check.  All you have to do to use this is email 
 *  me and let me know that you are.  Include your mud address and webpage 
 *  if you don't mind.  You have to know a bit of HTML to 
 *  make the changes necessary for this to work for your mud, but other 
 *  than that, its all self contained.  This code is compatible with Lope's
 *  Colour codes, if you use some other system, you'll need to change 
 *  get_who_data to fit.  If there are any problems, email me and let me know.
 *
 *  To get this to work, save this as a .c file.  Then add a line in update.c
 *  that declares the function, and another that calls it.  I added it to 
 *  the pulse_music part, so it updates about every 5 seconds.  You can add
 *  it elsewhere if you like.  The declaration looks like this:
 *                  void    who_html_update args( ( void ) );
 *  Then the function call looks like this:
 *                  who_html_update();
 *  Update the makefile to include this code, then compile and you'll be all set.
 */

 /*
  * Converted to work with SWR by Odis
  *		admin@ew.xidus.net
  *     huhahua@yahoo.com
  *     http://ew.xidus.net
  *		
  * For more clear instructions, please read the Readme file included with this distribution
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
bool tagged = FALSE; /* Keep track of color conversion */

int html_colour args (( char type, char *string ));
void html_colourconv args (( char *buffer, const char *txt, CHAR_DATA *ch ));

void who_html_update (void)
{

	/* this code assumes 45-character titles and max color switches (485 bytes).
	  if title length is increased the buf sizes must be increased */
  FILE *fp; 
  
  DESCRIPTOR_DATA *d;
  char buf[2*MAX_INPUT_LENGTH]; 
  char buf2[2*MAX_INPUT_LENGTH];
  int mCounter = 0; /* Mortal Count */
  int iCounter = 0; /* Immortal Count */
  
#ifdef DEBUG
        Debug ("who_html_update");
#endif

  buf[0] = '\0';
  buf2[0] = '\0';
 

  fclose(fpReserve);
  
  if ( (fp = fopen("../../../public_html/online.html", "w") ) == NULL)

     /*
	  * change the directory above to the absolute directory and filename
      * of the page you are going to make.  IMPORTANT:  The file needs to 
      * exist before you attempt to run this. 
      *         --Valatar
      */
	  /*
	   * Note: The above path specifies to move up out of the src directory,
	   * then out of the swr directory, into the public_html directory, and then the destination..
	   * which is online.html
	   */

  {
     bug( "online.html: fopen", 0 );
     perror( "online.html" );
     fpReserve = fopen( NULL_FILE, "r" );
     return;
  }
  else
  {
     fprintf(fp, "<!DOCTYPE html>\n");
     fprintf(fp, "<html>\n");
     fprintf(fp, "\t<head>\n");
     fprintf(fp, "\t\t<title>");
     fprintf(fp, "\t\t\tPlayers currently on Star Wars Galactic Dominion");
     fprintf(fp, "\t\t</title>\n");
     fprintf(fp, "\t\t<meta http-equiv=refresh content=30 />\n");
     fprintf(fp, "\t\t<meta name=\"generator\" content=\"Star Wars Galactic Dominion\" />\n");
     fprintf(fp, "\t\t<meta charset=\"UTF-8\" />\n");
     fprintf(fp, "\t\t<link href=\"./swgd_styles.css\" type=\"text/css\" rel=\"stylesheet\" />\n" );
     fprintf(fp, "\t</head>\n");
     fprintf(fp, "\t<body>\n");

/* Header */
     fprintf(fp, "\t\t<header><!-- Put in the banner -->\n" );
     fprintf(fp, "\t\t\t<img src=./images/banner.gif usemap=\"#banner\" alt=\"Star Wars Galactic Dominion Banner\" />\n" );
     fprintf(fp, "\t\t\t<map name=\"banner\">\n");
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"38,46,72,60\" href=\"./index.html\" alt=\"MOTD\" />\n" );
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"76,46,124,60\" href=\"./policy.html\" alt=\"Policy\" />\n" );
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"128,46,198,60\" href=\"./helps/index.html\" alt=\"Helpfiles\" />\n");
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"202,46,284,60\" href=\"./downloads.html\" alt=\"Downloads\" />\n");
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"288,46,360,60\" href=\"./snippets.html\" alt=\"Snippets\" />\n" );
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"364,46,410,60\" href=\"./online.html\" alt=\"Online Now\" />\n" );
     fprintf(fp, "\t\t\t\t<area shape=\"rect\" coords=\"414,46,450,60\" href=\"./links.html\" alt=\"Links\" /> \n" );
     fprintf(fp, "\t\t\t</map>\n" );
     fprintf(fp, "\t\t</header>\n\n");
/* Navbar */
 
     fprintf(fp, "\t\t<nav> <!--Setup Navigation Bar -->\n" );
     fprintf(fp, "\t\t\t<ul>\n" );
     fprintf(fp, "\t\t\t<li><a href=\"./index.html\">MOTD</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./policy.html\">Policy</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./helps/index.html\">Helpfiles</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./downloads.html\">Downloads</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./snippets.html\">Snippets</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./online.html\">Online Now</a></li>\n");
     fprintf(fp, "\t\t\t<li><a href=\"./links.html\">Links</a></li>\n");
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

     fprintf(fp, "\t\t<section>\n\t\t\t<article class=\"imperial\">\n");
     fprintf(fp, "\t\t\t<table>\n");
     fprintf(fp, "\t\t\t\t<tr>\n");
     fprintf(fp, "\t\t\t\t<td class=\"level\">Level</td>\n");
     fprintf(fp, "\t\t\t\t<td class=\"race\">Race </td>\n");
     fprintf(fp, "\t\t\t\t<td class=\"rank\">Rank </td>\n");
     fprintf(fp, "\t\t\t\t<td>Title</td>\n\t\t\t\t</tr>\n\t\t\t</table>\n\n");
     fprintf(fp, "\t\t\t<hr />\n\n");
     fprintf(fp, "\t\t\t<table>\n");    
     for ( d = first_descriptor; d != NULL ; d = d->next )
     {
        CHAR_DATA *wch;
        char class[5];
    
        if ( d->connected != CON_PLAYING && d->connected != CON_EDITING && d->connected != CON_CRAFTING && d->connected != CON_SELF_DESTRUCT )
           continue;
        wch   = ( d->original != NULL ) ? d->original : d->character;
        class[0] = '\0';

        if ( !IS_SET(wch->act, PLR_WIZINVIS ) )
        {
           if(IS_IMMORTAL(wch) )
              iCounter++;
           else
              mCounter++;
   	   fprintf(fp, "\t\t\t\t<tr>\n");
 	   fprintf(fp, "\t\t\t\t<td class=\"level\">%d</td>\n", wch->top_level);
           fprintf(fp, "\t\t\t\t<td class=\"race\">%s</td>\n", race_table[wch->race]->name);
           if( wch->pcdata && wch->pcdata->rank[0] != '\0' )
           {
              sprintf(buf2, "%s", stripbgclr(wch->pcdata->rank));
              html_colourconv( buf, buf2, wch );
           }
           else
           {
              buf2[0] = '\0';
              switch ( wch->top_level )
              {
              default:             sprintf(buf2, "&W%s", race_table[wch->race]->name ); break;
              case MAX_LEVEL -  0: sprintf(buf2, "%s", "&W(&CExecutive&W)");        break;
              case MAX_LEVEL -  1: sprintf(buf2, "%s", "&W(&cAdministrator&W)");    break;
              case MAX_LEVEL -  2: sprintf(buf2, "%s", "&W(&BSupervisor&W)");       break;
              case MAX_LEVEL -  3: sprintf(buf2, "%s", "&W(&bBuilder&W)");          break;
              case MAX_LEVEL -  4: sprintf(buf2, "%s", "&W(&zEnforcer&W)");         break;
              case MAX_LEVEL -  5: sprintf(buf2, "%s", "&W(&wIntern&W)");           break;
              case MAX_LEVEL -  6: sprintf(buf2, "%s", "&W(&wIntern&W)");           break;
              }
              if(buf2[0] == '\0')
                 sprintf(buf2, "(%s)", race_table[wch->race]->name );
              html_colourconv( buf, buf2, wch );
            }
            fprintf(fp, "\t\t\t\t<td class=\"rank\">%s</td>\n", buf);
            buf2[0] = '\0';
            sprintf(buf2, "%s", (IS_NPC(wch)? "" : stripbgclr(wch->pcdata->title)));
            html_colourconv( buf, buf2, wch );
            fprintf(fp, "<td>%s</td></tr>\n", buf);
       }  /*end if */
   }      /*end for */
  
   fprintf(fp, "\t\t\t</table>\n");
   if(mCounter > 0)
      fprintf(fp, "%d %s displayed.<br />\n", mCounter, mCounter == 1 ? "mortal" : "mortals" );
   if(iCounter > 0)
      fprintf(fp, "%d %s displayed.<br />\n", iCounter, iCounter == 1 ? "immortal" : "immortals" );
   fprintf(fp, "\t\t\t</article>\n\t\t</section>\t</body>\n");
   fprintf(fp, "</html>\n");
   fclose( fp ); 
   fpReserve = fopen( NULL_FILE, "r" );
  } /*end if */ 
  
  return;
}/* end function */


int html_colour( char type, char *string )
{
    char	code[ 555550 ];
    char	*p = '\0';
    char colorcode[17] = "xbcgprwOBCGPRWYz";
    char closed_tag[5];
#ifdef DEBUG
        Debug ("html_colour");
#endif
    if(type == '.')
    {
       type = colorcode[number_range(0, 16)];
    }        

    if( tagged ) 
    {
       sprintf( closed_tag, "</b>" );
    }
    else
       closed_tag[0] = '\0';
    if( tagged != TRUE )
        tagged = TRUE;
 
    switch( type )
    {
	default:
	case '\0':
	    code[0] = '\0';
	    break;
	case ' ':
	    sprintf( code, " " );
	    break;
	case 'x':
	    sprintf( code, "%s<b class=\"bold_black\">", closed_tag );
	    break;
	case 'b':
	    sprintf( code, "%s<b class=\"blue\">", closed_tag );
	    break;
	case 'c':
	    sprintf( code, "%s<b class=\"cyan\">", closed_tag );
	    break;
	case 'g':
	    sprintf( code, "%s<b class=\"green\">", closed_tag );
	    break;
	case 'p':
	    sprintf( code, "%s<b class=\"magenta\">", closed_tag );
	    break;
	case 'r':
	    sprintf( code, "%s<b class=\"red\">", closed_tag );
	    break;
	case 'w':
	    sprintf( code, "%s<b class=\"white\">", closed_tag );
	    break;
	case 'O':
	    sprintf( code, "%s<b class=\"brown\">", closed_tag );
	    break;
	case 'B':
	    sprintf( code, "%s<b class=\"bold_blue\">", closed_tag );
	    break;
	case 'C':
	    sprintf( code, "%s<b class=\"bold_cyan\">", closed_tag );
	    break;
	case 'G':
	    sprintf( code, "%s<b class=\"bold_green\">", closed_tag );
	    break;
	case 'P':
	    sprintf( code, "%s<b class=\"bold_magenta\">", closed_tag );
	    break;
	case 'R':
	    sprintf( code, "%s<b class=\"bold_red\">", closed_tag );
	    break;
	case 'W':
	    sprintf( code, "%s<b class=\"bold_white\">", closed_tag );
	    break;
	case 'Y':
	    sprintf( code, "%s<b class=\"yellow\">", closed_tag );
	    break;
        case 'z':
            sprintf( code, "%s<b class=\"bold_black\">", closed_tag );
            break;
        case '&':
            sprintf( code, "&amp;" );
            break;
    }

    p = code;
    while( *p != '\0' )
    {
	*string = *p++;
	*++string = '\0';
    }
    if( tagged != TRUE )
        tagged = TRUE;
    return( strlen( code ) );
}

/*
 * Note: Background colors were never tested on here because my mud doesn't use them
 */
void html_colourconv( char *buffer, const char *txt, CHAR_DATA *ch )
{
    const	char	*point;
		int	skip = 0;

#ifdef DEBUG
        Debug ("html_colourconv");
#endif
        
    for( point = txt ; *point ; point++ )
    {
	if( *point == '&' )
	{    
	    point++;
	    if( *point == '\0' )
		point--;
	    else
	      skip = html_colour( *point, buffer );
	    while( skip-- > 0 )
		++buffer;
             
	    continue;
	}
        /* Following is put in to prevent adding HTML tags to titles,
	   even for IMMS who know what they're doing. */
	if( (*point == '<') )
	{
          /* &ls to recreate the character in html */
/*	  *buffer   = '&';
          *++buffer = 'l';
          *++buffer = 's';
 */       *buffer   = '[';
	  *++buffer = '\0';
           continue;
	}
	if( (*point == '>') )
	{
          /* &gs to recreate the character in html */
/*          *buffer   = '&';
          *++buffer = 'g';
          *++buffer = 's';
 */       *buffer = ']';
          *++buffer = '\0';
          continue;
	}
	*buffer = *point;
	*++buffer = '\0';
    }
    if( tagged )
    {
       tagged = FALSE;
       *buffer = '<';
       *++buffer = '/';
       *++buffer = 'b';
       *++buffer = '>';
       *++buffer = '\0';
    }			
    *buffer = '\0';
    return;
}

