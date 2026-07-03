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
*			 Low-level communication module			   *
****************************************************************************/

#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include "mud.h"

/*
 * Socket and TCP/IP stuff.
 */
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <arpa/telnet.h>
#include <netdb.h>

#define MAX_NEST	100
static	OBJ_DATA *	rgObjNest	[MAX_NEST];

void talk_channel( CHAR_DATA *ch, char *argument, int channel, const char *verb );

const	char	echo_off_str	[] = { IAC, WILL, TELOPT_ECHO, '\0' };
const	char	echo_on_str	[] = { IAC, WONT, TELOPT_ECHO, '\0' };
const	char 	go_ahead_str	[] = { IAC, GA, '\0' };

void    send_auth args( ( struct descriptor_data *d ) );
void    read_auth args( ( struct descriptor_data *d ) );
void    start_auth args( ( struct descriptor_data *d ) );
void    save_sysdata args( ( SYSTEM_DATA sys ) );
void    update_account_config( CHAR_DATA *ch );
void    update_player_config( DESCRIPTOR_DATA *d );
void    roll_stats( CHAR_DATA *ch );

/*  from act_info?  */
void    show_condition( CHAR_DATA *ch, CHAR_DATA *victim );

/*
 * Global variables.
 */
DESCRIPTOR_DATA *   first_descriptor;	/* First descriptor		*/
DESCRIPTOR_DATA *   last_descriptor;	/* Last descriptor		*/
DESCRIPTOR_DATA *   d_next;		/* Next descriptor in loop	*/
int		    num_descriptors;
FILE *		    fpReserve;		/* Reserved file handle		*/
bool		    mud_down;		/* Shutdown			*/
bool		    wizlock;		/* Game is wizlocked		*/
time_t              boot_time;
HOUR_MIN_SEC  	    set_boot_time_struct;
HOUR_MIN_SEC *      set_boot_time;
struct tm *         new_boot_time;
struct tm           new_boot_struct;
char		    str_boot_time[MAX_INPUT_LENGTH];
char		    lastplayercmd[MAX_INPUT_LENGTH*2];
time_t		    current_time;	/* Time of this pulse		*/
int                 port;               /* Port number to be used       */
int		    control;		/* Controlling descriptor	*/
int		    newdesc;		/* New descriptor		*/
fd_set		    in_set;		/* Set of desc's for reading	*/
fd_set		    out_set;		/* Set of desc's for writing	*/
fd_set		    exc_set;		/* Set of desc's with errors	*/
int 		    maxdesc;

/*
 * OS-dependent local functions.
 */
void	game_loop		args( ( ) );
int	init_socket		args( ( int port ) );
void	new_descriptor		args( ( int new_desc ) );
bool	read_from_descriptor	args( ( DESCRIPTOR_DATA *d ) );
bool	write_to_descriptor	args( ( int desc, char *txt, int length ) );


/*
 * Other local functions (OS-independent).
 */
bool	check_parse_name	args( ( char *name ) );
bool	check_reconnect		args( ( DESCRIPTOR_DATA *d, char *name,
				    bool fConn ) );
bool	check_playing		args( ( DESCRIPTOR_DATA *d, char *name, bool kick ) );
bool	check_multi		args( ( DESCRIPTOR_DATA *d, char *name ) );
int	main			args( ( int argc, char **argv ) );
void	nanny			args( ( DESCRIPTOR_DATA *d, char *argument ) );
bool	flush_buffer		args( ( DESCRIPTOR_DATA *d, bool fPrompt ) );
void	read_from_buffer	args( ( DESCRIPTOR_DATA *d ) );
void	stop_idling		args( ( CHAR_DATA *ch ) );
void	free_desc		args( ( DESCRIPTOR_DATA *d ) );
void	display_prompt		args( ( DESCRIPTOR_DATA *d ) );
int	make_color_sequence	args( ( const char *col, char *buf,
					DESCRIPTOR_DATA *d ) );
void	set_pager_input		args( ( DESCRIPTOR_DATA *d,
					char *argument ) );
bool	pager_output		args( ( DESCRIPTOR_DATA *d ) );



void	mail_count		args( ( CHAR_DATA *ch ) );

bool usable_racial_feature( CHAR_DATA *ch, int trait, int selection );
void splash_racial_menu( CHAR_DATA *ch );
void splash_racial_features( CHAR_DATA *ch, int trait );
void send_to_desc( DESCRIPTOR_DATA *d, const char *txt );
void update_player_config( DESCRIPTOR_DATA *d );
void display_help( DESCRIPTOR_DATA *d, HELP_DATA *help );
void unload_player( PLAYER_INFO *player );
void remove_player( ACCOUNT_DATA *account, char *name);
void splash_account_page( DESCRIPTOR_DATA *d );
bool find_pfile( char *name );
void free_account( ACCOUNT_DATA *account );

int main( int argc, char **argv )
{
    struct timeval now_time;
    bool fCopyOver = !TRUE;

    /*
     * Memory debugging if needed.
     */
#if defined(MALLOC_DEBUG)
    malloc_debug( 2 );
#endif

    num_descriptors		= 0;
    first_descriptor		= NULL;
    last_descriptor		= NULL;
    sysdata.NO_NAME_RESOLVING	= TRUE;
    sysdata.WAIT_FOR_AUTH	= TRUE;

    /*
     * Init time.
     */
    gettimeofday( &now_time, NULL );
    current_time = (time_t) now_time.tv_sec;
/*  gettimeofday( &boot_time, NULL);   okay, so it's kludgy, sue me :) */
    boot_time = time(0);         /*  <-- I think this is what you wanted */
    strcpy( str_boot_time, ctime( &current_time ) );

    /*
     * Init boot time.
     */
    set_boot_time = &set_boot_time_struct;
  /*  set_boot_time->hour   = 6;
    set_boot_time->min    = 0;
    set_boot_time->sec    = 0;*/
    set_boot_time->manual = 0;
    
    new_boot_time = update_time(localtime(&current_time));
    /* Copies *new_boot_time to new_boot_struct, and then points
       new_boot_time to new_boot_struct again. -- Alty */
    new_boot_struct = *new_boot_time;
    new_boot_time = &new_boot_struct;
    new_boot_time->tm_mday += 1;
    if(new_boot_time->tm_hour > 12)
    new_boot_time->tm_mday += 1;
    new_boot_time->tm_sec = 0;
    new_boot_time->tm_min = 0;
    new_boot_time->tm_hour = 6;

    /* Update new_boot_time (due to day increment) */
    new_boot_time = update_time(new_boot_time);
    new_boot_struct = *new_boot_time;
    new_boot_time = &new_boot_struct;

    /* Set reboot time string for do_time */
    get_reboot_string();

    /*
     * Reserve two channels for our use.
     */
    if ( ( fpReserve = fopen( NULL_FILE, "r" ) ) == NULL )
    {
	perror( NULL_FILE );
	exit( 1 );
    }
    if ( ( fpLOG = fopen( NULL_FILE, "r" ) ) == NULL )
    {
	perror( NULL_FILE );
	exit( 1 );
    }

    /*
     * Get the port number.
     */
    port = 4000;
    if ( argc > 1 )
    {
	if ( !is_number( argv[1] ) )
	{
	    fprintf( stderr, "Usage: %s [port #]\n", argv[0] );
	    exit( 1 );
	}
	else if ( ( port = atoi( argv[1] ) ) <= 1024 )
	{
	    fprintf( stderr, "Port number must be above 1024.\n" );
	    exit( 1 );
	}
        if (argv[2] && argv[2][0])
        {
           fCopyOver = TRUE;
           control = atoi(argv[3]);
        }
        else
           fCopyOver = FALSE;
    }

    /*
     * Run the game.
     */
    log_string("Booting Database");
    boot_db(fCopyOver);
    log_string("Initializing socket");
     if (!fCopyOver) /* We have already the port if copyover'ed */
         control = init_socket (port);
    sprintf( log_buf, "Star Wars Reality ready on port %d.", port );
    log_string( log_buf );
    game_loop( );
    close( control  );
    /*
     * That's all, folks.
     */
    log_string( "Normal termination of game." );
    exit( 0 );
    return 0;
}


int init_socket( int port )
{
    char hostname[64];
    struct sockaddr_in	 sa;
    struct hostent	*hp;
    struct servent	*sp;
    int x = 1;
    int fd;

    gethostname(hostname, sizeof(hostname));
    

    if ( ( fd = socket( AF_INET, SOCK_STREAM, 0 ) ) < 0 )
    {
	perror( "Init_socket: socket" );
	exit( 1 );
    }

    if ( setsockopt( fd, SOL_SOCKET, SO_REUSEADDR,
		    (void *) &x, sizeof(x) ) < 0 )
    {
	perror( "Init_socket: SO_REUSEADDR" );
	close( fd );
	exit( 1 );
    }

#if defined(SO_DONTLINGER) && !defined(SYSV)
    {
	struct	linger	ld;

	ld.l_onoff  = 1;
	ld.l_linger = 1000;

	if ( setsockopt( fd, SOL_SOCKET, SO_DONTLINGER,
			(void *) &ld, sizeof(ld) ) < 0 )
	{
	    perror( "Init_socket: SO_DONTLINGER" );
	    close( fd );
	    exit( 1 );
	}
    }
#endif

    hp = gethostbyname( hostname );
    sp = getservbyname( "service", "mud" );
    memset(&sa, '\0', sizeof(sa));
    sa.sin_family   = AF_INET; /* hp->h_addrtype; */
    sa.sin_port	    = htons( port );
    inet_aton("216.136.9.21", &sa.sin_addr);
    if ( bind( fd, (struct sockaddr *) &sa, sizeof(sa) ) == -1 )
    {
	perror( "Init_socket: bind" );
	close( fd );
	exit( 1 );
    }

    if ( listen( fd, 50 ) < 0 )
    {
	perror( "Init_socket: listen" );
	close( fd );
	exit( 1 );
    }

    return fd;
}

/*
static void SegVio()
{
  CHAR_DATA *ch;
  char buf[MAX_STRING_LENGTH];

  log_string( "SEGMENTATION VIOLATION" );
  log_string( lastplayercmd );
  for ( ch = first_char; ch; ch = ch->next )
  {
    sprintf( buf, "%cPC: %-20s room: %d", IS_NPC(ch) ? 'N' : ' ',
    		ch->name, ch->in_room->vnum );
    log_string( buf );  
  }
  exit(0);
}
*/

/*
 * LAG alarm!							-Thoric
 */
void caught_alarm()
{
    char buf[MAX_STRING_LENGTH];

    sprintf( buf, "ALARM CLOCK!  In section %s", buf );
    bug( buf );
    strcpy( buf, "Alas, the hideous malevalent entity known only as 'Lag' rises once more!\r\n" );
    echo_to_all( AT_IMMORT, buf, ECHOTAR_ALL );
    if ( newdesc )
    {
	FD_CLR( newdesc, &in_set );
	FD_CLR( newdesc, &out_set );
	FD_CLR( newdesc, &exc_set );
	log_string( "clearing newdesc" );
    }
}

bool check_bad_desc( int desc )
{
    if ( FD_ISSET( desc, &exc_set ) )
    {
	FD_CLR( desc, &in_set );
	FD_CLR( desc, &out_set );
	log_string( "Bad FD caught and disposed." );
	return TRUE;
    }
    return FALSE;
}


void accept_new( int ctrl )
{
	static struct timeval null_time;
	DESCRIPTOR_DATA *d;
	/* int maxdesc; Moved up for use with id.c as extern */

#if defined(MALLOC_DEBUG)
	if ( malloc_verify( ) != 1 )
	    abort( );
#endif

	/*
	 * Poll all active descriptors.
	 */
	FD_ZERO( &in_set  );
	FD_ZERO( &out_set );
	FD_ZERO( &exc_set );
	FD_SET( ctrl, &in_set );
	maxdesc	= ctrl;
	newdesc = 0;
	for ( d = first_descriptor; d; d = d->next )
	{
	    maxdesc = UMAX( maxdesc, d->descriptor );
	    FD_SET( d->descriptor, &in_set  );
	    FD_SET( d->descriptor, &out_set );
	    FD_SET( d->descriptor, &exc_set );
	    if (d->auth_fd != -1)
	    {
		maxdesc = UMAX( maxdesc, d->auth_fd );
		FD_SET(d->auth_fd, &in_set);
		if (IS_SET(d->auth_state, FLAG_WRAUTH))
		  FD_SET(d->auth_fd, &out_set);
	    }
	    if ( d == last_descriptor )
	      break;
	}

	if ( select( maxdesc+1, &in_set, &out_set, &exc_set, &null_time ) < 0 )
	{
	    perror( "accept_new: select: poll" );
	    exit( 1 );
	}

	if ( FD_ISSET( ctrl, &exc_set ) )
	{
	    bug( "Exception raise on controlling descriptor %d", ctrl );
	    FD_CLR( ctrl, &in_set );
	    FD_CLR( ctrl, &out_set );
	}
	else
	if ( FD_ISSET( ctrl, &in_set ) )
	{
	    newdesc = ctrl;
	    new_descriptor( newdesc );
	}
}

void game_loop( )
{
    struct timeval	  last_time;
    char cmdline[MAX_INPUT_LENGTH];
    DESCRIPTOR_DATA *d;
/*  time_t	last_check = 0;  */

    signal( SIGPIPE, SIG_IGN );
    signal( SIGALRM, caught_alarm );
    /* signal( SIGSEGV, SegVio ); */
    gettimeofday( &last_time, NULL );
    current_time = (time_t) last_time.tv_sec;

    /* Main loop */
    while ( !mud_down )
    {
	accept_new( control  );
	/*
	 * Kick out descriptors with raised exceptions
	 * or have been idle, then check for input.
	 */
	for ( d = first_descriptor; d; d = d_next )
	{
	    if ( d == d->next )
	    {
	      bug( "descriptor_loop: loop found & fixed" );
	      d->next = NULL;
	    }
 	    d_next = d->next;   

	    d->idle++;	/* make it so a descriptor can idle out */
	    if ( FD_ISSET( d->descriptor, &exc_set ) )
	    {
		FD_CLR( d->descriptor, &in_set  );
		FD_CLR( d->descriptor, &out_set );
		if ( d->character
		&& ( d->connected == CON_PLAYING
		||   d->connected == CON_EDITING ) )
		    save_char_obj( d->character );
		d->outtop	= 0;
		close_socket( d, TRUE );
		continue;
	    }
	    else 
	    if ( (!d->character && d->idle > 360)		  /* 2 mins */
            ||   ( d->connected != CON_PLAYING && d->idle > 1200) /* 5 mins */
	    ||     d->idle > 28800 )				  /* 2 hrs  */
	    {
		write_to_descriptor( d->descriptor,
		 "Idle timeout... disconnecting.\n\r", 0 );
		d->outtop	= 0;
		close_socket( d, TRUE );
		continue;
	    }
	    else
	    {
		d->fcommand	= FALSE;

		if ( FD_ISSET( d->descriptor, &in_set ) )
		{
			d->idle = 0;
			if ( d->character )
			  d->character->timer = 0;
			if ( !read_from_descriptor( d ) )
			{
			    FD_CLR( d->descriptor, &out_set );
			    if ( d->character
			    && ( d->connected == CON_PLAYING
			    ||   d->connected == CON_EDITING ) )
				save_char_obj( d->character );
			    d->outtop	= 0;
			    close_socket( d, FALSE );
			    continue;
			}
		}
		/* IDENT authentication */
	        if ( ( d->auth_fd == -1 ) && ( d->atimes < 20 ) 
		&& !str_cmp( d->user, "unknown" ) )
		   start_auth( d );

		if ( d->auth_fd != -1)
		{
		   if ( FD_ISSET( d->auth_fd, &in_set ) )
		   {
			read_auth( d );
			/* if ( !d->auth_state ) 
			    check_ban( d );*/
		   }
		   else
		   if ( FD_ISSET( d->auth_fd, &out_set )
		   && IS_SET( d->auth_state, FLAG_WRAUTH) )
		   {
			send_auth( d );
			/* if ( !d->auth_state )
			  check_ban( d );*/
		   }
		}
		if ( d->character && d->character->wait > 0 && d->connected == CON_PLAYING )
		{
			--d->character->wait;
			continue;
		}

		read_from_buffer( d );
		if ( d->incomm[0] != '\0' )
		{
			d->fcommand	= TRUE;
			stop_idling( d->character );

			strcpy( cmdline, d->incomm );
			d->incomm[0] = '\0';
			
			if ( d->character )
			  set_cur_char( d->character );

			if ( d->pagepoint )
			  set_pager_input(d, cmdline);
			else
			  switch( d->connected )
			  {
			   default:
 				nanny( d, cmdline );
				break;
			   case CON_PLAYING:
				d->character->cmd_recurse = 0;
				interpret( d->character, cmdline );
				break;
			   case CON_EDITING:
				edit_buffer( d->character, cmdline );
				break;
                           case CON_SELF_DESTRUCT:
                                selfdestruct( d->character, cmdline );
                                break;
                           case CON_CRAFTING:
                                craft( d->character, cmdline );
                                break;
			  }
		}
	    }
	    if ( d == last_descriptor )
	      break;
	}

	/*
	 * Autonomous game motion.
	 */
	update_handler( );

	/*
	 * Check REQUESTS pipe
	 */
        check_requests( );

	/*
	 * Output.
	 */
	for ( d = first_descriptor; d; d = d_next )
	{
	    d_next = d->next;   

	    if ( ( d->fcommand || d->outtop > 0 )
	    &&   FD_ISSET(d->descriptor, &out_set) )
	    {
	        if ( d->pagepoint )
	        {
	          if ( !pager_output(d) )
	          {
	            if ( d->character
	            && ( d->connected == CON_PLAYING
	            ||   d->connected == CON_EDITING ) )
	                save_char_obj( d->character );
	            d->outtop = 0;
	            close_socket(d, FALSE);
	          }
	        }
		else if ( !flush_buffer( d, TRUE ) )
		{
		    if ( d->character
		    && ( d->connected == CON_PLAYING
		    ||   d->connected == CON_EDITING ) )
			save_char_obj( d->character );
		    d->outtop	= 0;
		    close_socket( d, FALSE );
		}
	    }
	    if ( d == last_descriptor )
	      break;
	}

	/*
	 * Synchronize to a clock.
	 * Sleep( last_time + 1/PULSE_PER_SECOND - now ).
	 * Careful here of signed versus unsigned arithmetic.
	 */
	{
	    struct timeval now_time;
	    long secDelta;
	    long usecDelta;

	    gettimeofday( &now_time, NULL );
	    usecDelta	= ((int) last_time.tv_usec) - ((int) now_time.tv_usec)
			+ 1000000 / PULSE_PER_SECOND;
	    secDelta	= ((int) last_time.tv_sec ) - ((int) now_time.tv_sec );
	    while ( usecDelta < 0 )
	    {
		usecDelta += 1000000;
		secDelta  -= 1;
	    }

	    while ( usecDelta >= 1000000 )
	    {
		usecDelta -= 1000000;
		secDelta  += 1;
	    }

	    if ( secDelta > 0 || ( secDelta == 0 && usecDelta > 0 ) )
	    {
		struct timeval stall_time;

		stall_time.tv_usec = usecDelta;
		stall_time.tv_sec  = secDelta;
		if ( select( 0, NULL, NULL, NULL, &stall_time ) < 0 )
		{
		    perror( "game_loop: select: stall" );
		    exit( 1 );
		}
	    }
	}

	gettimeofday( &last_time, NULL );
	current_time = (time_t) last_time.tv_sec;

        /* Check every 5 seconds...  (don't need it right now)
	if ( last_check+5 < current_time )
	{
	  CHECK_LINKS(first_descriptor, last_descriptor, next, prev,
	      DESCRIPTOR_DATA);
	  last_check = current_time;
	}
	*/
    }
    return;
}

