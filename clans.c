/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997 by Sean Cooper                                        *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright(c) Lucas Film Ltd.                 *
*--------------------------------------------------------------------------*
* SMAUG 1.0 (C) 1994, 1995, 1996 by Derek Snider                           *
* SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,                    *
* Scryn, Rennard, Swordbearer, Gorog, Grishnakh and Tricops                *
* ------------------------------------------------------------------------ *
* Merc 2.1 Diku Mud improvments copyright (C) 1992, 1993 by Michael        *
* Chastain, Michael Quan, and Mitchell Tse.                                *
* Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,          *
* Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.     *
* ------------------------------------------------------------------------ *
*			     Special clan module			    *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
/* #include <stdlib.h> */
#include <time.h>
#include "mud.h"

#define MAX_NEST	100
static	OBJ_DATA *	rgObjNest	[MAX_NEST];

extern sh_int top_cargo_sn;

CLAN_DATA * first_clan;
CLAN_DATA * last_clan;

PLANET_DATA * first_planet;
PLANET_DATA * last_planet;

GUARD_DATA * first_guard;
GUARD_DATA * last_guard;

/* local routines */
void	fread_clan	args( ( CLAN_DATA *clan, FILE *fp ) );
bool	load_clan_file	args( ( char *clanfile ) );
void	write_clan_list	args( ( void ) );
void	fread_planet	args( ( PLANET_DATA *planet, FILE *fp ) );
bool	load_planet_file	args( ( char *planetfile ) );
void	write_planet_list	args( ( void ) );

/* Arcturus' Additions */
bool    isally                  args( (CLAN_DATA *clan, CLAN_DATA *opclan) );
bool    isenemy                 args( (CLAN_DATA *clan, CLAN_DATA *opclan) );

/* Arcturus' Experimental Politics. */
void    do_initialize_cpolitics args( ( CHAR_DATA *ch, char *argument ) );
void    initialize_politics     args( ( CLAN_DATA *clan ) );
void    fread_politics          args( ( POL_DATA *politics, FILE *fp ) );
void    save_politics           args( ( CLAN_DATA *clan ) );
void    save_all_politics       args( ( void ) );
void    load_politics           args( ( void ) );
sh_int  get_pol_state           args( ( CLAN_DATA *clan, CLAN_DATA *opclan ) );
void    add_new_pol             args( ( CLAN_DATA *newclan ) );

/* Lajos's New Rank Structuring 
 * Talk about a serious pain in the arse.
 * -Lajos
 */
void    save_ranks              args( ( CLAN_DATA *clan ) );
void    fread_rank              args( ( RANK_DATA *rank, FILE *fp ) );
void    load_ranks              args( ( void ) );
void    free_ranks              args( ( CLAN_DATA *clan ) );
sh_int  add_rank                args( ( CLAN_DATA *clan ) );
void    init_clanranks          args( ( CLAN_DATA *clan ) );
void    save_all_ranks          args( ( void ) );
bool    ch_has_authority        args( ( CHAR_DATA *ch, CHAR_DATA *vict ) );
sh_int  get_top_authority_sn    args( ( CLAN_DATA *clan ) );
sh_int  get_next_rank_sn        args( ( CLAN_DATA *clan, sh_int slot ) );
sh_int  get_prev_rank_sn        args( ( CLAN_DATA *clan, sh_int slot ) );
sh_int  rank_slot_to_sn         args( ( CLAN_DATA *clan, sh_int slot ) );
sh_int  get_low_authority_sn    args( ( CLAN_DATA *clan ) );
bool    clan_perform_action     args( ( CHAR_DATA *ch, int action ) );
void    sort_ranks              args( ( CLAN_DATA *clan ) );
int     get_wages_by_slot       args( ( CLAN_DATA *clan, sh_int slot ) );
void    adjust_authority_sn     args( ( CLAN_DATA *clan, int sn ) );
void    fix_authority_loss      args( ( CLAN_DATA *clan ) );
sh_int  get_rank_by_name        args( ( CLAN_DATA *clan, char *name ) );

/* Lajos's new roster data */
void    load_roster             args( ( ) );
void    save_roster             args( ( CLAN_DATA *clan ) );
void    fread_roster            args( ( ROSTER_DATA *roster, FILE *fp ) );
void    update_roster           args( ( CHAR_DATA *ch, int action ) );
ROSTER_DATA *get_roster         args( ( CHAR_DATA *ch ) );
ROSTER_DATA *get_roster_by_name args( ( CLAN_DATA *clan, char *name ) );
void    initialize_roster       args( ( CLAN_DATA *clan ) );
void    sort_roster             args( ( CLAN_DATA *clan ) );


/*
 * Get pointer to clan structure from clan name.
 */
CLAN_DATA *get_clan( char *name )
{
    CLAN_DATA *clan;
    
    for ( clan = first_clan; clan; clan = clan->next )
       if ( !str_cmp( name, clan->name ) )
         return clan;
    return NULL;
}

PLANET_DATA *get_planet( char *name )
{
    PLANET_DATA *planet;
    
    for ( planet = first_planet; planet; planet = planet->next )
       if ( !str_cmp( name, planet->name ) )
         return planet;
    return NULL;
}

/* Get a planet from the vnum, quickly and easily- Arcturus */
PLANET_DATA *planet_from_vnum( int vnum )
{
    ROOM_INDEX_DATA *room;

    if( (room = get_room_index( vnum )) != NULL)
    {
       if(room->area->planet != NULL)
          return room->area->planet;
       return NULL;
    }
    return NULL;
}

void write_clan_list( )
{
    CLAN_DATA *tclan;
    FILE *fpout;
    char filename[256];

    sprintf( filename, "%s%s", CLAN_DIR, CLAN_LIST );
    fpout = fopen( filename, "w" );
    if ( !fpout )
    {
	bug( "FATAL: cannot open clan.lst for writing!\n\r", 0 );
 	return;
    }	  
    for ( tclan = first_clan; tclan; tclan = tclan->next )
	fprintf( fpout, "%s\n", tclan->filename );
    fprintf( fpout, "$\n" );
    fclose( fpout );
}

void write_planet_list( )
{
    PLANET_DATA *tplanet;
    FILE *fpout;
    char filename[256];

    sprintf( filename, "%s%s", PLANET_DIR, PLANET_LIST );
    fpout = fopen( filename, "w" );
    if ( !fpout )
    {
	bug( "FATAL: cannot open planet.lst for writing!\n\r", 0 );
 	return;
    }	  
    for ( tplanet = first_planet; tplanet; tplanet = tplanet->next )
	fprintf( fpout, "%s\n", tplanet->filename );
    fprintf( fpout, "$\n" );
    fclose( fpout );
}

/*
 * Save a clan's data to its data file
 */
void save_clan( CLAN_DATA *clan )
{
    FILE *fp;
    char filename[256];
    char buf[MAX_STRING_LENGTH];

    if ( !clan )
    {
	bug( "save_clan: null clan pointer!", 0 );
	return;
    }
        
    if ( !clan->filename || clan->filename[0] == '\0' )
    {
	sprintf( buf, "save_clan: %s has no filename", clan->name );
	bug( buf, 0 );
	return;
    }
 
    sprintf( filename, "%s%s", CLAN_DIR, clan->filename );
    
    fclose( fpReserve );
    if ( ( fp = fopen( filename, "w" ) ) == NULL )
    {
    	bug( "save_clan: fopen", 0 );
    	perror( filename );
    }
    else
    {
	fprintf( fp, "#CLAN\n" );
	fprintf( fp, "Name         %s~\n",	clan->name		);
	fprintf( fp, "Filename     %s~\n",	clan->filename		);
	fprintf( fp, "Description  %s~\n",	clan->description	);
	fprintf( fp, "Leader       %s~\n",	clan->leader		);
	fprintf( fp, "PKills       %d\n",	clan->pkills		);
	fprintf( fp, "PDeaths      %d\n",	clan->pdeaths		);
	fprintf( fp, "MKills       %d\n",	clan->mkills		);
	fprintf( fp, "MDeaths      %d\n",	clan->mdeaths		);
	fprintf( fp, "Type         %d\n",	clan->clan_type		);
	fprintf( fp, "Members      %d\n",	clan->members		);
	fprintf( fp, "Board        %d\n",	clan->board		);
	fprintf( fp, "Storeroom    %d\n",	clan->storeroom		);
	fprintf( fp, "GuardOne     %d\n",	clan->guard1		);
	fprintf( fp, "GuardTwo     %d\n",	clan->guard2		);
	fprintf( fp, "PatrolOne    %d\n",	clan->patrol1		);
	fprintf( fp, "PatrolTwo    %d\n",	clan->patrol2		);
	fprintf( fp, "TrooperOne   %d\n",	clan->trooper1		);
	fprintf( fp, "TrooperTwo   %d\n",	clan->trooper2		);
	fprintf( fp, "Funds        %ld\n",	clan->funds		);
	fprintf( fp, "Jail         %d\n",       clan->jail            	);
	if ( clan->mainclan )
   	   fprintf( fp, "MainClan     %s~\n",	clan->mainclan->name	);

	fprintf( fp, "End\n\n"						);
	fprintf( fp, "#END\n"						);
    }
    fclose( fp );
    fpReserve = fopen( NULL_FILE, "r" );
    save_politics(clan);
    save_ranks(clan);
    save_roster(clan );
    return;
}

void save_planet( PLANET_DATA *planet )
{
    FILE *fp;
    char filename[256];
    char buf[MAX_STRING_LENGTH];
    int i;
    if ( !planet )
    {
	bug( "save_planet: null planet pointer!", 0 );
	return;
    }
        
    if ( !planet->filename || planet->filename[0] == '\0' )
    {
	sprintf( buf, "save_planet: %s has no filename", planet->name );
	bug( buf, 0 );
	return;
    }
 
    sprintf( filename, "%s%s", PLANET_DIR, planet->filename );
    
    fclose( fpReserve );
    if ( ( fp = fopen( filename, "w" ) ) == NULL )
    {
    	bug( "save_planet: fopen", 0 );
    	perror( filename );
    }
    else
    {
        AREA_DATA *pArea;
        
	fprintf( fp, "#PLANET\n" );
	fprintf( fp, "Name         %s~\n",	planet->name		);
	fprintf( fp, "Filename     %s~\n",	planet->filename        );
	fprintf( fp, "BaseValue    %ld\n",	planet->base_value      );
	fprintf( fp, "Flags        %d\n",	planet->flags           );
	fprintf( fp, "PopSupport   %f\n",	planet->pop_support      );
	if ( planet->starsystem && planet->starsystem->name )
        	fprintf( fp, "Starsystem   %s~\n",	planet->starsystem->name);
	if ( planet->governed_by && planet->governed_by->name )
        	fprintf( fp, "GovernedBy   %s~\n",	planet->governed_by->name);
	for( pArea = planet->first_area ; pArea ; pArea = pArea->next_on_planet )
	    if (pArea->filename)
         	fprintf( fp, "Area         %s~\n",	pArea->filename  );
        for(i = 0; i <= top_cargo_sn; i++)
           fprintf(fp, "Resource %d %d %d %d %d\n", i, planet->rcost[i],
               planet->resource[i], planet->consumes[i], planet->produces[i]);

        fprintf( fp, "End\n\n"						);
	fprintf( fp, "#END\n"						);
    }
    fclose( fp );
    fpReserve = fopen( NULL_FILE, "r" );
    return;
}


/*
 * Read in actual clan data.
 */

#if defined(KEY)
#undef KEY
#endif

#define KEY( literal, field, value )					\
				if ( !str_cmp( word, literal ) )	\
				{					\
				    field  = value;			\
				    fMatch = TRUE;			\
				    break;				\
				}

void fread_clan( CLAN_DATA *clan, FILE *fp )
{
    char buf[MAX_STRING_LENGTH];
    char *word;
    bool fMatch;

    for ( ; ; )
    {
	word   = feof( fp ) ? "End" : fread_word( fp );
	fMatch = FALSE;

	switch UPPER( word[0] )
	{
	case '*':
	    fMatch = TRUE;
	    fread_to_eol( fp );
	    break;

	case 'B':
	    KEY( "Board",	clan->board,		fread_number( fp ) );
	    break;

	case 'D':
	    KEY( "Description",	clan->description,	fread_string( fp ) );
	    break;

	case 'E':

	    if (!str_cmp( word, "End" ))
	    {
		if (!clan->name)
		  clan->name		= STRALLOC( "" );
		if (!clan->leader)
		  clan->leader		= STRALLOC( "" );
		if (!clan->description)
		  clan->description 	= STRALLOC( "" );
		if (!clan->tmpstr)
		  clan->tmpstr		= STRALLOC( "" );
                clan->top_rank = -1;
		return;
	    }
	    
	case 'F':
	    KEY( "Funds",	clan->funds,		fread_number( fp ) );
	    KEY( "Filename",	clan->filename,		fread_string_nohash( fp ) );
	    break;

	case 'G':
	    KEY( "GuardOne",	clan->guard1,		fread_number( fp ) );
	    KEY( "GuardTwo",	clan->guard2,		fread_number( fp ) );
	    break;

	case 'J':
	    KEY( "Jail",	clan->jail,		fread_number( fp ) );
	    break;

	case 'L':
	    KEY( "Leader",	clan->leader,		fread_string( fp ) );
	    break;

	case 'M':
	    KEY( "MDeaths",	clan->mdeaths,		fread_number( fp ) );
	    KEY( "Members",	clan->members,		fread_number( fp ) );
	    KEY( "MKills",	clan->mkills,		fread_number( fp ) );
	    KEY( "MainClan",	clan->tmpstr,		fread_string( fp ) );
	    break;
 
	case 'N':
	    KEY( "Name",	clan->name,		fread_string( fp ) );
	    break;
	case 'P':
	    KEY( "PDeaths",	clan->pdeaths,		fread_number( fp ) );
	    KEY( "PKills",	clan->pkills,		fread_number( fp ) );
	    KEY( "PatrolOne",	clan->patrol1,		fread_number( fp ) );
	    KEY( "PatrolTwo",	clan->patrol2,		fread_number( fp ) );
	    break;

	case 'S':
	    KEY( "Storeroom",	clan->storeroom,	fread_number( fp ) );
	    break;

	case 'T':
	    KEY( "Type",	clan->clan_type,	fread_number( fp ) );
	    KEY( "TrooperOne",	clan->trooper1,		fread_number( fp ) );
	    KEY( "TrooperTwo",	clan->trooper2,		fread_number( fp ) );
	    break;
	}
	
	if ( !fMatch )
	{
	    sprintf( buf, "Fread_clan: no match: %s", word );
	    bug( buf, 0 );
	}
    }
}

void fread_planet( PLANET_DATA *planet, FILE *fp )
{
    char buf[MAX_STRING_LENGTH];
    char *word;
    bool fMatch;
    char *line;
    int x0, x1, x2, x3, x4, x5;

    for ( ; ; )
    {
	word   = feof( fp ) ? "End" : fread_word( fp );
	fMatch = FALSE;

	switch ( UPPER(word[0]) )
	{
	case '*':
	    fMatch = TRUE;
	    fread_to_eol( fp );
	    break;

	case 'A':
	    if ( !str_cmp( word, "Area" ) )
	    {
	        char aName[MAX_STRING_LENGTH];
                AREA_DATA *pArea;
                	        
	     	sprintf (aName, fread_string(fp));
		for( pArea = first_area ; pArea ; pArea = pArea->next )
	          if (pArea->filename && !str_cmp(pArea->filename , aName ) )
	          {
	             pArea->planet = planet; 
	             LINK( pArea, planet->first_area, planet->last_area, next_on_planet, prev_on_planet);
	          }      
                fMatch = TRUE;
	    }
	    break;

	case 'B':
	    KEY( "BaseValue",	planet->base_value,		fread_number( fp ) );
	    break;

	case 'E':
            if ( !str_cmp( word, "End" ) )
	    {
		if (!planet->name)
		  planet->name		= STRALLOC( "" );
		return;
	    }
	    break;

	case 'F':
	    KEY( "Filename",	planet->filename,		fread_string_nohash( fp ) );
	    KEY( "Flags",	planet->flags,		        fread_number( fp ) );
	    break;
	
	case 'G':
	    if ( !str_cmp( word, "GovernedBy" ) )
	    {
	     	planet->governed_by = get_clan ( fread_string(fp) );
                fMatch = TRUE;
	    }
	    break;
	case 'N':
	    KEY( "Name",	planet->name,		fread_string( fp ) );
	    break;
	
	case 'P':
//	    KEY( "PopSupport",	planet->pop_support,		fread_number( fp ) );
            if(!str_cmp( word, "PopSupport") )
            {
               float z = 0;
               line = fread_line(fp);
               sscanf(line, "%f\n", &z);
               planet->pop_support = z;
               fMatch = 1;
            }
	    break;
        case 'R':
          if( !str_cmp( word, "Resource" ) )
          {
             line = fread_line(fp);
             x0=x1=x2=x3=x4=x5=0;
             sscanf(line, "%d %d %d %d %d\n",
                    &x0, &x1, &x2, &x3, &x4 );
             planet->rcost   [x0] = x1;
             planet->resource[x0] = x2;
             planet->consumes[x0] = x3;
             planet->produces[x0] = x4;
             fMatch = 1;
          }
          break;
	case 'S':
	    if ( !str_cmp( word, "Starsystem" ) )
	    {
	     	planet->starsystem = starsystem_from_name ( fread_string(fp) );
                if (planet->starsystem)
                {
                     SPACE_DATA *starsystem = planet->starsystem;
                     
                     LINK( planet , starsystem->first_planet, starsystem->last_planet, next_in_system, prev_in_system );
                }
                fMatch = TRUE;
	    }
	    break;
	
	case 'T':
	    KEY( "Taxes",	planet->base_value,		fread_number( fp ) );
	    break;
    
	}
	
	if ( !fMatch )
	{
	    sprintf( buf, "Fread_planet: no match: %s", word );
	    bug( buf, 0 );
	}
	
    }
}