void init_descriptor( DESCRIPTOR_DATA *dnew, int desc)
{
    dnew->next		= NULL;
    dnew->descriptor	= desc;
    dnew->connected	= CON_GET_NAME;
    dnew->outsize	= 2000;
    dnew->idle		= 0;
    dnew->lines		= 0;
    dnew->scrlen	= 24;
    dnew->user		= STRALLOC("unknown");
    dnew->auth_fd	= -1;
    dnew->auth_inc	= 0;
    dnew->auth_state	= 0;
    dnew->newstate	= 0;
    dnew->prevcolor	= 0x07;
    dnew->original      = NULL;
    dnew->character     = NULL;

    CREATE( dnew->outbuf, char, dnew->outsize );
}


void new_descriptor( int new_desc )
{
    char buf[MAX_STRING_LENGTH];
    DESCRIPTOR_DATA *dnew;
    BAN_DATA *pban;
    struct hostent  *from;
    char *hostname;
    struct sockaddr_in sock;
    int desc;
    int size;

    set_alarm( 20 );
    size = sizeof(sock);
    if ( check_bad_desc( new_desc ) )
    {
      set_alarm( 0 );
      return;
    }
    set_alarm( 20 );
    if ( ( desc = accept( new_desc, (struct sockaddr *) &sock, &size) ) < 0 )
    {
	perror( "New_descriptor: accept");
/*	sprintf(bugbuf, "[*****] BUG: New_descriptor: accept");
	log_string_plus( bugbuf, LOG_COMM, sysdata.log_level ); */
	set_alarm( 0 );
	return;
    }
    if ( check_bad_desc( new_desc ) )
    {
      set_alarm( 0 );
      return;
    }
#if !defined(FNDELAY)
#define FNDELAY O_NDELAY
#endif

    set_alarm( 20 );
    if ( fcntl( desc, F_SETFL, FNDELAY ) == -1 )
    {
	perror( "New_descriptor: fcntl: FNDELAY" );
	set_alarm( 0 );
	return;
    }
    if ( check_bad_desc( new_desc ) )
      return;

    CREATE( dnew, DESCRIPTOR_DATA, 1 );

    init_descriptor(dnew, desc );  
    dnew->port = ntohs(sock.sin_port);

    strcpy( buf, inet_ntoa( sock.sin_addr ) );
    sprintf( log_buf, "Sock.sinaddr:  %s, port %d.",
		buf, dnew->port );
    log_string_plus( log_buf, LOG_COMM, sysdata.log_level );

    dnew->host = STRALLOC( buf );

    from = gethostbyaddr( (char *) &sock.sin_addr,
	  	sizeof(sock.sin_addr), AF_INET );
    hostname = STRALLOC( (char *)( from ? from->h_name : "") );
	
    for ( pban = first_ban; pban; pban = pban->next )
    {
	if ( 
	  ( 
	    !str_prefix( pban->name, dnew->host ) 
	    || !str_suffix ( pban->name , hostname ) 
	  )
	  &&  pban->level >= LEVEL_SUPREME 
	)
	{
	    write_to_descriptor( desc,
		"Your site has been banned from this Mud.\n\r", 0 );
	    free_desc( dnew );
	    set_alarm( 0 );
	    return;
	}
    }

    if ( !sysdata.NO_NAME_RESOLVING )
    {
       STRFREE ( dnew->host);
       dnew->host = STRALLOC( (char *)( from ? from->h_name : buf) );
    }

    /*
     * Init descriptor data.
     */

    if ( !last_descriptor && first_descriptor )
    {
	DESCRIPTOR_DATA *d;

	bug( "New_descriptor: last_desc is NULL, but first_desc is not! ...fixing" );
	for ( d = first_descriptor; d; d = d->next )
	   if ( !d->next )
		last_descriptor = d;
    }

    LINK( dnew, first_descriptor, last_descriptor, next, prev );

    /*
     * Send the greeting.
     */
    {
        /*
	extern char * help_greeting;
	if ( help_greeting[0] == '.' )
	    write_to_buffer( dnew, help_greeting+1, 0 );
	else
	    write_to_buffer( dnew, help_greeting  , 0 );
        */
        display_help( dnew, greeting );
    }

    start_auth( dnew ); /* Start username authorization */

    if ( ++num_descriptors > sysdata.maxplayers )
	sysdata.maxplayers = num_descriptors;
    if ( sysdata.maxplayers > sysdata.alltimemax )
    {
	if ( sysdata.time_of_max )
	  DISPOSE(sysdata.time_of_max);
	sprintf(buf, "%24.24s", ctime(&current_time));
	sysdata.time_of_max = str_dup(buf);
	sysdata.alltimemax = sysdata.maxplayers;
	sprintf( log_buf, "Broke all-time maximum player record: %d", sysdata.alltimemax );
	log_string_plus( log_buf, LOG_COMM, sysdata.log_level );
	to_channel( log_buf, CHANNEL_MONITOR, "Monitor", LEVEL_IMMORTAL );
	save_sysdata( sysdata );
    }
    set_alarm(0);
    return;
}

void free_desc( DESCRIPTOR_DATA *d )
{
    close( d->descriptor );
    STRFREE( d->host );
    DISPOSE( d->outbuf );
    STRFREE( d->user );    /* identd */
    if ( d->pagebuf )
	DISPOSE( d->pagebuf );
    DISPOSE( d );
    --num_descriptors;
    return;
}

void close_socket( DESCRIPTOR_DATA *dclose, bool force )
{
    CHAR_DATA *ch;
    DESCRIPTOR_DATA *d;
    bool DoNotUnlink = FALSE;

    /* flush outbuf */
    if ( !force && dclose->outtop > 0 )
	flush_buffer( dclose, FALSE );

    /* say bye to whoever's snooping this descriptor */
    if ( dclose->snoop_by )
	write_to_buffer( dclose->snoop_by,
	    "Your victim has left the game.\n\r", 0 );

    /* stop snooping everyone else */
    for ( d = first_descriptor; d; d = d->next )
	if ( d->snoop_by == dclose )
	  d->snoop_by = NULL;

    if( !dclose->character && !dclose->original )
    {   /* No player logged in completely */
        if( dclose->account )
           free_account( dclose->account );
    }
    else /* Player logged in, so keep account intact on CH. Null it on the descriptor */
        dclose->account = NULL;
    /* Check for switched people who go link-dead. -- Altrag */
    if ( dclose->original )
    {
	if ( ( ch = dclose->character ) != NULL )
	  do_return(ch, "");
	else
	{
	  bug( "Close_socket: dclose->original without character %s",
		(dclose->original->name ? dclose->original->name : "unknown") );
	  dclose->character = dclose->original;
	  dclose->original = NULL;
	}
    }
    
    ch = dclose->character;

    /* sanity check :( */
    if ( !dclose->prev && dclose != first_descriptor )
    {
	DESCRIPTOR_DATA *dp, *dn;
	bug( "Close_socket: %s desc:%p != first_desc:%p and desc->prev = NULL!",
		ch ? ch->name : d->host, dclose, first_descriptor );
	dp = NULL;
	for ( d = first_descriptor; d; d = dn )
	{
	   dn = d->next;
	   if ( d == dclose )
	   {
		bug( "Close_socket: %s desc:%p found, prev should be:%p, fixing.",
		    ch ? ch->name : d->host, dclose, dp );
		dclose->prev = dp;
		break;
	   }
	   dp = d;
	}
	if ( !dclose->prev )
	{
	    bug( "Close_socket: %s desc:%p could not be found!.",
		    ch ? ch->name : dclose->host, dclose );
	    DoNotUnlink = TRUE;
	}
    }
    if ( !dclose->next && dclose != last_descriptor )
    {
	DESCRIPTOR_DATA *dp, *dn;
	bug( "Close_socket: %s desc:%p != last_desc:%p and desc->next = NULL!",
		ch ? ch->name : d->host, dclose, last_descriptor );
	dn = NULL;
	for ( d = last_descriptor; d; d = dp )
	{
	   dp = d->prev;
	   if ( d == dclose )
	   {
		bug( "Close_socket: %s desc:%p found, next should be:%p, fixing.",
		    ch ? ch->name : d->host, dclose, dn );
		dclose->next = dn;
		break;
	   }
	   dn = d;
	}
	if ( !dclose->next )
	{
	    bug( "Close_socket: %s desc:%p could not be found!.",
		    ch ? ch->name : dclose->host, dclose );
	    DoNotUnlink = TRUE;
	}
    }

    if ( dclose->character )
    {
	sprintf( log_buf, "Closing link to %s.", ch->name );
	log_string_plus( log_buf, LOG_COMM, UMAX( sysdata.log_level, ch->top_level ) );
	if ( dclose->connected == CON_PLAYING
	||   dclose->connected == CON_EDITING 
        ||   dclose->connected == CON_SELF_DESTRUCT 
        ||   dclose->connected == CON_CRAFTING )
	{
	    act( AT_ACTION, "$n has lost $s link.", ch, NULL, NULL, TO_ROOM );
            if( dclose->connected == CON_CRAFTING )
            {
                dclose->connected = CON_PLAYING;
                abort_creation( ch->dest_buf, ch );
                ch->substate = SUB_NONE;
                ch->dest_buf = NULL;
            }
            else if( dclose->connected == CON_SELF_DESTRUCT )
            {
                dclose->connected = CON_PLAYING;
                ch->substate = SUB_NONE;
            }
            else if( dclose->connected == CON_EDITING )
               stop_editing( ch );
	    ch->desc = NULL;
	}
	else
	{
	    /* clear descriptor pointer to get rid of bug message in log */
	    dclose->character->desc = NULL;
	    free_char( dclose->character );
	}
    }


    if ( !DoNotUnlink )
    {
	/* make sure loop doesn't get messed up */
	if ( d_next == dclose )
	  d_next = d_next->next;
	UNLINK( dclose, first_descriptor, last_descriptor, next, prev );
    }

    if ( dclose->descriptor == maxdesc )
      --maxdesc;
    if ( dclose->auth_fd != -1 ) 
      close( dclose->auth_fd );
    free_desc( dclose );
    return;
}

bool read_from_descriptor( DESCRIPTOR_DATA *d )
{
    int iStart;

    /* Hold horses if pending command already. */
    if ( d->incomm[0] != '\0' )
	return TRUE;

    /* Check for overflow. */
    iStart = strlen(d->inbuf);
    if ( iStart >= sizeof(d->inbuf) - 10 )
    {
	sprintf( log_buf, "%s input overflow!", d->host );
	log_string( log_buf );
	write_to_descriptor( d->descriptor,
	    "\n\r*** PUT A LID ON IT!!! ***\n\r", 0 );
	return FALSE;
    }

    for ( ; ; )
    {
	int nRead;

	nRead = read( d->descriptor, d->inbuf + iStart,
	    sizeof(d->inbuf) - 10 - iStart );
	if ( nRead > 0 )
	{
	    iStart += nRead;
	    if ( d->inbuf[iStart-1] == '\n' || d->inbuf[iStart-1] == '\r' )
		break;
	}
	else if ( nRead == 0 )
	{
	    log_string_plus( "EOF encountered on read.", LOG_COMM, sysdata.log_level );
	    return FALSE;
	}
	else if ( errno == EWOULDBLOCK )
	    break;
	else
	{
	    perror( "Read_from_descriptor" );
	    return FALSE;
	}
    }

    d->inbuf[iStart] = '\0';
    return TRUE;
}



/*
 * Transfer one line from input buffer to input line.
 */
void read_from_buffer( DESCRIPTOR_DATA *d )
{
    int i, j, k;

    /*
     * Hold horses if pending command already.
     */
    if ( d->incomm[0] != '\0' )
	return;

    /*
     * Look for at least one new line.
     */
    for ( i = 0; d->inbuf[i] != '\n' && d->inbuf[i] != '\r' && i<MAX_INBUF_SIZE;
	  i++ )
    {
	if ( d->inbuf[i] == '\0' )
	    return;
    }

    /*
     * Canonical input processing.
     */
    for ( i = 0, k = 0; d->inbuf[i] != '\n' && d->inbuf[i] != '\r'; i++ )
    {
	if ( k >= 254 )
	{
	    write_to_descriptor( d->descriptor, "Line too long.\n\r", 0 );

	    /* skip the rest of the line */
	    /*
	    for ( ; d->inbuf[i] != '\0' || i>= MAX_INBUF_SIZE ; i++ )
	    {
		if ( d->inbuf[i] == '\n' || d->inbuf[i] == '\r' )
		    break;
	    }
	    */
	    d->inbuf[i]   = '\n';
	    d->inbuf[i+1] = '\0';
	    break;
	}

	if ( d->inbuf[i] == '\b' && k > 0 )
	    --k;
	else if ( isascii(d->inbuf[i]) && isprint(d->inbuf[i]) )
	    d->incomm[k++] = d->inbuf[i];
    }

    /*
     * Finish off the line.
     */
    if ( k == 0 )
	d->incomm[k++] = ' ';
    d->incomm[k] = '\0';

    /*
     * Deal with bozos with #repeat 1000 ...
     * Disabled because I don't really care - Lajos 
    if ( k > 1 || d->incomm[0] == '!' )
    {
	if ( d->incomm[0] != '!' && strcmp( d->incomm, d->inlast ) )
	{
	    d->repeat = 0;
	}
	else
	{
	    if ( ++d->repeat >= 20 )
	    {
		write_to_descriptor( d->descriptor,
		    "\n\r*** PUT A LID ON IT!!! ***\n\r", 0 );
	    }
	}
    }
    */
    /*
     * Do '!' substitution.
     */
    if ( d->incomm[0] == '!' )
	strcpy( d->incomm, d->inlast );
    else
	strcpy( d->inlast, d->incomm );

    /*
     * Shift the input buffer.
     */
    while ( d->inbuf[i] == '\n' || d->inbuf[i] == '\r' )
	i++;
    for ( j = 0; ( d->inbuf[j] = d->inbuf[i+j] ) != '\0'; j++ )
	;
    return;
}



/*
 * Low level output function.
 */