/*
 * Load a clan file
 */

bool load_clan_file( char *clanfile )
{
    char filename[256];
    CLAN_DATA *clan;
    FILE *fp;
    bool found;

    CREATE( clan, CLAN_DATA, 1 );
    clan->next_subclan  = NULL;
    clan->prev_subclan  = NULL;
    clan->last_subclan  = NULL;
    clan->first_subclan = NULL;    
    clan->mainclan      = NULL;

    found = FALSE;
    sprintf( filename, "%s%s", CLAN_DIR, clanfile );

    if ( ( fp = fopen( filename, "r" ) ) != NULL )
    {

	found = TRUE;
	for ( ; ; )
	{
	    char letter;
	    char *word;

	    letter = fread_letter( fp );
	    if ( letter == '*' )
	    {
		fread_to_eol( fp );
		continue;
	    }

	    if ( letter != '#' )
	    {
		bug( "Load_clan_file: # not found.", 0 );
		break;
	    }

	    word = fread_word( fp );
	    if ( !str_cmp( word, "CLAN"	) )
	    {
	    	fread_clan( clan, fp );
	    	break;
		log_string("we read the file at least");
	    }
	    else
	    if ( !str_cmp( word, "END"	) )
	        break;
	    else
	    {
		char buf[MAX_STRING_LENGTH];

		sprintf( buf, "Load_clan_file: bad section: %s.", word );
		bug( buf, 0 );
		break;
	    }
	}
	fclose( fp );
    }

    if ( found )
    {
	ROOM_INDEX_DATA *storeroom;

	LINK( clan, first_clan, last_clan, next, prev );

        if( !str_cmp( clan->name, "New Republic" ) )
            republic_clan = clan;
        else if( !str_cmp( clan->name, "The Empire" ) )
            empire_clan   = clan;  

	if ( clan->storeroom == 0
	|| (storeroom = get_room_index( clan->storeroom )) == NULL )
	{
	    log_string( "Storeroom not found" );
	    return found;
	}
	
	sprintf( filename, "%s%s.vault", CLAN_DIR, clan->filename );
	if ( ( fp = fopen( filename, "r" ) ) != NULL )
	{
	    int iNest;
	    bool found;
	    OBJ_DATA *tobj, *tobj_next;

	    log_string( "Loading clan storage room" );
	    rset_supermob(storeroom);
	    for ( iNest = 0; iNest < MAX_NEST; iNest++ )
		rgObjNest[iNest] = NULL;

	    found = TRUE;
	    for ( ; ; )
	    {
		char letter;
		char *word;

		letter = fread_letter( fp );
		if ( letter == '*' )
		{
		    fread_to_eol( fp );
		    continue;
		}

		if ( letter != '#' )
		{
		    bug( "Load_clan_vault: # not found.", 0 );
		    bug( clan->name, 0 );
		    break;
		}

		word = fread_word( fp );
		if ( !str_cmp( word, "OBJECT" ) )	/* Objects	*/
		  fread_obj  ( supermob, fp, OS_CARRY );
		else
		if ( !str_cmp( word, "END"    ) )	/* Done		*/
		  break;
		else
		{
		    bug( "Load_clan_vault: bad section.", 0 );
		    bug( clan->name, 0 );
		    break;
		}
	    }
	    fclose( fp );
	    for ( tobj = supermob->first_carrying; tobj; tobj = tobj_next )
	    {
		tobj_next = tobj->next_content;
		obj_from_char( tobj );
		obj_to_room( tobj, storeroom );
	    }
	    release_supermob();
	}
	else
	    log_string( "Cannot open clan vault" );
    }
    else
      DISPOSE( clan );
    return found;
}

bool load_planet_file( char *planetfile )
{
    char filename[256];
    PLANET_DATA *planet;
    FILE *fp;
    bool found;

    CREATE( planet, PLANET_DATA, 1 );
    
    planet->governed_by = NULL;
    planet->next_in_system = NULL;
    planet->prev_in_system = NULL;
    planet->starsystem = NULL ;
    planet->first_area = NULL;
    planet->last_area = NULL;
    planet->first_guard = NULL;
    planet->last_guard = NULL;
    
    found = FALSE;
    sprintf( filename, "%s%s", PLANET_DIR, planetfile );

    if ( ( fp = fopen( filename, "r" ) ) != NULL )
    {

	found = TRUE;
	for ( ; ; )
	{
	    char letter;
	    char *word;

	    letter = fread_letter( fp );
	    if ( letter == '*' )
	    {
		fread_to_eol( fp );
		continue;
	    }

	    if ( letter != '#' )
	    {
		bug( "Load_planet_file: # not found.", 0 );
		break;
	    }

	    word = fread_word( fp );
	    if ( !str_cmp( word, "PLANET"	) )
	    {
	    	fread_planet( planet, fp );
	    	break;
	    }
	    else
	    if ( !str_cmp( word, "END"	) )
	        break;
	    else
	    {
		char buf[MAX_STRING_LENGTH];

		sprintf( buf, "Load_planet_file: bad section: %s.", word );
		bug( buf, 0 );
		break;
	    }
	}
	fclose( fp );
    }

    if ( !found )
      DISPOSE( planet );
    else
      LINK( planet, first_planet, last_planet, next, prev );

    return found;
}

/*
 * Load in all the clan files.
 */

void load_clans( )
{
    FILE *fpList;
    char *filename;
    char clanlist[256];
    char buf[MAX_STRING_LENGTH];
    CLAN_DATA *clan;
    CLAN_DATA *bosclan;

    first_clan	= NULL;
    last_clan	= NULL;

    log_string( "Loading clans..." );

    sprintf( clanlist, "%s%s", CLAN_DIR, CLAN_LIST );
    fclose( fpReserve );
    if ( ( fpList = fopen( clanlist, "r" ) ) == NULL )
    {
	perror( clanlist );
	exit( 1 );
    }

    for ( ; ; )
    {
	filename = feof( fpList ) ? "$" : fread_word( fpList );
	log_string( filename );
	if ( filename[0] == '$' )
	  break;

	if ( !load_clan_file( filename ) )
	{
	  sprintf( buf, "Cannot load clan file: %s", filename );
	  bug( buf, 0 );
	}
    }
    fclose( fpList );
    log_string(" Done clans\n\rSorting clans...." );
    fpReserve = fopen( NULL_FILE, "r" );
    
    for ( clan=first_clan ; clan ; clan = clan->next )
    {
       if ( !clan->tmpstr || clan->tmpstr[0] == '\0' )
         continue;
         
       bosclan = get_clan ( clan->tmpstr );
       if ( !bosclan ) 
         continue;
         
       LINK( clan , bosclan->first_subclan , bosclan->last_subclan , next_subclan, prev_subclan );
       clan->mainclan = bosclan;
    }
    
    log_string(" Done sorting" );
    return;
}

void load_planets( )
{
    FILE *fpList;
    char *filename;
    char planetlist[256];
    char buf[MAX_STRING_LENGTH];
    
    first_planet	= NULL;
    last_planet	= NULL;

    log_string( "Loading planets..." );

    sprintf( planetlist, "%s%s", PLANET_DIR, PLANET_LIST );
    fclose( fpReserve );
    if ( ( fpList = fopen( planetlist, "r" ) ) == NULL )
    {
	perror( planetlist );
	exit( 1 );
    }

    for ( ; ; )
    {
	filename = feof( fpList ) ? "$" : fread_word( fpList );
	log_string( filename );
	if ( filename[0] == '$' )
	  break;

	if ( !load_planet_file( filename ) )
	{
	  sprintf( buf, "Cannot load planet file: %s", filename );
	  bug( buf, 0 );
	}
    }
    fclose( fpList );
    log_string(" Done planets " );  
    fpReserve = fopen( NULL_FILE, "r" );
    return;
}

void do_induct( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CLAN_DATA *clan;

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    clan = ch->pcdata->clan;
    
    if ( (ch->pcdata && ch->pcdata->bestowments
    &&    is_name("induct", ch->pcdata->bestowments))
    ||   !str_cmp( ch->name, clan->leader  ) 
    ||    clan_perform_action(ch, RANK_INDUCT) )
	;
    else
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Induct whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "That player is not here.\n\r", ch);
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    if ( victim->pcdata->clan )
    {
      if ( victim->pcdata->clan->clan_type == CLAN_CRIME )
      {
	if ( victim->pcdata->clan == clan )
	  send_to_char( "This player already belongs to your crime family!\n\r", ch );
	else
	  send_to_char( "This player already belongs to an organization!\n\r", ch );
	return;
      }
      else if ( victim->pcdata->clan->clan_type == CLAN_GOV )
      {
	if ( victim->pcdata->clan == clan )
	  send_to_char( "This player already belongs to your government!\n\r", ch );
	else
	  send_to_char( "This player already belongs to an organization!\n\r", ch );
	return;
      }
      else
      {
	if ( victim->pcdata->clan == clan )
	  send_to_char( "This player already belongs to your organization!\n\r", ch );
	else
	  send_to_char( "This player already belongs to an organization!\n\r", ch );
	return;
      }
      
    }

    victim->pcdata->clan = clan;
    STRFREE(victim->pcdata->clan_name);
    victim->pcdata->clan_name = QUICKLINK( clan->name );
    victim->pcdata->rank_sn = get_low_authority_sn(clan);
    victim->pcdata->clanlevel = clan->ranks[victim->pcdata->rank_sn]->slot;
    act( AT_MAGIC, "You induct $N into $t", ch, clan->name, victim, TO_CHAR );
    act( AT_MAGIC, "$n inducts $N into $t", ch, clan->name, victim, TO_NOTVICT );
    act( AT_MAGIC, "$n inducts you into $t", ch, clan->name, victim, TO_VICT );
    update_roster( victim, ADD_ROSTER );
    save_char_obj( victim );
    return;
}

void do_outcast( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CLAN_DATA *clan;
    char buf[MAX_STRING_LENGTH];
    sh_int currank;
    sh_int ch_rank;

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    clan = ch->pcdata->clan;

    if ( (ch->pcdata && ch->pcdata->bestowments
    &&    is_name("outcast", ch->pcdata->bestowments))
    ||   !str_cmp( ch->name, clan->leader  ) 
    ||   clan_perform_action( ch, RANK_OUTCAST) )
	;
    else
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }


    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Outcast whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_world_pc( ch, arg ) ) == NULL )
    {
	send_to_char( "That player is not here.\n\r", ch);
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	    send_to_char( "Kick yourself out of your own clan?\n\r", ch );
	    return;
    }
 
    if ( victim->pcdata->clan != ch->pcdata->clan )
    {
	    send_to_char( "This player does not belong to your clan!\n\r", ch );
	    return;
    }
    
    {  /* Rank Checking - Lajos */
       if( !ch_has_authority( ch, victim ) )
       {
          send_to_char( "You cannot outcast your superiors.\n\r", ch);
          return;
       }
    }
  
    currank = rank_slot_to_sn( clan, victim->pcdata->clanlevel );
    ch_rank = rank_slot_to_sn( clan, ch->pcdata->clanlevel );

    if( IS_SET( clan->ranks[currank]->flags, RANK_LOCKED) && !IS_SET( clan->ranks[ch_rank]->flags, RANK_LEADER ) )
    {
       send_to_char( "Only the clan leader has the authority.\n\r", ch);
       return;
    }

    if ( victim->speaking & LANG_CLAN )
        victim->speaking = LANG_BASIC;
    REMOVE_BIT( victim->speaks, LANG_CLAN );
    update_roster( victim, REMOVE_ROSTER );
    victim->pcdata->clan = NULL;
    STRFREE(victim->pcdata->clan_name);
    victim->pcdata->clan_name = STRALLOC( "" );
    act( AT_MAGIC, "You outcast $N from $t", ch, clan->name, victim, TO_CHAR );
    act( AT_MAGIC, "$n outcasts $N from $t", ch, clan->name, victim, TO_ROOM );
    act( AT_MAGIC, "$n outcasts you from $t", ch, clan->name, victim, TO_VICT );
    sprintf(buf, "%s has been outcast from %s!", victim->name, clan->name);
    echo_to_all(AT_MAGIC, buf, ECHOTAR_ALL);
    
    DISPOSE( victim->pcdata->bestowments );
    victim->pcdata->bestowments = str_dup("");
    
    save_char_obj( victim );	/* clan gets saved when pfile is saved */
    return;
}

void do_setclan( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    CLAN_DATA *clan;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    if ( arg1[0] == '\0' )
    {
	send_to_char( "Usage: setclan <clan> <field> <leader|number1|number2> <player>\n\r", ch );
	send_to_char( "\n\rField being one of:\n\r", ch );
	send_to_char( " leader number1 number2 subclan\n\r", ch ); 
	send_to_char( " members board recall storage\n\r", ch );
	send_to_char( " funds trooper1 trooper2 jail", ch );	
	send_to_char( " guard1 guard2 patrol1 patrol2\n\r", ch );
	if ( get_trust( ch ) >= LEVEL_SUB_IMPLEM )
	{
	  send_to_char( " name filename desc\n\r", ch );
	}
	return;
    }

    clan = get_clan( arg1 );
    if ( !clan )
    {
	send_to_char( "No such clan.\n\r", ch );
	return;
    }

    if ( !strcmp( arg2, "leader" ) )
    {
	STRFREE( clan->leader );
	clan->leader = STRALLOC( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "subclan" ) )
    {
        CLAN_DATA *subclan;
        subclan = get_clan( argument );
        if ( !subclan )
        {
            send_to_char( "Subclan is not a clan.\n\r", ch );
            return;
        }
        if ( subclan->clan_type == CLAN_SUBCLAN || subclan->mainclan )
        {
            send_to_char( "Subclan is already part of another organization.\n\r", ch );
            return;
        }
        if ( subclan->first_subclan )
        {
            send_to_char( "Subclan has subclans of its own that need removing first.\n\r", ch );
            return;
        }
        subclan->clan_type = CLAN_SUBCLAN;
        subclan->mainclan = clan;
        LINK(subclan, clan->first_subclan, clan->last_subclan, next_subclan, prev_subclan );
	save_clan( clan );
	save_clan( subclan );
	return;
    }

    if ( !strcmp( arg2, "board" ) )
    {
	clan->board = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "members" ) )
    {
	clan->members = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "funds" ) )
    {
	clan->funds = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }
    if ( !strcmp( arg2, "storage" ) )
    {
        int oldstoreroom;
        oldstoreroom = clan->storeroom;
	clan->storeroom = atoi( argument );
        if( get_room_index(clan->storeroom )!= NULL )
        {
           save_clan_storeroom( ch, clan );
           ROOM_INDEX_DATA *storeroom;
           storeroom = get_room_index(clan->storeroom);
           if( !IS_SET(storeroom->room_flags, ROOM_CLANSTOREROOM) )
             SET_BIT(storeroom->room_flags, ROOM_CLANSTOREROOM );
           fold_area( storeroom->area, storeroom->area->filename, FALSE );
        }
        else
        {
           clan->storeroom = oldstoreroom;
           send_to_char("New Storage MUST EXIST.\n\r", ch);
           return;
        }
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "guard1" ) )
    {
	clan->guard1 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "jail" ) )
    {
	clan->jail = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "guard2" ) )
    {
	clan->guard2 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "trooper1" ) )
    {
	clan->trooper1 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "trooper2" ) )
    {
	clan->trooper2 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }
    if ( !strcmp( arg2, "patrol1" ) )
    {
	clan->patrol1 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "patrol2" ) )
    {
	clan->patrol2 = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( get_trust( ch ) < LEVEL_SUB_IMPLEM )
    {
	do_setclan( ch, "" );
	return;
    }
    
    if ( !strcmp( arg2, "type" ) )
    {
        if ( clan->mainclan )
        {
            UNLINK ( clan , clan->mainclan->first_subclan, clan->mainclan->last_subclan, next_subclan, prev_subclan );
            clan->mainclan = NULL;
	}
	if ( !str_cmp( argument, "crime" ) )
	  clan->clan_type = CLAN_CRIME;
	else
	if ( !str_cmp( argument, "gov" ) )
	  clan->clan_type = CLAN_GOV;
	else
	if ( !str_cmp( argument, "misc" ) )  /*added by shriak to make*/
	  clan->clan_type = CLAN_MISC;       /*certain clans invis */
	else					/*sith-clan hehe*/
	  clan->clan_type = 0;
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    if ( !strcmp( arg2, "name" ) )
    {
         CHAR_DATA *wch;
         SHIP_DATA *ship;
/* Update the current members/mobs/ships online.
 * Arcturus */
         for ( wch = first_char; wch; wch = wch->next )
         {
           if(IS_NPC(wch))
           {
              if(!str_cmp(wch->mob_clan, clan->name) )
              {
                 STRFREE( wch->mob_clan );
                 wch->mob_clan = STRALLOC(argument);
              }
              continue;
           }
           else
           { 
              if(!IS_CLANNED(wch) )
                 continue;
              if(!str_cmp( wch->pcdata->clan->name, clan->name ) )
              { 
                 STRFREE( wch->pcdata->clan_name );
                 wch->pcdata->clan_name = STRALLOC(argument);
              }
              continue;
           }
        }         
        for ( ship = first_ship; ship; ship = ship->next )
        {
           if(!str_cmp(clan->name, ship->owner) )
           {
              STRFREE(ship->owner);
              ship->owner = STRALLOC( argument );
          }
        }
	STRFREE( clan->name );
	clan->name = STRALLOC( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }
    /* A little more tricky because of clan filename related dependencies.
     * Fixed up to work properly with current clan structure dependencies.
     * -Arcturus 
     */
    if ( !strcmp( arg2, "filename" ) )
    {
        char filename[256];
        char newfilename[256];
        sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".pol");
        sprintf( newfilename, "%s%s%s", CLAN_DIR, argument, ".pol");
        rename(filename, newfilename );
        sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".vault");
        sprintf( newfilename, "%s%s%s", CLAN_DIR, argument, ".vault");
        rename(filename, newfilename );
        sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".roster");
        sprintf( newfilename, "%s%s%s", CLAN_DIR, argument, ".roster");
        rename(filename, newfilename );
        sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".rank");
        sprintf( newfilename, "%s%s%s", CLAN_DIR, argument, ".rank");
        rename( filename, newfilename );
        sprintf( filename, "%s%s", CLAN_DIR, clan->filename);
        remove( filename );
        STRFREE( clan->filename );
	clan->filename = str_dup( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	write_clan_list( );
	return;
    }

    if ( !strcmp( arg2, "desc" ) )
    {
	STRFREE( clan->description );
	clan->description = STRALLOC( argument );
	send_to_char( "Done.\n\r", ch );
	save_clan( clan );
	return;
    }

    do_setclan( ch, "" );
    return;
}

void do_setplanet( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];

    char arg2[MAX_INPUT_LENGTH];
    char arg3[MAX_INPUT_LENGTH];
    PLANET_DATA *planet;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );
    if ( arg1[0] == '\0' )
    {
	send_to_char( "Usage: setplanet <planet> <field> [value]\n\r", ch );
	send_to_char( "\n\rField being one of:\n\r", ch );
	send_to_char( " base_value flags\n\r", ch ); 
	send_to_char( " name filename starsystem governed_by pop_support\n\r", ch );
	send_to_char( " resource produces consumes\n\r", ch );
	return;
    }

    planet = get_planet( arg1 );
    if ( !planet )
    {
	send_to_char( "No such planet.\n\r", ch );
	return;
    }

    if ( !strcmp( arg2, "pop_support" ) )
    {
        planet->pop_support = atof(argument);
        send_to_char("Done.\n\r", ch);
        save_planet( planet );
        return;
    }
    if ( !strcmp( arg2, "name" ) )
    {
	STRFREE( planet->name );
	planet->name = STRALLOC( argument );
	send_to_char( "Done.\n\r", ch );
	save_planet( planet );
	return;
    }

    if ( !strcmp( arg2, "governed_by" ) )
    {
        CLAN_DATA *clan;
        clan = get_clan( argument );
        if ( clan )
        { 
           planet->governed_by = clan;
           send_to_char( "Done.\n\r", ch ); 
       	   save_planet( planet );
        }
        else if( !str_cmp(argument, "none") )
        {
          planet->governed_by = NULL;
          send_to_char("Done.\n\r", ch);
          save_planet(planet);
        }
        else
           send_to_char( "No such clan.\n\r", ch ); 
	return;
    }
    if ( !strcmp( arg2, "resource"))
    {
       int cargonum;
       argument = one_argument(argument, arg3);
       cargonum = get_cargo_num(arg3);
       if(cargonum == CARGO_NONE)
       {
          if(is_number(arg3))
             cargonum = atoi(arg3);
       }
       if(cargonum != CARGO_NONE && cargonum <= top_cargo_sn)
       {
          planet->resource[cargonum] = atoi(argument);
          send_to_char("done.\n\r", ch );
          update_cargo_costs( planet );
          save_planet( planet );
          return;
       }
       send_to_char("No such resource type\r\n", ch);
       return;
    }
    if ( !strcmp( arg2, "produces"))
    {
       int cargonum;
       argument = one_argument(argument, arg3);
       cargonum = get_cargo_num(arg3);
       if(cargonum == CARGO_NONE)
       {
          if(is_number(arg3))
             cargonum = atoi(arg3);
       }
       if(cargonum != CARGO_NONE && cargonum <= top_cargo_sn)
       {
          planet->produces[cargonum] = atoi(argument);
          send_to_char("done.\n\r", ch );
          save_planet( planet );
          return;
       }
       send_to_char("No such resource type\r\n", ch);
       return;
    }
    if ( !strcmp( arg2, "consumes"))
    {
       int cargonum;
       argument = one_argument(argument, arg3);
       cargonum = get_cargo_num(arg3);
       if(cargonum == CARGO_NONE)
       {
          if(is_number(arg3))
             cargonum = atoi(arg3);
       }
       if(cargonum != CARGO_NONE && cargonum <= top_cargo_sn)
       {
          planet->consumes[cargonum] = atoi(argument);
          send_to_char("done.\n\r", ch );
          update_cargo_costs(planet);
          save_planet( planet );
          return;
       }
       send_to_char("No such resource type\r\n", ch);
       return;
    }
    if ( !strcmp( arg2, "starsystem" ) )
    {
        SPACE_DATA *starsystem;
        
        if ((starsystem=planet->starsystem) != NULL)
          UNLINK(planet, starsystem->first_planet, starsystem->last_planet, next_in_system, prev_in_system);
	if ( (planet->starsystem = starsystem_from_name(argument)) )
        {
           starsystem = planet->starsystem;
           LINK(planet, starsystem->first_planet, starsystem->last_planet, next_in_system, prev_in_system);	
           send_to_char( "Done.\n\r", ch );
	}
	else 
	       	send_to_char( "No such starsystem.\n\r", ch );
	save_planet( planet );
	return;
    }

    if ( !strcmp( arg2, "filename" ) )
    {
	DISPOSE( planet->filename );
	planet->filename = str_dup( argument );
	send_to_char( "Done.\n\r", ch );
	save_planet( planet );
	write_planet_list( );
	return;
    }

    if ( !strcmp( arg2, "base_value" ) )
    {
	planet->base_value = atoi( argument );
	send_to_char( "Done.\n\r", ch );
	save_planet( planet );
	return;
    }
 
    if ( !strcmp( arg2, "flags" ) )
    {
        char farg[MAX_INPUT_LENGTH];
        
        argument = one_argument( argument, farg); 
        
        if ( farg[0] == '\0' )
        {
           send_to_char( "Possible flags: nocapture\n\r", ch );
           return;
        }
        
        for ( ; farg[0] != '\0' ; argument = one_argument( argument, farg) )
        {
            if ( !str_cmp( farg, "nocapture" ) )
               TOGGLE_BIT( planet->flags, PLANET_NOCAPTURE );
            else
               ch_printf( ch , "No such flag: %s\n\r" , farg );
	}
	send_to_char( "Done.\n\r", ch );
	save_planet( planet );
	return;
    }

    do_setplanet( ch, "" );
    return;
}

void do_showclan( CHAR_DATA *ch, char *argument )
{   
    CLAN_DATA *clan;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    if ( argument[0] == '\0' )
    {
	send_to_char( "Usage: showclan <clan>\n\r", ch );
	return;
    }

    clan = get_clan( argument );
    if ( !clan )
    {
	send_to_char( "No such clan.\n\r", ch );
	return;
    }

    ch_printf( ch, "&w&z%s      &w: &w&z%s\n\r&w&zFilename&w: %s\n\r",
			clan->clan_type == CLAN_CRIME ? "Crime Family " : 
			    clan->clan_type == CLAN_GOV ? "Government " : "Organization ",
    			clan->name,
    			clan->filename);
    ch_printf( ch, "&w&zDescription&w: %s\n\r&w&zLeader: &w%s\n\r",
    			clan->description,
    			clan->leader );
    ch_printf( ch, "&w&zPKills&w:   %6d    &w&zPDeaths&w: %6d\n\r",
    			clan->pkills,
    			clan->pdeaths );
    ch_printf( ch, "&w&zMKills&w:   %6d    &w&zMDeaths&w: %6d\n\r",
    			clan->mkills,
    			clan->mdeaths );
    ch_printf( ch, "&w&zType&w:     %d\n\r",
    			clan->clan_type );
    ch_printf( ch, "&w&zMembers&w:  %5d\n\r",
    			clan->members );
    ch_printf( ch, "&w&zBoard&w:    %5d   &w&zJail&w:     %ld\n\r",
    			clan->board, clan->jail);
    ch_printf( ch, "&w&zGuard1&w:   %5d   &w&zGuard2&w:   %5d\n\r",
    			clan->guard1,
    			clan->guard2 );
    ch_printf( ch, "&w&zPatrol1&w:  %5d   &w&zPatrol2&w:  %5d\n\r",
    			clan->patrol1,
    			clan->patrol2 );
    ch_printf( ch, "&w&zTrooper1&w: %5d   &w&zTrooper2&w: %5d\n\r",
    			clan->trooper1,
    			clan->trooper2 );
    ch_printf( ch, "&w&zFunds&w: %ld\n\r",
    			clan->funds );
    ch_printf( ch, "&w&zStorage&w:  %5d\n\r", clan->storeroom );
    return;
}

void do_showplanet( CHAR_DATA *ch, char *argument )
{   
    PLANET_DATA *planet;
    AREA_DATA *area;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    if ( argument[0] == '\0' )
    {
	send_to_char( "Usage: showplanet <planet>\n\r", ch );
	return;
    }

    planet = get_planet( argument );
    if ( !planet )
    {
	send_to_char( "No such planet.\n\r", ch );
	return;
    }

    ch_printf( ch, "&w&zPlanet:&w %s\n\r&w&zFilename&w: %s\n\r",
    			planet->name,
    			planet->filename);
    ch_printf( ch, "&w&zAreas&w:&w ");
    for ( area = planet->first_area ; area ; area = area->next_on_planet )
        ch_printf( ch , "%s,  ", area->filename );
    ch_printf( ch, "\n\r" );
    ch_printf( ch, "&w&zGoverned By&w: %s\n\r&w&zFlags&w: %s\n\r",
               planet->governed_by ? planet->governed_by->name : "None",
               IS_SET(planet->flags, PLANET_NOCAPTURE ) ? "nocapture" : "" );
    ch_printf( ch, "&w&zValue&w:&w %-10d&w&z/&w%-10d   ",
               get_taxes(planet) , planet->base_value);
    ch_printf( ch, "&w&zPopulation&w:&w %-5d   &w&zPop Support&w: %.1f\n\r",
               planet->population , planet->pop_support );
    ch_printf( ch, "\n\r" );
    return;
}

/* Originally extremely buggy for some reason. 
 * Probably because of changes in clan data throughout the time
 * but this function was never updated. Until now, its pretty stable
 * for the muds current clan structure.
 * -Arcturus 
 */
void do_makeclan( CHAR_DATA *ch, char *argument )
{
    char filename[256];
    CLAN_DATA *clan;

    if ( !argument || argument[0] == '\0' )
    {
	send_to_char( "Usage: makeclan <clan name>\n\r", ch );
	return;
    }
    
    if((clan = get_clan(argument)) != NULL )
    {
        send_to_char("That clan already exists.\n\r", ch);
        return;
    }

    CREATE( clan, CLAN_DATA, 1 );
    LINK( clan, first_clan, last_clan, next, prev );
    clan->next_subclan  = NULL;
    clan->prev_subclan  = NULL;
    clan->last_subclan  = NULL;
    clan->first_subclan = NULL;    
    clan->mainclan      = NULL;
    clan->clan_type     = CLAN_CRIME;
    clan->name		= STRALLOC( argument );
    clan->description	= STRALLOC( "" );
    clan->leader	= STRALLOC( "" );
    clan->tmpstr	= STRALLOC( "" );
    /* Clan Rank Information */
    /* Setting of the clan Filename */
    sprintf( filename, "%s%s", argument, ".clan");
    clan->filename      = STRALLOC( filename );
    /* Create necessary files */
    /* Without these files clans will not work properly. */
    initialize_politics( clan );
    add_new_pol( clan );
    clan->top_rank = -1;
    init_clanranks( clan );
    /* Save the clan */
    save_clan( clan );
    /* Update the list */
    write_clan_list( );
    send_to_char("Clan creation complete.\n\r", ch);
    return;
}

void do_makeplanet( CHAR_DATA *ch, char *argument )
{
    char filename[256];
    PLANET_DATA *planet;
    bool found;

    if ( !argument || argument[0] == '\0' )
    {
	send_to_char( "Usage: makeplanet <planet name>\n\r", ch );
	return;
    }

    found = FALSE;
    sprintf( filename, "%s%s", PLANET_DIR, strlower(argument) );

    CREATE( planet, PLANET_DATA, 1 );
    LINK( planet, first_planet, last_planet, next, prev );
    planet->governed_by = NULL;
    planet->next_in_system = NULL;
    planet->prev_in_system = NULL;
    planet->starsystem = NULL ;
    planet->first_area = NULL;
    planet->last_area = NULL;
    planet->first_guard = NULL;
    planet->last_guard = NULL;
    planet->name		= STRALLOC( argument );
    planet->flags               = 0;
}

void do_clans( CHAR_DATA *ch, char *argument )
{
    CLAN_DATA *clan;
    PLANET_DATA *planet;
    int count = 0;
    int pCount = 0;
    int support;
    long revenue;

    if(IS_NPC(ch))
    {
        send_to_char("And you care about clans because...", ch);
        return;
    }

    for ( clan = first_clan; clan; clan = clan->next )
    {
        if ( clan->clan_type != CLAN_GOV 
          && clan->clan_type != CLAN_PLAIN )
          continue;

        pCount = 0;
        support = 0;
        revenue = 0;

        for ( planet = first_planet ; planet ; planet = planet->next )
        {
          if ( clan == planet->governed_by )
          {
            support += planet->pop_support;
            pCount++;
            revenue += get_taxes(planet);
          }
        } /*end our planet for loop*/

        if ( pCount > 1)
           support /= pCount;

        ch_printf( ch, "&r&zOrganization&w: &z&b%s&w\n\r",
                   clan->name);
        ch_printf( ch, "  &zPlanets&w: &z&B%-2d&W       &zAvg Pop Support&w: &W&B%-3d&W    &zRevenue&w: &W&B%-10ld&w\n\r",
                   pCount,support,revenue);
        ch_printf( ch, "  &zDivision             Leader             &zMembers&w/&zFunds&w\n\r");
        ch_printf( ch, "  &z&b%-20s&w&B  %-10s           %-2d   %-3d&w \n\r",
                  "Main", clan->leader, clan->members, clan->funds );
        if ( clan->first_subclan )
        {
           CLAN_DATA *subclan;

           for ( subclan = clan->first_subclan ; subclan ; subclan = subclan->next_subclan )
               ch_printf( ch, "  &z&b%-20s &B%-10s            %-2d   %-3d&w \n\r",subclan->name, subclan->leader,  subclan->members, subclan->funds );
        }
        ch_printf( ch , "&w\n\r" );
        count++;
    }

    ch_printf( ch, "&w&zMisc. Organizations    Leader              Members&w/&zFunds&w\n\r");
    for ( clan = first_clan; clan; clan = clan->next )
    {
        if ( clan->clan_type != CLAN_MISC )
                continue;
        ch_printf( ch, "&z&b%-22s &B%-10s            %-2d   %-3d&w\n\r",clan->name, clan->leader, clan->members, clan->funds );

        count++;
    }

    ch_printf( ch, "\n\r&w&zCrime Organizations    Leader              Members&w/&zFunds\n\r");

    for ( clan = first_clan; clan; clan = clan->next )
    {
        if ((clan->clan_type == CLAN_CRIME) ) 
           ch_printf( ch, "&z&b%-22s &B%-10s            %-2d   %-3d&w \n\r",clan->name, clan->leader, clan->members, clan->funds );
        else
           continue;
        count++;
    }

    if ( !count )
    {
        set_char_color( AT_BLOOD, ch);
        send_to_char( "There are no organizations currently formed.\n\r", ch );
    }

    set_char_color( AT_WHITE, ch );
    send_to_char( "\n\r&zSee also&w:&B Planets \n\r", ch );

}