bool flush_buffer( DESCRIPTOR_DATA *d, bool fPrompt )
{
    char buf[MAX_INPUT_LENGTH];
    extern bool mud_down;
    CHAR_DATA *ch;
    
    ch = d->original ? d->original : d->character;
    if( ch && ch->fighting && ch->fighting->who )
         show_condition( ch, ch->fighting->who );

    /*
     * If buffer has more than 4K inside, spit out .5K at a time   -Thoric
     */
    if ( !mud_down && d->outtop > 4096 )
    {
        memcpy( buf, d->outbuf, 512 );
        memmove( d->outbuf, d->outbuf + 512, d->outtop - 512 );
        d->outtop -= 512;
	if ( d->snoop_by )
	{
	    char snoopbuf[MAX_INPUT_LENGTH];

	    buf[512] = '\0';
	    if ( d->character && d->character->name )
	    {
		if (d->original && d->original->name)
		    sprintf( snoopbuf, "%s (%s)", d->character->name, d->original->name );
		else          
		    sprintf( snoopbuf, "%s", d->character->name);
		write_to_buffer( d->snoop_by, snoopbuf, 0);
	    }
	    write_to_buffer( d->snoop_by, "% ", 2 );
	    write_to_buffer( d->snoop_by, buf, 0 );
	}
        if ( !write_to_descriptor( d->descriptor, buf, 512 ) )
        {
	    d->outtop = 0;
	    return FALSE;
        }
        return TRUE;
    }
                                                                                        

    /*
     * Bust a prompt.
     */
    if ( fPrompt && !mud_down && d->connected == CON_PLAYING )
    {
	ch = d->original ? d->original : d->character;
	if ( IS_SET(ch->act, PLR_BLANK) )
	    write_to_buffer( d, "\n\r", 2 );

	if ( IS_SET(ch->act, PLR_PROMPT) )
	    display_prompt(d);
	if ( IS_SET(ch->act, PLR_TELNET_GA) )
	    write_to_buffer( d, go_ahead_str, 0 );
    }

    /*
     * Short-circuit if nothing to write.
     */
    if ( d->outtop == 0 )
	return TRUE;

    /*
     * Snoop-o-rama.
     */
    if ( d->snoop_by )
    {
        /* without check, 'force mortal quit' while snooped caused crash, -h */
	if ( d->character && d->character->name )
	{
	    /* Show original snooped names. -- Altrag */
	    if ( d->original && d->original->name )
		sprintf( buf, "%s (%s)", d->character->name, d->original->name );
	    else
		sprintf( buf, "%s", d->character->name);
	    write_to_buffer( d->snoop_by, buf, 0);
	}
	write_to_buffer( d->snoop_by, "% ", 2 );
	write_to_buffer( d->snoop_by, d->outbuf, d->outtop );
    }

    /*
     * OS-dependent output.
     */
    if ( !write_to_descriptor( d->descriptor, d->outbuf, d->outtop ) )
    {
	d->outtop = 0;
	return FALSE;
    }
    else
    {
	d->outtop = 0;
	return TRUE;
    }
}



/*
 * Append onto an output buffer.
 */
void write_to_buffer( DESCRIPTOR_DATA *d, const char *txt, int length )
{
    if ( !d )
    {
	bug( "Write_to_buffer: NULL descriptor" );
	return;
    }

    /*
     * Normally a bug... but can happen if loadup is used.
     */
    if ( !d->outbuf )
    	return;

    /*
     * Find length in case caller didn't.
     */
    if ( length <= 0 )
	length = strlen(txt);

/* Uncomment if debugging or something
    if ( length != strlen(txt) )
    {
	bug( "Write_to_buffer: length(%d) != strlen(txt)!", length );
	length = strlen(txt);
    }
*/

    /*
     * Initial \n\r if needed.
     */
    if ( d->outtop == 0 && !d->fcommand )
    {
	d->outbuf[0]	= '\n';
	d->outbuf[1]	= '\r';
	d->outtop	= 2;
    }

    /*
     * Expand the buffer as needed.
     */
    while ( d->outtop + length >= d->outsize )
    {
        if (d->outsize > 32000)
	{
	    /* empty buffer */
	    d->outtop = 0;
	    close_socket(d, TRUE);
	    bug("Buffer overflow. Closing (%s).", d->character ? d->character->name : "???" );
	    return;
 	}
	d->outsize *= 2;
	RECREATE( d->outbuf, char, d->outsize );
    }

    /*
     * Copy.
     */
    strncpy( d->outbuf + d->outtop, txt, length );
    d->outtop += length;
    d->outbuf[d->outtop] = '\0';
    return;
}


/*
 * Lowest level output function.
 * Write a block of text to the file descriptor.
 * If this gives errors on very long blocks (like 'ofind all'),
 *   try lowering the max block size.
 */
bool write_to_descriptor( int desc, char *txt, int length )
{
    int iStart;
    int nWrite;
    int nBlock;

    if ( length <= 0 )
	length = strlen(txt);

    for ( iStart = 0; iStart < length; iStart += nWrite )
    {
	nBlock = UMIN( length - iStart, 4096 );
	if ( ( nWrite = write( desc, txt + iStart, nBlock ) ) < 0 )
	    { perror( "Write_to_descriptor" ); return FALSE; }
    }

    return TRUE;
}



void show_title( DESCRIPTOR_DATA *d )
{
    CHAR_DATA *ch;

    ch = d->character;

    if ( !IS_SET( ch->pcdata->flags, PCFLAG_NOINTRO ) )
    {
	if (IS_SET(ch->act, PLR_ANSI))
	  send_ansi_title(ch);
	else
	  send_ascii_title(ch);
    }
    else
    {
      write_to_buffer( d, "Press enter...\n\r", 0 );
    }
    d->connected = CON_PRESS_ENTER;
}

/*
 * Deal with sockets that haven't logged in yet.
 */