void do_planets( CHAR_DATA *ch, char *argument )
{
    PLANET_DATA *planet;
    int count = 0;
    AREA_DATA   *area;

    set_char_color( AT_WHITE, ch );
    for ( planet = first_planet; planet; planet = planet->next )
    {
        ch_printf( ch, "&w&zPlanet&w: &z&b%-15s   &w&zGoverned By&w:&w &B%s %s\n\r",
                   planet->name ,
                   planet->governed_by ? planet->governed_by->name : "",
                   IS_SET(planet->flags, PLANET_NOCAPTURE ) ? "&w&z&b(&Bpermanent&w&z&b)&w" : "" );
        ch_printf( ch, "&w&zValue&w:&w &B%-10d&w&z/&w&B%-10d   ",
                   get_taxes(planet) , planet->base_value);
        ch_printf( ch, "&w&zPopulation&w:&w &B%-5d   &w&z Pop Support&w&z:&w&B %.1f\n\r",
                   planet->population , planet->pop_support );
        if ( IS_IMMORTAL(ch) )
        {
          ch_printf( ch, "&w&zAreas&w:&w &B");
          for ( area = planet->first_area ; area ; area = area->next_on_planet )
             ch_printf( ch , "%s,  ", area->filename );
          ch_printf( ch, "\n\r" );
        }
        ch_printf( ch, "\n\r" );

        count++;
    }

    if ( !count )
    {
        set_char_color( AT_BLOOD, ch);
        send_to_char( "There are no planets currently formed.\n\r", ch );
    }

}

void do_shove( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    int exit_dir;
    EXIT_DATA *pexit;
    CHAR_DATA *victim;
    bool nogo;
    ROOM_INDEX_DATA *to_room;    
    int chance;  
    int temp;

    argument = one_argument( argument, arg );
    argument = one_argument( argument, arg2 );

    
    if ( arg[0] == '\0' )
    {
	send_to_char( "Shove whom?\n\r", ch);
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch);
	return;
    }

    if (victim == ch)
    {
	send_to_char("You shove yourself around, to no avail.\n\r", ch);
	return;
    }
    
    if ( (victim->position) != POS_STANDING )
    {
	act( AT_PLAIN, "$N isn't standing up.", ch, NULL, victim, TO_CHAR );
	return;
    }

    if ( arg2[0] == '\0' )
    {
	send_to_char( "Shove them in which direction?\n\r", ch);
	return;
    }

    exit_dir = get_dir( arg2 );
    if ( IS_SET(victim->in_room->room_flags, ROOM_SAFE)
    &&  get_timer(victim, TIMER_SHOVEDRAG) <= 0)
    {
	send_to_char("That character cannot be shoved right now.\n\r", ch);
	return;
    }
    if( IS_NPC( victim ) )
    {
        send_to_char("You can only shove player characters.\n\r", ch);
        return;
    }

    temp = victim->position;
    victim->position = POS_SHOVE;
    nogo = FALSE;
    if ((pexit = get_exit(ch->in_room, exit_dir)) == NULL )
      nogo = TRUE;
    else
    if ( IS_SET(pexit->exit_info, EX_CLOSED)
    && (!IS_AFFECTED(victim, AFF_PASS_DOOR)
    ||   IS_SET(pexit->exit_info, EX_NOPASSDOOR)) )
      nogo = TRUE;
    if ( nogo )
    {
	send_to_char( "There's no exit in that direction.\n\r", ch );
        victim->position = temp;
	return;
    }
    to_room = pexit->to_room;
    
    if (ch->in_room->area != to_room->area
    &&  !in_hard_range( victim, to_room->area ) )
    {
      send_to_char("That character cannot enter that area.\n\r", ch);
      victim->position = temp;
      return;
    }

chance = 50;

/* Add 3 points to chance for every str point above 15, subtract for 
below 15 */

chance += ((get_curr_str(ch) - 15) * 3);

chance += (ch->top_level - victim->top_level);
 
/* Debugging purposes - show percentage for testing */

/* sprintf(buf, "Shove percentage of %s = %d", ch->name, chance);
act( AT_ACTION, buf, ch, NULL, NULL, TO_ROOM );
*/

if (chance < number_percent( ))
{
  send_to_char("You failed.\n\r", ch);
  victim->position = temp;
  return;
}
    act( AT_ACTION, "You shove $M.", ch, NULL, victim, TO_CHAR );
    act( AT_ACTION, "$n shoves you.", ch, NULL, victim, TO_VICT );
    move_char( victim, get_exit(ch->in_room,exit_dir), 0);
    if ( !char_died(victim) )
      victim->position = temp;
    WAIT_STATE(ch, 12);
    /* Remove protection from shove/drag if char shoves -- Blodkai */
    if ( IS_SET(ch->in_room->room_flags, ROOM_SAFE)   
    &&   get_timer(ch, TIMER_SHOVEDRAG) <= 0 )
      add_timer( ch, TIMER_SHOVEDRAG, 10, NULL, 0 );
}

void do_drag( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    int exit_dir;
    CHAR_DATA *victim;
    EXIT_DATA *pexit;
    ROOM_INDEX_DATA *to_room;
    bool nogo;
    int chance;

    argument = one_argument( argument, arg );
    argument = one_argument( argument, arg2 );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Drag whom?\n\r", ch);
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch);
	return;
    }

    if ( victim == ch )
    {
	send_to_char("You take yourself by the scruff of your neck, but go nowhere.\n\r", ch);
	return; 
    }

    if ( IS_NPC(victim) )
    {
	send_to_char("You can only drag player characters.\n\r", ch);
	return;
    }

    if ( victim->fighting )
    {
        send_to_char( "You try, but can't get close enough.\n\r", ch);
        return;
    }
          
    if ( arg2[0] == '\0' )
    {
	send_to_char( "Drag them in which direction?\n\r", ch);
	return;
    }

    exit_dir = get_dir( arg2 );

    if ( IS_SET(victim->in_room->room_flags, ROOM_SAFE)
    &&   get_timer( victim, TIMER_SHOVEDRAG ) <= 0)
    {
	send_to_char("That character cannot be dragged right now.\n\r", ch);
	return;
    }

    nogo = FALSE;
    if ((pexit = get_exit(ch->in_room, exit_dir)) == NULL )
      nogo = TRUE;
    else
    if ( IS_SET(pexit->exit_info, EX_CLOSED)
    && (!IS_AFFECTED(victim, AFF_PASS_DOOR)
    ||   IS_SET(pexit->exit_info, EX_NOPASSDOOR)) )
      nogo = TRUE;
    if ( nogo )
    {
	send_to_char( "There's no exit in that direction.\n\r", ch );
	return;
    }

    to_room = pexit->to_room;

    if (ch->in_room->area != to_room->area
    && !in_hard_range( victim, to_room->area ) )
    {
      send_to_char("That character cannot enter that area.\n\r", ch);
      return;
    }
    
    chance = 50;
    

/*
sprintf(buf, "Drag percentage of %s = %d", ch->name, chance);
act( AT_ACTION, buf, ch, NULL, NULL, TO_ROOM );
*/
if (chance < number_percent( ))
{
  send_to_char("You failed.\n\r", ch);
  return;
}
    if ( victim->position < POS_STANDING )
    {
	sh_int temp;

	temp = victim->position;
	victim->position = POS_DRAG;
	act( AT_ACTION, "You drag $M into the next room.", ch, NULL, victim, TO_CHAR ); 
	act( AT_ACTION, "$n grabs your hair and drags you.", ch, NULL, victim, TO_VICT ); 
	move_char( victim, get_exit(ch->in_room,exit_dir), 0);
	if ( !char_died(victim) )
	  victim->position = temp;
/* Move ch to the room too.. they are doing dragging - Scryn */
	move_char( ch, get_exit(ch->in_room,exit_dir), 0);
	WAIT_STATE(ch, 12);
	return;
    }
    send_to_char("You cannot do that to someone who is standing.\n\r", ch);
    return;
}

void do_enlist( CHAR_DATA *ch, char *argument )
{

        CLAN_DATA *clan;
        
	if ( IS_NPC(ch) || !ch->pcdata )
	{
	    send_to_char( "You can't do that.\n\r", ch );
	    return;
	}
        
        if ( ch->pcdata->clan )
        {
            ch_printf( ch , "You will have to resign from %s before you can join a new organization.\n\r", ch->pcdata->clan->name );
            return;
        }
        
        if ( IS_SET( ch->in_room->room_flags , ROOM_R_RECRUIT ) )
           clan = get_clan( "New Republic" ); 
        else if ( IS_SET( ch->in_room->room_flags , ROOM_E_RECRUIT ) )
           clan = get_clan( "The Empire" ); 
        else 
        {
            send_to_char( "You don't seem to be in a recruitment office.\n\r", ch );
	    return;
        }   
        
        if ( !clan )
        {
            send_to_char( "They don't seem to be recruiting right now.\n\r", ch );
	    return;
        }   

        SET_BIT( ch->speaks, LANG_CLAN );
	STRFREE( ch->pcdata->clan_name );
	ch->pcdata->clan_name = QUICKLINK( clan->name );
	ch->pcdata->clan = clan;
        ch->pcdata->rank_sn   = get_low_authority_sn(clan);
        ch->pcdata->clanlevel = clan->ranks[ch->pcdata->rank_sn]->slot;
	ch_printf( ch, "Welcome to %s.\n\r", clan->name );
        if(IS_SET(ch->act, PLR_SOUND) )
        {
           if(!str_cmp(ch->pcdata->clan->name, "New Republic") )
              send_to_char("!!SOUND(nreptheme.wav V=100 P=100 T=sound)\n\r", ch);
           else if(!str_cmp(ch->pcdata->clan->name, "The Empire") )
              send_to_char("!!SOUND(emptheme.wav V=100 P=100 T=sound)\n\r", ch);
        }
        save_clan ( clan );
	return;

}

void do_resign( CHAR_DATA *ch, char *argument )
{
 
       	CLAN_DATA *clan;
        long lose_exp;    
        char buf[MAX_STRING_LENGTH];
            
        if ( IS_NPC(ch) || !ch->pcdata )
	{
	    send_to_char( "You can't do that.\n\r", ch );
	    return;
	}
        
        clan =  ch->pcdata->clan;
        
        if ( clan == NULL )
        {
	    send_to_char( "You have to join an organization before you can quit it.\n\r", ch );
	    return;
	}
       if ( !str_cmp( ch->name, ch->pcdata->clan->leader ) )
       {
           ch_printf( ch, "You can't resign from %s ... you are the leader!\n\r", clan->name );
           return;
       }
    update_roster( ch, REMOVE_ROSTER );
    if ( ch->speaking & LANG_CLAN )
      ch->speaking = LANG_BASIC;
    REMOVE_BIT( ch->speaks, LANG_CLAN );
    ch->pcdata->clan = NULL;
    STRFREE(ch->pcdata->clan_name);
    ch->pcdata->clan_name = STRALLOC( "" );
    act( AT_MAGIC, "You resign your position in $t", ch, clan->name, NULL , TO_CHAR );
    sprintf(buf, "%s has quit %s!", ch->name, clan->name);
    echo_to_all(AT_MAGIC, buf, ECHOTAR_ALL);

    lose_exp = UMAX( ch->experience[LEADERSHIP_ABILITY] - exp_level( ch->skill_level[LEADERSHIP_ABILITY]  ) , 0 );
    ch_printf( ch, "You lose %ld leadership experience.\n\r", lose_exp ); 
    ch->experience[LEADERSHIP_ABILITY] -= lose_exp; 

    DISPOSE( ch->pcdata->bestowments );
    ch->pcdata->bestowments = str_dup("");

    save_char_obj( ch );
    save_clan( clan ); /* clan gets saved with CH only when ch is part of the clan. */    
    return;

}

void do_clan_withdraw( CHAR_DATA *ch, char *argument )
{
    CLAN_DATA *clan;
    long       amount;
    
    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "You don't seem to belong to an organization to withdraw funds from...\n\r", ch );
	return;
    }

    if (!ch->in_room || !IS_SET(ch->in_room->room_flags, ROOM_BANK) )
    {
       send_to_char( "You must be in a bank to do that!\n\r", ch );
       return;
    }
    
    if ( (ch->pcdata && ch->pcdata->bestowments
    &&    is_name("withdraw", ch->pcdata->bestowments))
    ||   !str_cmp( ch->name, ch->pcdata->clan->leader  )
    ||   clan_perform_action(ch, RANK_WITHDRAW) )
	;
    else
    {
   	send_to_char( "&RYour organization hasn't seen fit to bestow you with that ability." ,ch );
   	return;
    }

    clan = ch->pcdata->clan;
    
    amount = atoi( argument );
    
    if ( !amount )
    {
	send_to_char( "How much would you like to withdraw?\n\r", ch );
	return;
    }
    
    if ( amount > clan->funds )
    {
	ch_printf( ch,  "%s doesn't have that much!\n\r", clan->name );
	return;
    }
    
    if ( amount < 0 )
    {
	ch_printf( ch,  "Nice try...\n\r" );
	return;
    }
    
    ch_printf( ch,  "You withdraw %ld credits from %s's funds.\n\r", amount, clan->name );
    
    clan->funds -= amount;
    ch->gold += amount;
    save_clan ( clan );
            
}


void do_clan_donate( CHAR_DATA *ch, char *argument )
{
    CLAN_DATA *clan;
    long       amount;

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "You don't seem to belong to an organization to donate to...\n\r", ch );
	return;
    }

    if (!ch->in_room || !IS_SET(ch->in_room->room_flags, ROOM_BANK) )
    {
       send_to_char( "You must be in a bank to do that!\n\r", ch );
       return;
    }

    clan = ch->pcdata->clan;
    
    amount = atoi( argument );
    
    if ( !amount )
    {
	send_to_char( "How much would you like to donate?\n\r", ch );
	return;
    }

    if ( amount < 0 )
    {
	ch_printf( ch,  "Nice try...\n\r" );
	return;
    }
    
    if ( amount > ch->gold )
    {
	send_to_char( "You don't have that much!\n\r", ch );
	return;
    }
    
    ch_printf( ch,  "You donate %ld credits to %s's funds.\n\r", amount, clan->name );
    if( clan->funds + amount > 2000000000 )
        clan->funds = 2000000000;
    else 
        clan->funds += amount;
    ch->gold -= amount;
    save_clan ( clan );
            
}

void do_capture ( CHAR_DATA *ch , char *argument )
{
   CLAN_DATA *clan;
   PLANET_DATA *planet;
   PLANET_DATA *cPlanet;
   float support = 0.0;
   int pCount = 0;   
   char buf[MAX_STRING_LENGTH];
   
   if ( !ch->in_room || !ch->in_room->area)
      return;   

   if ( IS_NPC(ch) || !ch->pcdata )
   {
       send_to_char ( "huh?\n\r" , ch );
       return;
   }
   
   if ( !ch->pcdata->clan )
   {
       send_to_char ( "You need to be a member of an organization to do that!\n\r" , ch );
       return;
   }
   
   if ( ch->pcdata->clan->mainclan )
      clan = ch->pcdata->clan->mainclan;
   else
      clan = ch->pcdata->clan;
      
   if ( clan->clan_type != CLAN_GOV )
   {
       send_to_char ( "Only Governments may control worlds.\n\r" , ch );
       return;
   }

   if ( ( planet = ch->in_room->area->planet ) == NULL )
   {
       send_to_char ( "You must be on a planet to capture it.\n\r" , ch );
       return;
   }   
   
   if ( clan == planet->governed_by )
   {
       send_to_char ( "Your organization already controls this planet.\n\r" , ch );
       return;
   }
   
   if ( planet->starsystem )
   {
       SHIP_DATA *ship;
       CLAN_DATA *sClan;
              
       for ( ship = planet->starsystem->first_ship ; ship ; ship = ship->next_in_starsystem )
       {
          sClan = get_clan(ship->owner);
          if ( !sClan ) 
             continue;
          if ( sClan->mainclan )
             sClan = sClan->mainclan;
          if ( sClan == planet->governed_by )
          {
             send_to_char ( "A planet cannot be captured while protected by orbiting spacecraft.\n\r" , ch );
             return;
          }
       }
   }

   if ( IS_SET( planet->flags, PLANET_NOCAPTURE ) )
   {
       send_to_char ( "This planet cannot be captured.\n\r" , ch);
       return;
   }

   if ( planet->pop_support > 0 )
   {
       send_to_char ( "The population is not in favour of changing leaders right now.\n\r" , ch );
       return;
   }
   
   for ( cPlanet = first_planet ; cPlanet ; cPlanet = cPlanet->next )
        if ( clan == cPlanet->governed_by )
        {
            pCount++;
            support += cPlanet->pop_support;
        }
   
   if ( support < 0 )
   {
       send_to_char ( "There is not enough popular support for your organization!\n\rTry improving loyalty on the planets that you already control.\n\r" , ch );
       return;
   }
   
   planet->governed_by = clan;
   planet->pop_support = 50;
   
   sprintf( buf , "%s has been captured by %s!", planet->name, clan->name );   
   echo_to_all( AT_RED , buf , 0 );
   
   save_planet( planet );
      
   return; 
}

void do_empower ( CHAR_DATA *ch , char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CLAN_DATA *clan;
    char buf[MAX_STRING_LENGTH];

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    clan = ch->pcdata->clan;

    argument = one_argument( argument, arg );
    argument = one_argument( argument, arg2 );
    if( !clan_perform_action( ch, RANK_EMPOWER ) )
    {
        send_to_char("You lack the rank for that.\n\r", ch);
        return;
    }
    if ( arg[0] == '\0' )
    {
	send_to_char( "Empower whom to do what?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "That player is not here.\n\r", ch);
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	    send_to_char( "Nice try.\n\r", ch );
	    return;
    }
 
    if ( victim->pcdata->clan != ch->pcdata->clan )
    {
	    send_to_char( "This player does not belong to your clan!\n\r", ch );
	    return;
    }

    if (!victim->pcdata->bestowments)
      victim->pcdata->bestowments = str_dup("");

    if ( arg2[0] == '\0' || !str_cmp( arg2, "list" ) )
    {
        ch_printf( ch, "Current bestowed commands on %s: %s.\n\r",
                      victim->name, victim->pcdata->bestowments );
        return;
    }

    if ( !str_cmp( arg2, "none" ) &&  !str_cmp( ch->name, clan->leader ) )
    {
        DISPOSE( victim->pcdata->bestowments );
	victim->pcdata->bestowments = str_dup("");
        ch_printf( ch, "Bestowments removed from %s.\n\r", victim->name );
        ch_printf( victim, "%s has removed your bestowed clan abilities.\n\r", ch->name );
        return;
    }
    else if ( !str_cmp( arg2, "pilot" ) )
    {
      if ( (ch->pcdata && ch->pcdata->bestowments
      &&    is_name("pilot", ch->pcdata->bestowments))
      || !str_cmp( ch->name, clan->leader  ) );
      else
      {
          send_to_char( "Your clan hasn't seen fit to bestow that ability to you!\n\r", ch );
          return;
      }
      sprintf( buf, "%s %s", victim->pcdata->bestowments, arg2 );
      DISPOSE( victim->pcdata->bestowments );
      victim->pcdata->bestowments = str_dup( buf );
      ch_printf( victim, "%s has given you permission to fly clan ships.\n\r", 
             ch->name );
      send_to_char( "Ok, they now have the ability to fly clan ships.\n\r", ch );
    }
    else if ( !str_cmp( arg2, "withdraw" ) )
    {
      if ( (ch->pcdata && ch->pcdata->bestowments
      &&    is_name("withdraw", ch->pcdata->bestowments))
      || !str_cmp( ch->name, clan->leader  ) );
      else
      {
          send_to_char( "Your clan hasn't seen fit to bestow that ability to you!\n\r", ch );
          return;
      }
      sprintf( buf, "%s %s", victim->pcdata->bestowments, arg2 );
      DISPOSE( victim->pcdata->bestowments );
      victim->pcdata->bestowments = str_dup( buf );
      ch_printf( victim, "%s has given you permission to withdraw clan funds.\n\r", 
             ch->name );
      send_to_char( "Ok, they now have the ablitity to withdraw clan funds.\n\r", ch );
    }
    else if ( !str_cmp( arg2, "clanbuyship" ) )
    {
      if ( (ch->pcdata && ch->pcdata->bestowments
      &&    is_name("clanbuyship", ch->pcdata->bestowments))
      || !str_cmp( ch->name, clan->leader  ) );
      else
      {
          send_to_char( "Your clan hasn't seen fit to bestow that ability to you!\n\r", ch );
          return;
      }
      sprintf( buf, "%s %s", victim->pcdata->bestowments, arg2 );
      DISPOSE( victim->pcdata->bestowments );
      victim->pcdata->bestowments = str_dup( buf );
      ch_printf( victim, "%s has given you permission to buy clan ships.\n\r", 
             ch->name );
      send_to_char( "Ok, they now have the ablitity to use clanbuyship.\n\r", ch );
    }
    else if ( !str_cmp( arg2, "induct" ) )
    {
      if ( (ch->pcdata && ch->pcdata->bestowments
      &&    is_name("induct", ch->pcdata->bestowments))
      || !str_cmp( ch->name, clan->leader  ) );
      else
      {
          send_to_char( "Your clan hasn't seen fit to bestow that ability to you!\n\r", ch );
          return;
      }
      sprintf( buf, "%s %s", victim->pcdata->bestowments, arg2 );
      DISPOSE( victim->pcdata->bestowments );
      victim->pcdata->bestowments = str_dup( buf );
      ch_printf( victim, "%s has given you permission to induct new members.\n\r", 
             ch->name );
      send_to_char( "Ok, they now have the ablitity to induct new members.\n\r", ch );
    }
    else if( !str_cmp(arg2, "clansellship" ))
    {
      if ( (ch->pcdata && ch->pcdata->bestowments
      &&    is_name("clansellship", ch->pcdata->bestowments))
      || !str_cmp( ch->name, clan->leader  ) );
      else
      {
          send_to_char( "Your clan hasn't seen fit to bestow that ability to you!\n\r", ch );
          return;
      }
      sprintf( buf, "%s %s", victim->pcdata->bestowments, arg2 );
      DISPOSE( victim->pcdata->bestowments );
      victim->pcdata->bestowments = str_dup( buf );
      ch_printf( victim, "%s has given you permission to sell clan craft.\n\r",
             ch->name );
      send_to_char( "Ok, they now have the ablitity to sell clan craft\n\r", ch );
    }
    else
    {
      send_to_char( "Currently you may empower members with only the following:\n\r", ch ); 
      send_to_char( "\n\rpilot:       ability to fly clan ships\n\r", ch );
      send_to_char(     "withdraw:    ability to withdraw clan funds\n\r", ch );
      send_to_char(     "clanbuyship: ability to buy clan ships\n\r", ch );    
      send_to_char(     "clansellship: ability to sell clan ships.\n\r", ch);
      send_to_char(     "induct:      ability to induct new members\n\r", ch );   
      send_to_char(     "none:        removes bestowed abilities\n\r", ch );    
    }
    
    save_char_obj( victim );	/* clan gets saved when pfile is saved */
    return;


}

long get_taxes( PLANET_DATA *planet )
{
      long gain;
      
      gain = planet->base_value;
      gain += planet->base_value*planet->pop_support/100;
      gain += UMAX(0, planet->pop_support/10 * planet->population);
      
      return gain;
}

/* This was a mess when I got to it, anyways this is extremely clean and should work
 * the way it was originally supposed to. It even kicks people out of clans if they are
 * online and in the wrong clan properly. Very nice for getting rid of clans in those
 * spur of the moment "I want some blood" type things.
 * -Arcturus 
 */
void do_delclan( CHAR_DATA *ch, char *argument )
{
    char filename[256];
    CLAN_DATA *clan;
    CHAR_DATA *wch;
    SHIP_DATA *ship;

    if ( !argument || argument[0] == '\0' )
    {
	send_to_char( "Usage: delclan <clan name>\n\r", ch );
	return;
    }

    clan = get_clan (argument);
    if( clan == NULL )
    {
       send_to_char("Invalid clan name.\n\r", ch);
       return;
    }
    /* Kick everyone out if they are online 
     * Arcturus */
    for ( wch = first_char; wch; wch = wch->next )
    {
       if(IS_NPC(wch))
       {
          if(!str_cmp(wch->mob_clan, clan->name) )
          {
             STRFREE( wch->mob_clan );
             wch->mob_clan = STRALLOC("");
          }
          continue;
       }
       else
       { 
          if(!IS_CLANNED(wch) )
             continue;
          if(!str_cmp( wch->pcdata->clan->name, clan->name ) )
          { 
             wch->pcdata->clan = NULL;
             STRFREE( wch->pcdata->clan_name );
             wch->pcdata->clan_name = STRALLOC("");
          }
          continue;
       }
    }             
   
    free_ranks(clan); /* Unload the ranks */
    /* First unlink the politics... */
    {
       CLAN_DATA *opclan;
       POL_DATA  *politics;
       for(opclan = first_clan; opclan; opclan = opclan->next)
       {
          for(politics = opclan->first_pol; politics; politics = politics->next_pol)
          {
             if(politics->clan != clan)
                continue;
             UNLINK ( politics , opclan->first_pol, opclan->last_pol, next_pol, prev_pol );
             DISPOSE(politics);
             break;
          }
       }
    }
    /* Then unlink it from the clans list. */
    UNLINK( clan, first_clan, last_clan, next, prev );
    /* Then unlink any ship ownership. */
    for( ship = first_ship; ship; ship = ship->next )
    {
       if(!str_cmp(clan->name, ship->owner) )
       {
          STRFREE(ship->owner);
          STRFREE(ship->pilot);
          STRFREE(ship->copilot);
          ship->owner = STRALLOC("");
          ship->pilot = STRALLOC("");
          ship->copilot = STRALLOC("");
       } 
    }
    /* Then start deleting its remnants. */
    sprintf( filename, "%s%s", CLAN_DIR, clan->filename);
    remove (filename);
    sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".pol");
    remove(filename);
    sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".vault");
    remove(filename);
    sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".roster");
    remove(filename);
    sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".rank");
    remove(filename);
    /* Dispose of it */
    DISPOSE(clan); 
    /* Write the new clan list */
    write_clan_list( );
    save_all_politics( );
    send_to_char("Clan deleted.\n\r", ch);
    return;
}

/*
    (link)->prev		= (insert)->prev;		
    if ( !(insert)->prev )					
      (first)			= (link);			
    else							
      (insert)->prev->next	= (link);			
    (insert)->prev		= (link);			
    (link)->next		= (insert);			
*/

void do_imports( CHAR_DATA *ch, char *argument )
{
   PLANET_DATA *planet;
   int cargonum;
   if (argument[0] == '\0')
   {
      send_to_char("Usage: imports <planet>\r\n", ch);
      return;
   }

   planet = get_planet( argument );

   if (!planet)
   {
      send_to_char("&RNo such planet\r\n", ch);
      return;
   }
   ch_printf(ch,"&BImport and Export data for %s:\r\n", planet->name);
   ch_printf(ch, "&GResource                 &CPrice     &PProduces     &RConsumes     &GAmount\r\n");
   ch_printf(ch, "&G--------                 ------    --------     --------     ------\r\n");
   for (cargonum = CARGO_NONE+1; cargonum <= top_cargo_sn; cargonum++ )
   ch_printf(ch,"&G%-18s    &C%5d/ton  &P%6d/ton  &R%6d tons &G%4s%6d tons\r\n",
             cargo_table[cargonum]->name, planet->rcost[cargo_table[cargonum]->sn],
             planet->produces[cargo_table[cargonum]->sn], planet->consumes[cargo_table[cargonum]->sn], " ",
             planet->resource[cargo_table[cargonum]->sn]);
   return;
}

/* New Setrank by Lajos */
void do_setrank(CHAR_DATA *ch, char *argument)
{
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   int sn;
   int newsn;
   int value = 0;   
   CLAN_DATA *clan;

   if( IS_NPC(ch) )
      return;

   if ( !ch->pcdata->clan)
   {
       send_to_char( "You're not in a clan.\n\r", ch );
       return;
   }

   if (  str_cmp( ch->name, ch->pcdata->clan->leader  )  )
   {
       send_to_char( "Only your leader can do that!\n\r", ch );
       return;
   }

   clan = ch->pcdata->clan;

   argument = one_argument(argument, arg1);

   if( !str_cmp( arg1, "add" ) )
   {
      if( argument[0] == '\0' )
      {
           send_to_char("Syntax: setrank add <newrank>\n\r", ch);
           return; 
      }
      if( (newsn = get_rank_by_name( clan, stripclr(argument) )) != -1 )
      {
         send_to_char("That name is already in use by another rank.\n\r", ch);
         return;
      }

      sn = add_rank( clan );

      if( sn == -1 )
      { 
         send_to_char("Unable to add additional ranks.\n\r", ch);
         return;
      }
      STRFREE( clan->ranks[sn]->name );
      clan->ranks[sn]->name = STRALLOC( stripclr(argument) );
      send_to_char("Done.\n\r", ch);
      save_ranks( clan );
      return;
   }

   argument = one_argument(argument, arg2);

   if( argument[0] == '\0' && !str_cmp(arg2, "flags" ) )
   {
      send_to_char("Flags are: officer withdraw pilot   clanbuyship clansellship\n\r", ch);
      send_to_char("         : induct  outcast  promote demote      empower\n\r" ,ch );
      send_to_char("         : roster  locked\n\r", ch);
      return;
   }

   if(argument[0] == '\0')
   {
      send_to_char("Syntax: setrank add <newrank>\n\r", ch);
      send_to_char("Syntax: setrank <rank> <field> <value>\n\r", ch);
      send_to_char("Fields are:\n\r", ch);
      send_to_char(" name flags authority wage\n\r", ch);
      return;
   }

   
   if((sn = get_rank_by_name(clan, arg1)) == -1)
   {
      send_to_char("Invalid rank.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "name"))
   {
      if((newsn = get_rank_by_name(clan, stripclr(argument))) != -1)
      {
         send_to_char("Rank name already in use.\n\r", ch);
         return;
      }
      STRFREE(clan->ranks[sn]->name);
      clan->ranks[sn]->name = STRALLOC(stripclr(argument));
      save_ranks( clan );
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "flags") )
   {
      if((value = get_rankflag(argument)) < 0)
         value = atoi( argument );
      if(value < 1 || value > RANK_FLAGS)
      {
         ch_printf( ch, "Unknown rank flag type %s.\n\r", argument );
         return;
      }
      TOGGLE_BIT(clan->ranks[sn]->flags, (1 << value ));
      save_ranks(clan);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "wage") )
   {
      value = atoi(argument);
      if( value < 0 )
      {
         send_to_char("Wages must be higher than 0.\n\r", ch);
         return;
      }
      if( value > 1000000 )
      {
         send_to_char("Being a little loose with your money are you? Try less than a million.\n\r", ch);
         return;
      }
      clan->ranks[sn]->wage = value;
      save_ranks( clan );
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "authority") )
   {
      if( IS_SET( clan->ranks[sn]->flags, RANK_LEADER ) )
      {
         send_to_char( "Unable to change leader's authority.\n\r", ch);
         return;
      }
      value = atoi(argument);
      newsn = get_low_authority_sn( clan );
      if( newsn == -1 )
      {
         send_to_char("Error, unable to perform request.\n\r", ch);
         return;
      }
      if( value <= 1 || value > clan->ranks[newsn]->authority+1)
      {
         send_to_char("Out of possible ranges. Must be within your current authority ratings.\n\r", ch);
         return;
      }
      clan->ranks[sn]->authority = value;
      adjust_authority_sn( clan, sn ); /* make sure its only one */
      fix_authority_loss( clan );      /* fix any possible gaps */
      sort_ranks( clan );              /* resort the ranks */
      save_ranks( clan );              /* save */
      send_to_char("Done.\n\r", ch);
      return;
   }
   return;
}