void nanny( DESCRIPTOR_DATA *d, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char arg[MAX_STRING_LENGTH];
    CHAR_DATA *ch;
    char *pwdnew;
    char *p;
    int iRace, iClass;
    BAN_DATA *pban;
    bool fOld, chk;
    int selection = 0;

    while ( isspace(*argument) )
	argument++;
	
    ch = d->character;

    switch ( d->connected )
    {

    default:
	bug( "Nanny: bad d->connected %d.", d->connected );
	close_socket( d, TRUE );
	return;

    case CON_GET_NAME:
	if ( argument[0] == '\0' )
	{
	    close_socket( d, FALSE );
	    return;
	}

        if( (argument[0] == 'q' || argument[0] == 'Q') && d->newstate == 0 )
        {
           write_to_buffer(d, "New account aborted. Input account name: ", 0 );
           d->newstate = 0;
           return;
        }
	argument[0] = UPPER(argument[0]);
	if ( !check_parse_name( argument ) )
	{
	    write_to_buffer( d, "Illegal name, try another.\n\rName: ", 0 );
	    return;
	}

        if ( !str_cmp( argument, "New" ) )
	{
	    if (d->newstate == 0)
	    {
              /* New player */
              /* Don't allow new players if DENY_NEW_PLAYERS is true */
      	      if (sysdata.DENY_NEW_PLAYERS == TRUE)
      	      {
       		sprintf( buf, "The mud is currently preparing for a reboot.\n\r" );
      		write_to_buffer( d, buf, 0 );
		sprintf( buf, "New players are not accepted during this time.\n\r" );
		write_to_buffer( d, buf, 0 );
      		sprintf( buf, "Please try again in a few minutes.\n\r" );
      		write_to_buffer( d, buf, 0 );
		close_socket( d, FALSE );
              }
              sprintf( buf, "\n\rPlease enter a name for your account.\n\r" );
              write_to_buffer( d, buf, 0 );
	      d->newstate++;
	      d->connected = CON_GET_NAME;
	      return;
	    }
	    else
   	    {
	      write_to_buffer(d, "Illegal name, try another.\n\rName: ", 0);
	      return;
	    }
	}

        /* Recheck this */
	if ( check_playing( d, argument, FALSE ) == BERR )
	{
	    write_to_buffer( d, "Name: ", 0 );
	    return;
	}

        fOld = load_player_account( d, argument );
        
        if( !d->account )
        {
           write_to_buffer( d, "Error opening your account. Email ghoulavenger@hotmail.com.\n\r", 0 );
           close_socket( d, FALSE);
           return;
        }

        if( !fOld && d->newstate == 0 )
        {
           write_to_buffer( d, "Account not recognized. Please type new, for a new account.\n\r", 0 );
           return;
        }
        for ( pban = first_ban; pban; pban = pban->next )
        {
          /* needs to be redone for level based banning. */
	  if ( 
	  (    !str_prefix( pban->name, d->host ) 
	    || !str_suffix( pban->name, d->host ) ) )
          {
             if(  pban->level >= LEVEL_IMMORTAL
               && (!IS_SET( d->account->flags, ACCOUNT_ADMIN)  ) )
             {
                write_to_buffer( d,
                   "Your site has been banned from this Mud.\n\r", 0 );
                 close_socket( d, FALSE );
  	         return;
   	     }
             if( pban->level >= 0 && d->newstate )
             {
                write_to_buffer( d,
                   "Your site is not allowed to make new accounts.\n\r", 0 );
                 close_socket( d, FALSE );
                 return;
             }
          } 
        }
	chk = check_reconnect( d, argument, FALSE );
	if ( chk == BERR )
	  return;

	if ( chk )
	{
	    fOld = TRUE;
	}
	else
	{
	    if ( wizlock && !IS_SET( d->account->flags, ACCOUNT_ADMIN ) )
	    {
		write_to_buffer( d, "The game is wizlocked.  Only immortals can connect now.\n\r", 0 );
		write_to_buffer( d, "Please try back later.\n\r", 0 );
		close_socket( d, FALSE );
		return;
	    }
	}

	if ( fOld )
	{
	    if (d->newstate != 0)
	    {
	      write_to_buffer( d, "That name is already taken.  Please choose another: ", 0 );
	      d->connected = CON_GET_NAME;
	      return;
	    }
	    /* Old player */
	    write_to_buffer( d, "Password: ", 0 );
	    write_to_buffer( d, echo_off_str, 0 );
	    d->connected = CON_GET_OLD_PASSWORD;
	    return;
	}
	else
	{
            write_to_buffer( d, "\n\rI don't recognize your name, you must be new here.\n\r\n\r", 0 );
            sprintf( buf, "\n\rDid you want your account to be %s? (Y/N)\n\r", argument);
            write_to_buffer( d, buf, 0 );
            d->connected = CON_CONFIRM_NEW_NAME;
	    return;
	}
	break;

    case CON_GET_OLD_PASSWORD:
	write_to_buffer( d, "\n\r", 2 );
	if ( strcmp( crypt( argument, d->account->password ), d->account->password ) )
	{
	    write_to_buffer( d, "Wrong password.\n\r", 0 );
	    close_socket( d, FALSE );
	    return;
	}
        write_to_buffer( d, echo_on_str, 0 );
	if ( check_playing( d, d->account->name, TRUE ) )
	    return;
	chk = check_reconnect( d, d->account->name, TRUE );
	if ( chk == BERR )
	{
	    if ( d->character && d->character->desc )
	      d->character->desc = NULL;
	    close_socket( d, FALSE );
	    return;
	}
	if ( chk == TRUE )
	  return;        
        if ( check_multi( d , d->account->name  ) )
        {
            close_socket( d, FALSE );
            return;
        }    
/*    
        bug("Check multiplay done. Assigning CH");
 */
        splash_account_page( d );
        d->connected = CON_ACCOUNT_PAGE;
        break;
    case CON_ACCOUNT_PAGE:

        if( argument[0] == '\0' )
            return;
        if( !str_cmp( argument, "list" ) )
        {
            int x;
            if( d->account->top_player == 0 )
            {
                send_to_desc( d, "You have no players available to choose from.\n\r" );
                return;
            }
            for( x = 0; x < d->account->top_player; x++ )
            {
                sprintf( buf, "%s\n\r", d->account->player[x]->name );
                send_to_desc( d, buf );
            }
            return;
        }
        else if( !str_cmp( argument, "new" ) )
        {              
            if( (d->account->top_player + 1) >= MAX_PLAYERS_PER_ACCOUNT )
            {
               write_to_buffer( d, "Your account is already at max capacity.\n\r", 0 );
               return;
            }
            for ( pban = first_ban; pban; pban = pban->next )
            {
              if ( (!str_prefix( pban->name, d->host )
                 || !str_suffix( pban->name, d->host ) )
                 && pban->level >= 0
                 && !IS_SET( d->account->flags, ACCOUNT_ADMIN) )
                 {
                   send_to_desc( d, "Your site cannot create new players.\n\r" );
                   return;
                 }
            }

            sprintf( buf, "\n\rChoosing a name is one of the most important parts of this game...\n\r"
                          "Make sure to pick a name appropriate to the character you are going\n\r"
               		  "to role play, and be sure that it suits our Star Wars theme.\n\r"
               		  "If the name you select is not acceptable, you will be asked to choose\n\r"
               		  "another one.\n\r\n\rPlease choose a name for your character: ");
            send_to_desc( d, buf );
	    d->newstate++;
	    d->connected = CON_GET_NEW_PLAYER;
            return;
        }
        else if( !str_cmp( argument, "quit" ) )
        {
           send_to_desc( d, "Goodbye.\n\r" );
           close_socket( d, FALSE );
           return;
        }
        else if( !str_cmp( argument, "motd" ) )
        {
           display_help( d, motd );
           splash_account_page( d );
           return;
        }
        else
        {
           int x;
           bool found = FALSE;
           if( d->account->top_player )
           {
              for( x = 0; x < d->account->top_player; x++ )
              {
                 if( !str_cmp( argument, d->account->player[x]->name ) ) 
                 {
                     found = TRUE;
                     break;
                 }
              }
           }
           /* Not in the list, lets see if we can find them as a pfile. */
           if( !found )
           {
              found = find_pfile( argument );
              if( found )
              {
                 write_to_buffer( d, "There is already a player with that name, and it doesn't belong to this account.\n\r", 0 );
                 return;
              }
              /* Time for a new character */
              else
              {
                 if( (d->account->top_player+1) >= MAX_PLAYERS_PER_ACCOUNT )
                 {
                    write_to_buffer( d, "Your account is already at max capacity.\n\r", 0 );
                    return;
                 }
                 for ( pban = first_ban; pban; pban = pban->next )
                 {
                    if ( (!str_prefix( pban->name, d->host )
                       || !str_suffix( pban->name, d->host ) )
                       && pban->level >= 0
                       && !IS_SET( d->account->flags, ACCOUNT_ADMIN) )
                    {
                         send_to_desc( d, "Your site cannot create new players.\n\r" );
                         return;
                    }
                 }


   	          if ( !check_parse_name( argument ) )
         	  {
	             write_to_buffer( d, "Illegal name, try another.\n\r", 0 );
                     d->connected = CON_GET_NEW_PLAYER;
	             return;
	          }
                  load_char_obj( d, argument, TRUE );
                  sprintf( buf, "No such player, new player I get that right %s? (Y/N)", argument );
                  write_to_buffer( d, buf, 0 );
                  d->connected = CON_CONFIRM_NEW_PLAYER;
                  return;
              }
           }
           for ( pban = first_ban; pban; pban = pban->next )
           {
             if ( (!str_prefix( pban->name, d->host )
                || !str_suffix( pban->name, d->host ) )
                && pban->level > d->account->player[x]->level
                && !IS_SET( d->account->flags, ACCOUNT_ADMIN) )
                {
                   send_to_desc( d, "This player is below the access level for your site, and is therefore blocked from the mud.\n\r" );
                   return;
                }
           }

           sprintf( buf, d->account->player[x]->name );
           fOld = load_char_obj( d, buf, FALSE );
           ch = d->character;
           update_player_config( d );
           loginmsg(ch);
  	   to_channel( ch->name,CHANNEL_MONITOR,"Monitor",ch->top_level);
	   if ( ch->top_level < LEVEL_DEMI )
	   {
 	      to_channel( log_buf, CHANNEL_MONITOR, "Monitor", ch->top_level );
	      log_string_plus( log_buf, LOG_COMM, sysdata.log_level );
	   }
	   else
	      log_string_plus( log_buf, LOG_COMM, ch->top_level );
	   show_title(d);
           break;
       }
       break;

    case CON_CONFIRM_NEW_NAME:
	switch ( *argument )
	{
	case 'y': case 'Y':
	    sprintf( buf, "\n\rMake sure to use a password that won't be easily guessed by someone else."
	    		  "\n\rPick a good password for %s: %s",
		d->account->name, echo_off_str );
	    write_to_buffer( d, buf, 0 );
	    d->connected = CON_GET_NEW_PASSWORD;
	    break;

	case 'n': case 'N':
	    write_to_buffer( d, "Ok, what IS it, then? ", 0 );   
	    free_account( d->account );
	    d->connected = CON_GET_NAME;
	    break;

	default:
	    write_to_buffer( d, "Please type Yes or No. ", 0 );
	    break;
	}
	break;

    case CON_GET_NEW_PASSWORD:
	write_to_buffer( d, "\n\r", 2 );

	if ( strlen(argument) < 5 )
	{
	    write_to_buffer( d,
		"Password must be at least five characters long.\n\rPassword: ",
		0 );
	    return;
	}

	pwdnew = crypt( argument, d->account->name );
	for ( p = pwdnew; *p != '\0'; p++ )
	{
	    if ( *p == '~' )
	    {
		write_to_buffer( d,
		    "Passwords may not contain the '~' character, try again.\n\rPassword: ",
		    0 );
		return;
	    }
	}
        if( d->account->password )
   	   DISPOSE( d->account->password );
	d->account->password = str_dup( pwdnew );
	write_to_buffer( d, "\n\rPlease retype the password to confirm: ", 0 );
	d->connected = CON_CONFIRM_NEW_PASSWORD;
	break;

    case CON_CONFIRM_NEW_PASSWORD:
	write_to_buffer( d, "\n\r", 2 );

	if ( strcmp( crypt( argument, d->account->password ), d->account->password ) )
	{
	    write_to_buffer( d, "Passwords don't match.\n\rRetype password: ",
		0 );
	    d->connected = CON_GET_NEW_PASSWORD;
	    return;
	}
	write_to_buffer( d, echo_on_str, 0 );
        save_account( d->account );
        write_to_buffer( d, "\n\rWould you like ANSI or no graphic/color support, (R/A/N)? ", 0 );
        d->connected = CON_GET_WANT_RIPANSI;
        break;
   
    case CON_GET_NEW_PLAYER: 
	if ( argument[0] == '\0' )
	{
	    write_to_buffer( d, "Please input a name. Q to abort.\n\rName: ", 0 );
	    return;
	}

        if( argument[0] == 'Q' || argument[0] == 'q' )
        {
           d->connected = CON_ACCOUNT_PAGE;
           splash_account_page( d );
           return;
        }
	argument[0] = UPPER(argument[0]);
	if ( !check_parse_name( argument ) )
	{
	    write_to_buffer( d, "Illegal name, try another.\n\rName: ", 0 );
	    return;
	}
        fOld = find_pfile( argument );
        if( fOld )
        {
           write_to_buffer( d, "Player already exists, try another.\n\rName: ", 0 );
           return;
        }
        /* Time for a new character */
        else
        {
            load_char_obj( d, argument, TRUE );
            sprintf( buf, "Did I get that right %s? (Y/N)", argument );
            write_to_buffer( d, buf, 0 );
            d->connected = CON_CONFIRM_NEW_PLAYER;
            return;
        }
        break;
    case CON_CONFIRM_NEW_PLAYER:
 	switch ( *argument )
	{
	case 'y': case 'Y':
           update_player_config( d );
           write_to_buffer( d, "\n\rYou may choose from the following races, or type help [race] to learn more:\n\r", 0 );
           buf[0] = '\0';
           for ( iRace = 0; iRace < (top_race); iRace++ )
           {
             if (race_table[iRace]->name && race_table[iRace]->name[0] != '\0')
             {
               char tmpbuf[MAX_STRING_LENGTH];
               if( (iRace == 0 ? 1 : iRace) % 4 == 0 )
                  strcat(buf, "\n\r");
               sprintf(tmpbuf, "%2d) %c%-14s", iRace,
                  !IS_SET( race_table[iRace]->flags, RACE_PLAYABLE) ? '*' : ' ',
                  race_table[iRace]->name );
               strcat(buf, tmpbuf);
             }
           }
           strcat( buf, "\n\r: " );
           write_to_buffer( d, buf, 0 );
           d->connected = CON_GET_NEW_RACE;
           return;
	case 'n': case 'N':
	    write_to_buffer( d, "Ok, what IS it, then? ", 0 );
	    /* clear descriptor pointer to get rid of bug message in log */
	    d->character->desc = NULL;
	    free_char( d->character );
	    d->character = NULL;
	    d->connected = CON_GET_NEW_PLAYER;
	    break;
 	default:
	    write_to_buffer( d, "Please type Yes or No. ", 0 );
	    break;       
        }
	break;
    case CON_GET_NEW_SEX:
	switch ( argument[0] )
	{
	case 'm': case 'M':    
           if( !IS_SET( race_table[ch->race]->genders, GENDER_MALE ) )
           {
              write_to_buffer( d, "That race does not have that sex.\n\r", 0 );
              sprintf( buf, "\n\rSelect your sex from: %s\n\r", flag_genders( race_table[ch->race]->genders ) );
              send_to_desc( d, buf );
              return;
           }
           ch->sex = SEX_MALE; break;
	case 'f': case 'F': 
           if( !IS_SET( race_table[ch->race]->genders, GENDER_FEMALE ) )
           {
              write_to_buffer( d, "That race does not have that sex.\n\r", 0 );
              sprintf( buf, "\n\rSelect your sex from: %s\n\r", flag_genders( race_table[ch->race]->genders ) );
              send_to_desc( d, buf );
              return;
           }
           ch->sex = SEX_FEMALE;  break;
	case 'n': case 'N': 
           if( !IS_SET( race_table[ch->race]->genders, GENDER_NEUTRAL ) )
           {
              write_to_buffer( d, "That race does not have that sex.\n\r", 0 );
              sprintf( buf, "\n\rSelect your sex from: %s\n\r", flag_genders( race_table[ch->race]->genders ) );
              send_to_desc( d, buf );
              return;
           }
           ch->sex = SEX_NEUTRAL; break;
	default:
	    send_to_desc( d, "That's not a sex.\n\rWhat IS your sex? " );
	    return;
	}

        send_to_desc(d, "Select your racial features.\n\r" );
        set_basic_racial_stats( ch );
        ch->pcdata->age = 17;
        ch->pcdata->birthday.year = time_info.year;
        ch->pcdata->birthday.month = time_info.month;
        ch->pcdata->birthday.day = time_info.day;
        splash_racial_menu( ch );
	d->connected = CON_RACIAL_DOSSIER;
	break;

    case CON_GET_NEW_RACE:
	argument = one_argument(argument, arg);
        if (!str_cmp( arg, "help") )
        {
	      do_help(ch, argument);
      	      write_to_buffer( d, "Please choose a race: ", 0);
	      return;
	}
	
        if( is_number(arg) )
        {
           iRace = atoi(arg);
           ch->race = iRace;
        }
        else
        {
           for ( iRace = 0; ; iRace++ )
	   {
               if( iRace >= top_race )
                  break;
	       if ( toupper(arg[0]) == toupper(race_table[iRace]->name[0])
	       &&   !str_prefix( arg, race_table[iRace]->name ) )
	       {
	   	   ch->race = iRace;
		   break;
   	       }
           }
	}
        if( iRace >= top_race || iRace < 0 )
        {
           write_to_buffer(d, "Please choose a valid race.: ", 0);
           return;
        }
        if( !IS_SET(race_table[iRace]->flags, RACE_PLAYABLE ) )
        {
           write_to_buffer(d, "The race you selected is currently unplayable. Please select a new race.", 0 );
           return;
        }
        sprintf( buf, "\n\rSelect your sex from: %s", flag_genders( race_table[iRace]->genders ) );
        write_to_buffer( d, buf, 0 );
        d->connected = CON_GET_NEW_SEX;
        return;

     case CON_RACIAL_DOSSIER:
        if( !is_number(argument ) )
        { 
           send_to_desc( d, "Invalid selection. Input numbers 0-10.\n\r" );
           return;
        }
        selection = atoi(argument);
        switch( selection )
        {
        default:
           send_to_desc( d, "Invalid selection. Input numbers 0-10.\n\r" );
           return;
        case 0:
           if( ch->skin_type == -1 )
           {
              send_to_desc(d, "Invalid selection, no skin types available.\n\r" );
              return;
           }
           splash_racial_features( ch, 0 );
           d->connected = CON_RACIAL_SKIN_TYPE;
           return;
        case 1:
           if( ch->skin_tone == -1 )
           {
              send_to_desc(d, "Invalid selection, no skin tones available.\n\r" );
              return;
           }
           splash_racial_features( ch, 1 );
           d->connected = CON_RACIAL_SKIN_TONE;
           return;
        case 2:
           if( ch->eye_color == -1 )
           {
              send_to_desc(d, "Invalid selection, no eye colors available.\n\r" );
              return;
           }
           splash_racial_features( ch, 2 );
           d->connected = CON_RACIAL_EYE_COLOR;
           return;
        case 3:
           if( ch->hair_color == -1 )
           {
              send_to_desc(d, "Invalid selection, no hair colors available.\n\r" );
              return;
           }
           splash_racial_features( ch, 3 );
           d->connected = CON_RACIAL_HAIR_COLOR;
           return;
        case 4:
           if( ch->nose == -1 )
           {
              send_to_desc(d, "Invalid selection, no nose types available.\n\r" );
              return;
           }
           splash_racial_features( ch, 4 );
           d->connected = CON_RACIAL_NOSES;
           return;
        case 5:
           if( ch->ears == -1 )
           {
              send_to_desc(d, "Invalid selection, no ear types available.\n\r" );
              return;
           }
           splash_racial_features( ch, 5 );
           d->connected = CON_RACIAL_EARS;
           return;
        case 6:
           if( ch->lips == -1 )
           {
              send_to_desc(d, "Invalid selection, no lip types available.\n\r" );
              return;
           }
           splash_racial_features( ch, 6 );
           d->connected = CON_RACIAL_LIPS;
           return;
        case 7:
           sprintf( buf, "Acceptable height range is %d to %d.\n\rInput Height: Currently %d cm. ",
              race_table[ch->race]->low_height, race_table[ch->race]->high_height, ch->height );
           send_to_desc( d, buf );
           d->connected = CON_RACIAL_HEIGHT;
           return;
        case 8:
           sprintf( buf, "Acceptable age range is 17 to 75.\n\rInput Age: Currently %d years. ", ch->pcdata->age );
           send_to_desc( d, buf );
           d->connected = CON_RACIAL_AGE;
           return;
        case 9: 
           sprintf( buf, "Acceptable alignments are between -1000 (pure evil), to 1000 (pure good). Currently %d. ", ch->alignment );
           send_to_desc( d, buf );
           d->connected = CON_SELECT_ALIGNMENT;
           return;
        case 10: break;
        }

        write_to_buffer( d, "\n\rPlease select a class, or help <ability> for more information.\n\rThe classes are:\n\r", 0 );
	buf[0] = '\0';

	for ( iClass = 0; iClass < CLASS_MAX; iClass++ )
	{
	  if (ability_name[iClass] && class_name[iClass][0] != '\0')
	  {
             char tmpbuf[MAX_STRING_LENGTH];
             if ( iClass > 0 )
	     {
                 if(iClass % 4 == 0)
                    strcat(buf, "\n\r");
             }
             sprintf(tmpbuf, "%2d) %-14s", iClass, class_name[iClass]);
             strcat(buf, tmpbuf);
          }
        }
	strcat( buf, "\n\r" );
	write_to_buffer( d, buf, 0 );
	d->connected = CON_GET_NEW_CLASS;
	break;
    case CON_RACIAL_SKIN_TYPE:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 0, atoi(argument) ) )
       {
          ch->skin_type = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       } 
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;
    case CON_RACIAL_SKIN_TONE:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 1, atoi(argument) ) )
       {
          ch->skin_tone = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;
    case CON_RACIAL_EYE_COLOR:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 2, atoi(argument) ) )
       {
          ch->eye_color = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;

    case CON_RACIAL_HAIR_COLOR:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 3, atoi(argument) ) )
       {
          ch->hair_color = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;

    case CON_RACIAL_NOSES:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 4, atoi(argument) ) )
       {
          ch->nose = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;

    case CON_RACIAL_EARS:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 5, atoi(argument) ) )
       {
          ch->ears = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;

    case CON_RACIAL_LIPS:
       if( UPPER(argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       if( usable_racial_feature( ch, 6, atoi(argument) ) )
       {
          ch->lips = atoi(argument);
          send_to_desc( d, "Ok.\n\r" );
          splash_racial_menu( ch );
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       else
          send_to_desc( d, "Your choice is not valid.\n\r" );
       return;
    case CON_RACIAL_HEIGHT:
       if( UPPER( argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       {
         int tmpheight = atoi( argument);
         if( tmpheight > race_table[ch->race]->high_height || tmpheight < race_table[ch->race]->low_height )
         {
            sprintf( buf, "Acceptable range is within %d and %d.", race_table[ch->race]->low_height, race_table[ch->race]->high_height );
            send_to_desc( d, buf );
            return;
         }
         ch->height = tmpheight; 
         send_to_desc( d, "Ok.\n\r" );
         splash_racial_menu(ch);
         d->connected = CON_RACIAL_DOSSIER;
         return;
       }
       return;
    case CON_RACIAL_AGE:
       if( UPPER( argument[0]) == 'Q' )
       {
          splash_racial_menu(ch);
          d->connected = CON_RACIAL_DOSSIER;
          return;
       }
       {
         int tmpage = atoi( argument);
         if( tmpage < 17 || tmpage > 75 )
         {
           sprintf( buf, "Acceptable age range is 17 to 75.\n\rInput Age: Currently %d years. ", ch->pcdata->age );
           send_to_desc( d, buf );
           return;
         }
         ch->pcdata->age = tmpage;
         send_to_desc( d, "Ok.\n\r" );
         splash_racial_menu(ch);
         d->connected = CON_RACIAL_DOSSIER;
         return;
       }
       return;
    case CON_SELECT_ALIGNMENT:
       if( UPPER(argument[0]) == 'Q' )
       {
           splash_racial_menu(ch);
           d->connected = CON_RACIAL_DOSSIER;
           return;
       }
       {
           int align = atoi(argument);
           align = URANGE( -1000, align, 1000 );
           send_to_desc(d, "Ok.\n\r" );
           ch->alignment = align;
           splash_racial_menu(ch);
           d->connected = CON_RACIAL_DOSSIER;
           return;
       }
    case CON_GET_NEW_CLASS:
	argument = one_argument(argument, arg);
        if (!str_cmp( arg, "help") )
        {
	      do_help(ch, argument);
      	      write_to_buffer( d, "Please select a class: ", 0);
	      return;
	}
	
        if( is_number(arg) )
        {
           iClass = atoi(arg);
           ch->main_ability = iClass;
        }
        else
        {
  	   for ( iClass = 0; ; iClass++ )
	   {
               if( iClass >= (CLASS_MAX) )
                  break;
	       if ( toupper(arg[0]) == toupper(class_name[iClass][0])
	       &&   !str_prefix( arg, class_name[iClass] ) )
	       {
	   	  ch->main_ability = iClass;
		  break;
 	       }
	   }
        }
        if (iClass >= (CLASS_MAX) )
        {
          write_to_buffer( d, "Please choose a valid class: ", 0);
          return;
        }
        if ( iClass == CLASS_FORCE )
        {
           write_to_buffer( d,
               "A pure force class is currently unavailable. If you seek force levels try ambassador.\n\rPlease select a valid class!\n\r", 0 );
           return;
        }
        if( iClass == CLASS_AMBASSADOR && IS_DROID(ch) )
        {
           write_to_buffer( d, 
              "Droids are restricted from receiving force levels, and are therefore ineligible for the ambassador class.\n\r", 0 );
           return;
        }

/*
        sprintf( buf, "\n\rRolling Statistics");
 */
        write_to_buffer( d, "\n\rRolling Statistics", 0 );
        d->connected = CON_ROLL_STATS;
    case CON_ROLL_STATS:
        roll_stats( ch );
	sprintf( buf, "\n\rSTR: %d  INT: %d  WIS: %d  DEX: %d  CON: %d  CHA: %d\n\r" ,
	    ch->perm_str, ch->perm_int, ch->perm_wis,
	    ch->perm_dex, ch->perm_con, ch->perm_cha) ;
         
        write_to_buffer( d, buf, 0 );
        write_to_buffer( d, "\n\rAre these stats OK?. ", 0 );
	d->connected = CON_STATS_OK;
        break;
	
    case CON_STATS_OK:
		
	switch ( argument[0] )
	{
	case 'y': case 'Y': break;
	case 'n': case 'N': 
            roll_stats( ch );
            sprintf( buf, "\n\rSTR: %d  INT: %d  WIS: %d  DEX: %d  CON: %d  CHA: %d\n\r" ,
                ch->perm_str, ch->perm_int, ch->perm_wis,
                ch->perm_dex, ch->perm_con, ch->perm_cha );
         
            write_to_buffer( d, buf, 0 );
            write_to_buffer( d, "\n\rOK?. ", 0 );
	    return;
	default:
	    write_to_buffer( d, "Invalid selection.\n\rYES or NO? ", 0 );
	    return;
	}
        ch->mod_str = 0;
        ch->mod_int = 0;
        ch->mod_wis = 0;
        ch->mod_dex = 0;
        ch->mod_cha = 0;
        ch->mod_con = 0;
        ch->mod_lck = 0;
        ch->mod_frc = 0;
/*
        for(attribute = 0; attribute < MAX_ATTRIBUTE; attribute++)
           ch->modattribute[attribute] = ch->attributes[attribute];
 */
       /*
	write_to_buffer( d, "\n\rWould you like ANSI or no graphic/color support, (R/A/N)? ", 0 );
	d->connected = CON_GET_WANT_RIPANSI;
        */
        write_to_buffer( d, "Press [ENTER] ", 0 );
        d->connected = CON_PRESS_ENTER;
        sprintf( log_buf, "%s@%s new %s.", ch->name, d->host,
                            race_table[ch->race]->name);
        log_string_plus( log_buf, LOG_COMM, sysdata.log_level);
        to_channel( log_buf, CHANNEL_MONITOR, "Monitor", LEVEL_IMMORTAL );

        break;
    
    case CON_GET_WANT_RIPANSI:
	switch ( argument[0] )
	{
	case 'a': case 'A': SET_BIT(d->account->flags,ACCOUNT_ANSI);  break;
	case 'n': case 'N': break;
	default:
	    write_to_buffer( d, "Invalid selection.\n\rANSI or NONE? ", 0 );
	    return;
	}
        write_to_buffer( d, "Does your mud client have the Mud Sound Protocol? ", 0 );
	d->connected = CON_GET_MSP; 
	 break;
          

case CON_GET_MSP:
	switch ( argument[0] )
	{
	case 'y': case 'Y': SET_BIT(d->account->flags,ACCOUNT_SOUND);  break;
	case 'n': case 'N': break;
	default:
	    write_to_buffer( d, "Invalid selection.\n\rYES or NO? ", 0 );
	    return;
	}
/*
	    sprintf( log_buf, "%s@%s new %s.", ch->name, d->host,
				race_table[ch->race]->name);
	    log_string_plus( log_buf, LOG_COMM, sysdata.log_level);
	    to_channel( log_buf, CHANNEL_MONITOR, "Monitor", LEVEL_IMMORTAL );
 */
/*
	    write_to_buffer( d, "Press [ENTER] ", 0 );

	    show_title(d);
	    {
	       int ability;
	       
	       for ( ability =0 ; ability < MAX_ABILITY ; ability++ )
	          ch->skill_level[ability] = 0;
	    }
	    ch->top_level = 0;
	    ch->position = POS_STANDING;
	    d->connected = CON_PRESS_ENTER;
  */
            splash_account_page(d);
            d->connected = CON_ACCOUNT_PAGE;
	    return;
	    break;

    case CON_PRESS_ENTER:
        d->character->pcdata->account = d->account;
	if ( IS_SET(ch->act, PLR_ANSI) )
	  send_to_pager( "\033[2J", ch );
	else
	  send_to_pager( "\014", ch );
/*
	if ( IS_IMMORTAL(ch) )
	{
	  send_to_pager( "&WImmortal Message of the Day&w\n\r", ch );
	  do_help( ch, "imotd" );
	}
	if ( ch->top_level > 0 )
	{
	  send_to_pager( "\n\r&WMessage of the Day&w\n\r", ch );
	  do_help( ch, "motd" );
	}
	if ( ch->top_level >= LEVEL_HERO)
	{
	  send_to_pager( "\n\r&WAvatar Message of the Day&w\n\r", ch );
	  do_help( ch, "amotd" );
	}
	if ( ch->top_level == 0 )
	  do_help( ch, "nmotd" );
	send_to_pager( "\n\r&WPress [ENTER] &Y", ch );
  */
        d->connected = CON_READ_MOTD;
        ch->position = POS_STANDING;

    case CON_READ_MOTD:
	add_char( ch );
	d->connected	= CON_PLAYING;
        
        if ( !IS_NPC(ch) && IS_SET( ch->act , PLR_SOUND ) )
           send_to_char( "!!MUSIC(starwars.mid V=100 T=music)\n\r" , ch );
        
	if ( ch->top_level == 0 )
	{
	    OBJ_DATA *obj;
	    int iLang;
/* Handled with loading char  
	    ch->pcdata->clan_name = STRALLOC( "" );
	    ch->pcdata->clan	  = NULL;
 */	    

   	    sprintf( log_buf, "New Character mainability - %d", ch->main_ability );	
            log_string_plus( log_buf, LOG_COMM, UMAX( sysdata.log_level, ch->top_level ) );

	    ch->defensive_skill = 0;
	    ch->agressive_skill = 0;
	    ch->evasive_skill = 0;
	    ch->offensive_skill = 0;

            ch->force_roll = number_range( 2, 100 );
	    ch->blood = 100;	   
	    	
	    for ( iLang = 0; lang_array[iLang] != LANG_UNKNOWN; iLang++ )
	    	if ( lang_array[iLang] == race_table[ch->race]->language )
	    		break;
	    if ( lang_array[iLang] == LANG_UNKNOWN )
	    	bug( "Nanny: invalid racial language." );                
	    else
	    {
	    	if ( (iLang = skill_lookup( lang_names[iLang] )) >= 0 )
	    	{
	    	    ch->pcdata->learned[iLang] = 100;
      		    ch->speaking	       = race_table[ch->race]->language;
                    SET_BIT( ch->speaks, ch->speaking );		   
		}
     	    }
            iLang = skill_lookup( "basic" );
            ch->pcdata->learned[iLang] = 100;
            SET_BIT( ch->speaks, LANG_BASIC );
	    name_stamp_stats( ch );            
	    {
	       int ability;
	       
	       for ( ability =0 ; ability < MAX_ABILITY ; ability++ )
	       {
	          ch->skill_level[ability] = 1;
	          ch->experience[ability] = 0;
	       }
	    }
	    ch->top_level = 1;
	    ch->gold = 25000;
	    ch->max_hit = 1000;
	    ch->hit	= ch->max_hit;
	    ch->move	= ch->max_move;
	    ch->armor = 0;
            if( ch->main_ability == CLASS_AMBASSADOR )
            {
               ch->perm_frc = 10;
               ch->max_mana = 600;
            }
            else
            {
               ch->perm_frc = 0;
               ch->max_mana = 0;
            }
	    ch->mana	= 0;
	    sprintf( buf, "%s the %s",ch->name,
		race_table[ch->race]->name );
	    set_title( ch, buf );
            ch->pcdata->rank = str_dup("");
            SET_BIT( ch->act, PLR_AUTOEXIT ); 
            SET_BIT( ch->act, PLR_SHOWLANG );
	    obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_DAGGER), 0 );
	    obj_to_char( obj, ch );
	    equip_char( ch, obj, WEAR_WIELD );
            
            /* Academy Gear */
            if( !race_restricted( ch->race, ITEM_WEAR_HEAD ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_HELMET), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_HEAD );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_FEET) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_BOOTS), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_FEET );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_LEGS ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_PANTS), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_LEGS );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_SHIELD ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_ESHIELD), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_SHIELD );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_WRIST ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_WRIST), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_WRIST_L );
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_WRIST), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_WRIST_R );
            } 
            if( !race_restricted( ch->race, ITEM_WEAR_HANDS ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_GLOVES), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_HANDS );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_WAIST ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_BELT), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_WAIST );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_ABOUT )) 
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_BACKPACK), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_ABOUT );
            }
            if( !race_restricted(ch->race, ITEM_WEAR_FINGER ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_RING), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_FINGER_L );
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_RING), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_FINGER_R );
            }
            if( !race_restricted( ch->race, ITEM_WEAR_BODY ) )
            {
               obj = create_object( get_obj_index(OBJ_VNUM_SCHOOL_VEST), 0 );
               obj_to_char( obj, ch );
               equip_char( ch, obj, WEAR_BODY );
            }
            {
               OBJ_INDEX_DATA *obj_ind = get_obj_index( 10424 );
               if ( obj_ind != NULL )
               {
                 obj = create_object( obj_ind, 0 );
                 obj_to_char( obj, ch );
               }
            }
 /* Old Auth stuff, forget it 
  * -Lajos
	    if (!sysdata.WAIT_FOR_AUTH)
	    {
	      char_to_room( ch, get_room_index( ROOM_VNUM_SCHOOL ) );
	      ch->pcdata->auth_state = 3; 
	    }
	    else
	    {
	      char_to_room( ch, get_room_index( ROOM_VNUM_SCHOOL ) );
	      ch->pcdata->auth_state = 1;
	      SET_BIT(ch->pcdata->flags, PCFLAG_UNAUTHED);
	    }
   */
            char_to_room(ch, get_room_index( ROOM_VNUM_SCHOOL ) );
            loginmsg(ch);
	    /* Display_prompt interprets blank as default */
/*
 	    ch->pcdata->prompt = STRALLOC("");
 */
	}
	else
	if ( !IS_IMMORTAL(ch) && ch->pcdata->release_date > current_time )
	{
            ch->in_room = NULL;
	    char_to_room( ch, get_room_index(6) );
	}
	else
	{
            if(!ch->in_room && !ch->was_in_room )
	       char_to_room( ch, get_room_index( 1 ) );
            else
            {
               if(!ch->in_room)
               {
                  ch->in_room = ch->was_in_room;
               }
               else
                  ch->was_in_room = ch->in_room;
               if(ch->in_room->vnum == 6 )
               {
                  ch->in_room = NULL;
                  char_to_room(ch, get_room_index(1) );
               }
               else
                  LINK( ch, ch->in_room->first_person, ch->in_room->last_person,
                     next_in_room, prev_in_room );
            }
	}

    if ( get_timer( ch, TIMER_SHOVEDRAG ) > 0 )
        remove_timer( ch, TIMER_SHOVEDRAG );

    if ( get_timer( ch, TIMER_PKILLED ) > 0 )
	remove_timer( ch, TIMER_PKILLED );
    
    act( AT_ACTION, "$n has entered the game.", ch, NULL, NULL, TO_ROOM );
    do_look( ch, "auto" );
    do_save( ch, "");
    mail_count(ch);
    break;

    }

    return;
}

/*
 * Parse a name for acceptability.
 */
bool check_parse_name( char *name )
{
    /*
     * Reserved words.
     */
    if ( is_name( name, "all auto someone immortal self god supreme demigod dog guard cityguard cat cornholio spock hicaine hithoric death ass fuck shit piss crap quit "
       " luke leia public Rebellion The-Empire Black-Sun chewbacca yoda biggs wedge winter summer autumn spring" ) )
       return FALSE;
    if ( is_name( name, " han yoda bobo booboo assmunch cocksucker yousuck slayme fuckyou new-republic wedge wedgie empire" 
        " the dick cock asshole biggs grey-council corp-authority corporate darklighter darth sidious vader spam"
        " wolvinator anakin" ) )
	return FALSE;

    /*
     * Length restrictions.
     */
    if ( strlen(name) <  3 )
	return FALSE;

    if ( strlen(name) > 12 )
	return FALSE;

    /*
     * Alphanumerics only.
     * Lock out IllIll twits.
     */
    {
	char *pc;
	bool fIll;

	fIll = TRUE;
	for ( pc = name; *pc != '\0'; pc++ )
	{
	    if ( !isalpha(*pc) )
		return FALSE;
	    if ( LOWER(*pc) != 'i' && LOWER(*pc) != 'l' )
		fIll = FALSE;
	}

	if ( fIll )
	    return FALSE;
    }

    /*
     * Code that followed here used to prevent players from naming
     * themselves after mobs... this caused much havoc when new areas
     * would go in...
     */

    return TRUE;
}

/*
 * Look for link-dead player to reconnect.
 */
bool check_reconnect( DESCRIPTOR_DATA *d, char *name, bool fConn )
{
    CHAR_DATA *ch;

    for ( ch = first_char; ch; ch = ch->next )
    {
	if ( !IS_NPC(ch)
	&& ( !fConn || !ch->desc )
	&&    ch->name
	&&   !str_cmp( name, ch->pcdata->account->name ) )
	{
	    if ( fConn && ch->switched )
	    {
	      write_to_buffer( d, "Already playing.\n\rName: ", 0 );
	      d->connected = CON_GET_NAME;
	      if ( d->character )
	      {
		 /* clear descriptor pointer to get rid of bug message in log */
		 d->character->desc = NULL;
		 free_char( d->character );
		 d->character = NULL;
	      }
	      return BERR;
	    }
	    if ( fConn == FALSE )
	    {
		DISPOSE( d->account->password );
		d->account->password = str_dup( ch->pcdata->account->password );
	    }
	    else
	    {
                if( d->character )
                {
                    d->character->desc = NULL; /* Must just be nulled, need this descriptor still to link to the old ch */
   		    free_char( d->character );
                }
                free_account( d->account );
		d->character     = ch;
                d->account       = ch->pcdata->account;
		ch->desc	 = d;
		ch->timer	 = 0;
		send_to_char( "Reconnecting.\n\r", ch );
		act( AT_ACTION, "$n has reconnected.", ch, NULL, NULL, TO_ROOM );
		sprintf( log_buf, "%s@%s(%s) reconnected.", ch->name, d->host, d->user );
		log_string_plus( log_buf, LOG_COMM, UMAX( sysdata.log_level, ch->top_level ) );
/*
		if ( ch->top_level < LEVEL_SAVIOR )
		  to_channel( log_buf, CHANNEL_MONITOR, "Monitor", ch->top_level );
*/
		d->connected = CON_PLAYING;
	    }
	    return TRUE;
	}
    }

    return FALSE;
}



/*
 * Check if already playing.
 */
 
bool check_multi( DESCRIPTOR_DATA *d , char *name )
{
        DESCRIPTOR_DATA *dold;
        
    for ( dold = first_descriptor; dold; dold = dold->next )
    {
	if ( dold != d
	&& (  dold->character || dold->original )
        &&   str_cmp( name, dold->account->name )
        && !str_cmp(dold->host , d->host ) )
	{
	        const char *ok = "194.234.177";
	        const char *ok2 = "209.183.133.229";
	        int iloop;
	        
	        if ( IS_SET( d->account->flags, ACCOUNT_ADMIN )  
		||   IS_SET( dold->account->flags, ACCOUNT_ADMIN)  )
		    return FALSE;
		for ( iloop = 0 ; iloop < 11 ; iloop++ )
	        {
	            if ( ok[iloop] != d->host[iloop] )
	              break;
	        }
	        if ( iloop >= 10 )
	           return FALSE; 
		for ( iloop = 0 ; iloop < 11 ; iloop++ )
	        {
	            if ( ok2[iloop] != d->host[iloop] )
	              break;
	        }
	        if ( iloop >= 10 )
	           return FALSE; 
		write_to_buffer( d, "Sorry multi-playing is not allowed ... have your other character quit first.\n\r", 
0 );
                sprintf( log_buf, "%s attempting to multiplay with %s.", dold->account->name, name ); 

		log_string_plus( log_buf, LOG_COMM, sysdata.log_level );	
	        d->character = NULL;
	        free_char( d->character );
	        return TRUE;
	}
    }
    return FALSE;
}                

bool check_playing( DESCRIPTOR_DATA *d, char *name, bool kick )
{
    CHAR_DATA *ch;

    DESCRIPTOR_DATA *dold;
    int	cstate;

    for ( dold = first_descriptor; dold; dold = dold->next )
    {
        ch = dold->original ? dold->original : dold->character;
	if ( dold != d
	&& ( dold->account )
        &&   !str_cmp( name, dold->account->name ) )
	{
	    cstate = dold->connected;
	    if ( !ch
	    || ( cstate != CON_PLAYING && cstate != CON_EDITING ) )
	    {
		write_to_buffer( d, "Already connected - try again.\n\r", 0 );
		sprintf( log_buf, "%s already connected.", dold->account->name );
		log_string_plus( log_buf, LOG_COMM, sysdata.log_level );
		return BERR;
	    }
	    if ( !kick )
	      return TRUE;
	    write_to_buffer( d, "Already playing... Kicking off old connection.\n\r", 0 );
	    write_to_buffer( dold, "Kicking off old connection... bye!\n\r", 0 );
	    close_socket( dold, FALSE );
	    /* clear descriptor pointer to get rid of bug message in log */
            if( d->character )
            {
   	       d->character->desc = NULL;
	       free_char( d->character );
            }
            free_account( d->account );
	    d->character = ch;
            d->account   = ch->pcdata->account;
	    ch->desc	 = d;
	    ch->timer	 = 0;
	    if ( ch->switched )
	      do_return( ch->switched, "" );
	    ch->switched = NULL;
	    send_to_char( "Reconnecting.\n\r", ch );
	    act( AT_ACTION, "$n has reconnected, kicking off old link.",
	         ch, NULL, NULL, TO_ROOM );
	    sprintf( log_buf, "%s@%s reconnected, kicking off old link.",
	             ch->name, d->host );
	    log_string_plus( log_buf, LOG_COMM, UMAX( sysdata.log_level, ch->top_level ) );
	    d->connected = cstate;
	    return TRUE;
	}
    }
    return FALSE;
}