void do_promote( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CLAN_DATA *clan;
    sh_int nextrank;
    sh_int currank;
    sh_int ch_rank;

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    clan = ch->pcdata->clan;

    if( !clan_perform_action(ch, RANK_PROMOTE) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Promomte whom?\n\r", ch );
	return;
    }
    if ( ( victim = get_char_world( ch, arg ) ) == NULL )
    {
	send_to_char( "That player is not here.\n\r", ch);
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	    send_to_char( "Unable to promote/Demote Self\n\r", ch );
	    return;
    }
 
    if ( victim->pcdata->clan != ch->pcdata->clan )
    {
	    send_to_char( "This player does not belong to your clan!\n\r", ch );
	    return;
    }
    if( argument[0] != '\0' )
    {
       nextrank = get_rank_by_name( clan, argument );
       if( nextrank == -1 )
       {
          send_to_char("That rank does not exist, defaulting to next rank.\n\r", ch);
          nextrank = get_next_rank_sn(clan, victim->pcdata->clanlevel );
       }
    }
    else
       nextrank = get_next_rank_sn(clan, victim->pcdata->clanlevel );

    if( nextrank == -1 )
    {
        send_to_char("Thats impossible I'm afraid.\n\r", ch);
        return;
    }
    /* I would use the sn they have but I need absolute accuracy */
    currank = rank_slot_to_sn( clan, victim->pcdata->clanlevel );
    ch_rank = rank_slot_to_sn( clan, ch->pcdata->clanlevel );

    if( IS_SET( clan->ranks[currank]->flags, RANK_LOCKED) && !IS_SET( clan->ranks[ch_rank]->flags, RANK_LEADER ) )
    {
        send_to_char( "You don't have the authority to promote them.\n\r", ch );
        return;
    }
    if( clan->ranks[currank]->authority < clan->ranks[nextrank]->authority )
    {
        send_to_char("Try demoting them instead.\n\r", ch);
        return;
    }

    if ( victim->pcdata->clanlevel == clan->ranks[nextrank]->slot )
    {
	    send_to_char( "Already at that rank.\n\r", ch );
	    return;
    }
    if( !can_promote_to_sn( ch, nextrank ) )
    {
       send_to_char("You don't have the authority to promote them any further.\n\r", ch);
       return;
    }
    victim->pcdata->clanlevel = clan->ranks[nextrank]->slot;    
    victim->pcdata->rank_sn   = nextrank;
	    send_to_char( "Player Promoted\n\r", ch );
    save_char_obj( victim );	/* clan gets saved when pfile is saved */
    return;
}

void do_demote( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CLAN_DATA *clan;
    int prevrank;
    int currank;
    int ch_rank;
    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    clan = ch->pcdata->clan;

    if ( !clan_perform_action(ch, RANK_DEMOTE) )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Demomte whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_world( ch, arg ) ) == NULL )
    {
	send_to_char( "That player is not here.\n\r", ch);
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	    send_to_char( "Unable to promote/Demote Self\n\r", ch );
	    return;
    }
     
    if ( victim->pcdata->clan != ch->pcdata->clan )
    {
	    send_to_char( "This player does not belong to your clan!\n\r", ch );
	    return;
    }

    if( !ch_has_authority( ch, victim ) )
    {
       send_to_char("You have no authority over them.\n\r", ch);
       return;
    }

    if( argument[0] != '\0' )
    {
       prevrank = get_rank_by_name( clan, argument );
       if( prevrank == -1 )
       {
          send_to_char("That rank does not exist, defaulting to previous rank.\n\r", ch);
          prevrank = get_prev_rank_sn(clan, victim->pcdata->clanlevel );
       }
    }
    else
       prevrank = get_prev_rank_sn(clan, victim->pcdata->clanlevel );

    if(prevrank == -1 )
    {
       send_to_char("Thats impossible I'm afraid.\n\r", ch );
       return;
    }

    currank = rank_slot_to_sn( clan, victim->pcdata->clanlevel );
    ch_rank = rank_slot_to_sn( clan, ch->pcdata->clanlevel );

    if( IS_SET( clan->ranks[currank]->flags, RANK_LOCKED) && !IS_SET( clan->ranks[ch_rank]->flags, RANK_LEADER ) )
    { 
        send_to_char( "Only your leader has the authority.\n\r", ch );
        return;
    }
    if( clan->ranks[currank]->authority > clan->ranks[prevrank]->authority )
    {
        send_to_char("Try promoting them instead.\n\r", ch);
        return;
    }

    if ( victim->pcdata->clanlevel == clan->ranks[prevrank]->slot )
    {
	    send_to_char( "Already at that rank.\n\r", ch );
	    return;
    }

    victim->pcdata->clanlevel = clan->ranks[prevrank]->slot;    
    victim->pcdata->rank_sn   = prevrank;
	    send_to_char( "Player Demoted\n\r", ch );
    save_char_obj( victim );	/* clan gets saved when pfile is saved */
    return;
}

/* Are they allied or not? ?
 * -Arcturus
 */
bool isally(CLAN_DATA *clan, CLAN_DATA *opclan)
{
   if(get_pol_state(clan, opclan) == POL_ALLY)
     return TRUE;
   else
     return FALSE;
}

/* Are they considered enemies? ?
 * -Arcturus
 */
bool isenemy(CLAN_DATA *clan, CLAN_DATA *opclan)
{
   if(get_pol_state(clan, opclan) == POL_ATWAR)
      return TRUE;
   else
      return FALSE;
}


/* New Politics Stuff, Upgraded a bit, experimental
 * -Arcturus
 */
void load_politics( )
{
   char filename[256];
   FILE *fp;
   POL_DATA *politics;
   CLAN_DATA *clan;

   for( clan = first_clan; clan; clan = clan->next )
   {
      clan->first_pol = NULL; 
      clan->last_pol  = NULL;
      sprintf( filename, "%s%s.pol", CLAN_DIR, clan->filename );
      if ( ( fp = fopen( filename, "r" ) ) != NULL )
      {
         for ( ; ; )
         {
            char letter;
            char *word;
            letter = fread_letter( fp );
            if ( letter == '*' )
            {
                fread_to_eol( fp );
                continue;
            }
            if ( letter != '#' )
            {
                bug( "Load_Politics: # not found.", 0 );
                break;
            }
            word = fread_word( fp );
            if ( !str_cmp( word, "CLAN" ) )
            {
                CREATE( politics, POL_DATA, 1 );
                fread_politics( politics, fp );
                LINK( politics, clan->first_pol, clan->last_pol, next_pol, prev_pol );
                continue;
            }
            else if ( !str_cmp( word, "END"  ) )
                break;
            else
            {
                char buf[MAX_STRING_LENGTH];
                sprintf( buf, "Load_politics: bad section: %s.", word );
                bug( buf, 0 );
                continue;
            }
         }
         fclose( fp );
      }
      else
      {
         char buf[MAX_STRING_LENGTH];
         sprintf(buf, "load_politics: could not open politics file for clan %s.", clan->name);
         bug( buf, 0 );
         continue;
      }
   }
   return;
}


/* Gotta save all the politics... */
void save_all_politics( )
{
   FILE *fp;
   char filename[256];
   CLAN_DATA *clan;
   POL_DATA  *politics;

   for( clan = first_clan; clan; clan = clan->next )
   {
      sprintf( filename, "%s%s.pol", CLAN_DIR, clan->filename );
      if( ( fp = fopen( filename, "w" )) == NULL )
      {
         bug( "Failure to save politics." );
      }
      else
      {
         for( politics = clan->first_pol; politics; politics = politics->next_pol )
         {
            fprintf( fp, "#CLAN\n" );
            fprintf( fp, "Name      %s~\n", politics->clan->name );
            fprintf( fp, "Polstate  %d\n",  politics->pol_state );
            fprintf( fp, "End\n\n" );
         }
         fprintf( fp, "#END\n" );
      }  
      fclose( fp );
   }
   return;
}

void save_politics( CLAN_DATA *clan )
{
   FILE *fp;
   char filename[256];
   POL_DATA *politics;
   
   sprintf( filename, "%s%s.pol", CLAN_DIR, clan->filename );
   if( ( fp = fopen( filename, "w" )) == NULL )
   {
      bug( "Failure to save politics." );
      return;
   }
   else
   {
      for( politics = clan->first_pol; politics; politics = politics->next_pol )
      {
         fprintf( fp, "#CLAN\n" );
         fprintf( fp, "Name      %s~\n", politics->clan->name );
         fprintf( fp, "Polstate  %d\n",  politics->pol_state );
         fprintf( fp, "End\n\n" );
      }
      fprintf( fp, "#END\n" );
   }  
   fclose( fp );
}

void fread_politics( POL_DATA *politics, FILE *fp )
{
     char buf[MAX_STRING_LENGTH];
     char *word;
     bool fMatch;

     for ( ; ; )
     {
        word   = feof( fp ) ? "End" : fread_word( fp );
        fMatch = FALSE;

        switch ( UPPER(word[0]) )
        {
        case '*':
            fMatch = TRUE;
            fread_to_eol( fp );
            break;
        case 'E':
            if ( !str_cmp( word, "End" ) )
            {
                if(politics->clan == NULL)
                   bug("Politics linked to NULL clan.");
                return;
            }
            break;
        case 'N':
            if ( !str_cmp( word, "Name" ) )
            {
               politics->clan = get_clan( fread_string( fp ) );
               fMatch = TRUE;
               break;
            }                 
        case 'P':
            KEY( "Polstate",    politics->pol_state,    fread_number( fp ) );
        }
        if ( !fMatch )
        {
            sprintf( buf, "Fread_politics: no match: %s", word );
            bug( buf, 0 );
        }
    }
}

/* Initialize a politics file. For usability with clan functions. */
void initialize_politics( CLAN_DATA *clan )
{
    char filename[256];
    CLAN_DATA *oclan; /* Other Clans */
    FILE *fp;
    POL_DATA *politics;

    if( clan->first_pol != NULL )
    {
       politics = clan->first_pol;
       while( clan->first_pol != NULL )
       {
             if(politics == NULL)
                break;
             UNLINK ( politics , clan->first_pol, clan->last_pol, next_pol, prev_pol);
             DISPOSE( politics );
             politics = clan->first_pol;
             if(politics == NULL)
                break;
       }
    }

    clan->first_pol = NULL; 
    clan->last_pol  = NULL;

    sprintf( filename, "%s%s%s", CLAN_DIR, clan->filename, ".pol");
    remove(filename); /* Just in case it already exists */
    fp = fopen(filename, "w"); /* Recreate it */
    if( fp == NULL )
    {
       bug("Initialize politics unable to make file.");
       return;
    }
    for(oclan = first_clan; oclan; oclan = oclan->next )
    {
       if( oclan == clan ) /* Add politics to yourself? ? ? */
          continue;
       CREATE( politics, POL_DATA, 1 );
       politics->clan = oclan;
       if((oclan->mainclan && oclan->mainclan == clan)
       || (clan->mainclan  && clan->mainclan == oclan) ) 
       /* Subclans default as allied. */
          politics->pol_state = POL_ALLY;
       else /* Or they are simply neutral, by default. */
          politics->pol_state = POL_NEUTRAL;
       LINK( politics, clan->first_pol, clan->last_pol, next_pol, prev_pol );
    }
    save_politics( clan );
}

/* Reinitialize a clans politics. 
 * Probably don't need to use this one either. Mostly
 * was for testing purposes.
 * -Lajos
 */
void do_initialize_cpolitics(CHAR_DATA *ch, char *argument )
{
    CLAN_DATA *clan;

    if ( !argument || argument[0] == '\0' )
    {
        send_to_char( "Usage: initialize_cpolitics <clan name>\n\r", ch );
        return;
    }

    if((clan = get_clan(argument)) == NULL )
    {
        send_to_char("That clan does not exist.\n\r", ch);
        return;
    }
    initialize_politics( clan );
    send_to_char("Done.\n\r", ch);
}

/* Initialize all politics to defaults. 
 * Shouldn't need to use this again, unless all the clan politics
 * disappear somehow. 
 * -Lajos
 */
void do_init_all_cpolitics( CHAR_DATA *ch, char *argument )
{
    CLAN_DATA *clan;
    for( clan = first_clan; clan; clan = clan->next)
       initialize_politics(clan);
    send_to_char("Done.\n\r", ch);
}
      
/* A command for viewing the politics of any given clan.
 * -Arcturus
 */
void do_politics( CHAR_DATA *ch, char *argument )
{
   POL_DATA *politics;
   CLAN_DATA *clan;
   char buf[MAX_STRING_LENGTH];

   if(IS_NPC(ch))
      return;

   if( argument[0] != '\0' && IS_IMMORTAL(ch) ) /* Clan argument given. */
   {
      clan = get_clan(argument); 
      if( clan == NULL )
      {
         ch_printf(ch, "Thats not a clan.\n\r");
         return;
      }
   }
   else
   { /* Defaults out to local politics. */
      if(ch->pcdata->clan != NULL)
      {
         clan = ch->pcdata->clan;
      }
      else
      {
         ch_printf(ch, "You aren't in a clan stupid.\n\r");
         return;
      }
   }
   pager_printf(ch, "&z&cPolitics for &B%s&z:\n\r", clan->name);
   for(politics = clan->first_pol; politics; politics = politics->next_pol )
   {
      sprintf(buf, "&z&cClan&z:&B %-20s &z&cStatus&z:&w %-17s &z&cOpstatus&r&z:&w %-17s\n\r", politics->clan->name,
        political_states[politics->pol_state], political_states[get_pol_state(politics->clan, clan)] );
      pager_printf(ch, buf);
   }
   pager_printf(ch, "\n\r");
}

/* The new allpolitics command. Shows politics for all clans.
 * -Arcturus
 */
void do_shownewpol( CHAR_DATA *ch, char *argument )
{
  CLAN_DATA *clan;
  POL_DATA  *politics;
  char buf[MAX_STRING_LENGTH];
  
  for( clan = first_clan; clan; clan = clan->next )
  {
     pager_printf(ch, "&z&cPolitics for&B %s&z:\n\r", clan->name); 
     for(politics = clan->first_pol; politics; politics = politics->next_pol )
     {
        sprintf(buf, "&z&cClan&z:&B %-20s &z&cStatus&z:&w %-17s &z&cOpstatus&z:&w %-17s\n\r", politics->clan->name, 
            political_states[politics->pol_state], political_states[get_pol_state(politics->clan, clan)] );
        pager_printf(ch, buf);
     }
     pager_printf(ch, "\n\r");
  }
}

/* For retrieving opposing political states. 
 * -Arcturus 
 */
sh_int get_pol_state( CLAN_DATA *clan, CLAN_DATA *opclan )
{
   POL_DATA *politics;
   
   for( politics = clan->first_pol; politics; politics = politics->next_pol )
   {
      if(politics->clan != opclan)
         continue;
      return politics->pol_state;
   }
   return POL_NEUTRAL;
}

/* Update all clans to have the new clan in the politics.
 * -Arcturus
 */
void add_new_pol( CLAN_DATA *newclan )
{
   CLAN_DATA *clan;
   POL_DATA *politics;
   for(clan = first_clan; clan; clan = clan->next)
   {
      if( clan == newclan ) /* Don't store politics for your own clan... */
         continue;
      CREATE(politics, POL_DATA, 1);
      politics->clan = newclan;
      politics->pol_state = POL_NEUTRAL;
      LINK( politics, clan->first_pol, clan->last_pol, next_pol, prev_pol );
   }
   save_all_politics( );
}

/* For updating the clan politics as a clan leader.
 * Its a little bit different from most algorithms, but it
 * accounts for an infinite amount of political states, unlike
 * its predecessors.
 * -Arcturus
 */
void do_setpolitics(CHAR_DATA *ch, char *argument)
{
   POL_DATA *politics;
   CLAN_DATA *clan;
   char arg[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
   sh_int pol_state;
   char buf[MAX_STRING_LENGTH];
   char buf2[MAX_STRING_LENGTH];

   argument = one_argument(argument, arg);
   strcpy(arg2, argument);
   /* Make sure they can perform the command. */
   if(IS_NPC(ch))
      return;
   if( ch->pcdata && !ch->pcdata->clan )
   {
      send_to_char("You aren't in a clan to change the politics of.\n\r", ch);
      return;
   }
   if( str_cmp(ch->name, ch->pcdata->clan->leader) )
   {
      send_to_char("Only the leader can change political views.\n\r", ch);
      return;
   }
   /* Check the syntax */
   if( arg2[0] == '\0' )
   {
      send_to_char("Syntax: setpolitics <clan> <state>\n\r", ch);
      sprintf(buf, "Possible political states:\n\r"); 
      /* Report the political states */
      for(pol_state = 0; pol_state < POL_MAX; pol_state++)
      {
         sprintf(buf2, "%-17s ", stripclr(political_states[pol_state]));
         strcat(buf, buf2);
         if((pol_state % 3) == 0 && pol_state != 0)
         strcat(buf, "\n\r");
      }
      send_to_char(buf, ch);
      return;
   }
   /* Grab clan data. */
   if( (clan = get_clan(arg)) == NULL )
   {
      char swap[MAX_INPUT_LENGTH]; /* Just in case clan came second. */
      if( (clan = get_clan(arg2)) == NULL )
      {  /* Clan not specified, exit. */
         send_to_char("No clan specified.\n\r", ch);
         return;
      }
      /* Clan did come second, swap the variables. */
      *swap = *arg;
      *arg  = *arg2;
      *arg2 = *swap;
   }
   if(clan == ch->pcdata->clan )
   {
      send_to_char("You can't set politics on your own organization.\n\r", ch);
      return;
   }
   /* Find the referenced political state. */
   for(pol_state = 0; pol_state < POL_MAX; pol_state++)
   {
/*     sprintf(buf, "%s", stripclr(political_states[pol_state]) );
       if(arg2[0] == buf[0])
       {
          if( str_prefix(arg2, buf) )
             break;
       }
 */
       if(!str_cmp(arg2, stripclr(political_states[pol_state]) ) )
          break;
   }
   /* If the pol_state is too large, we know that its not a possible political state */
   if( pol_state >= POL_MAX )
   {
       send_to_char("Unknown political state.\n\r", ch);
       return;
   }
   /* Now comes the fun part, finding the politics to update them. */
   for(politics = ch->pcdata->clan->first_pol; politics; politics = politics->next_pol)
   {
      if(politics->clan != clan) /* Find the clan. */
         continue;
      /* Update the politics. */
      politics->pol_state = pol_state;
      break;
   }
   save_politics( ch->pcdata->clan ); /* Save the changes. */
   send_to_char("Politics Updated.\n\r", ch);
   return;
}

/* Display the properties of the clan you're in.
 * -Lajos
 */
void do_myclan( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;

   if( IS_NPC(ch) )
      return;

   if( !ch->pcdata->clan || ch->pcdata->clan == NULL )
   {
      send_to_char("You're not in a clan.\n\r", ch );
      return;
   }
   clan = ch->pcdata->clan;

   ch_printf( ch, "&w&z%-20s &W: &w&b%s\n\r", clan->clan_type == CLAN_CRIME ? "Crime Family " :
                                 clan->clan_type == CLAN_GOV ? "Government " : "Organization ",
                                 clan->name );
   ch_printf( ch, "&w&zDescription&W: &w&b%s\n\r", clan->description );
   ch_printf( ch, "&w&zLeader&W: &w&b%-12s\n\r", clan->leader);
   ch_printf( ch, "&w&zPkills&W: &w&b%0.5d &w&zPdeaths&W: &w&b%0.5d\n\r", clan->pkills, clan->pdeaths );
   ch_printf( ch, "&w&zCurrent Membership&W: &w&b%d\n\r", clan->members );
   ch_printf( ch, "\n\r&w&z%45s\n\r\n\r", "Rank Information");
   do_ranks( ch, "" );
   return;
}

/* Does ch have enough authority to push a promotion.
 * Requires that their rank has at least one more authority than
 * the rank they are going for. 
 * -Lajos
 */
bool can_promote_to_sn( CHAR_DATA *ch, int new_sn )
{
   int ch_sn;
   CLAN_DATA *clan;

   if( IS_NPC(ch) )
      return FALSE;
   if( !ch->pcdata->clan )
      return FALSE;

   clan = ch->pcdata->clan;
    
   if( (ch_sn = rank_slot_to_sn( clan, ch->pcdata->clanlevel)) == -1 )
      return FALSE;
   if( new_sn == -1 )
      return TRUE;
   if( clan->ranks[ch_sn]->authority < clan->ranks[new_sn]->authority )
      return TRUE;
   return FALSE;
}

/* Get the next rank, used primarily for promotions.
 * -Lajos
 */
sh_int get_next_rank_sn( CLAN_DATA *clan, sh_int slot )
{
   sh_int sn = 0;
   sh_int current_sn;
   sh_int authority = 0;
   bool found = FALSE;
   current_sn = rank_slot_to_sn( clan, slot );
   authority  = clan->ranks[current_sn]->authority;

   /* 1 is the top authority */
   if( authority == 1 )
       return current_sn;

   authority--;
   for( sn = 0; sn <= clan->top_rank; sn++ )
   {
     if( clan->ranks[sn]->authority == authority )
     {
        found = TRUE;
        break;
     }
   }
   if( !found )
   {
      bug("Next level of authority unfound", 0);
      return -1;         
   }
   return sn;
}

/* Find the previous rank sn. Used primarily for demotions.
 * -Lajos
 */
sh_int get_prev_rank_sn( CLAN_DATA *clan, sh_int slot )
{
   sh_int sn = 0;
   sh_int current_sn;
   sh_int authority = 0;
   bool found = FALSE;

   if( !clan )
      return -1;

   current_sn = rank_slot_to_sn( clan, slot );
   authority  = clan->ranks[current_sn]->authority + 1;

   for( sn = 0; sn <= clan->top_rank; sn++ )	
   {
     if( clan->ranks[sn]->authority == authority )
     {
        found = TRUE;
        break;
     }
   }
   if( !found )
   {
      bug("Prev level of authority unfound", 0);
      return -1;
   }
   return sn;
}

/* Find the lowest authority. This is primarily used
 * when joining a new clan. But also in fixing the lists.
 * -Lajos
 */
sh_int get_low_authority_sn( CLAN_DATA *clan )
{
   sh_int sn = 0;
   sh_int last_sn = sn;
   sh_int authority = 0;

   if( !clan )
      return -1;
   for( sn = 0; sn <= clan->top_rank; sn++ )
   {
      if(clan->ranks[sn]->authority > authority )
      {
         authority = clan->ranks[sn]->authority;
         last_sn = sn;
      }
   }
   return last_sn;
}

/* Find the highest authority, commonly used for assigning leaders.
 * -Lajos
 */
sh_int get_top_authority_sn( CLAN_DATA *clan )
{
   sh_int sn = 0;
   bool found = FALSE;

   for( sn = 0; sn <= clan->top_rank; sn++ )
   {
      if(clan->ranks[sn]->authority == 1 )
      {
         found = TRUE; 
         break;
      }
   }
   if( !found )
   {
      bug("Top authority unfound", 0);
      return -1;
   }
   return sn;
}

/* Does ch outrank the victim?
 * -Lajos
 */
bool ch_has_authority( CHAR_DATA *ch, CHAR_DATA *vict )
{
   sh_int ch_sn   = 0;
   sh_int vict_sn = 0;
   CLAN_DATA *clan;

   if( IS_NPC(ch) )
      return FALSE;
   if( IS_NPC(vict) )
      return TRUE;

   if( !ch->pcdata->clan )
      return FALSE;
   if( !vict->pcdata->clan )
      return FALSE;
   clan = ch->pcdata->clan;

   if( clan == vict->pcdata->clan )
   {
      ch_sn   = rank_slot_to_sn( clan, ch->pcdata->clanlevel );
      vict_sn = rank_slot_to_sn( clan, vict->pcdata->clanlevel );
      if( vict_sn < 0 )
         return TRUE;
      if( ch_sn   < 0 )
         return FALSE;
      /* Lower is better */
      if( clan->ranks[ch_sn]->authority < clan->ranks[vict_sn]->authority )
         return TRUE;
      return FALSE;         
   }
   return FALSE;
}

/* Get wages based by rank.
 * -Lajos
 */
int get_wages_by_slot( CLAN_DATA *clan, sh_int slot )
{
   int sn = rank_slot_to_sn( clan, slot );

   if( sn == -1 )
       return 0;
   else
       return (clan->ranks[sn]->wage);
   return 0;
}

/* Find the rank sn by its name
 * -Lajos
 */
sh_int get_rank_by_name( CLAN_DATA *clan, char *name )
{
   int x;
   for( x = 0; x <= clan->top_rank; x++ )
   {
      if( !str_cmp( clan->ranks[x]->name, name) )
          return x;
   }
   return -1;
}

/* Translate character save to the actual SN */
sh_int rank_slot_to_sn( CLAN_DATA *clan, sh_int slot )
{
   int sn = 0;
   bool found = FALSE;

   for( sn = 0; sn <= clan->top_rank; sn++ )
   {
      if( clan->ranks[sn]->slot == slot )
      {
         found = TRUE; 
         break;
      }
   }
   if( !found )
   {
      bug("Invalid rank slot for clan.\n\r", 0);
      return -1;
   }
   return sn;
}

/* Check if the players rank in a given clan allows that action.
 * -Lajos
 */
bool clan_perform_action( CHAR_DATA *ch, int action )
{
   CLAN_DATA *clan;
   int sn;
   
   if( IS_NPC(ch) )
      return FALSE;
   if( !ch->pcdata->clan )
      return FALSE;
   clan = ch->pcdata->clan;

   if( ch->pcdata->rank_sn == -1 )
      sn = rank_slot_to_sn( clan, ch->pcdata->clanlevel );
   else
      sn = ch->pcdata->rank_sn;
   if( sn == -1 )
      return FALSE;

   if( IS_SET( clan->ranks[sn]->flags, action ) )
      return TRUE;
   if( IS_SET( clan->ranks[sn]->flags, RANK_LEADER ) )
      return TRUE;
   return FALSE;
}

/* Initialize clanranks for a new clan, or a clan without them.
 * -Lajos
 */
void init_clanranks( CLAN_DATA *clan )
{
   RANK_DATA *rank;
 
   if( clan->top_rank >= 0)
   {
      bug("Can't initialize ranks that already exist, free them first.", 0);
      return;
   }
   
   CREATE( rank, RANK_DATA, 1);
   rank->authority = 1;
   rank->sn        = 0;
   rank->slot      = 1;
   rank->name      = STRALLOC("Leader");
   rank->flags     = RANK_LEADER;
   rank->wage      = 0;
   clan->ranks[0]  = rank;
   clan->top_rank  = 0;
}

/* Add a rank and return its sn if successful.
 * Returns -1 if not. -Lajos
 */
sh_int add_rank( CLAN_DATA *clan )
{
    sh_int x;
    sh_int slot;
    RANK_DATA *rank;
    sh_int authority_sn;

    if( clan->top_rank >= MAX_CLANRANK )
    {
       bug("Trying to add a rank when maxed.", 0);
       return -1;
    }
    
    if( clan->top_rank < 0 )
    {
       bug("Clan ranks are unitialized. Initialize first then add.", 0);
       return -1;
    }

    /* Slots aren't necessarily loaded in order */
    for( x = 0; x <= clan->top_rank; x++ )
       slot = clan->ranks[x]->slot > slot ? clan->ranks[x]->slot
                                          : slot;
    slot++;
    CREATE( rank, RANK_DATA, 1 );
    rank->sn    = ++clan->top_rank;
    rank->slot  = slot;
    rank->name  = STRALLOC( "Default" );
    rank->wage  = 0;
    rank->flags = 0; 
    clan->ranks[clan->top_rank] = rank;
    authority_sn = get_low_authority_sn( clan );
    clan->ranks[clan->top_rank]->authority = clan->ranks[authority_sn]->authority + 1;
    return rank->sn;
}

/* Dispose of the ranks that are loaded.
 * -Lajos
 */
void free_ranks( CLAN_DATA *clan )
{
   sh_int x;
   for( x = 0; x <= clan->top_rank; x++ )
   {
      if( clan->ranks[x]->name )
          STRFREE(clan->ranks[x]->name );
      DISPOSE(clan->ranks[x] );
   }
   clan->top_rank = -1;
   return;
}

/* New Rank Stuff, Upgraded a bit, experimental
 * -Lajos
 */
void load_ranks( )
{
   char filename[256];
   FILE *fp;
   RANK_DATA *ranks;
   CLAN_DATA *clan;

   for( clan = first_clan; clan; clan = clan->next )
   {
      clan->top_rank   = -1;

      sprintf( filename, "%s%s.rank", CLAN_DIR, clan->filename );
      if ( ( fp = fopen( filename, "r" ) ) != NULL )
      {
         for ( ; ; )
         {
            char letter;
            char *word;
            letter = fread_letter( fp );
            if ( letter == '*' )
            {
                fread_to_eol( fp );
                continue;
            }
            if ( letter != '#' )
            {
                bug( "Load_ranks: # not found.", 0 );
                break;
            }
            word = fread_word( fp );
            if ( !str_cmp( word, "RANK" ) )
            {
                CREATE( ranks, RANK_DATA, 1 );
                fread_rank( ranks, fp );
                clan->ranks[++clan->top_rank]     = ranks;
                clan->ranks[clan->top_rank]->sn   = clan->top_rank;
                clan->ranks[clan->top_rank]->clan = clan;
                ranks = NULL;
                continue;
            }
            else if ( !str_cmp( word, "END"  ) )
                break;
            else
            {
                char buf[MAX_STRING_LENGTH];
                sprintf( buf, "Load_ranks: bad section: %s.", word );
                bug( buf, 0 );
                continue;
            }
         }
         fclose( fp );
         sort_ranks(clan);
      }
      else
      {
         char buf[MAX_STRING_LENGTH];
         sprintf(buf, "load_ranks: could not open ranks file for clan %s.", clan->name);
         bug( buf, 0 );
         continue;
      }
   }
   return;
}

/* Read the clanrank from the file 
 * -Lajos
 */
void fread_rank( RANK_DATA *rank, FILE *fp )
{
     char buf[MAX_STRING_LENGTH];
     char *word;
     bool fMatch;

     for ( ; ; )
     {
        word   = feof( fp ) ? "End" : fread_word( fp );
        fMatch = FALSE;

        switch ( UPPER(word[0]) )
        {
        case '*':
            fMatch = TRUE;
            fread_to_eol( fp );
            break;
        case 'A':
            KEY( "Authority", rank->authority, fread_number(fp) );
            break;
        case 'E':
            if ( !str_cmp( word, "End" ) )
            {
                if(rank->name == NULL)
                {
                   bug("Rank without a name", 0);
                   rank->name = STRALLOC("default");
                }
                return;
            }
            break;
        case 'F':
            KEY( "Flags", rank->flags, fread_number( fp ) );
            break;
        case 'N':
            KEY( "Name", rank->name, fread_string( fp ) );
            break;
        case 'S':
            KEY( "Slot", rank->slot, fread_number( fp ) );
            break; 
        case 'W':
            KEY( "Wage", rank->wage, fread_number( fp) );
            break;
        }
        if ( !fMatch )
        {
            sprintf( buf, "Fread_rank: no match: %s", word );
            bug( buf, 0 );
        }
    }
}

/* Save the ranks from any given clan -Lajos */
void save_ranks( CLAN_DATA *clan )
{
   FILE *fp;
   char filename[256];
   int x;

   sprintf( filename, "%s%s.rank", CLAN_DIR, clan->filename );
   if( ( fp = fopen( filename, "w" )) == NULL )
   {
      bug( "Failure to save ranks." );
      return;
   }
   else
   {
      for( x = 0; x <= clan->top_rank; x++ )
      {
         fprintf( fp, "#RANK\n" );
         fprintf( fp, "Name      %s~\n", clan->ranks[x]->name );
         fprintf( fp, "Authority %d\n",  clan->ranks[x]->authority );
         fprintf( fp, "Flags     %d\n",  clan->ranks[x]->flags );
         fprintf( fp, "Slot      %d\n",  clan->ranks[x]->slot );
         fprintf( fp, "Wage      %d\n",  clan->ranks[x]->wage );
         fprintf( fp, "End\n\n" );
      }
      fprintf( fp, "#END\n" );
   }
   fclose( fp );
}

void save_all_ranks( )
{
   CLAN_DATA *clan;

   for( clan = first_clan; clan; clan = clan->next )
      save_ranks( clan );
}

/* Uses a shell sort algorithm.
 * Not the fastest, but fast enough for
 * this relatively small list to maintain.
 * -Lajos
 */
void sort_ranks( CLAN_DATA *clan )
{
  int i, j, increment;
  int array_size = clan->top_rank + 1;
  RANK_DATA *temp_rank;

  increment = 3;
  while (increment > 0)
  {
    for (i=0; i < array_size; i++)
    {
      j = i;
      temp_rank = clan->ranks[i];
      /* Change the > sign at clan->ranks[j-increment]->authority to < to 
       * reverse the order. -Lajos
       */
      while ((j >= increment) && (clan->ranks[j-increment]->authority > temp_rank->authority))
      {
        clan->ranks[j] = clan->ranks[j - increment];
        j = j - increment;
      }
      clan->ranks[j] = temp_rank;
    }
    if (increment/2 != 0)
      increment = increment/2;
    else if (increment == 1)
      increment = 0;
    else
      increment = 1;
  }
}

/* Moved here from misc.c after discovering it wasn't in clans.c while
 * working on ranks. -Lajos
 */
void do_overthrow ( CHAR_DATA *ch, char *argument )
{
    char buf [MAX_STRING_LENGTH];
    CLAN_DATA *clan;

    if ( !argument || argument[0] == '\0' )
    {
        send_to_char( "Overthrow what clan?\n\r", ch );
        return;
    }
    clan = get_clan( argument );

    if( !clan )
    {
        send_to_char( "Invalid clan name.\n\r", ch );
        return;
    }

    if( ch->pcdata->clan && ch->pcdata->clan != clan )
    {
        send_to_char( "You'll have to quit your clan before you can do that\n\r", ch );
        return;
    }

    if( clan->leader[0] != '\0' )
    {
        send_to_char( "You can't overthrow a clan with a leader!\n\r", ch );
        return;
    }

    if( clan->leader[0] == '\0' )
    {
        SET_BIT( ch->speaks, LANG_CLAN );
        STRFREE( ch->pcdata->clan_name );
        ch->pcdata->clan_name = QUICKLINK( clan->name );
        ch->pcdata->clan = clan;
        STRFREE(clan->leader);
        clan->leader = STRALLOC(ch->name);
        send_to_char( "Clan overthrown!\n\r", ch );
        sprintf( buf, "%s has been overthrown!", clan->name );
        echo_to_all( AT_RED , buf, 0 );
        ch->pcdata->rank_sn = get_top_authority_sn( clan );
        ch->pcdata->clanlevel = clan->ranks[ch->pcdata->rank_sn]->slot;
        update_roster( ch, ADD_ROSTER );
        save_clan( clan );
        return;
    }
}

/* View the new ranks structure 
 * -Lajos
 */
void do_ranks( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;
   int x;
   char buf[MAX_INPUT_LENGTH];

   if( IS_NPC(ch) )
      return;

   if( IS_IMMORTAL(ch) && argument[0] != '\0' )
   {
      clan = get_clan( argument );
      if( !clan )
      {
         send_to_char("That isn't a valid clan.\n\r", ch);
         return;
      }
   }
   else
   {
      if( ch->pcdata->clan )
         clan = ch->pcdata->clan;
      else
      {
         send_to_char("You aren't part of a clan.\n\r", ch);
         return;
      }
   }

   for( x = 0; x <= clan->top_rank; x++ )
   {
      sprintf(buf, "&w&zRank&W: &w&b%-40s &w&zAuthority&W: &w&b%2d &w&zWage&W: &w&b%10d\n\r", clan->ranks[x]->name, clan->ranks[x]->authority, clan->ranks[x]->wage );
      ch_printf( ch, "%s&w&zFlags&W: &w&b%s&w\n\r\n\r", buf, flag_string( clan->ranks[x]->flags, rank_flags) );
   }
}

/* Make sure that only one rank carries said authority */
void adjust_authority_sn( CLAN_DATA *clan, int sn )
{
   int x;
   int authority = clan->ranks[sn]->authority;
  
   for( x = 0; x < clan->top_rank; x++ )
   {
      if( x == sn )
         continue;
      if( clan->ranks[x]->authority >= authority )
          clan->ranks[x]->authority++;
   }
}

/* Remove gaps from the authority chain.
 * Only run this if a possible gap could be generated, such
 * as when authorities change.
 * -Lajos
 */
void fix_authority_loss( CLAN_DATA *clan )
{
  int x;
  int authority;
  bool found;
  sh_int low_authority_sn = get_low_authority_sn( clan );
  authority = clan->ranks[low_authority_sn]->authority;

  while( authority > 1 )
  {
     found = FALSE;
     for( x = 0; x <= clan->top_rank; x++ )
     {
        if( clan->ranks[x]->authority == (authority - 1) )
        {
           found = TRUE;
           break;
        }
     }
     if( found )
     {
        authority--;
        continue;
     }
     if( !found )
     { 
        /* This means we got a gap, fix it */
        for( x = 0; x < clan->top_rank; x++ )
        { /* close it up. */
           if( clan->ranks[x]->authority >= authority )
               clan->ranks[x]->authority--;
        }
        authority--;
        continue;
     }
  }
}

/* New roster stuff, upgraded a bit, experimental
 * -Lajos
 */
void load_roster( )
{
   char filename[256];
   FILE *fp;
   ROSTER_DATA *roster;
   CLAN_DATA *clan;
  
   for( clan = first_clan; clan; clan = clan->next )
   {
      clan->first_roster = NULL; 
      clan->last_roster  = NULL;
      clan->members      = 0;
      sprintf( filename, "%s%s.roster", CLAN_DIR, clan->filename );
      if ( ( fp = fopen( filename, "r" ) ) != NULL )
      {
         for ( ; ; )
         {
            char letter;
            char *word;
            letter = fread_letter( fp );
            if ( letter == '*' )
            {
                fread_to_eol( fp );
                continue;
            }
            if ( letter != '#' )
            {
                bug( "Load_Roster: # not found.", 0 );
                break;
            }
            word = fread_word( fp );
            if ( !str_cmp( word, "ROSTER" ) )
            {
                CREATE( roster, ROSTER_DATA, 1 );
                roster->clan = clan;
                fread_roster( roster, fp );
                LINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
                clan->members++;
                continue;
            }
            else if ( !str_cmp( word, "END"  ) )
                break;
            else
            {
                char buf[MAX_STRING_LENGTH];
                sprintf( buf, "Load_roster: bad section: %s.", word );
                bug( buf, 0 );
                continue;
            }
         }
         fclose( fp );
         sort_roster( clan );
      }
      else
      {
         char buf[MAX_STRING_LENGTH];
         sprintf(buf, "load_roster: could not open roster file for clan %s.", clan->name);
         bug( buf, 0 );
         continue;
      }
   }
   return;
}

void save_roster( CLAN_DATA *clan )
{
   FILE *fp;
   char filename[256];
   ROSTER_DATA *roster;
   
   sprintf( filename, "%s%s.roster", CLAN_DIR, clan->filename );
   if( ( fp = fopen( filename, "w" )) == NULL )
   {
      bug( "Failure to save roster." );
      return;
   }
   else
   {
      for( roster = clan->first_roster; roster; roster = roster->next_roster )
      {
         fprintf( fp, "#ROSTER\n" );
         fprintf( fp, "Name      %s~\n", roster->name );
         fprintf( fp, "Rank      %d\n",  roster->rank );
         fprintf( fp, "End\n\n" );
      }
      fprintf( fp, "#END\n" );
   }  
   fclose( fp );
}

void fread_roster( ROSTER_DATA *roster, FILE *fp )
{
     char buf[MAX_STRING_LENGTH];
     char *word;
     bool fMatch;

     roster->rank = -1;
     for ( ; ; )
     {
        word   = feof( fp ) ? "End" : fread_word( fp );
        fMatch = FALSE;

        switch ( UPPER(word[0]) )
        {
        case '*':
            fMatch = TRUE;
            fread_to_eol( fp );
            break;
        case 'E':
            if ( !str_cmp( word, "End" ) )
            {
              if(roster->rank == -1 )
              {
                roster->sn = get_low_authority_sn( roster->clan );
                if( roster->sn != -1 )
                   roster->rank = roster->clan->ranks[roster->sn]->slot;
              }
              else
                roster->sn = rank_slot_to_sn( roster->clan, roster->rank );
              return;
            }
            break;
        case 'N':
            KEY( "Name",    roster->name, fread_string( fp ) );
            break;                
        case 'R':
            KEY( "Rank",    roster->rank,    fread_number( fp ) );
            break;
        }
        if ( !fMatch )
        {
            sprintf( buf, "Fread_roster: no match: %s", word );
            bug( buf, 0 );
        }
    }
}


ROSTER_DATA *get_roster_by_name( CLAN_DATA *clan, char *name )
{
   ROSTER_DATA *roster;

   for( roster = clan->first_roster; roster; roster = roster->next_roster )
   {
       if( !str_cmp(roster->name, name ) )
           return roster;
   }
   return NULL;
}

ROSTER_DATA *get_roster( CHAR_DATA *ch )
{
   CLAN_DATA *clan;
   ROSTER_DATA *roster;

   if( IS_NPC(ch) )
      return NULL;
   if( !(ch->pcdata && ch->pcdata->clan) )
      return NULL;
   clan = ch->pcdata->clan;
   for( roster = clan->first_roster; roster; roster = roster->next_roster )
   {
       if( !str_cmp(roster->name, ch->name ) )
           return roster;
   }
   return NULL;
}   

void update_roster( CHAR_DATA *ch, int action)
{
  CLAN_DATA *clan;
  ROSTER_DATA *roster;

  if( IS_NPC(ch) )
     return;
  
  if( !(ch->pcdata && ch->pcdata->clan) )
     return;

  if( IS_IMMORTAL( ch ) )
     return;

  clan = ch->pcdata->clan;
  roster = get_roster( ch );

  switch( action )
  {
  default:
  case ADD_ROSTER:
     if( roster != NULL )
     {
        roster->rank = ch->pcdata->clanlevel;
        roster->sn   = ch->pcdata->rank_sn;
     }
     else
     {
        CREATE(roster, ROSTER_DATA, 1 );
        roster->clan = clan;
        roster->name = STRALLOC( ch->name );
        roster->rank = ch->pcdata->clanlevel;
        roster->sn   = ch->pcdata->rank_sn;
        LINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
        clan->members++;
     }     
     break;
  case REMOVE_ROSTER:
     if( roster != NULL )
     {
        UNLINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
        roster->clan = NULL;
        STRFREE( roster->name );
        DISPOSE( roster );
        clan->members--;
     }   
     break;
  }
  save_roster( clan );
  return;
}

     
void do_roster( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;
   ROSTER_DATA *roster;
   char buf[MAX_INPUT_LENGTH];
   sh_int sn;

   if( IS_NPC(ch) )
      return;

   if( IS_IMMORTAL(ch) && argument[0] != '\0' )
   {
      clan = get_clan( argument );
      if( !clan )
      {
         send_to_char("That isn't a valid clan.\n\r", ch);
         return;
      }
   }
   else
   {
      if( ch->pcdata->clan )
         clan = ch->pcdata->clan;
      else
      {
         send_to_char("You aren't part of a clan.\n\r", ch);
         return;
      }
   }

   if( !clan_perform_action( ch, RANK_ROSTER ) && !IS_IMMORTAL(ch) )
   {
      send_to_char("You aren't privileged enough to view the roster.\n\r", ch);
      return;
   }

   sprintf( buf,   "&CRoster data for &B%s&w:\n\r", clan->name );
   ch_printf( ch, buf );
   sprintf( buf,   "&C%-40.40s &w&B| &C%s\n\r", "Name", "Rank");
   ch_printf(ch, buf);
   for( roster = clan->first_roster; roster; roster = roster->next_roster )
   {
      if( roster->sn == -1 )
         sn = rank_slot_to_sn( clan, roster->rank );  
      else
         sn = roster->sn;
      sprintf(buf, "&C%-40.40s &w&B| &C%s\n\r", roster->name, sn == -1 ? "default" :
                                                          clan->ranks[sn]->name );
      ch_printf(ch, buf );
   }   
   return;
}

void do_init_rosters( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA * clan;
   for( clan = first_clan; clan; clan = clan->next )
       initialize_roster( clan );
}

void initialize_roster( CLAN_DATA *clan )
{
   ROSTER_DATA *roster;
   ROSTER_DATA *old_roster;
   int rank_sn;

   if( clan->first_roster != NULL )
   {
      for( roster = clan->last_roster; roster; roster = old_roster )
      {
         old_roster = roster->prev_roster;
         UNLINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
         STRFREE( roster->name );
         DISPOSE( roster );
      }
   }
   CREATE( roster, ROSTER_DATA, 1 );
   clan->first_roster = roster;
   clan->last_roster  = roster;
   clan->next_roster  = NULL;
   clan->prev_roster  = NULL;
   roster->name = STRALLOC("default");
   rank_sn = get_low_authority_sn( clan );
   roster->rank = clan->ranks[rank_sn]->slot;
   roster->sn = rank_sn;
   save_clan( clan );
   return;
}
                
void do_fix_clan_membership( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;
   ROSTER_DATA *roster;
   int count;

   if( IS_NPC(ch) )
      return;

   if( !IS_IMMORTAL(ch) )
      return;

   for( clan = first_clan; clan; clan = clan->next )
   {
      count = 0;
      for( roster = clan->first_roster; roster; roster = roster->next_roster )
         count++;
      clan->members = count;
   }
   send_to_char("Done.\n\r", ch);
   return;
}

   
/* Uses a shell sort algorithm.
 * Not the fastest, but fast enough for
 * this relatively small list to maintain.
 * -Lajos
 */
void sort_roster( CLAN_DATA *clan )
{
  int i, j, increment;
  int array_size;
  int counter;
  ROSTER_DATA *roster_list[500]; /* 500 should theoretically be enough. */
  ROSTER_DATA *roster;
  ROSTER_DATA *temp_roster;

  array_size = 0;
  /* Nothing to sort. */
  if( clan->first_roster == NULL )
     return; 
  /* Convert the linked list into an array format */
  for( roster = clan->first_roster; roster; roster = roster->next_roster )
  {
    roster_list[array_size++] = roster;
    if( array_size > 498 )
    {
       bug("Roster is impossibly huge, unable to sort.", 0);
       return;
    }
  }
  /* Now that we've successfully converted the linked list, release it */
  for( roster = clan->last_roster; roster; roster = temp_roster )
  {
     temp_roster = roster->prev_roster;
     UNLINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
     /* Since they're still loaded in the array this is just to unlink it. Not dispose of it */
  }

  /* Sort the list */
  increment = 3;
  while (increment > 0)
  {
    for (i=0; i < array_size; i++)
    {
      j = i;
      temp_roster = roster_list[i];
      /* Change the > sign to < to
       * reverse the order. -Lajos
       */
      while ((j >= increment) 
         && (clan->ranks[roster_list[j-increment]->sn]->authority 
           > clan->ranks[temp_roster->sn]->authority) )
      {
        roster_list[j] = roster_list[j - increment];
        j = j - increment;
      }
      roster_list[j] = temp_roster;
    }
    if (increment/2 != 0)
      increment = increment/2;
    else if (increment == 1)
      increment = 0;
    else
      increment = 1;
  }
  /* Now the list should be sorted, now reload it back into the linked list */
  for( counter = 0; counter < array_size; counter++ )
     LINK( roster_list[counter], clan->first_roster, clan->last_roster, next_roster, prev_roster );
}

void do_remove_roster( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;
   ROSTER_DATA *roster;
   char arg[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];

   if( IS_NPC(ch) || !IS_IMMORTAL( ch ) )
   {
      send_to_char("Huh?\n\r", ch);
      return;
   }

   if( argument[0] == '\0' )
   {
      send_to_char("&w&RSyntax: remove_roster 'clan' char.&w\n\r", ch);
      return;
   }

   argument = one_argument( argument, arg );
   argument = one_argument( argument, arg2);

   if( arg[0] == '\0' )
   {
      send_to_char("From what roster?\n\r", ch);
      return;
   }
   if( arg2[0] == '\0' )
   {
      send_to_char("Remove whom?\n\r", ch );
      return;
   }
   if( (clan = get_clan(arg)) == NULL )
   {
      send_to_char("Invalid clan.\n\r", ch);
      return;
   }
   if( (roster = get_roster_by_name( clan, arg2 )) == NULL )
   {
      send_to_char("Not on roster.\n\r", ch);
      return;
   }
   UNLINK( roster, clan->first_roster, clan->last_roster, next_roster, prev_roster );
   roster->clan = NULL;
   STRFREE( roster->name );
   DISPOSE( roster );
   clan->members--;
   send_to_char("Done.\n\r", ch );
   save_roster( clan );
   return;
}
   
void do_fix_ranks( CHAR_DATA *ch, char *argument )
{
   int x;
   sh_int low_authority_sn;
   CLAN_DATA *clan;

   if( IS_NPC(ch) )
      return;
   if( !IS_IMMORTAL(ch) )
   {
      send_to_char("Huh?!?\n\r", ch ); 
      return;
   }

   clan = get_clan( argument );

   if ( !clan )
   {
       send_to_char( "No such clan.\n\r", ch );
       return;
   }
   low_authority_sn = get_low_authority_sn( clan );

   for( x = 0; x <= clan->top_rank; x++ )
   {
      if( IS_SET( clan->ranks[x]->flags, RANK_LEADER ) )
      {
         if( clan->ranks[x]->authority != 1 )
         {
            bug( "Leader not in top authority, repairing." );
            clan->ranks[x]->authority = 1;
         }
      }
      if( clan->ranks[x]->authority == 1 && !IS_SET( clan->ranks[x]->flags, RANK_LEADER) )
      {
         bug( "Rank in top authority is not the leader, shifting to bottom authority." );
         clan->ranks[x]->authority = clan->ranks[low_authority_sn]->authority + 1;
         low_authority_sn = x;
      }
   }
   fix_authority_loss(clan);
   send_to_char( "Done.\n\r", ch );
   return;
}