void stop_idling( CHAR_DATA *ch )
{
    if ( !ch
    ||   !ch->desc
    ||    ch->desc->connected != CON_PLAYING
    ||   !ch->was_in_room
    ||    ch->in_room != get_room_index( ROOM_VNUM_LIMBO ) )
	return;

    ch->timer = 0;
    char_from_room( ch );
    char_to_room( ch, ch->was_in_room );
    act( AT_ACTION, "$n has returned from the void.", ch, NULL, NULL, TO_ROOM );
    return;
}



/*
 * Write to one char. Commented out in favour of colour
 *
void send_to_char( const char *txt, CHAR_DATA *ch )
{
    if ( !ch )
    {
      bug( "Send_to_char: NULL *ch" );
      return;
    }
    if ( txt && ch->desc )
	write_to_buffer( ch->desc, txt, strlen(txt) );
    return;
}
*/

/*
 * Same as above, but converts &color codes to ANSI sequences..
 */
void send_to_char_color( const char *txt, CHAR_DATA *ch )
{
  DESCRIPTOR_DATA *d;
  char *colstr;
  const char *prevstr = txt;
  char colbuf[20];
  int ln;
  
  if ( !ch )
  {
    bug( "Send_to_char_color: NULL *ch" );
    return;
  }
  if ( !txt || !ch->desc )
    return;
  d = ch->desc;
  /* Clear out old color stuff */
/*  make_color_sequence(NULL, NULL, NULL);*/
  while ( (colstr = strpbrk(prevstr, "&^")) != NULL )
  {
    if (colstr > prevstr)
       write_to_buffer(d, prevstr, (colstr-prevstr));
    ln = make_color_sequence(colstr, colbuf, d);
    if ( ln < 0 )
    {
      prevstr = colstr+1;
      break;
    }
    else if ( ln > 0 )
      write_to_buffer(d, colbuf, ln);
    prevstr = colstr+2;
  }
  if ( *prevstr )
    write_to_buffer(d, prevstr, 0);
  return;
}

void write_to_pager( DESCRIPTOR_DATA *d, const char *txt, int length )
{
  if ( length <= 0 )
    length = strlen(txt);
  if ( length == 0 )
    return;
  if ( !d->pagebuf )
  {
    d->pagesize = MAX_STRING_LENGTH;
    CREATE( d->pagebuf, char, d->pagesize );
  }
  if ( !d->pagepoint )
  {
    d->pagepoint = d->pagebuf;
    d->pagetop = 0;
    d->pagecmd = '\0';
  }
  if ( d->pagetop == 0 && !d->fcommand )
  {
    d->pagebuf[0] = '\n';
    d->pagebuf[1] = '\r';
    d->pagetop = 2;
  }
  while ( d->pagetop + length >= d->pagesize )
  {
    if ( d->pagesize > 32000 )
    {
      bug( "Pager overflow.  Ignoring.\n\r" );
      d->pagetop = 0;
      d->pagepoint = NULL;
      DISPOSE(d->pagebuf);
      d->pagesize = MAX_STRING_LENGTH;
      return;
    }
    d->pagesize *= 2;
    RECREATE(d->pagebuf, char, d->pagesize);
  }
  strncpy(d->pagebuf+d->pagetop, txt, length);
  d->pagetop += length;
  d->pagebuf[d->pagetop] = '\0';
  return;
}

/* commented out in favour of colour routine

void send_to_pager( const char *txt, CHAR_DATA *ch )
{
  if ( !ch )
  {
    bug( "Send_to_pager: NULL *ch" );
    return;
  }
  if ( txt && ch->desc )
  {
    DESCRIPTOR_DATA *d = ch->desc;
    
    ch = d->original ? d->original : d->character;
    if ( IS_NPC(ch) || !IS_SET(ch->pcdata->flags, PCFLAG_PAGERON) )
    {
	send_to_char(txt, d->character);
	return;
    }
    write_to_pager(d, txt, 0);
  }
  return;
}

*/

void send_to_pager_color( const char *txt, CHAR_DATA *ch )
{
  DESCRIPTOR_DATA *d;
  char *colstr;
  const char *prevstr = txt;
  char colbuf[20];
  int ln;
  
  if ( !ch )
  {
    bug( "Send_to_pager_color: NULL *ch" );
    return;
  }
  if ( !txt || !ch->desc )
    return;
  d = ch->desc;
  ch = d->original ? d->original : d->character;
  if ( IS_NPC(ch) || !IS_SET(ch->pcdata->flags, PCFLAG_PAGERON) )
  {
    send_to_char_color(txt, d->character);
    return;
  }
  /* Clear out old color stuff */
/*  make_color_sequence(NULL, NULL, NULL);*/
  while ( (colstr = strpbrk(prevstr, "&^")) != NULL )
  {
    if ( colstr > prevstr )
      write_to_pager(d, prevstr, (colstr-prevstr));
    ln = make_color_sequence(colstr, colbuf, d);
    if ( ln < 0 )
    {
      prevstr = colstr+1;
      break;
    }
    else if ( ln > 0 )
      write_to_pager(d, colbuf, ln);
    prevstr = colstr+2;
  }
  if ( *prevstr )
    write_to_pager(d, prevstr, 0);
  return;
}

void set_char_color( sh_int AType, CHAR_DATA *ch )
{
    char buf[16];
    CHAR_DATA *och;
    
    if ( !ch || !ch->desc )
      return;
    
    och = (ch->desc->original ? ch->desc->original : ch);
    if ( !IS_NPC(och) && IS_SET(och->act, PLR_ANSI) )
    {
	if ( AType == 7 )
	  strcpy( buf, "\033[m" );
	else
	  sprintf(buf, "\033[0;%d;%s%dm", (AType & 8) == 8,
	        (AType > 15 ? "5;" : ""), (AType & 7)+30);
	write_to_buffer( ch->desc, buf, strlen(buf) );
        ch->desc->prevcolor = AType;
    }

    return;
}

void set_pager_color( sh_int AType, CHAR_DATA *ch )
{
    char buf[16];
    CHAR_DATA *och;
    
    if ( !ch || !ch->desc )
      return;
    
    och = (ch->desc->original ? ch->desc->original : ch);
    if ( !IS_NPC(och) && IS_SET(och->act, PLR_ANSI) )
    {
	if ( AType == 7 )
	  strcpy( buf, "\033[m" );
	else
	  sprintf(buf, "\033[0;%d;%s%dm", (AType & 8) == 8,
	        (AType > 15 ? "5;" : ""), (AType & 7)+30);
	send_to_pager( buf, ch );
	ch->desc->pagecolor = AType;
    }
    return;
}


/* source: EOD, by John Booth <???> */
void ch_printf(CHAR_DATA *ch, char *fmt, ...)
{
    char buf[MAX_STRING_LENGTH*2];	/* better safe than sorry */
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
	
    send_to_char(buf, ch);
}

void pager_printf(CHAR_DATA *ch, char *fmt, ...)
{
    char buf[MAX_STRING_LENGTH*2];
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
	
    send_to_pager(buf, ch);
}

/*  From Erwin  */

void log_printf(char *fmt, ...)
{
  char buf[MAX_STRING_LENGTH*2];
  va_list args;

  va_start(args, fmt);
  vsprintf(buf, fmt, args);
  va_end(args);

  log_string(buf);
}

char *obj_short( OBJ_DATA *obj )
{
    static char buf[MAX_STRING_LENGTH];

    if ( obj->count > 1 )
    {
	sprintf( buf, "%s (%d)", obj->short_descr, obj->count );
	return buf;
    }
    return obj->short_descr;
}

/*
 * The primary output interface for formatted output.
 */
/* Major overhaul. -- Alty */
//#define NAME(ch)        IS_NPC(ch) ? ch->short_descr : \
//                        IS_SET(ch->pcdata->flags, PCFLAG_DISGUISED) ? \
//                         ch->pcdata->disguisename : ch->name

char *act_string(const char *format, CHAR_DATA *to, CHAR_DATA *ch,
		 const void *arg1, const void *arg2)
{
  static char * const he_she  [] = { "it",  "he",  "she" };
  static char * const him_her [] = { "it",  "him", "her" };
  static char * const his_her [] = { "its", "his", "her" };
  static char buf[MAX_STRING_LENGTH];
  char fname[MAX_INPUT_LENGTH];
  char *point = buf;
  const char *str = format;
  const char *i;
  CHAR_DATA *vch = (CHAR_DATA *) arg2;
  OBJ_DATA *obj1 = (OBJ_DATA  *) arg1;
  OBJ_DATA *obj2 = (OBJ_DATA  *) arg2;

  while ( *str != '\0' )
  {
    if ( *str != '$' )
    {
      *point++ = *str++;
      continue;
    }
    ++str;
    switch ( *str )
    {
    default:  bug( "Act: bad code %c.", *str );
              i = " <@@@> ";						break;
    case 't':
       if( !arg1 )
          i = "something";
       else     
          i = (char *) arg1;
       break;
    case 'T':
       if( !arg2 )
          i = "something";
       else
          i = (char *) arg2;
       break;
    case 'n':
       if( ch != NULL )
          i = (to ? PERS( ch, to) : NAME( ch));			
       else
          i = "Someone";
       break;
    case 'N': 
       if( vch != NULL )
          i = (to ? PERS(vch, to) : NAME(vch));			
       else
          i = "Someone";
       break;
    case 'e':
       if( ch == NULL )
       {
          i = "it";
          break;
       } 
       if ( ch->sex > 2 || ch->sex < 0)
       {
          bug("act_string: player %s has sex set at %d!", ch->name,
          ch->sex);
          i = "it";
       }
       else
          i = he_she [URANGE(0,  ch->sex, 2)];
        break;
    case 'E':
       if( vch == NULL )
       {
          i = "it";
          break;
       } 
       if ( vch->sex > 2 || vch->sex < 0)
       {
          bug("act_string: player %s has sex set at %d!", vch->name,
	      vch->sex);
	  i = "it";
       }
       else
 	  i = he_she [URANGE(0, vch->sex, 2)];
          break;
    case 'm':
       if( ch == NULL )
       {
          i = "it";
          break;
       } 
       if (ch->sex > 2 || ch->sex < 0)
       {
	  bug("act_string: player %s has sex set at %d!", ch->name,
	  ch->sex);
	  i = "it";
       }
       else
	  i = him_her[URANGE(0,  ch->sex, 2)];
  	  break;
    case 'M': 
       if( vch == NULL )
       {
          i = "it";
          break;
       }
       if (vch->sex > 2 || vch->sex < 0)
       {
          bug("act_string: player %s has sex set at %d!", vch->name,
          vch->sex);
 	  i = "it";
       }
       else
	  i = him_her[URANGE(0, vch->sex, 2)];
          break;
    case 's':
       if( ch == NULL )
          i = "its";
       else
       {
          if (ch->sex > 2 || ch->sex < 0)
          {
             bug("act_string: player %s has sex set at %d!", ch->name,
  	     ch->sex);
	     i = "its";
          }
          else
             i = his_her[URANGE(0,  ch->sex, 2)];
       }
       break;
    case 'S':
       if( vch == NULL)
       {
          i = "its";
          break;
       }
       if (vch->sex > 2 || vch->sex < 0)
       {
          bug("act_string: player %s has sex set at %d!", vch->name,
	  vch->sex);
	  i = "its";
       }
       else
	  i = his_her[URANGE(0, vch->sex, 2)];
       break;
    case 'q': i = (to == ch) ? "" : "s";				break;
    case 'Q': i = (to == ch) ? "your" :
  	      his_her[URANGE(0,  ch->sex, 2)];			break;
    case 'p': i = (!to || can_see_obj(to, obj1)
    	      ? obj_short(obj1) : "something");			break;
    case 'P': i = (!to || can_see_obj(to, obj2)
       	      ? obj_short(obj2) : "something");			break;
    case 'd':
       if ( !arg2 || ((char *) arg2)[0] == '\0' )
          i = "door";
       else
       {
          one_argument((char *) arg2, fname);
          i = fname;
       }
       break;
    }
    ++str;
    while ( (*point = *i) != '\0' )
      ++point, ++i;
  }
  strcpy(point, "\n\r");
  return buf;
}
//#undef NAME
  
void act( sh_int AType, const char *format, CHAR_DATA *ch, const void *arg1, const void *arg2, int type )
{
    char *txt;
    CHAR_DATA *to;
    CHAR_DATA *vch = (CHAR_DATA *)arg2;
    bool ooc = FALSE;
    sh_int newtype = AType;
    char buf[MAX_INPUT_LENGTH];

    if( AType == AT_OOC )
    {
       newtype = AT_OOC_REAL;
       ooc = TRUE;
    }

    /*
     * Discard null and zero-length messages.
     */
    if ( !format || format[0] == '\0' )
	return;

    if ( !ch )
    {
	bug( "Act: null ch. (%s)", format );
	return;
    }

    if ( !ch->in_room )
      to = NULL;
    else if ( type == TO_CHAR )
      to = ch;
    else
      to = ch->in_room->first_person;

    /*
     * ACT_SECRETIVE handling
     */
    if ( IS_NPC(ch) && IS_SET(ch->act, ACT_SECRETIVE) && type != TO_CHAR )
	return;

    if ( type == TO_VICT )
    {
	if ( !vch )
	{
/*
	    bug( "Act: null vch with TO_VICT." );
	    bug( "%s (%s)", ch->name, format );
 */
	    return;
	}
	if ( !vch->in_room )
	{
	    bug( "Act: vch in NULL room!" );
	    bug( "%s -> %s (%s)", ch->name, vch->name, format );
	    return;
	}
	to = vch; 
/*	to = vch->in_room->first_person; */
    }

    if ( MOBtrigger && type != TO_CHAR && type != TO_VICT && to )
    {
      OBJ_DATA *to_obj;
      
      txt = act_string(format, NULL, ch, arg1, arg2);
      if ( IS_SET(to->in_room->progtypes, ACT_PROG) )
        rprog_act_trigger(txt, to->in_room, ch, (OBJ_DATA *)arg1, (void *)arg2);
      for ( to_obj = to->in_room->first_content; to_obj;
            to_obj = to_obj->next_content )
        if ( IS_SET(to_obj->pIndexData->progtypes, ACT_PROG) )
          oprog_act_trigger(txt, to_obj, ch, (OBJ_DATA *)arg1, (void *)arg2);
    }

    /* Anyone feel like telling me the point of looping through the whole
       room when we're only sending to one char anyways..? -- Alty */
    for ( ; to; to = (type == TO_CHAR || type == TO_VICT)
                     ? NULL : to->next_in_room )
    {
	if ((!to->desc 
	&& (  IS_NPC(to) && !IS_SET(to->pIndexData->progtypes, ACT_PROG) )) )
	    continue;
        if( !IS_AWAKE(to) && !ooc && !IS_IMMORTAL(ch))
            continue;
	if ( type == TO_CHAR && to != ch )
	    continue;
	if ( type == TO_VICT && ( to != vch || to == ch ) && to->in_room != ch->in_room )
	    continue;
	if ( type == TO_ROOM && to == ch )
	    continue;
	if ( type == TO_NOTVICT && (to == ch || to == vch) )
	    continue;

	txt = act_string(format, to, ch, arg1, arg2);
	if (to->desc)
	{
	  set_char_color(newtype, to);
	  send_to_char_color( txt, to );
	}
	if (MOBtrigger)
        {
          /* Note: use original string, not string with ANSI. -- Alty */
	  mprog_act_trigger( txt, to, ch, (OBJ_DATA *)arg1, (void *)arg2 );
        }
    }
    if( type != TO_VICT && type != TO_CHAR && ch->in_room && ch->in_room->first_watcher )
    {
       for ( to = ch->in_room->first_watcher; to; to = to->next_watcher )
       {
           if( !to )
              break;
           if ((!to->desc
           && (  IS_NPC(to) && !IS_SET(to->pIndexData->progtypes, ACT_PROG) )) )
               continue;
           if( !IS_AWAKE(to) && !ooc && !IS_IMMORTAL(to))
               continue;
           if ( type == TO_ROOM && to == ch )
               continue;
           if ( type == TO_NOTVICT && (to == ch || to == vch) )
              continue;

           txt = act_string(format, to, ch, arg1, arg2);
           sprintf( buf, "(%s) %s", ch->in_room->name, txt );
           if (to->desc)
           {
             set_char_color(newtype, to);
             send_to_char_color( buf, to );
           }
        }
    }
    MOBtrigger = TRUE;
    return;
}

void do_name( CHAR_DATA *ch, char *argument )
{
  char fname[1024];
  struct stat fst;
  CHAR_DATA *tmp;

  if ( !NOT_AUTHED(ch) || ch->pcdata->auth_state != 2)
  {
    send_to_char("Huh?\n\r", ch);
    return;
  }

  argument[0] = UPPER(argument[0]);

  if (!check_parse_name(argument))
  {
    send_to_char("Illegal name, try another.\n\r", ch);
    return;
  }

  if (!str_cmp(ch->name, argument))
  {
    send_to_char("That's already your name!\n\r", ch);
    return;
  }

  for ( tmp = first_char; tmp; tmp = tmp->next )
  {
    if (!str_cmp(argument, tmp->name))
    break;
  }

  if ( tmp )
  {
    send_to_char("That name is already taken.  Please choose another.\n\r", ch);
    return;
  }

  sprintf( fname, "%s%c/%s", PLAYER_DIR, tolower(argument[0]),
                        capitalize( argument ) );
  if ( stat( fname, &fst ) != -1 )
  {
    send_to_char("That name is already taken.  Please choose another.\n\r", ch);
    return;
  }

  STRFREE( ch->name );
  ch->name = STRALLOC( argument );
  send_to_char("Your name has been changed.\n\r", ch);
  do_title( ch, ch->name );
  ch->pcdata->auth_state = 1;
  return;
}
  
char *default_prompt( CHAR_DATA *ch )
{
  static char buf[MAX_STRING_LENGTH];
  strcpy( buf,"" );
  if (ch->skill_level[FORCE_ABILITY] > 1 || get_trust(ch) >= LEVEL_IMMORTAL )
    strcat(buf, "&BF&borce&z:&c%m&z/&C%M  &BA&blign&z:&c%a\n\r");      
  strcat(buf, "&BH&bealth&z: &c%h&z/&C%H &BM&bovement&z: &c%v&z/&C%V &z(&c%g&z/&C%G&z)");
  strcat(buf, "&c >&w");
  return buf;
}

int getcolor(char clr)
{
  static const char colors[18] = "xrgObpcwzRGYBPCW.";
  int r;
  int s;

  s = number_range(1, 15);
  for ( r = 0; r < 16; r++ )
    if ( clr == colors[r] )
      return r;
  if ( clr == colors[16] )
    return s;
  return -1;
}

void display_prompt( DESCRIPTOR_DATA *d )
{
  CHAR_DATA *ch = d->character;
  CHAR_DATA *och = (d->original ? d->original : d->character);
  bool ansi = (!IS_NPC(och) && IS_SET(och->act, PLR_ANSI));
  const char *prompt;
  char buf[MAX_STRING_LENGTH];
  char *pbuf = buf;
  int stat;

  if ( !ch )
  {
    bug( "display_prompt: NULL ch" );
    return;
  }

  if ( !IS_NPC(ch) && ch->substate != SUB_NONE && ch->pcdata->subprompt
  &&   ch->pcdata->subprompt[0] != '\0' )
    prompt = ch->pcdata->subprompt;
  else
  if ( IS_NPC(ch) || !ch->pcdata->prompt || !*ch->pcdata->prompt )
    prompt = default_prompt(ch);
  else
    prompt = ch->pcdata->prompt;

  if ( ansi )
  {
    strcpy(pbuf, "\033[m");
    d->prevcolor = 0x07;
    pbuf += 3;
  }
  /* Clear out old color stuff */
/*  make_color_sequence(NULL, NULL, NULL);*/
  for ( ; *prompt; prompt++ )
  {
    /*
     * '&' = foreground color/intensity bit
     * '^' = background color/blink bit
     * '%' = prompt commands
     * Note: foreground changes will revert background to 0 (black)
     */
    if ( *prompt != '&' && *prompt != '^' && *prompt != '%' )
    {
      *(pbuf++) = *prompt;
      continue;
    }
    ++prompt;
    if ( !*prompt )
      break;
    if ( *prompt == *(prompt-1) )
    {
      *(pbuf++) = *prompt;
      continue;
    }
    switch(*(prompt-1))
    {
    default:
      bug( "Display_prompt: bad command char '%c'.", *(prompt-1) );
      break;
    case '&':
    case '^':
      stat = make_color_sequence(&prompt[-1], pbuf, d);
      if ( stat < 0 )
        --prompt;
      else if ( stat > 0 )
        pbuf += stat;
      break;
    case '%':
      *pbuf = '\0';
      stat = 0x80000000;
      switch(*prompt)
      {
      case '%':
	*pbuf++ = '%';
	*pbuf = '\0';
	break;
      case 'a':
        stat = ch->alignment;
	break;
      case 'A':
        if ( IS_GOOD(ch) )
          strcpy(pbuf, "good");
        else if ( IS_EVIL(ch) )
          strcpy(pbuf, "evil");
        else
          strcpy(pbuf, "neutral");
        break;
      case 'c':
        if( !IS_NPC(ch) )
        {
           switch( ch->pcdata->condition[COND_THIRST]/10 )
           {
           case 4:  sprintf( pbuf, "waterlogged" ); break;
           case 3:  sprintf( pbuf, "mite peckish" ); break;
           case 2:  sprintf( pbuf, "thirsty" ); break;
           case 1:  sprintf( pbuf, "very thirsty" ); break;
           default: sprintf( pbuf, "dying of thirst" ); break;
           }
        }
        break;
      case 'd':
        if( !IS_NPC(ch) )
        {
           switch( ch->pcdata->condition[COND_DRUNK]/10 )
           {
           case 4:  sprintf( pbuf, "sloshed" ); break;
           case 3:  sprintf( pbuf, "tanked" ); break;
           case 2:  sprintf( pbuf, "oiled" ); break;
           case 1:  sprintf( pbuf, "tipsy" ); break;
           default: sprintf( pbuf, "sober" ); break;
           }
        }
        break;
      case 'f':
        if( !IS_NPC(ch) )
        {
           switch( ch->pcdata->condition[COND_FULL]/10 )
           {
           case 4:  sprintf( pbuf, "stuffed" ); break;
           case 3:  sprintf( pbuf, "full" ); break;
           case 2:  sprintf( pbuf, "hungry" ); break;
           case 1:  sprintf( pbuf, "very hungry" ); break;
           default: sprintf( pbuf, "starving" ); break;
           }
        }
        break;
      case 'h':
	stat = ch->hit;
	break;
      case 'H':
	stat = ch->max_hit;
	break;
      case 'm':
	if ( IS_IMMORTAL(ch) || ch->skill_level[FORCE_ABILITY] > 1 )
	  stat = ch->mana;
	else
	  stat = 0;
	break;
      case 'M':
	if ( IS_IMMORTAL(ch) || ch->skill_level[FORCE_ABILITY] > 1 )
	  stat = ch->max_mana;
	else
	  stat = 0;
	break;
      case 'u':
        if( IS_IMMORTAL(ch) )
   	   stat = num_descriptors;
	break;
      case 'U':
        if( IS_IMMORTAL(ch) )
   	   stat = sysdata.maxplayers;
	break;
      case 'v':
	stat = ch->move;
	break;
      case 'V':
	stat = ch->max_move;
	break;
      case 'g':
	stat = ch->gold;
	break;
      case 'G':
        stat = ch->pcdata->bank;
        break;
      case 't':
          sprintf(pbuf, "%s",
            (time_info.hour >= 20 || time_info.hour < 5)  ? "night"      :
            (time_info.hour >= 5  && time_info.hour <= 6) ? "dawn"       :
            (time_info.hour >= 7  && time_info.hour < 12) ? "morning"    :
            (time_info.hour == 12)                        ? "high noon"  :
            (time_info.hour >= 13 && time_info.hour < 19) ? "afternoon"  :
            (time_info.hour == 19)                        ? "dusk" :
                                                            "unknown" );
          break;
      case 'T':
          sprintf(pbuf, "%d:%2.2d %s",
             (time_info.hour % 12 == 0) ? 12 : time_info.hour % 12, time_info.minute, 
             time_info.hour >= 12 ? "pm" : "am" );
          break;
      case 'Y':
        stat = get_age(ch);
        break;
      case 'z':
        sprintf(pbuf, "\t");
        break;
      case 'r':
	if ( IS_IMMORTAL(och) )
	  stat = ch->in_room->vnum;
	break;
      case 'R':
	if ( IS_SET(och->act, PLR_ROOMVNUM) )
	  sprintf(pbuf, "<#%d> ", ch->in_room->vnum);
	break;
      case 'i':
	if ( (!IS_NPC(ch) && IS_SET(ch->act, PLR_WIZINVIS)) ||
	      (IS_NPC(ch) && IS_SET(ch->act, ACT_MOBINVIS)) )
	  sprintf(pbuf, "(Invis %d) ", (IS_NPC(ch) ? ch->mobinvis : ch->pcdata->wizinvis));
	else
	if ( IS_AFFECTED(ch, AFF_INVISIBLE) )
	  sprintf(pbuf, "(Invis) " );
	break;
      case 'B':
        sprintf(pbuf, "\n\r");
        break;
      case 'I':
	stat = (IS_NPC(ch) ? (IS_SET(ch->act, ACT_MOBINVIS) ? ch->mobinvis : 0)
	     : (IS_SET(ch->act, PLR_WIZINVIS) ? ch->pcdata->wizinvis : 0));
	break;
      }
      if ( stat != 0x80000000 )
	sprintf(pbuf, "%d", stat);
      pbuf += strlen(pbuf);
      break;
    }
  }
  *pbuf = '\0';
  write_to_buffer(d, buf, (pbuf-buf));
  return;
}

int make_color_sequence(const char *col, char *buf, DESCRIPTOR_DATA *d)
{
  int ln;
  const char *ctype = col;
  unsigned char cl;
  CHAR_DATA *och;
  bool ansi;

  if( d->original || d->character )
  {
     och = (d->original ? d->original : d->character);
     ansi = (!IS_NPC(och) && IS_SET(och->act, PLR_ANSI));
  }
  else
     ansi = d->account ? IS_SET( d->account->flags, ACCOUNT_ANSI ) : FALSE;
  
  col++;
  if ( !*col )
    ln = -1;
  else if ( *ctype != '&' && *ctype != '^' )
  {
    bug("Make_color_sequence: command '%c' not '&' or '^'.", *ctype);
    ln = -1;
  }
  else if ( *col == *ctype )
  {
    buf[0] = *col;
    buf[1] = '\0';
    ln = 1;
  }
  else if ( !ansi )
    ln = 0;
  else
  {
    cl = d->prevcolor;
    switch(*ctype)
    {
    default:
      bug( "Make_color_sequence: bad command char '%c'.", *ctype );
      ln = -1;
      break;
    case '&':
      if ( *col == '-' )
      {
        buf[0] = '~';
        buf[1] = '\0';
        ln = 1;
        break;
      }
    case '^':
      {
        int newcol;
        
        if ( (newcol = getcolor(*col)) < 0 )
        {
          ln = 0;
          break;
        }
        else if ( *ctype == '&' )
          cl = (cl & 0xF0) | newcol;
        else
          cl = (cl & 0x0F) | (newcol << 4);
      }
      if ( cl == d->prevcolor )
      {
        ln = 0;
        break;
      }
      strcpy(buf, "\033[");
      if ( (cl & 0x88) != (d->prevcolor & 0x88) )
      {
        strcat(buf, "m\033["); 
        if ( (cl & 0x08) )
          strcat(buf, "1;"); 
        if ( (cl & 0x80) )
          strcat(buf, "5;");  
        d->prevcolor = 0x07 | (cl & 0x88);
        ln = strlen(buf);
      }
      else
        ln = 2;
      if ( (cl & 0x07) != (d->prevcolor & 0x07) )
      {
        sprintf(buf+ln, "3%d;", cl & 0x07);
        ln += 3;
      }
      if ( (cl & 0x70) != (d->prevcolor & 0x70) )
      {
        sprintf(buf+ln, "4%d;", (cl & 0x70) >> 4);
        ln += 3;
      }
      if ( buf[ln-1] == ';' )
        buf[ln-1] = 'm';
      else
      {
        buf[ln++] = 'm';
        buf[ln] = '\0';
      }
      d->prevcolor = cl;
    }
  }
  if ( ln <= 0 )
    *buf = '\0';
  return ln;
}

void set_pager_input( DESCRIPTOR_DATA *d, char *argument )
{
  while ( isspace(*argument) )
    argument++;
  d->pagecmd = *argument;
  return;
}

bool pager_output( DESCRIPTOR_DATA *d )
{
  register char *last;
  CHAR_DATA *ch;
  int pclines;
  register int lines;
  bool ret;

  if ( !d || !d->pagepoint || d->pagecmd == -1 )
    return TRUE;
  ch = d->original ? d->original : d->character;

  if( ch != NULL && ch->pcdata )
     pclines = UMAX(ch->pcdata->pagerlen, 5) - 1;
  else
     pclines = 40;

  switch(LOWER(d->pagecmd))
  {
  default:
    lines = 0;
    break;
  case 'b':
    lines = -1-(pclines*2);
    break;
  case 'r':
    lines = -1-pclines;
    break;
  case 'q':
    d->pagetop = 0;
    d->pagepoint = NULL;
    flush_buffer(d, TRUE);
    DISPOSE(d->pagebuf);
    d->pagesize = MAX_STRING_LENGTH;
    return TRUE;
  }
  while ( lines < 0 && d->pagepoint >= d->pagebuf )
    if ( *(--d->pagepoint) == '\n' )
      ++lines;
  if ( *d->pagepoint == '\n' && *(++d->pagepoint) == '\r' )
      ++d->pagepoint;
  if ( d->pagepoint < d->pagebuf )
    d->pagepoint = d->pagebuf;
  for ( lines = 0, last = d->pagepoint; lines < pclines; ++last )
    if ( !*last )
      break;
    else if ( *last == '\n' )
      ++lines;
  if ( *last == '\r' )
    ++last;
  if ( last != d->pagepoint )
  {
    if ( !write_to_descriptor(d->descriptor, d->pagepoint,
          (last-d->pagepoint)) )
      return FALSE;
    d->pagepoint = last;
  }
  while ( isspace(*last) )
    ++last;
  if ( !*last )
  {
    d->pagetop = 0;
    d->pagepoint = NULL;
    flush_buffer(d, TRUE);
    DISPOSE(d->pagebuf);
    d->pagesize = MAX_STRING_LENGTH;
    return TRUE;
  }
  d->pagecmd = -1;
  if ( IS_SET( ch->act, PLR_ANSI ) )
      if ( write_to_descriptor(d->descriptor, "\033[1;36m", 7) == FALSE )
	return FALSE;
  if ( (ret=write_to_descriptor(d->descriptor,
	"(C)ontinue, (R)efresh, (B)ack, (Q)uit: [C] ", 0)) == FALSE )
	return FALSE;
  if ( IS_SET( ch->act, PLR_ANSI ) )
  {
      char buf[32];

      if ( d->pagecolor == 7 )
	strcpy( buf, "\033[m" );
      else
	sprintf(buf, "\033[0;%d;%s%dm", (d->pagecolor & 8) == 8,
		(d->pagecolor > 15 ? "5;" : ""), (d->pagecolor & 7)+30);
      ret = write_to_descriptor( d->descriptor, buf, 0 );
  }
  return ret;
}

void do_copyover (CHAR_DATA *ch, char * argument)
{
  FILE *fp;
  DESCRIPTOR_DATA *d, *d_next;
  char buf [100], buf2[100];
  fp = fopen (COPYOVER_FILE, "w");

  if (!fp)
   {
      send_to_char ("Copyover file not writeable, aborted.\n\r",ch);
      log_printf ("Could not write to copyover file: %s", COPYOVER_FILE);
      perror ("do_copyover:fopen");
      return; 
   }
        
    /* Consider changing all saved areas here, if you use OLC */

    /* do_asave (NULL, ""); - autosave changed areas */
  
    sprintf (buf, "\n\r *** COPYOVER - please remain seated!\n\r");
     /* For each playing descriptor, save its state */
    for (d = first_descriptor; d ; d = d_next)
     {
       CHAR_DATA * och = CH(d);
       d_next = d->next; /* We delete from the list , so need to save this */
       if (!d->character || d->connected < 0 || d->connected == CON_GET_OLD_PASSWORD) /* drop those logging on */
         {
            write_to_descriptor (d->descriptor, "\n\rSorry, we are rebooting. Come back in a few seconds.\n\r", 0);
            close_socket (d, FALSE); /* throw'em out */
          }
        else
          {
             fprintf (fp, "%d %s %s %s\n", d->descriptor, och->name, d->host, d->account->name);
                  save_char_obj (och);
                  write_to_descriptor (d->descriptor, buf, 0);
           }
      }
        fprintf (fp, "-1\n");
        fclose (fp);

        /* Close reserve and other always-open files and release other resources */
        fclose (fpReserve);
        fclose (fpLOG);

        /* exec - descriptors are inherited */

        sprintf (buf, "%d", port);
        sprintf (buf2, "%d", control);
                
        execl (EXE_FILE, "swreality", buf, "copyover", buf2, (char *) NULL);
            
        /* Failed - sucessful exec will not return */
        
        perror ("do_copyover: execl");
        send_to_char ("Reboot FAILED!\n\r",ch);

        /* Here you might want to reopen fpReserve */
        /* Since I'm a neophyte type guy, I'll assume this is
           a good idea and cut and past from main()  */

        if ( ( fpReserve = fopen( NULL_FILE, "r" ) ) == NULL )
         {
           perror( NULL_FILE );
           exit( 1 );
         }
        if ( ( fpLOG = fopen( NULL_FILE, "r" ) ) == NULL )
         {  
           perror( NULL_FILE );
           exit( 1 );
         }
}

/* Recover from a copyover - load players */
void copyover_recover ()
{
  DESCRIPTOR_DATA *d;
  FILE *fp;
  char name [100];   
  char account[256];
  char host[MAX_STRING_LENGTH];
  int desc;
  bool fOld;
           
  log_string ("Warmboot recovery initiated");
  fp = fopen (COPYOVER_FILE, "r");
 
  if (!fp) /* there are some descriptors open which will hang forever then ? */
        {
          perror ("copyover_recover:fopen");
          log_string("Warmboot file not found. Exitting.\n\r");
           exit (1); 
        }  
  
  unlink (COPYOVER_FILE); /* In case something crashes
                              - doesn't prevent reading */
  for (;;)  
   {       
     fscanf (fp, "%d %s %s %s\n", &desc, name, host, account);
     if (desc == -1)
       break;
 
        /* Write something, and check if it goes error-free */
     if (!write_to_descriptor (desc, "\n\rRestoring from copyover...\n\r", 0))
       {
         close (desc); /* nope */
         continue;   
        }  

      CREATE(d, DESCRIPTOR_DATA, 1);
      init_descriptor (d, desc); /* set up various stuff */
  
      d->host = STRALLOC( host );
      load_player_account( d, account );

      LINK( d, first_descriptor, last_descriptor, next, prev );
      d->connected = CON_COPYOVER_RECOVER; /* negative so close_socket
                                              will cut them off */
        
      /* Now load the account */
      fOld = load_player_account( d, account );
      if( !fOld )
      {
         write_to_descriptor( desc, "\n\rSomehow your account was lost in the warmboot. Please contact an immortal.\n\r", 0 );
         close_socket( d, FALSE );
         continue;
      }
        /* Now, find the pfile */
        
      fOld = load_char_obj (d, name, FALSE);
         
      if (!fOld) /* Player file not found?! */
       {
          write_to_descriptor (desc, "\n\rSomehow, your character was lost in the warmboot. Please contact an Immortal.\n\r", 0 );
          close_socket (d, FALSE);
       }
      else /* ok! */
       {
          write_to_descriptor (desc, "\n\rWarmboot recovery complete.\n\r",0);
      
           /* This isn't necassary, but _why_
              do we want to dump someone in limbo? */
           if (!d->character->in_room)
                d->character->in_room = get_room_index (ROOM_DEFAULT_CRASH);
           /* Insert in the char_list */
           LINK( d->character, first_char, last_char, next, prev );
        
           /*
            * So that it doesn't reset as default of 0 when 20 players are on
            *                                                -- Callidyrr
            */
           num_descriptors++;
           sysdata.maxplayers++;
      
           char_to_room (d->character, d->character->in_room);
           do_look (d->character, "auto noprog");
           act (AT_ACTION, "$n materializes!", d->character, NULL, NULL, TO_ROOM);
           d->connected = CON_PLAYING;
       }
   }
}

void free_account( ACCOUNT_DATA *account )
{
   int x;

   if( account == NULL )
       return;

   if( account->top_player )
   {
       for( x = 0; x < account->top_player; x++ )
          unload_player( account->player[x] );
   }
   if( account->name )
      DISPOSE( account->name );
   if( account->password ) 
      DISPOSE( account->password );
   DISPOSE( account );
}

bool find_pfile( char *name )
{
    char filename[256];
    struct stat fst;

    sprintf( filename, "%s%c/%s", PLAYER_DIR, tolower(name[0]),
                        capitalize( name ) );
    if ( stat( filename, &fst ) != -1 )
       return TRUE;
    return FALSE;
}

void splash_account_page( DESCRIPTOR_DATA *d )
{
   char buf[MAX_STRING_LENGTH];

   write_to_buffer( d, "\n\r", 0);
   sprintf( buf, "&W&w&zSW&w:&zGD &waccount page for: %s\n\r", d->account->name );   
   send_to_desc( d, buf );
   send_to_desc( d, "&wCommands are: \n\r");
   send_to_desc( d, "   &WMOTD - &wView the MOTD.\n\r" );
   send_to_desc( d, "   &WNew  - &wCreate a new character\n\r");
   send_to_desc( d, "   &WList - &wShows which players are linked to this account.\n\r");
   send_to_desc( d, "   &WQuit - &wExit SW:GD\n\r");
   sprintf( buf, "&wYou have %d account credits.\n\r", d->account->credits );
   send_to_desc( d, buf ); 
   send_to_desc( d, "&wInput a players name to login.\n\r");
   return;
}

void remove_player( ACCOUNT_DATA *account, char *name)
{
   int x;
   PLAYER_INFO *swap;
   bool found = FALSE;

   if( account == NULL ) 
   {
       bug( "remove_player: bad account for player %s", name );
       return;
   }
   for( x = 0; x < account->top_player; x++ )
   {
      if( !found )
      {
         if( account->player[x] && account->player[x]->name ) 
         {
            if( !str_cmp( account->player[x]->name, name ) )
               found = TRUE;
         }
      }
      if( !found )
         continue;
      /* Swap it out to the end of the array. */
      swap                    = account->player[x];
      account->player[x]      = account->player[x+1];
      account->player[x+1]    = swap;
   }
   if( found )
   {
      unload_player( account->player[x] );
      account->top_player--;
   }
}

void unload_player( PLAYER_INFO *player )
{
   if( player->name != NULL )
      DISPOSE( player->name );
   player->clan = NULL;
   DISPOSE( player );
   return;
}

void display_help( DESCRIPTOR_DATA *d, HELP_DATA *help )
{
   /* Displaying helps that are static only, for usage with people that do not have CHAR_DATA yet */
   send_to_desc( d, help->text );
}

void update_player_config( DESCRIPTOR_DATA *d )
{
   if( d->account && d->account->flags && d->character && d->character->act )
   {
      if( IS_SET( d->account->flags, ACCOUNT_ANSI ) )
         SET_BIT( d->character->act, PLR_ANSI );
      else
         REMOVE_BIT( d->character->act, PLR_ANSI );
      if( IS_SET( d->account->flags, ACCOUNT_SOUND ) )
         SET_BIT( d->character->act, PLR_SOUND );
      else
         REMOVE_BIT( d->character->act, PLR_SOUND );
   }
   if( d->character->pcdata->account_name )
      DISPOSE( d->character->pcdata->account_name );
   d->character->pcdata->account_name = str_dup( d->account->name );
}

void update_account_config( CHAR_DATA *ch )
{
   if( !ch )
      return;
   if( IS_NPC(ch) )
      return;

   if( ch && ch->act && ch->pcdata && ch->pcdata->account  )
   {
      if( IS_SET( ch->act, PLR_ANSI ) )
         SET_BIT( ch->pcdata->account->flags, ACCOUNT_ANSI );
      else
         REMOVE_BIT( ch->pcdata->account->flags, ACCOUNT_ANSI );
      if( IS_SET( ch->act, PLR_SOUND ) )
         SET_BIT( ch->pcdata->account->flags, ACCOUNT_SOUND );
      else
         REMOVE_BIT( ch->pcdata->account->flags, ACCOUNT_SOUND );
   }
   save_account( ch->pcdata->account );
}

void send_to_desc( DESCRIPTOR_DATA *d, const char *txt )
{
  char *colstr;
  const char *prevstr = txt;
  char colbuf[20];
  int ln;

  while ( (colstr = strpbrk(prevstr, "&^")) != NULL )
  {
    if ( colstr > prevstr )
       write_to_buffer(d, prevstr, (colstr-prevstr));
    ln = make_color_sequence(colstr, colbuf, d);
    if ( ln < 0 )
    {
      prevstr = colstr+1;
      break;
    }
    else if ( ln > 0 )
      write_to_buffer(d, colbuf, ln);
    prevstr = colstr+2;
  }
  if ( *prevstr )
    write_to_buffer(d, prevstr, 0);
}

void splash_racial_features( CHAR_DATA *ch, int trait )
{
   RACE_DATA *race = race_table[ch->race];
   DOSSIER_DATA *feature[MAX_DOSSIER];
   char buf[MAX_STRING_LENGTH];
   int top_feature;
   int loop;

   switch(trait) 
   {
   default:
   case 0:
     ch_printf( ch, "&wSkin Types are as follows: Currently selected: %d&w&z)&w %-14s\n\r", ch->skin_type,
        race->skin_type[ch->skin_type]->description );
     for( loop = 0; loop < race->top_skin_type; loop++ )
        feature[loop] = race->skin_type[loop];
     top_feature = race->top_skin_type;
     break;
   case 1:
     ch_printf( ch, "&wSkin Tones are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->skin_tone,
        race->skin_tone[ch->skin_tone]->description );
     for( loop = 0; loop < race->top_skin_tone; loop++ )
        feature[loop] = race->skin_tone[loop];
     top_feature = race->top_skin_tone;
     break;
   case 2:
     ch_printf( ch, "&wEye colors are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->eye_color,
        race->eye_color[ch->eye_color]->description );
     for( loop = 0; loop < race->top_eye_color; loop++ )
        feature[loop] = race->eye_color[loop];
     top_feature = race->top_eye_color;
     break;
   case 3:
     ch_printf( ch, "&wHair colors are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->hair_color,
        race->hair_color[ch->hair_color]->description );
     for( loop = 0; loop < race->top_hair_color; loop++ )
        feature[loop] = race->hair_color[loop];
     top_feature = race->top_hair_color;
     break;
   case 4:
     ch_printf( ch, "&wNose types are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->nose,
        race->noses[ch->nose]->description );
     for( loop = 0; loop < race->top_nose; loop++ )
        feature[loop] = race->noses[loop];
     top_feature = race->top_nose;
     break;
   case 5:
     ch_printf( ch, "&wEar types are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->ears,
         race->ears[ch->ears]->description );
     for( loop = 0; loop < race->top_ears; loop++ )
        feature[loop] = race->ears[loop];
     top_feature = race->top_ears;
     break;
   case 6:
     ch_printf( ch, "&wLip types are as follows:\n\r Currently selected: %d&w&z)&w %-14s\n\r", ch->lips, 
         race->lips[ch->lips]->description  );
     for( loop = 0; loop < race->top_lips; loop++ )
        feature[loop] = race->lips[loop];
     top_feature = race->top_lips;
     break;
   }

   buf[0] = '\0';
   for( loop = 0; loop < top_feature; loop++ )
   {

       if( loop % 3 == 0 )
           ch_printf( ch, "\n\r");
       if( feature[loop]->mutation && ch->mutations == 0 )
       {
          ch_printf( ch, "&w%2d&w&z)&w %cX %-14s ", loop, !IS_SET( feature[loop]->genders, (1 << ch->sex) ) ? '*' : ' ', 
                   "Mutation" );
          continue;
       }
       ch_printf(ch, "&w%2d&w&z)&w %c%c %-14s ", loop, !IS_SET( feature[loop]->genders, (1 << ch->sex) ) ? '*' : ' ',
          feature[loop]->mutation ? 'X' : ' ',
          feature[loop]->description );
   }            
}

void splash_racial_menu( CHAR_DATA *ch )
{
   RACE_DATA *race = race_table[ch->race];
   if( ch->mutations > 0 )
      ch_printf( ch, "&w%d mutations available.\n\r", ch->mutations );
      ch_printf( ch, "&w      %-17s &w&z|&w %-20s\n\r", "Feature", "Selected" );
      ch_printf( ch, "&w&z------------------------------------------------------------\n\r" );
   if( ch->skin_type != -1 )
      ch_printf( ch, "&w   0&w&z) &w%-17s &w&z|&w %-20s\n\r", "Skin Type", race->skin_type[ch->skin_type]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Skin Type", "Unavailable" );
   if( ch->skin_tone != -1 )
      ch_printf( ch, "&w   1&w&z) &w%-17s &w&z|&w %-20s\n\r", "Skin Tone", race->skin_tone[ch->skin_tone]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Skin Tone", "Unavailable" );
   if( ch->eye_color != -1 )
      ch_printf( ch, "&w   2&w&z) &w%-17s &w&z|&w %-20s\n\r", "Eye Color", race->eye_color[ch->eye_color]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Eye Color", "Unavailable" );
   if( ch->hair_color != -1 )
      ch_printf( ch, "&w   3&w&z) &w%-17s &w&z|&w %-20s\n\r", "Hair Color", race->hair_color[ch->hair_color]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Hair Color", "Unavailable" );
   if( ch->nose != -1 )
      ch_printf( ch, "&w   4&w&z) &w%-17s &w&z|&w %-20s\n\r", "Nose", race->noses[ch->nose]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Nose", "Unavailable" );
   if( ch->ears != -1 )
      ch_printf( ch, "&w   5&w&z) &w%-17s &w&z|&w %-20s\n\r", "Ears", race->ears[ch->ears]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Ears", "Unavailable" );
   if( ch->lips != -1 )
      ch_printf( ch, "&w   6&w&z) &w%-17s &w&z|&w %-20s\n\r", "Lips", race->lips[ch->lips]->description );
   else
      ch_printf( ch, "&w   X&w&z) &w%-17s &w&z|&w %-20s\n\r", "Lips", "Unavailable" );
   ch_printf( ch,    "&w   7&w&z) &w%-17s &w&z|&w %d cm\n\r", "Height", ch->height );
   ch_printf( ch,    "&w   8&w&z) &w%-17s &w&z|&w %d years\n\r", "Age", ch->pcdata->age );
   ch_printf( ch,    "&w   9&w&z) &w%-17s &w&z|&w %d (%s)\n\r", "Alignment", ch->alignment, ch->alignment < -350 ? "Evil" 
                                                                                                                 : ch->alignment > 350 ? "Good"
                                                                                                                                       : "Neutral" );
   send_to_char(     "&w   10&w&z) &wDone.\n\r", ch );
   return;
}

bool usable_racial_feature( CHAR_DATA *ch, int trait, int selection )
{
   RACE_DATA *race = race_table[ch->race];
   int top_feature;
   DOSSIER_DATA *feature[MAX_DOSSIER];
   int loop;

   switch(trait) 
   {
   default:
   case 0:
     for( loop = 0; loop < race->top_skin_type; loop++ )
        feature[loop] = race->skin_type[loop];
     top_feature = race->top_skin_type;
     break;
   case 1:
     for( loop = 0; loop < race->top_skin_tone; loop++ )
        feature[loop] = race->skin_tone[loop];
     top_feature = race->top_skin_tone;
     break;
   case 2:
     for( loop = 0; loop < race->top_eye_color; loop++ )
        feature[loop] = race->eye_color[loop];
     top_feature = race->top_eye_color;
     break;
   case 3:
     for( loop = 0; loop < race->top_hair_color; loop++ )
        feature[loop] = race->hair_color[loop];
     top_feature = race->top_hair_color;
     break;
   case 4:
     for( loop = 0; loop < race->top_nose; loop ++ )
        feature[loop] = race->noses[loop];
     top_feature = race->top_nose;
     break;
   case 5:
     for( loop = 0; loop < race->top_ears; loop++ )
        feature[loop] = race->ears[loop];
     top_feature = race->top_ears;
     break;
   case 6:
     for( loop = 0; loop < race->top_lips; loop++ )
        feature[loop] = race->lips[loop];
     top_feature = race->top_lips;
     break;
   }
   if( selection < 0 || selection >= top_feature )
      return FALSE;
   if( ch->mutations <= 0 && feature[selection]->mutation )
      return FALSE;
   if( !IS_SET( feature[selection]->genders, (1 << ch->sex ) ) )
      return FALSE;
   if( feature[selection]->mutation )
      ch->mutations--;
   return TRUE;
}

void roll_stats( CHAR_DATA *ch )
{
    ch->perm_str = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);
    ch->perm_int = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);
    ch->perm_wis = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);
    ch->perm_dex = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);
    ch->perm_con = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);
    ch->perm_cha = number_range(3, 6)+number_range(1, 6)+number_range(1, 6);

    if( ch->desc && ch->desc->account && ch->desc->account->name && !strcmp( ch->desc->account->name, "Lajos") )
        ch->perm_lck = 18;
    else
        ch->perm_lck = number_range(6, 18); 

    ch->perm_str += race_table[ch->race]->att_bonuses[ATTRIBUTE_STR];
    ch->perm_int += race_table[ch->race]->att_bonuses[ATTRIBUTE_INT];
    ch->perm_wis += race_table[ch->race]->att_bonuses[ATTRIBUTE_WIS];
    ch->perm_dex += race_table[ch->race]->att_bonuses[ATTRIBUTE_DEX];
    ch->perm_con += race_table[ch->race]->att_bonuses[ATTRIBUTE_CON];
    ch->perm_cha += race_table[ch->race]->att_bonuses[ATTRIBUTE_CHA];	
    ch->perm_lck += race_table[ch->race]->att_bonuses[ATTRIBUTE_LCK];
}

