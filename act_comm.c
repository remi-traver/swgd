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
*			   Player communication module     		   *
****************************************************************************/


#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

#if defined(BFS_MARK)
#undef BFS_MARK
#endif
#define BFS_MARK         BV01

/*
 *  Externals
 */
void send_obj_page_to_char(CHAR_DATA * ch, OBJ_INDEX_DATA * idx, char page);
void send_room_page_to_char(CHAR_DATA * ch, ROOM_INDEX_DATA * idx, char page);
void send_page_to_char(CHAR_DATA * ch, MOB_INDEX_DATA * idx, char page);
void send_control_page_to_char(CHAR_DATA * ch, char page);

/*~
 * Local functions.
 */
void	talk_channel	args( ( CHAR_DATA *ch, char *argument,
			    int channel, const char *verb ) );

char *  scramble        args( ( const char *argument, int modifier ) );			    
char *  drunk_speech    args( ( const char *argument, CHAR_DATA *ch ) ); 
void    trace           args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );

float   calc_reception  args( ( OBJ_DATA * comlink, OBJ_DATA *test_comlink ) ); /* Transmissions Stuff */
char *  static_speech   args( ( const char *argument, float reception ) );
char *  muffle_freq     args( ( CHAR_DATA *ch, OBJ_DATA *comlink, float reception ) );
void    transfer_speech args( ( CHAR_DATA *ch, char * argument, ROOM_INDEX_DATA *startroom, char
                                speech[MAX_STRING_LENGTH], char speech_lang[MAX_STRING_LENGTH], int range, int channel ) );

void    clear_bfs_mark  args( ( ROOM_INDEX_DATA *firstroom, int range ) ); /* Clear the bfs mark within radius */

int     find_lang       args( ( int lang ) );

void sound_to_room( ROOM_INDEX_DATA *room , char *argument )
{
   CHAR_DATA *vic;

        if ( room == NULL ) return;
        
        for ( vic = room->first_person; vic; vic = vic->next_in_room )
	   if ( !IS_NPC(vic) && IS_SET( vic->act, PLR_SOUND ) )
	     send_to_char( argument, vic );
     
}


void do_beep( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    char arg[MAX_STRING_LENGTH];
    OBJ_DATA *obj;
    bool ch_comlink, victim_comlink;
    
    argument = one_argument( argument, arg );
    
    REMOVE_BIT( ch->deaf, CHANNEL_TELLS );
    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
    {
        send_to_char( "You can't do that here.\n\r", ch );
        return;
    }
                                
    if (!IS_NPC(ch)
        && ( IS_SET(ch->act, PLR_SILENCE)
        ||   IS_SET(ch->act, PLR_NO_TELL) ) )
    {
         send_to_char( "You can't do that.\n\r", ch );
         return;
    }
                                    
    if ( arg[0] == '\0' )
    {
         send_to_char( "Beep who?\n\r", ch );
         return;
    }
                            
    if ( ( victim = get_char_world( ch, arg ) ) == NULL 
       || ( IS_NPC(victim) && victim->in_room != ch->in_room ) 
       || (!NOT_AUTHED(ch) && NOT_AUTHED(victim) && !IS_IMMORTAL(ch) ) )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }
    
      ch_comlink = FALSE;
      victim_comlink = FALSE;
      
      if ( IS_IMMORTAL( ch ) )
      {
         ch_comlink = TRUE;
         victim_comlink = TRUE;
      }
      
      if ( IS_IMMORTAL( victim ) )
         victim_comlink = TRUE;
      
      for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
      {
        if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
        ch_comlink = TRUE;
      }
    
      if ( !ch_comlink )
      {
	send_to_char( "You need a comlink to do that!\n\r", ch);
	return;
      }
      
      for ( obj = victim->last_carrying; obj; obj = obj->prev_content )
      {
        if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
        victim_comlink = TRUE;
      }

      if ( !victim_comlink )
      {
	send_to_char( "They don't seem to have a comlink!\n\r", ch);
	return;
      }
    
    if (NOT_AUTHED(ch) && !NOT_AUTHED(victim) && !IS_IMMORTAL(victim) )
    {
	send_to_char( "They can't hear you because you are not authorized.\n\r", ch);
	return;
    }

    if ( !IS_NPC( victim ) && ( victim->switched ) 
	&& ( get_trust( ch ) > LEVEL_AVATAR ) )
    {
      send_to_char( "That player is switched.\n\r", ch );
      return;
    }

   else if ( !IS_NPC( victim ) && ( !victim->desc ) )
    {
      send_to_char( "That player is link-dead.\n\r", ch );
      return;
    }

    if ( IS_SET( victim->deaf, CHANNEL_TELLS ) 
    && ( !IS_IMMORTAL( ch ) || ( get_trust( ch ) < get_trust( victim ) ) ) )
    {
      act( AT_PLAIN, "$E has $S tells turned off.", ch, NULL, victim,
		TO_CHAR );
      return;
    }

    if ( !IS_NPC (victim) && ( IS_SET (victim->act, PLR_SILENCE ) ) )
      {
      send_to_char( "That player is silenced.  They will receive your message but can not respond.\n\r", ch );
      }   

    if ( (!IS_IMMORTAL(ch) && !IS_AWAKE(victim) )
    || (!IS_NPC(victim)&&IS_SET(victim->in_room->room_flags, ROOM_SILENCE ) ) )
    {
    act( AT_PLAIN, "$E can't hear you.", ch, 0, victim, TO_CHAR );
	return;
    }

    if ( victim->desc		/* make sure desc exists first  -Thoric */
    &&   victim->desc->connected == CON_EDITING 
    &&   get_trust(ch) < LEVEL_GOD )
    {
	act( AT_PLAIN, "$E is currently in a writing buffer.  Please try again in a few minutes.", ch, 0, victim, TO_CHAR );
        return;
    }

    ch_printf(ch , "&z&b(&BOOC&z&b)&W You beep %s: %s\n\r\a" , victim->name, argument );
    send_to_char("\a",victim);    
    victim->reply = ch;
    if ( knows_language( victim, ch->speaking, ch )
    ||  (IS_NPC(ch) && !ch->speaking) )
	act( AT_WHITE, "&z&b(&BOOC&z&b)&W $n beeps: '$t'", ch, argument, victim, TO_VICT );
    else
	act( AT_WHITE, "&z&b(&BOOC&z&b)&W $n beeps: '$t'", ch, scramble(argument, ch->speaking), victim, TO_VICT );
}

/* Text scrambler -- Altrag */
char *scramble( const char *argument, int modifier )
{
    static char arg[MAX_INPUT_LENGTH];
    sh_int position;
    sh_int conversion = 0;
    
	modifier %= number_range( 80, 300 ); /* Bitvectors get way too large #s */
    for ( position = 0; position < MAX_INPUT_LENGTH; position++ )
    {
    	if ( argument[position] == '\0' )
    	{
    		arg[position] = '\0';
    		return arg;
    	}
    	else if ( argument[position] >= 'A' && argument[position] <= 'Z' )
	    {
	    	conversion = -conversion + position - modifier + argument[position] - 'A';
	    	conversion = number_range( conversion - 5, conversion + 5 );
	    	while ( conversion > 25 )
	    		conversion -= 26;
	    	while ( conversion < 0 )
	    		conversion += 26;
	    	arg[position] = conversion + 'A';
	    }
	    else if ( argument[position] >= 'a' && argument[position] <= 'z' )
	    {
	    	conversion = -conversion + position - modifier + argument[position] - 'a';
	    	conversion = number_range( conversion - 5, conversion + 5 );
	    	while ( conversion > 25 )
	    		conversion -= 26;
	    	while ( conversion < 0 )
	    		conversion += 26;
	    	arg[position] = conversion + 'a';
	    }
	    else if ( argument[position] >= '0' && argument[position] <= '9' )
	    {
	    	conversion = -conversion + position - modifier + argument[position] - '0';
	    	conversion = number_range( conversion - 2, conversion + 2 );
	    	while ( conversion > 9 )
	    		conversion -= 10;
	    	while ( conversion < 0 )
	    		conversion += 10;
	    	arg[position] = conversion + '0';
	    }
	    else
	    	arg[position] = argument[position];
	}
	arg[position] = '\0';
	return arg;	     
}

/* I'll rewrite this later if its still needed.. -- Altrag */
char *translate( CHAR_DATA *ch, CHAR_DATA *victim, const char *argument )
{
	return "";
}

char *drunk_speech( const char *argument, CHAR_DATA *ch )
{
  const char *arg = argument;
  static char buf[MAX_INPUT_LENGTH*2];
  char buf1[MAX_INPUT_LENGTH*2];
  sh_int drunk;
  char *txt;
  char *txt1;  

  if ( IS_NPC( ch ) || !ch->pcdata ) return (char *) argument;

  drunk = ch->pcdata->condition[COND_DRUNK];

  if ( drunk <= 0 )
    return (char *) argument;

  buf[0] = '\0';
  buf1[0] = '\0';

  if ( !argument )
  {
     bug( "Drunk_speech: NULL argument", 0 );
     return "";
  }

  /*
  if ( *arg == '\0' )
    return (char *) argument;
  */

  txt = buf;
  txt1 = buf1;

  while ( *arg != '\0' )
  {
    if ( toupper(*arg) == 'S' )
    {
	if ( number_percent() < ( drunk * 2 ) )		/* add 'h' after an 's' */
	{
	   *txt++ = *arg;
	   *txt++ = 'h';
	}
       else
	*txt++ = *arg;
    }
   else if ( toupper(*arg) == 'X' )
    {
	if ( number_percent() < ( drunk * 2 / 2 ) )
	{
	  *txt++ = 'c', *txt++ = 's', *txt++ = 'h';
	}
       else
	*txt++ = *arg;
    }
   else if ( number_percent() < ( drunk * 2 / 5 ) )  /* slurred letters */
    {
      sh_int slurn = number_range( 1, 2 );
      sh_int currslur = 0;	

      while ( currslur < slurn )
	*txt++ = *arg, currslur++;
    }
   else
    *txt++ = *arg;

    arg++;
  };

  *txt = '\0';

  txt = buf;

  while ( *txt != '\0' )   /* Let's mess with the string's caps */
  {
    if ( number_percent() < ( 2 * drunk / 2.5 ) )
    {
      if ( isupper(*txt) )
        *txt1 = tolower( *txt );
      else
      if ( islower(*txt) )
        *txt1 = toupper( *txt );
      else
        *txt1 = *txt;
    }
    else
      *txt1 = *txt;

    txt1++, txt++;
  };

  *txt1 = '\0';
  txt1 = buf1;
  txt = buf;

  while ( *txt1 != '\0' )   /* Let's make them stutter */
  {
    if ( *txt1 == ' ' )  /* If there's a space, then there's gotta be a */
    {			 /* along there somewhere soon */

      while ( *txt1 == ' ' )  /* Don't stutter on spaces */
        *txt++ = *txt1++;

      if ( ( number_percent() < ( 2 * drunk / 4 ) ) && *txt1 != '\0' )
      {
	sh_int offset = number_range( 0, 2 );
	sh_int pos = 0;

	while ( *txt1 != '\0' && pos < offset )
	  *txt++ = *txt1++, pos++;

	if ( *txt1 == ' ' )  /* Make sure not to stutter a space after */
	{		     /* the initial offset into the word */
	  *txt++ = *txt1++;
	  continue;
	}

	pos = 0;
	offset = number_range( 2, 4 );	
	while (	*txt1 != '\0' && pos < offset )
	{
	  *txt++ = *txt1;
	  pos++;
	  if ( *txt1 == ' ' || pos == offset )  /* Make sure we don't stick */ 
	  {		               /* A hyphen right before a space	*/
	    txt1--;
	    break;
	  }
	  *txt++ = '-';
	}
	if ( *txt1 != '\0' )
	  txt1++;
      }     
    }
   else
    *txt++ = *txt1++;
  }

  *txt = '\0';

  return buf;
}

/*
 * Generic channel function.
 */
void talk_channel( CHAR_DATA *ch, char *argument, int channel, const char *verb )
{
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    char ch_buf[MAX_STRING_LENGTH];
    char lang_buf[MAX_STRING_LENGTH];
    DESCRIPTOR_DATA *d;
    int position;
    CLAN_DATA *clan = NULL;
    SHIP_DATA *ship = ship_from_cockpit( ch->in_room->vnum );        
    bool  ch_comlink = FALSE;
    int language;
    char *lbuf;

    if ( REQUIRES_COMLINK(channel) )
    {
      OBJ_DATA *obj;
      
      if ( IS_IMMORTAL( ch ) )
          ch_comlink = TRUE;
      else
      {
        for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
        {
           if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
           ch_comlink = TRUE;
        }
      }
      if ( !ch_comlink )
      {
	send_to_char( "You need a comlink to do that!\n\r", ch);
	return;
      }
    }
     
    if ( IS_NPC( ch ) && channel == CHANNEL_CLAN )
    {
	send_to_char( "Mobs can't be in clans.\n\r", ch );
	return;
    }

    if ( channel == CHANNEL_CLAN )
    {
        if ( ch->pcdata->clan->mainclan )
           clan = ch->pcdata->clan->mainclan;
        else
           clan = ch->pcdata->clan;
    }
                                              
    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) && channel != CHANNEL_OOC && channel != CHANNEL_NEWBIE )
    {
	send_to_char( "You can't do that here.\n\r", ch );
	return;
    }
    
    if ( argument[0] == '\0' )
    {
	sprintf( buf, "%s what?\n\r", verb );
	buf[0] = UPPER(buf[0]);
	send_to_char( buf, ch );	/* where'd this line go? */
	return;
    }

    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_SILENCE) )
    {
	ch_printf( ch, "You can't %s.\n\r", verb );
	return;
    }

    REMOVE_BIT(ch->deaf, channel);

    {
       language = 0;
       bool foundlang = FALSE;

       if(ch->speaking != ~LANG_CLAN )
       {
           for( language = 0; lang_array[language] != LANG_UNKNOWN; language++ )
           {
              if( lang_array[language] == ch->speaking )
              {
                 foundlang = TRUE;
                 break;
              }
           }
           if( !foundlang )
              language = -1;
       }
       else
         language = ~LANG_CLAN;
       if(language == -1)
          lbuf = "unknown";
       else if(language == ~LANG_CLAN)
          lbuf = "all";
       else
          lbuf = lang_names[language];
    }

    switch ( channel )
    {
    default:
    case CHANNEL_CHAT:
	sprintf( ch_buf, "&b[&cPublic Comm Frequency&b]&W:&w $t");
	sprintf( buf, "&b[&cPublic Comm Frequency&b] &G$n&W: &w $t");
        sprintf( lang_buf, "&b[&cPublic Comm Frequency&b] &G$n&W (%s): &w $t", lbuf);
        act( AT_GOSSIP, ch_buf, ch, argument, NULL, TO_CHAR );
	break;
    case CHANNEL_PLAYERCOUNCIL:
        sprintf( ch_buf, "&z&cP&Clayer &cC&Council&z:&w $t" );
        sprintf( buf, "&z&w(&z%s&w) &cP&Clayer &cC&Council&z:&w $t", ch->name );
        strcpy( lang_buf, buf );
        act( AT_OOC, ch_buf, ch, argument, NULL, TO_CHAR );
        break;
    case CHANNEL_MUSIC:
	sprintf( ch_buf, "&Y&R-&YMu&Os&Yic&R-&O: &G$t" );
	sprintf( buf, "&Y&R-&YMu&Os&Yic&R- &W%s&c: &G$t", ch->name );
        strcpy( lang_buf, buf );
        act( AT_OOC, ch_buf, ch, argument, NULL, TO_CHAR );
	break;
    case CHANNEL_QUEST:
	sprintf( ch_buf, "&z&g{&BQ&buest&BC&bha&Bt&z&g}&z %s&O:&z&w $t", ch->name );
	sprintf( buf, "&z&g{&BQ&buest&BC&bha&Bt&z&g}&z %s&O:&z&w $t", ch->name );
        strcpy( lang_buf, buf );
        act( AT_OOC, ch_buf, ch, argument, NULL, TO_CHAR );
	break; 
    case CHANNEL_CLANTALK:
	sprintf( ch_buf, "&gClanlink&r: &W$t");
	sprintf( buf, "&c{&gClanlink&r:&g%s&c}&W $t", NAME(ch));
        sprintf( lang_buf, "&c{&gClanlink&r:&g%s (%s)&c}&W $t", NAME(ch), lbuf );
        act( AT_CLAN, ch_buf, ch, argument, NULL, TO_CHAR );
	break;
    case CHANNEL_SHIP:
	sprintf( ch_buf, "&w&z{&bShipcomm&w&z} &w$t" );
	sprintf( buf, "&w&z{&bShipcomm &W%s&w&z} &w$t", NAME(ch) );
        sprintf( lang_buf, "&w&z{&bShipcomm &W%s &w(%s)&w&z} &w$t", NAME(ch), lbuf );
        act( AT_SHIP, ch_buf, ch, argument, NULL, TO_CHAR );
	break;
    case CHANNEL_SYSTEM:
    case CHANNEL_SPACE:
	sprintf( ch_buf, "&b%s&r{&b%s&r}&b:&c $t", verb, ship->name );
	sprintf( buf, "&b%s&r{&b%s&r}&b:&c $t", verb, ship->name );
        sprintf( lang_buf, "&b%s&r{&b%s (%s)&r}&b:&c $t", verb, ship->name, lbuf );
        act( AT_GOSSIP, ch_buf, ch, argument, NULL, TO_CHAR );
	break;

    case CHANNEL_YELL:
    case CHANNEL_SHOUT:
	sprintf( ch_buf, "You %s, '$t'", verb );
	sprintf( buf, "$n %ss, '$t'",     verb );
        sprintf( lang_buf, "$n %ss (%s), '$t'", verb, lbuf );
        act( AT_GOSSIP, ch_buf, ch, argument, NULL, TO_CHAR );
	break;
    case CHANNEL_ASK:
	if ( IS_SET(ch->act, PLR_NOOC) )
	{
	    ch_printf( ch, "You can't ooc, learn to rp?\n\r" );
	    return;
	}
	else
	{
	    sprintf( ch_buf, "&z&b(&RO&rO&RC&z&b) &CYou %s, '$t'", verb );
 	    sprintf( buf, "&z&b(&RO&rO&w&RR&z&b)&C $n %ss, &g'$t'",     verb );
            strcpy( lang_buf, buf );
            act( AT_OOC, ch_buf, ch, argument, NULL, TO_CHAR );
	    break;
	}
    case CHANNEL_NEWBIE:
	if ( IS_SET(ch->act, PLR_NOOC) )
	{
	    ch_printf( ch, "You can't ooc, learn to rp?\n\r" );
	    return;
	}
	else
	{
            sprintf( ch_buf, "&z&b(&zNe&wwb&zie&b)&z %s&O:&z&w $t", ch->name );
    	    sprintf( buf, "&z&b(&zNe&wwb&zie&b)&z $n&O:&z&w $t" );
            strcpy( lang_buf, buf );
            act( AT_OOC, ch_buf, ch, argument, NULL, TO_CHAR );
    	    break;
	}
    case CHANNEL_OOC:
	if ( IS_SET(ch->act, PLR_NOOC) )
	{
	    ch_printf( ch, "You can't ooc.\n\r" );
            return;
        }
        else
        {
            set_char_color( AT_OOC, ch );
            sprintf( buf, "&z&b(&RO&rO&RC&z&b)&C %s:&G $t", ch->name );
            strcpy( lang_buf, buf );
            position        = ch->position;
            ch->position    = POS_STANDING;        
            act( AT_OOC, buf, ch, argument, NULL, TO_CHAR );
	    ch->position    = position;
	    break;
	}
    case CHANNEL_IMMTALK:
    case CHANNEL_ULTALK:
    case CHANNEL_107:
	if ( channel == CHANNEL_IMMTALK )
             	sprintf( buf, "$n> $t" );
        else if ( channel == CHANNEL_ULTALK )
		sprintf( buf, "&B(&bUl&Btim&bate&B)&C $n&O:&G $t" );
	else if ( channel == CHANNEL_107 )
                sprintf( buf, "&z[&wI107&z] &c$n&O:&w $t" );
        strcpy( lang_buf, buf );
	position	= ch->position;
	ch->position	= POS_STANDING;
        {
           sh_int AT;
           switch ( channel )
           {
           default: 
                  AT = AT_IMMORT;
                  break;
           case CHANNEL_ULTALK:
                  AT = AT_OOC;
                  break;
           }
           act( AT, buf, ch, argument, NULL, TO_CHAR );
        }
 	ch->position	= position;
	break;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf2, "%s: %s (%s)", IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument, verb );
	append_to_file( LOG_FILE, buf2 );
    }
    if (channel == CHANNEL_YELL || channel == CHANNEL_SHOUT )
    {
        if(channel == CHANNEL_YELL )
        {
           transfer_speech( ch, argument, ch->in_room, buf, lang_buf, 5, CHANNEL_YELL);
           clear_bfs_mark( ch->in_room, 5 );
        }
        else
        {
           transfer_speech( ch, argument, ch->in_room, buf, lang_buf, 10, CHANNEL_SHOUT );
           clear_bfs_mark( ch->in_room, 10 );
        }
        return;
    }      

    for ( d = first_descriptor; d; d = d->next )
    {
	CHAR_DATA *och;
	CHAR_DATA *vch;

	och = d->original ? d->original : d->character;
	vch = d->character;

	if ( (d->connected == CON_PLAYING || d->connected == CON_EDITING || d->connected == CON_SELF_DESTRUCT || d->connected == CON_CRAFTING ) 
	&&   vch != ch
	&&  !IS_SET(och->deaf, channel) )
	{
            char *sbuf = argument;
  	    ch_comlink = FALSE;
            if ( REQUIRES_COMLINK(channel) )
            {
               OBJ_DATA *obj;
      
               if ( IS_IMMORTAL( och ) )
               ch_comlink = TRUE;
               else
               for ( obj = och->last_carrying; obj; obj = obj->prev_content )
               {
                  if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
                  ch_comlink = TRUE;
               }
    
               if ( !ch_comlink )
                 continue;
            }
  	    
	    if ( channel == CHANNEL_IMMTALK && !IS_IMMORTAL(och) )
		continue;
	    else if ( channel == CHANNEL_107 && och->top_level != MAX_LEVEL )
                continue;
            else if ( channel == CHANNEL_PLAYERCOUNCIL && !IS_NPC(och) && !IS_SET(och->pcdata->flags, PCFLAG_PCOUNCIL) )
                continue;
            else if ( channel == CHANNEL_ULTALK && !IS_NPC(och) && !IS_SET( och->pcdata->flags, PCFLAG_ULTALK ) )
                continue;
            else if ( channel != CHANNEL_OOC && channel != CHANNEL_NEWBIE && IS_SET( vch->in_room->room_flags, ROOM_SILENCE ) )
	    	continue;
	    else if ( channel == CHANNEL_CLAN )
	    {
		
		if ( IS_NPC( vch ) )
		  continue;
		
		if ( !vch->pcdata->clan )
	    	  continue;
		
		if ( vch->pcdata->clan != clan && vch->pcdata->clan->mainclan != clan )
	    	  continue;
	    }
            else if ( channel == CHANNEL_SHIP || channel == CHANNEL_SPACE || channel == CHANNEL_SYSTEM )
            {
                SHIP_DATA *ship = ship_from_vnum( ch->in_room->vnum );
                SHIP_DATA *target;
                
                if ( !ship )
                   continue;
                
                if ( !vch->in_room )
                    continue;

                if ( channel == CHANNEL_SHIP )
                {
                   if ( vch->in_room->vnum > ship->lastroom || vch->in_room->vnum < ship->firstroom )
                      continue;
                }
                else
                {
                   target = ship_from_vnum( vch->in_room->vnum );
                
                   if (!target) 
                      continue;
                   if ( channel == CHANNEL_SYSTEM )
                   {
                      if (target->starsystem != ship->starsystem )
                         continue; 
                   }                          
                } 
            }
	    position		= vch->position;
	    if ( !knows_language( vch, ch->speaking, ch ) &&
     	        (!IS_NPC(ch) || ch->speaking != 0)   &&
		( IS_IC_CHANNEL(channel) ) )
			sbuf = scramble(argument, ch->speaking);
            MOBtrigger = FALSE;

            if( IS_IC_CHANNEL( channel ) )
            {
               if( !IS_NPC(vch)
               && IS_SET( vch->act, PLR_SHOWLANG ) && knows_language( vch, ch->speaking, ch ) )
                  act( AT_GOSSIP, lang_buf, ch, sbuf, vch, TO_VICT );
               else
                  act( AT_GOSSIP, buf, ch, sbuf, vch, TO_VICT );
            }
	    else if ( channel == CHANNEL_IMMTALK || channel == CHANNEL_107)
	      act( AT_IMMORT , buf, ch, sbuf, vch, TO_VICT );
	    else if (channel == CHANNEL_OOC || channel == CHANNEL_NEWBIE  )
            {
		if(channel == CHANNEL_OOC )
		{
		  if(IS_IMMORTAL(ch) && IS_SET(ch->act, PLR_WIZINVIS) && ch->pcdata->wizinvis > get_trust(vch) )
                     sprintf( buf, "&z&b(&RO&rO&RC&z&b)&C An Immortal:&G $t");
                  else
                     sprintf( buf, "&z&b(&RO&rO&RC&z&b)&C %s: &G $t", ch->name );
                  act( AT_OOC, buf, ch, sbuf, vch, TO_VICT );
		}
		else if(channel == CHANNEL_NEWBIE)
		{
		  if(IS_IMMORTAL(ch) && IS_SET(ch->act, PLR_WIZINVIS) && ch->pcdata->wizinvis > get_trust(vch) )
		    sprintf(buf, "&z&b(&zNe&wwb&zie&b)&z An Immortal&O:&z&w $t");
		  else
		    sprintf(buf, "&z&b(&zNe&wwb&zie&b)&z %s&O:&z&w $t", ch->name );
                  act( AT_OOC, buf, ch, sbuf, vch, TO_VICT );
	        }
            }	    
	    else
 	       act( AT_OOC, buf, ch, sbuf, vch, TO_VICT );
	    vch->position	= position;
	}
    }

    return;
}

void to_channel( const char *argument, int channel, const char *verb, sh_int level )
{
    char buf[MAX_STRING_LENGTH];
    DESCRIPTOR_DATA *d;

    if ( !first_descriptor || argument[0] == '\0' )
      return;

    sprintf(buf, "%s: %s\r\n", verb, argument );

    for ( d = first_descriptor; d; d = d->next )
    {
	CHAR_DATA *och;
	CHAR_DATA *vch;

	och = d->original ? d->original : d->character;
	vch = d->character;

	if ( !och || !vch )
	  continue;
	if ( !IS_IMMORTAL(vch)
	|| ( get_trust(vch) < sysdata.build_level && channel == CHANNEL_BUILD )
	|| ( get_trust(vch) < sysdata.log_level && ( channel == CHANNEL_LOG || channel == CHANNEL_COMM) ) )
	  continue;

	if ( (d->connected == CON_PLAYING || d->connected == CON_EDITING || d->connected == CON_SELF_DESTRUCT || d->connected == CON_CRAFTING )
	&&  !IS_SET(vch->deaf, channel)
	&&   get_trust( vch ) >= level )
	{
	  set_char_color( AT_LOG, vch );
	  send_to_char( buf, vch );
          set_char_color( AT_GREY, vch );
	}
    }

    return;
}

void do_chat( CHAR_DATA *ch, char *argument )
{
    talk_channel( ch, drunk_speech( argument, ch ), CHANNEL_CHAT, "chat" );
    return;
}

void do_shiptalk( CHAR_DATA *ch, char *argument )
{
     SHIP_DATA *ship;

     if ( (ship = ship_from_cockpit(ch->in_room->vnum)) == NULL )  
     {
    	  send_to_char("&RYou must be in the cockpit of a ship to do that!\n\r",ch);
    	  return;
     }
     talk_channel( ch, drunk_speech( argument, ch ), CHANNEL_SHIP, "shiptalk" );
     return;
}    	        

void do_systemtalk( CHAR_DATA *ch, char *argument )
{
     SHIP_DATA *ship;
     
     if ( (ship = ship_from_cockpit(ch->in_room->vnum)) == NULL )  
     {
    	  send_to_char("&RYou must be in the cockpit of a ship to do that!\n\r",ch);
    	  return;
     }
     talk_channel( ch, drunk_speech( argument, ch ) , CHANNEL_SYSTEM, "systemtalk" );
     return;
}    	        

void do_spacetalk( CHAR_DATA *ch, char *argument )
{
     SHIP_DATA *ship;

     if ( (ship = ship_from_cockpit(ch->in_room->vnum)) == NULL )  
     {
    	  send_to_char("&RYou must be in the cockpit of a ship to do that!\n\r",ch);
    	  return;
     }
     talk_channel( ch, drunk_speech( argument, ch ) , CHANNEL_SPACE, "spacetalk" );
     return;
}    	        

void do_ooc( CHAR_DATA *ch, char *argument )
{
    talk_channel( ch, argument, CHANNEL_OOC, "&wo&zo&wc" );
    return;
}

void do_clantalk( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }

    if ( IS_NPC( ch ) || !ch->pcdata->clan )
    {
	send_to_char( "Huh?\n\r", ch );
	return;
    }
    talk_channel( ch, drunk_speech( argument, ch), CHANNEL_CLAN, "clantalk" );
    return;
}

void do_newbiechat( CHAR_DATA *ch, char *argument )
{
    if(IS_NPC(ch) )
    {
        send_to_char("Mobs can't do that.\n\r", ch);
        return;
    }
    if ( ch->top_level > 5 && ch->top_level < LEVEL_IMMORTAL && !IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL) )
    {
	send_to_char( "Aren't you a little old for the newbie channel?\n\r", ch );
	return;
    }
    talk_channel( ch, argument, CHANNEL_NEWBIE, "newbiechat" );
    return;
}

void do_music( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_MUSIC, "sing" );
    return;
}


void do_quest( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_QUEST, "quest" );
    return;
}

void do_ask( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_ASK, "ask" );
    return;
}

void do_answer( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_ASK, "answer" );
    return;
}

void do_shout( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
  talk_channel( ch, drunk_speech( argument, ch ), CHANNEL_SHOUT, "shout" );
  return;
}

void do_yell( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, drunk_speech( argument, ch ), CHANNEL_YELL, "yell" );
    return;
}

void do_immtalk( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_IMMTALK, "immtalk" );
    return;
}

void do_ultalk( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    if( IS_NPC(ch) )
       return;

    if( !IS_SET( ch->pcdata->flags, PCFLAG_ULTALK) )
    {
      send_to_char("Huh?\n\r", ch);
      return;
   }
    talk_channel( ch, argument, CHANNEL_ULTALK, "UltimateTalk" );
    return;
}

void do_i107( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    talk_channel( ch, argument, CHANNEL_107, "i107" );
    return;
}

void do_pctalk( CHAR_DATA *ch, char *argument )
{
    if (NOT_AUTHED(ch))
    {
      send_to_char("Huh?\n\r", ch);
      return;
    }
    if(IS_NPC(ch))
       return;
    if(!IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL ) )
    {
       send_to_char("This channel is restricted for the player council.\n\r", ch);
       return;
    }
    talk_channel( ch, argument, CHANNEL_PLAYERCOUNCIL, "pctalk" );
    return;
}

void do_say( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *vch;
    int actflags;

    int langs = 0;
    char *lbuf = "";
    char spoken[MAX_STRING_LENGTH];
    bool foundlang = FALSE;

    if ( argument[0] == '\0' )
    {
	send_to_char( "Say what?\n\r", ch );
	return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
    {
	send_to_char( "You can't do that here.\n\r", ch );
	return;
    }

    for( langs = 0; lang_array[langs] != LANG_UNKNOWN; langs++ )
    {
       if( lang_array[langs] == ch->speaking )
       {
           foundlang = TRUE;
           break;
       }
    }
    if( !foundlang )
    {
       if( ch->speaking == ~LANG_CLAN )
          lbuf = "all";
       else
          lbuf = "basic";
    }
    else
       lbuf = lang_names[langs];

    actflags = ch->act;
    if ( IS_NPC( ch ) )
       REMOVE_BIT( ch->act, ACT_SECRETIVE );

    for ( vch = ch->in_room->first_person; vch; vch = vch->next_in_room )
    {
	char *sbuf = argument;
	if ( vch == ch )
 	   continue;
	if ( !knows_language(vch, ch->speaking, ch) &&
	   (!IS_NPC(ch) || ch->speaking != 0) )
	       sbuf = scramble(argument, ch->speaking);
        sbuf = drunk_speech( sbuf, ch );

        if ( knows_language( vch, ch->speaking, ch ) && !IS_NPC(vch)
        &&   IS_SET(vch->act, PLR_SHOWLANG) )
        {
           sprintf( spoken, "$n says (%s) '$t'", lbuf );
           MOBtrigger = FALSE;
           act( AT_SAY, spoken, ch, sbuf, vch, TO_VICT );
        }
        else
        {
 	   MOBtrigger = FALSE;
	   act( AT_SAY, "$n says '$t'", ch, sbuf, vch, TO_VICT );
        }
    }
    if( ch->in_room->first_watcher )
    {
      for ( vch = ch->in_room->first_watcher; vch; vch = vch->next_watcher )
      {
        char *sbuf = argument;
        if ( vch == ch )
           continue;
        if ( !knows_language(vch, ch->speaking, ch) &&
           (!IS_NPC(ch) || ch->speaking != 0) )
               sbuf = scramble(argument, ch->speaking);
        sbuf = drunk_speech( sbuf, ch );

        if ( knows_language( vch, ch->speaking, ch ) && !IS_NPC(vch)
        &&   IS_SET(vch->act, PLR_SHOWLANG) )
        {
           sprintf( spoken, "(%s) $n says (%s) '$t'", ch->in_room->name, lbuf );
           MOBtrigger = FALSE;
           act( AT_SAY, spoken, ch, sbuf, vch, TO_VICT );
        }
        else
        {
           MOBtrigger = FALSE;
           sprintf( spoken, "(%s) $n says '$t'", ch->in_room->name );
           act( AT_SAY, spoken, ch, sbuf, vch, TO_VICT );
        }
      }
    }
    ch->act = actflags;
    MOBtrigger = FALSE;
    act( AT_SAY, "You say '$T'", ch, NULL, drunk_speech( argument, ch ), TO_CHAR ); 
    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf, "%s: %s", IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument );
	append_to_file( LOG_FILE, buf );
    }
    mprog_speech_trigger( argument, ch );
    if ( char_died(ch) )
      return;
    oprog_speech_trigger( argument, ch ); 
    if ( char_died(ch) )
      return;
    rprog_speech_trigger( argument, ch ); 
    return;
}

void do_tell( CHAR_DATA *ch, char *argument )
{
    
    char arg[MAX_INPUT_LENGTH];
    char buf[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int position;
    CHAR_DATA *switched_victim;
    bool ch_comlink;
    bool victim_comlink;
    OBJ_DATA *obj;

    switched_victim = NULL;

    if ( IS_SET( ch->deaf, CHANNEL_TELLS ) 
    && !IS_IMMORTAL( ch ) )
    {
      act( AT_PLAIN, "You have tells turned off... try chan +tells first", ch, NULL, NULL,
		TO_CHAR );
      return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
    {
	send_to_char( "You can't do that here.\n\r", ch );
	return;
    }

    if (!IS_NPC(ch)
    && ( IS_SET(ch->act, PLR_SILENCE)
    ||   IS_SET(ch->act, PLR_NO_TELL) ) )
    {
	send_to_char( "You can't do that.\n\r", ch );
	return;
    }

    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' || argument[0] == '\0' )
    {
	send_to_char( "OOCLY Tell whom what?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_world( ch, arg ) ) == NULL 
       || ( IS_NPC(victim) && victim->in_room != ch->in_room ) 
       || (!NOT_AUTHED(ch) && NOT_AUTHED(victim)) )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }
                     
    if ( ch == victim )
    {
	send_to_char( "You have a nice little chat with yourself.\n\r", ch );
	return;
    }
    
    if (victim->in_room != ch->in_room && !IS_IMMORTAL(ch) )
    {
      ch_comlink = FALSE;
      victim_comlink = FALSE;
    
      for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
      {
        if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
        ch_comlink = TRUE;
      }
    
      if ( !ch_comlink )
      {
	send_to_char( "You need a comlink to do that!\n\r", ch);
	return;
      }
      
      if ( IS_IMMORTAL ( victim ) )
         victim_comlink = TRUE; 
      
      for ( obj = victim->last_carrying; obj; obj = obj->prev_content )
      {
        if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
        victim_comlink = TRUE;
      }

      if ( !victim_comlink )
      {
	send_to_char( "They don't seem to have a comlink!\n\r", ch);
	return;
      }
    
    }    
    
    if (NOT_AUTHED(ch) && !NOT_AUTHED(victim) && !IS_IMMORTAL(victim) )
    {
	send_to_char( "They can't hear you because you are not authorized.\n\r", ch);
	return;
    }

    if ( !IS_NPC( victim ) && ( victim->switched ) 
	&& ( get_trust( ch ) > LEVEL_AVATAR ) 
        && !IS_SET(victim->switched->act, ACT_POLYMORPHED) )
    {
      send_to_char( "That player is switched.\n\r", ch );
      return;
    }

   else if ( !IS_NPC( victim ) && victim->switched  
           && IS_SET(victim->switched->act, ACT_POLYMORPHED) )
     switched_victim = victim->switched;

   else if ( !IS_NPC( victim ) && ( !victim->desc ) )
    {
      send_to_char( "That player is link-dead.\n\r", ch );
      return;
    }

    if ( !IS_NPC (victim) && ( IS_SET (victim->act, PLR_AFK ) ) )
      {
      send_to_char( "That player is afk.\n\r", ch );
      return;
      }

    if ( IS_SET( victim->deaf, CHANNEL_TELLS ) 
    && ( !IS_IMMORTAL( ch ) || ( get_trust( ch ) < get_trust( victim ) ) ) )
    {
      act( AT_PLAIN, "$E has $S tells turned off.", ch, NULL, victim,TO_CHAR );
      return;
    }

    if ( !IS_NPC (victim) && ( IS_SET (victim->act, PLR_SILENCE ) ) )
      {
      send_to_char( "That player is silenced.  They will receive your message but can not respond.\n\r", ch );
      }   

    if ( (!IS_IMMORTAL(ch) && !IS_AWAKE(victim) )
    || (!IS_NPC(victim)&&IS_SET(victim->in_room->room_flags, ROOM_SILENCE ) ) )
    {
    act( AT_PLAIN, "$E can't hear you.", ch, 0, victim, TO_CHAR );
	return;
    }

    if ( victim->desc		/* make sure desc exists first  -Thoric */
    &&   victim->desc->connected == CON_EDITING 
    &&   get_trust(ch) < LEVEL_GOD )
    {
	act( AT_PLAIN, "$E is currently in a writing buffer.  Please try again in a few minutes.", ch, 0, victim, TO_CHAR );
        return;
    }



    if(switched_victim)
      victim = switched_victim;
   
    act( AT_TELL, "&z&b(&BOOC&z&b)&B You tell $N '$t'", ch, argument, victim, TO_CHAR );
    position		= victim->position;
    victim->position	= POS_STANDING;
    act( AT_TELL, "&z&b(&BOOC&z&b)&B $n tells you '$t'", ch, argument, victim, TO_VICT );
    victim->position	= position;
    victim->reply	= ch;
    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf, "%s: %s (tell to) %s.",
		 IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument,
		 IS_NPC( victim ) ? victim->short_descr : victim->name );
	append_to_file( LOG_FILE, buf );
    }
    mprog_speech_trigger( argument, ch );
    return;
}



void do_reply( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *victim;
    int position;

    REMOVE_BIT( ch->deaf, CHANNEL_TELLS );
    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
    {
	send_to_char( "You can't do that here.\n\r", ch );
	return;
    }

    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_SILENCE) )
    {
	send_to_char( "Your message didn't get through.\n\r", ch );
	return;
    }

    if ( ( victim = ch->reply ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( !IS_NPC( victim ) && ( victim->switched )
	&& can_see( ch, victim ) && ( get_trust( ch ) > LEVEL_AVATAR ) )
    {
      send_to_char( "That player is switched.\n\r", ch );
      return;
    }
   else if ( !IS_NPC( victim ) && ( !victim->desc ) )
    {
      send_to_char( "That player is link-dead.\n\r", ch );
      return;
    }

    if ( !IS_NPC (victim) && ( IS_SET (victim->act, PLR_AFK ) ) )
      {
      send_to_char( "That player is afk.\n\r", ch );
      return;
      }

    if ( IS_SET( victim->deaf, CHANNEL_TELLS ) 
    && ( !IS_IMMORTAL( ch ) || ( get_trust( ch ) < get_trust( victim ) ) ) )
    {
      act( AT_PLAIN, "$E has $S tells turned off.", ch, NULL, victim,
	TO_CHAR );
      return;
    }

    if ( ( !IS_IMMORTAL(ch) && !IS_AWAKE(victim) )
    || ( !IS_NPC(victim) && IS_SET( victim->in_room->room_flags, ROOM_SILENCE ) ) )
    {
    act( AT_PLAIN, "$E can't hear you.", ch, 0, victim, TO_CHAR );
	return;
    }


    act( AT_TELL, "&z&b(&BOOC&z&b) &BYou tell $N '$t'", ch, argument, victim, TO_CHAR );
    position		= victim->position;
    victim->position	= POS_STANDING;
    {
	    act( AT_TELL, "&z&b(&BOOC&z&b)&B $n tells you '$t'", ch, argument, victim, TO_VICT );
    }
    victim->position	= position;
    victim->reply	= ch;
    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf, "%s: %s (reply to) %s.",
		 IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument,
		 IS_NPC( victim ) ? victim->short_descr : victim->name );
	append_to_file( LOG_FILE, buf );
    }

    return;
}



void do_emote( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char *plast;
    int actflags;

    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_NO_EMOTE) )
    {
	send_to_char( "&C&cYou can't show your emotions.\n\r", ch );
	return;
    }

    if ( argument[0] == '\0' )
    {
	send_to_char( "&C&cEmote what?\n\r", ch );
	return;
    }

    actflags = ch->act;
    if ( IS_NPC( ch ) ) REMOVE_BIT( ch->act, ACT_SECRETIVE );
    for ( plast = argument; *plast != '\0'; plast++ )
	;

    strcpy( buf, argument );
    if ( isalpha(plast[-1]) )
	strcat( buf, "." );

    MOBtrigger = FALSE;
    act( AT_ACTION, "&C&c$n $T", ch, NULL, buf, TO_ROOM );
    MOBtrigger = FALSE;
    act( AT_ACTION, "&C&c$n $T", ch, NULL, buf, TO_CHAR );
    ch->act = actflags;
    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf, "%s %s (emote)", IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument );
	append_to_file( LOG_FILE, buf );
    }
    return;
}


void do_bug( CHAR_DATA *ch, char *argument )
{
    append_file( ch, BUG_FILE, argument );
    send_to_char( "Ok.  Thanks.\n\r", ch );
    return;
}


void do_ide( CHAR_DATA *ch, char *argument )
{
    send_to_char("If you want to send an idea, type 'idea <message>'.\n\r", ch);
    send_to_char("If you want to identify an object and have the identify spell,\n\r", ch);
    send_to_char("Type 'cast identify <object>'.\n\r", ch);
    return;
}

void do_idea( CHAR_DATA *ch, char *argument )
{
    append_file( ch, IDEA_FILE, argument );
    send_to_char( "Ok.  Thanks.\n\r", ch );
    return;
}



void do_typo( CHAR_DATA *ch, char *argument )
{
    append_file( ch, TYPO_FILE, argument );
    send_to_char( "Ok.  Thanks.\n\r", ch );
    return;
}



void do_rent( CHAR_DATA *ch, char *argument )
{
    set_char_color( AT_WHITE, ch );
    send_to_char( "There is no rent here.  Just save and quit.\n\r", ch );
    return;
}



void do_qui( CHAR_DATA *ch, char *argument )
{
    set_char_color( AT_RED, ch );
    send_to_char( "If you want to QUIT, you have to spell it out.\n\r", ch );
    return;
}

void do_quit( CHAR_DATA *ch, char *argument )
{
    int x, y;
    int level;

    if ( IS_NPC(ch) )
    {
        if( IS_SET( ch->act, ACT_POLYMORPHED ) )
        {
           send_to_char( "Revert first.\n\r", ch );
           return;
        }
        if( ch->desc )
        {
           send_to_char( "Not while a mob.\n\r", ch );
           return;
        }
	return;
    }
    if ( ch->position == POS_FIGHTING )
    {
	set_char_color( AT_RED, ch );
	send_to_char( "No way! You are fighting.\n\r", ch );
	return;
    }

    if ( ch->position  < POS_STUNNED  )
    {
	set_char_color( AT_BLOOD, ch );
	send_to_char( "You're not DEAD yet.\n\r", ch );
	return;
    }

    if ( auction->item != NULL && ((ch == auction->buyer) || (ch == auction->seller) ) )
    {
	send_to_char("Wait until you have bought/sold the item on auction.\n\r", ch);
	return;
    }
    
    if ( !IS_IMMORTAL(ch) && ch->in_room && !IS_SET( ch->in_room->room_flags , ROOM_HOTEL ) && !NOT_AUTHED(ch) )
    {
	send_to_char("You may not quit here.\n\r", ch);
	send_to_char("You will have to find a safer resting place such as a hotel...\n\r", ch);
	send_to_char("Maybe you could HAIL a speeder.\n\r", ch);
	return;
    }
    
    quitmsg(ch);
    set_char_color( AT_WHITE, ch );
    send_to_char( "You retire to your bedchambers. When you come to, things are not as they were.\n\r\n\r", ch );
    act( AT_SAY, "A strange voice says, 'We await your return, $n...'", ch, NULL, NULL, TO_CHAR );
    act( AT_BYE, "$n has left the game.", ch, NULL, NULL, TO_ROOM );
    sprintf( log_buf, "%s has quit.", ch->name );
    quitting_char = ch;
    save_char_obj( ch );
    save_home(ch);
    saving_char = NULL;

    level = get_trust(ch);
    if( ch->desc && ch->desc->account )
    {
       ch->pcdata->account = NULL;
       ch->desc->connected = CON_ACCOUNT_PAGE;
       ch->desc->character = NULL;
       ch->desc->original  = NULL;
       splash_account_page( ch->desc );    
    }
    else
    {
       if( ch->pcdata->account )
          free_account(ch->pcdata->account);
    }

    /*
     * After extract_char the ch is no longer valid!
     */
    if( ch->desc )
       ch->desc = NULL;

    extract_char( ch, TRUE );
    for ( x = 0; x < MAX_WEAR; x++ )
	for ( y = 0; y < MAX_LAYERS; y++ )
	    save_equipment[x][y] = NULL;

    /* don't show who's logging off to leaving player */
    log_string_plus( log_buf, LOG_COMM, level );
    return;
}


void send_rip_screen( CHAR_DATA *ch )
{
    FILE *rpfile;
    int num=0;
    char BUFF[MAX_STRING_LENGTH*2];

    if ((rpfile = fopen(RIPSCREEN_FILE,"r")) !=NULL) {
      while ((BUFF[num]=fgetc(rpfile)) != EOF)
	 num++;
      fclose(rpfile);
      BUFF[num] = 0;
      write_to_buffer(ch->desc,BUFF,num);
    }
}

void send_rip_title( CHAR_DATA *ch )
{
    FILE *rpfile;
    int num=0;
    char BUFF[MAX_STRING_LENGTH*2];

    if ((rpfile = fopen(RIPTITLE_FILE,"r")) !=NULL) {
      while ((BUFF[num]=fgetc(rpfile)) != EOF)
	 num++;
      fclose(rpfile);
      BUFF[num] = 0;
      write_to_buffer(ch->desc,BUFF,num);
    }
}

void send_ansi_title( CHAR_DATA *ch )
{
    FILE *rpfile;
    int num=0;
    char BUFF[MAX_STRING_LENGTH*2];

    if ((rpfile = fopen(ANSITITLE_FILE,"r")) !=NULL) {
      while ((BUFF[num]=fgetc(rpfile)) != EOF)
	 num++;
      fclose(rpfile);
      BUFF[num] = 0;
      write_to_buffer(ch->desc,BUFF,num);
    }
}

void send_ascii_title( CHAR_DATA *ch )
{
    FILE *rpfile;
    int num=0;
    char BUFF[MAX_STRING_LENGTH];

    if ((rpfile = fopen(ASCTITLE_FILE,"r")) !=NULL) {
      while ((BUFF[num]=fgetc(rpfile)) != EOF)
	 num++;
      fclose(rpfile);
      BUFF[num] = 0;
      write_to_buffer(ch->desc,BUFF,num);
    }
}

void do_ansi( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "ANSI ON or OFF?\n\r", ch );
	return;
    }
    if ( (strcmp(arg,"on")==0) || (strcmp(arg,"ON") == 0) ) {
	SET_BIT(ch->act, PLR_ANSI);
	set_char_color( AT_WHITE + AT_BLINK, ch);
	send_to_char( "ANSI ON!!!\n\r", ch);
        update_account_config( ch );
	return;
    }

    if ( (strcmp(arg,"off")==0) || (strcmp(arg,"OFF") == 0) ) {
	REMOVE_BIT(ch->act, PLR_ANSI);
	send_to_char( "Okay... ANSI support is now off\n\r", ch );
        update_account_config( ch );
	return;
    }
}

void do_sound( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "SOUND ON or OFF?\n\r", ch );
	return;
    }
    if ( (strcmp(arg,"on")==0) || (strcmp(arg,"ON") == 0) ) {
	SET_BIT(ch->act,PLR_SOUND);
	set_char_color( AT_WHITE + AT_BLINK, ch);
	send_to_char( "SOUND ON!!!\n\r", ch);
	send_to_char( "!!SOUND(hopeknow.wav P=100 V=100)", ch);
        update_account_config( ch );
	return;
    }

    if ( (strcmp(arg,"off")==0) || (strcmp(arg,"OFF") == 0) ) {
	REMOVE_BIT(ch->act,PLR_SOUND);
	send_to_char( "Okay... SOUND support is now off\n\r", ch );
        update_account_config( ch );
	return;
    }
}

void do_save( CHAR_DATA *ch, char *argument )
{
    int x; 

    if ( IS_NPC(ch) && IS_SET(ch->act, ACT_POLYMORPHED))
    { 
      send_to_char("You can't save while polymorphed.\n\r", ch);
      return;
    }

    if ( IS_NPC(ch) )
	return;

    /* Miniature fixchar by Lajos */
    for( x = 0; x < 32; x++ )
    {
       if( IS_SET( race_table[ch->race]->affected, (1 << x) ) )
           SET_BIT( ch->affected_by, (1 << x ) );
       if( IS_SET( race_table[ch->race]->resist,   (1 << x ) ) )
           SET_BIT( ch->resistant, (1 << x) ); 
       if( IS_SET( race_table[ch->race]->suscept,  (1 << x) ) )
           SET_BIT( ch->susceptible, (1 << x) );
       if( IS_SET( race_table[ch->race]->immune,   (1 << x) ) )
           SET_BIT( ch->immune, (1 << x) );
    }

    /* Old method, doesn't appear to work anymore. 
     * -Lajos
    if ( !IS_SET( ch->affected_by, race_table[ch->race]->affected ) )
	SET_BIT( ch->affected_by, race_table[ch->race]->affected );
    if ( !IS_SET( ch->resistant, race_table[ch->race]->resist ) )
	SET_BIT( ch->resistant, race_table[ch->race]->resist );
    if ( !IS_SET( ch->susceptible, race_table[ch->race]->suscept ) )
	SET_BIT( ch->susceptible, race_table[ch->race]->suscept );	   
    if ( !IS_SET( ch->immune, race_table[ch->race]->immune )) 
        SET_BIT( ch->immune, race_table[ch->race]->immune );
     */

    if ( NOT_AUTHED(ch) )
    { 
      send_to_char("You cannot save until you have been authorized by a player or an immortal!\n\r", ch);
      return;
    }

    save_char_obj( ch );
    save_home (ch );
    saving_char = NULL;
    send_to_char( "You are saved.\n\r", ch );
    return;
}

/*
 * Something from original DikuMUD that Merc yanked out.
 * Used to prevent following loops, which can cause problems if people
 * follow in a loop through an exit leading back into the same room
 * (Which exists in many maze areas)			-Thoric
 */
bool circle_follow( CHAR_DATA *ch, CHAR_DATA *victim )
{
    CHAR_DATA *tmp;

    for ( tmp = victim; tmp; tmp = tmp->master )
	if ( tmp == ch )
	  return TRUE;
    return FALSE;
}


void do_follow( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Follow whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( IS_AFFECTED(ch, AFF_CHARM) && ch->master )
    {
	act( AT_PLAIN, "But you'd rather follow $N!", ch, NULL, ch->master, TO_CHAR );
	return;
    }

    if ( victim == ch )
    {
	if ( !ch->master )
	{
	    send_to_char( "You already follow yourself.\n\r", ch );
	    return;
	}
	stop_follower( ch );
	return;
    }

    if ( circle_follow( ch, victim ) )
    {
	send_to_char( "Following in loops is not allowed... sorry.\n\r", ch );
	return;
    }

    if ( ch->master )
	stop_follower( ch );

    add_follower( ch, victim );
    return;
}



void add_follower( CHAR_DATA *ch, CHAR_DATA *master )
{
    if ( ch->master )
    {
	bug( "Add_follower: non-null master.", 0 );
	return;
    }

    ch->master        = master;
    ch->leader        = NULL;
    if( IS_NPC(ch) && IS_AFFECTED(ch, AFF_CHARM ) )
       master->mob_followers++;
    if ( can_see( master, ch ) )
    act( AT_ACTION, "$n now follows you.", ch, NULL, master, TO_VICT );

    act( AT_ACTION, "You now follow $N.",  ch, NULL, master, TO_CHAR );

    return;
}



void stop_follower( CHAR_DATA *ch )
{
    if ( !ch->master )
    {
	bug( "Stop_follower: null master.", 0 );
	return;
    }

    if ( IS_AFFECTED(ch, AFF_CHARM) )
    {
        if( IS_NPC(ch) )
           ch->master->mob_followers--;
	REMOVE_BIT( ch->affected_by, AFF_CHARM );
	affect_strip( ch, gsn_charm_person );
    }
    
    if ( can_see( ch->master, ch ) )
    act( AT_ACTION, "$n stops following you.",     ch, NULL, ch->master, TO_VICT    );
    act( AT_ACTION, "You stop following $N.",      ch, NULL, ch->master, TO_CHAR    );

    ch->master = NULL;
    ch->leader = NULL;
    return;
}



void die_follower( CHAR_DATA *ch )
{
    CHAR_DATA *fch;

    if ( ch->master )
	stop_follower( ch );

    ch->leader = NULL;

    for ( fch = first_char; fch; fch = fch->next )
    {
	if ( fch->master == ch )
	    stop_follower( fch );
	if ( fch->leader == ch )
	    fch->leader = fch;
    }
    return;
}



void do_order( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char argbuf[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CHAR_DATA *och;
    CHAR_DATA *och_next;
    bool found;
    bool fAll;

    strcpy( argbuf, argument );
    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' || argument[0] == '\0' )
    {
	send_to_char( "Order whom to do what?\n\r", ch );
	return;
    }

    if ( IS_AFFECTED( ch, AFF_CHARM ) )
    {
	send_to_char( "You feel like taking, not giving, orders.\n\r", ch );
	return;
    }

    if ( !str_prefix(argument, "mp" ) )
    {
	send_to_char( "Oh, I get it...wise guy, eh?\n\r", ch);
	return;
    }

    if ( !str_cmp( arg, "all" ) )
    {
	fAll   = TRUE;
	victim = NULL;
    }
    else
    {
	fAll   = FALSE;
	if ( ( victim = get_char_room( ch, arg ) ) == NULL )
	{
	    send_to_char( "They aren't here.\n\r", ch );
	    return;
	}

	if ( victim == ch )
	{
	    send_to_char( "Aye aye, right away!\n\r", ch );
	    return;
	}

	if ( !IS_AFFECTED(victim, AFF_CHARM) || victim->master != ch )
	{
	    send_to_char( "Do it yourself!\n\r", ch );
	    return;
	}
    }

    found = FALSE;
    /* The original method is broken -- with snipe it had the possibility to endlessly give the order to the same mob
     * as a fix last person and goes backward instead 
     * -Lajos
     
    for ( och = ch->in_room->first_person; och; och = och_next )
    {
 	och_next = och->next_in_room;
     */
    for( och = ch->in_room->last_person; och; och = och_next )
    {
        och_next = och->prev_in_room;
      	if ( IS_AFFECTED(och, AFF_CHARM)
	&&   och->master == ch
	&& ( fAll || och == victim ) )
	{
	    found = TRUE;
	act( AT_ACTION, "$n orders you to '$t'.", ch, argument, och, TO_VICT );
	    interpret( och, argument );
	}
    }
    

    if ( found )
    {
//        sprintf( log_buf, "%s: order %s.", ch->name, argbuf );
//        log_string_plus( log_buf, LOG_NORMAL, ch->top_level );
 	send_to_char( "Ok.\n\r", ch );
        WAIT_STATE( ch, 12 );
    }
    else
	send_to_char( "You have no followers here.\n\r", ch );
    return;
}

/*
char *itoa(int foo)
{
  static char bar[256];

  sprintf(bar,"%d",foo);
  return(bar);

}
*/

void do_group( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	CHAR_DATA *gch;
	CHAR_DATA *leader;

	leader = ch->leader ? ch->leader : ch;
	set_char_color( AT_GREEN, ch );
	ch_printf( ch, "%s's group:\n\r", PERS(leader, ch) );

	for ( gch = first_char; gch; gch = gch->next )
	{
	    if ( is_same_group( gch, ch ) )
	    {
		set_char_color( AT_DGREEN, ch );
		  ch_printf( ch,
		    "[%2d %s] %-16s %4d/%4d hp %4d/%4d mv\n\r",
		    gch->top_level,
		    IS_NPC(gch) ? "Mob" : race_table[gch->race]->name,
		    capitalize( PERS(gch, ch) ),
		    gch->hit,   
		    gch->max_hit,
		    gch->move,  
		    gch->max_move   );
	    }
	}
	return;
    }

    if ( !strcmp( arg, "disband" ))
    {
	CHAR_DATA *gch;
	int count = 0;

	if ( ch->leader || ch->master )
	{
	    send_to_char( "You cannot disband a group if you're following someone.\n\r", ch );
	    return;
	}
	
	for ( gch = first_char; gch; gch = gch->next )
	{
	    if ( is_same_group( ch, gch )
	    && ( ch != gch ) )
	    {
		gch->leader = NULL;
		gch->master = NULL;
		count++;
		send_to_char( "Your group is disbanded.\n\r", gch );
	    }
	}

	if ( count == 0 )
	   send_to_char( "You have no group members to disband.\n\r", ch );
	else
	   send_to_char( "You disband your group.\n\r", ch );
	
    return;
    }

    if ( !strcmp( arg, "all" ) )
    {
	CHAR_DATA *rch;
	int count = 0;

        for ( rch = ch->in_room->first_person; rch; rch = rch->next_in_room )
	{
           if ( ch != rch
	   &&   rch->master == ch
	   &&   !ch->master
	   &&   !ch->leader
    	   &&   !is_same_group( rch, ch )
	      )
	   {
		rch->leader = ch;
		count++;
	   }
	}
	
	if ( count == 0 )
	  send_to_char( "You have no eligible group members.\n\r", ch );
	else
	{
     	   act( AT_ACTION, "$n groups $s followers.", ch, NULL, victim, TO_ROOM );
	   send_to_char( "You group your followers.\n\r", ch );
	}
        return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( ch->master || ( ch->leader && ch->leader != ch ) )
    {
	send_to_char( "But you are following someone else!\n\r", ch );
	return;
    }

    if ( victim->master != ch && ch != victim )
    {
    act( AT_PLAIN, "$N isn't following you.", ch, NULL, victim, TO_CHAR );
	return;
    }

    if ( is_same_group( victim, ch ) && ch != victim )
    {
	victim->leader = NULL;
        act( AT_ACTION, "$n removes $N from $s group.",   ch, NULL, victim, TO_NOTVICT );
        act( AT_ACTION, "$n removes you from $s group.",  ch, NULL, victim, TO_VICT    );
        act( AT_ACTION, "You remove $N from your group.", ch, NULL, victim, TO_CHAR    );
	return;
    }

    victim->leader = ch;
    act( AT_ACTION, "$N joins $n's group.", ch, NULL, victim, TO_NOTVICT );
    act( AT_ACTION, "You join $n's group.", ch, NULL, victim, TO_VICT    );
    act( AT_ACTION, "$N joins your group.", ch, NULL, victim, TO_CHAR    );
    return;
}



/*
 * 'Split' originally by Gnort, God of Chaos.
 */
void do_split( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *gch;
    int members;
    int amount;
    int share;
    int extra;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Split how much?\n\r", ch );
	return;
    }

    amount = atoi( arg );

    if ( amount < 0 )
    {
	send_to_char( "Your group wouldn't like that.\n\r", ch );
	return;
    }

    if ( amount == 0 )
    {
	send_to_char( "You hand out zero credits, but no one notices.\n\r", ch );
	return;
    }

    if ( ch->gold < amount )
    {
	send_to_char( "You don't have that many credits.\n\r", ch );
	return;
    }

    members = 0;
    for ( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
    {
	if ( is_same_group( gch, ch ) )
	    members++;
    }

    
    if (( IS_SET(ch->act, PLR_AUTOGOLD)) && (members < 2))
        return;

    if ( members < 2 )
    {
	send_to_char( "Just keep it all.\n\r", ch );
	return;
    }

    share = amount / members;
    extra = amount % members;

    if ( share == 0 )
    {
	send_to_char( "Don't even bother, cheapskate.\n\r", ch );
	return;
    }

    ch->gold -= amount;
    ch->gold += share + extra;

    set_char_color( AT_GOLD, ch );
    ch_printf( ch,
	"You split %d credits.  Your share is %d credits.\n\r",
	amount, share + extra );

    sprintf( buf, "$n splits %d credits.  Your share is %d credits.",
	amount, share );

    for ( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
    {
	if ( gch != ch && is_same_group( gch, ch ) )
	{
	    act( AT_GOLD, buf, ch, NULL, gch, TO_VICT );
	    gch->gold += share;
	}
    }
    return;
}

void do_gtell( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *gch;

    if ( argument[0] == '\0' )
    {
	send_to_char( "Tell your group what?\n\r", ch );
	return;
    }

    /*
     * Note use of send_to_char, so gtell works on sleepers.
     */
    argument = drunk_speech(argument, ch);
    for ( gch = first_char; gch; gch = gch->next )
    {
	if ( is_same_group( gch, ch ) )
	{
	    set_char_color( AT_GTELL, gch );
	    /* Groups unscrambled regardless of clan language.  Other languages
		   still garble though. -- Altrag */
	    if ( knows_language( gch, ch->speaking, gch )
	    ||  (IS_NPC(ch) && !ch->speaking) )
		ch_printf( gch, "%s tells the group, '%s'.\n\r", ch->name, argument );
	    else
		ch_printf( gch, "%s tells the group, '%s'.\n\r", ch->name, scramble(argument, ch->speaking) );
	}
    }
    return;
}


/*
 * It is very important that this be an equivalence relation:
 * (1) A ~ A
 * (2) if A ~ B then B ~ A
 * (3) if A ~ B  and B ~ C, then A ~ C
 */
bool is_same_group( CHAR_DATA *ach, CHAR_DATA *bch )
{
    if ( ach->leader ) ach = ach->leader;
    if ( bch->leader ) bch = bch->leader;
    return ach == bch;
}

/*
 * this function sends raw argument over the AUCTION: channel
 * I am not too sure if this method is right..
 */

void talk_auction (char *argument)
{
    DESCRIPTOR_DATA *d;
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *original;

    sprintf (buf,"Auction: %s", argument); /* last %s to reset color */

    for (d = first_descriptor; d; d = d->next)
    {
        original = d->original ? d->original : d->character; /* if switched */
        if ( (d->connected == CON_PLAYING || d->connected == CON_EDITING || d->connected == CON_SELF_DESTRUCT || d->connected == CON_CRAFTING )
        && !IS_SET(original->deaf,CHANNEL_AUCTION) 
        && !IS_SET(original->in_room->room_flags, ROOM_SILENCE) && !NOT_AUTHED(original))
            act( AT_GOSSIP, buf, original, NULL, NULL, TO_CHAR );
    }
}

/*
 * Language support functions. -- Altrag
 * 07/01/96
 */
bool knows_language( CHAR_DATA *ch, int language, CHAR_DATA *cch )
{
	sh_int sn;

	if ( IS_NPC(ch) )
		return TRUE;
	if ( !IS_NPC(ch) && IS_IMMORTAL(ch) )
		return TRUE;
	if ( IS_NPC(ch) && !ch->speaks ) /* No langs = knows all for npcs */
		return TRUE;
	if ( IS_NPC(ch) && IS_SET(ch->speaks, (language & ~LANG_CLAN)) )
		return TRUE;
	if ( IS_SET(language, LANG_BASIC) )
		return TRUE;
	if ( language & LANG_CLAN )
	{
		/* Clan = common for mobs.. snicker.. -- Altrag */
		if ( IS_NPC(ch) || IS_NPC(cch) )
			return TRUE;
		if ( ch->pcdata->clan == cch->pcdata->clan &&
			 ch->pcdata->clan != NULL )
			return TRUE;
	}
	if ( !IS_NPC( ch ) )
	{
	    int lang;
	    
		/* Racial languages for PCs */
	    for ( lang = 0; lang_array[lang] != LANG_UNKNOWN; lang++ )
/*	      if ( IS_SET(language, lang_array[lang]) &&
	      	   IS_SET(ch->speaks, lang_array[lang]) )
 */           
              if( IS_SET( language, lang_array[lang] ) )
	      {
		  if ( (sn = skill_lookup(lang_names[lang])) != -1
		  &&    get_skill_percent(ch, sn) >= 60 )
		    return TRUE;
	      }
	}
	return FALSE;
}

bool can_learn_lang( CHAR_DATA *ch, int language )
{
	if ( language & LANG_CLAN )
		return FALSE;
	if ( IS_NPC(ch) || IS_IMMORTAL(ch) )
		return FALSE;
	if ( ch->speaks & language )
	{
		int lang;
		
		for ( lang = 0; lang_array[lang] != LANG_UNKNOWN; lang++ )
			if ( language & lang_array[lang] )
			{
				int sn;
				
				if ( !(VALID_LANGS & lang_array[lang]) )
					return FALSE;
				if ( ( sn = skill_lookup( lang_names[lang] ) ) < 0 )
				{
					bug( "Can_learn_lang: valid language without sn: %d", lang );
					continue;
				}
				if ( ch->pcdata->learned[sn] >= 99 )
					return FALSE;
			}
	}
	if ( VALID_LANGS & language )
		return TRUE;
	return FALSE;
}

int const lang_array[] = { LANG_BASIC, LANG_SHRIIWOOK, LANG_TWI_LEK, LANG_RODIAN,
						   LANG_HUTTESE, LANG_MON_CALAMARI, LANG_NOGHRI, LANG_EWOK,
						   LANG_ITHORIAN, LANG_GOTAL, LANG_DEVARONIAN,
						   LANG_DROID, LANG_SPIRITUAL, LANG_MAGICAL,
						   LANG_GAMORREAN, LANG_UGNAUGHT, LANG_GUNGAN, LANG_JAWA,
						   LANG_CLAN, LANG_ADARIAN, LANG_RADIO_WAVES, LANG_DEFEL,
						   LANG_TRANDO, LANG_CHADRA_FAN, LANG_QUARREN, 
						   LANG_DUINUOGWUIN, 
LANG_BINARY, LANG_BITH, LANG_DUG, 
LANG_SULLUSTAN, LANG_BOTHAN, LANG_GAND, LANG_UNKNOWN };
/* Note: does not count racial language.  This is intentional (for now). */
int countlangs( int languages )
{
	int numlangs = 0;
	int looper;

	for ( looper = 0; lang_array[looper] != LANG_UNKNOWN; looper++ )
	{
		if ( lang_array[looper] == LANG_CLAN )
			continue;
		if ( languages & lang_array[looper] )
			numlangs++;
	}
	return numlangs;
}

char * const lang_names[] = { "basic", "shyriiwook", "twilek", "rodian", "huttese",
							 "mon calamari", "noghri", "ewok", "ithorian",
							 "gotal", "devaronian", "droid", "spiritual",
							 "magical", "gamorrean", "gentan", "gungan",
							 "jawa", "clan", "adarian", "radio_waves", "defel", 
							 "trando", 
"chadra-fan", "quarren", "duinuogwuin", "binary",  "bith", "dug", "sullustan", "bothan", "gand"  };

int find_lang( int lang )
{
     int language; 
     bool foundlang = FALSE;

     for( language = 0; lang_array[language] != LANG_UNKNOWN; language++ )
     {
       if(lang_array[language] == lang )
       {
         foundlang = TRUE;
         break;
       }
     }
     if( foundlang )
         return language;
     return -1;
}


void do_speak( CHAR_DATA *ch, char *argument )
{
	int langs;
	char arg[MAX_INPUT_LENGTH];
	
	argument = one_argument(argument, arg );
	
	if ( !str_cmp( arg, "all" ) && IS_IMMORTAL( ch ) )
	{
		set_char_color( AT_SAY, ch );
		ch->speaking = ~LANG_CLAN;
		send_to_char( "Now speaking all languages.\n\r", ch );
		return;
	}
	if ( !str_prefix( arg, "basic" ) && ch->race == RACE_WOOKIEE )
	{
		set_char_color( AT_SAY, ch );
		send_to_char( "Wookiees cannot speak basic even though some can understand it.\n\r", ch );
		return;
	}
	if ( !str_prefix( arg, "twilek" ) && ch->race != RACE_TWI_LEK )
	{
		set_char_color( AT_SAY, ch );
		send_to_char( "To speak the Twi'lek language requires body parts that you don't have.\n\r", ch );
		return;
	}
	if ( !str_prefix( arg, "binary" ) && !IS_DROID(ch) )
	{
		set_char_color( AT_SAY, ch );
		send_to_char( "Only droids may speak binary, although others may understand it.\n\r", ch );
		return;
	}
	for ( langs = 0; lang_array[langs] != LANG_UNKNOWN; langs++ )
		if ( !str_prefix( arg, lang_names[langs] ) )
			if ( knows_language( ch, lang_array[langs], ch ) )
			{
				if ( lang_array[langs] == LANG_CLAN 
                                && (IS_NPC(ch) || !ch->pcdata->clan
                                || !IS_IMMORTAL(ch) ) )
					continue;
				ch->speaking = lang_array[langs];
				set_char_color( AT_SAY, ch );
				ch_printf( ch, "You now speak %s.\n\r", lang_names[langs] );
				return;
			}
	set_char_color( AT_SAY, ch );
	send_to_char( "You do not know that language.\n\r", ch );
}

void do_languages( CHAR_DATA *ch, char *argument )
{
	char arg[MAX_INPUT_LENGTH];
	int lang;
        int sn;
        	
	argument = one_argument( argument, arg );
	if ( arg[0] != '\0' && !str_prefix( arg, "learn" ) &&
		!IS_IMMORTAL(ch) && !IS_NPC(ch) )
	{
		CHAR_DATA *sch;
		char arg2[MAX_INPUT_LENGTH];
		int prct;
		
		argument = one_argument( argument, arg2 );
		if ( arg2[0] == '\0' )
		{
			send_to_char( "Learn which language?\n\r", ch );
			return;
		}
		for ( lang = 0; lang_array[lang] != LANG_UNKNOWN; lang++ )
		{
			if ( lang_array[lang] == LANG_CLAN )
				continue;
			if ( !str_prefix( arg2, lang_names[lang] ) )
				break;
		}
		if ( lang_array[lang] == LANG_UNKNOWN )
		{
			send_to_char( "That is not a language.\n\r", ch );
			return;
		}
		if ( !(VALID_LANGS & lang_array[lang]) )
		{
			send_to_char( "You may not learn that language.\n\r", ch );
			return;
		}
		if ( ( sn = skill_lookup( lang_names[lang] ) ) < 0 )
		{
			send_to_char( "That is not a language.\n\r", ch );
			return;
		}
		for ( sch = ch->in_room->first_person; sch; sch = sch->next )
			if ( IS_NPC(sch) && IS_SET(sch->act, ACT_SCHOLAR) &&
					knows_language( sch, ch->speaking, ch ) &&
					knows_language( sch, lang_array[lang], sch ) &&
					(!sch->speaking || knows_language( ch, sch->speaking, sch )) )
				break;
		if ( !sch )
		{
			send_to_char( "There is no one who can teach that language here.\n\r", ch );
			return;
		}
                if ( ch->gold < 10 )
		{
			send_to_char( "language lessons cost 10 credits... you don't have enough.\n\r", ch );
			return;
		}
                if( ch->pcdata->learned[sn] >= 99 )
                {
                        act( AT_PLAIN, "You already speak perfect $t.", ch, lang_names[lang], NULL, TO_CHAR );
                        return;
                }
                ch->gold -= 10;
		/* Max 12% (5 + 4 + 3) at 24+ int and 21+ wis. -- Altrag */
		prct = 5 + (get_curr_int(ch) / 6) + (get_curr_wis(ch) / 7);
		ch->pcdata->learned[sn] += prct;
		ch->pcdata->learned[sn] = UMIN(ch->pcdata->learned[sn], 99);
		SET_BIT( ch->speaks, lang_array[lang] );
		if ( ch->pcdata->learned[sn] == prct )
			act( AT_PLAIN, "You begin lessons in $t.", ch, lang_names[lang],
				 NULL, TO_CHAR );
		else if ( ch->pcdata->learned[sn] < 60 )
			act( AT_PLAIN, "You continue lessons in $t.", ch, lang_names[lang],
				 NULL, TO_CHAR );
		else if ( ch->pcdata->learned[sn] < 60 + prct )
			act( AT_PLAIN, "You feel you can start communicating in $t.", ch,
				 lang_names[lang], NULL, TO_CHAR );
		else if ( ch->pcdata->learned[sn] < 99 )
			act( AT_PLAIN, "You become more fluent in $t.", ch,
				 lang_names[lang], NULL, TO_CHAR );
		else
			act( AT_PLAIN, "You now speak perfect $t.", ch, lang_names[lang],
				 NULL, TO_CHAR );
		return;
	}
	for ( lang = 0; lang_array[lang] != LANG_UNKNOWN; lang++ )
		{
		       if ( !(VALID_LANGS & lang_array[lang]) )
                                continue;		
			if ( ch->speaking & lang_array[lang] ||
				(IS_NPC(ch) && !ch->speaking) )
				set_char_color( AT_RED, ch );
			else
				set_char_color( AT_SAY, ch );
	                sn = skill_lookup( lang_names[lang] );
		        ch_printf( ch , "(%3d) ", get_skill_percent(ch, sn) );
		        send_to_char( lang_names[lang], ch );
			send_to_char( "\n\r", ch );			
		}
	send_to_char( "\n\r", ch );
	return;
}

void do_rebeep( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *victim;
    int position;


    REMOVE_BIT( ch->deaf, CHANNEL_TELLS );
    if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
    {
	send_to_char( "You can't do that here.\n\r", ch );
	return;
    }

    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_SILENCE) )
    {
	send_to_char( "Your message didn't get through.\n\r", ch );
	return;
    }

    if ( ( victim = ch->reply ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( !IS_NPC( victim ) && ( victim->switched )
	&& can_see( ch, victim ) && ( get_trust( ch ) > LEVEL_AVATAR ) )
    {
      send_to_char( "That player is switched.\n\r", ch );
      return;
    }
   else if ( !IS_NPC( victim ) && ( !victim->desc ) )
    {
      send_to_char( "That player is link-dead.\n\r", ch );
      return;
    }

    if ( !IS_NPC (victim) && ( IS_SET (victim->act, PLR_AFK ) ) )
      {
      send_to_char( "That player is afk.\n\r", ch );
      return;
      }

    if ( IS_SET( victim->deaf, CHANNEL_TELLS ) 
    && ( !IS_IMMORTAL( ch ) || ( get_trust( ch ) < get_trust( victim ) ) ) )
    {
      act( AT_PLAIN, "$E has $S tells turned off.", ch, NULL, victim,
	TO_CHAR );
      return;
    }

    if ( ( !IS_IMMORTAL(ch) && !IS_AWAKE(victim) )
    || ( !IS_NPC(victim) && IS_SET( victim->in_room->room_flags, ROOM_SILENCE ) ) )
    {
    act( AT_PLAIN, "$E can't hear you.", ch, 0, victim, TO_CHAR );
	return;
    }

    act( AT_WHITE, "&z&b(&BOOC&z&B)&W You Rebeep $N: $t", ch, argument, victim, TO_CHAR );
    position		= victim->position;
    victim->position	= POS_STANDING;
    if ( knows_language( victim, ch->speaking, ch ) ||
    	 (IS_NPC(ch) && !ch->speaking) )
	    act( AT_WHITE, "&z&b(&BOOC&z&b)&W $n Rebeeps: $t\a", ch, argument, victim, TO_VICT );
	else
		act( AT_TELL, "&z&b(&BOOC&z&b)&W $n Rebeeps: $t\a", ch, scramble(argument, ch->speaking), victim, TO_VICT );
    victim->position	= position;
    victim->reply	= ch;
    if ( IS_SET( ch->in_room->room_flags, ROOM_LOGSPEECH ) )
    {
	sprintf( buf, "%s: %s (rebeep to) %s.",
		 IS_NPC( ch ) ? ch->short_descr : ch->name,
		 argument,
		 IS_NPC( victim ) ? victim->short_descr : victim->name );
	append_to_file( LOG_FILE, buf );
    }

    return;
}

void trace(CHAR_DATA *ch, CHAR_DATA *victim )
{
   if( ch->in_room->area->planet != NULL)
      ch_printf(victim, "%s is on the planet %s.", ch->name, ch->in_room->area->planet->name );
   else
   {
      bool found = FALSE;
      SHIP_DATA *ship;
      SPACE_DATA *starsystem;
      PLANET_DATA *planet;
      for( ship = first_ship; ship; ship= ship->next)
      {     
         if ( (ch->in_room->vnum >= ship->firstroom) && (ch->in_room->vnum <= ship->lastroom) )
         {
            ch_printf( victim, "%s is aboard the %s.\n\r", ch->name, ship->name);
            if(ship->starsystem != NULL )
            {
               ch_printf( victim, "The vessel is in the %s system.\n\r", ship->starsystem->name);
            }
            else
            {
               if( (starsystem = starsystem_from_vnum(ship->location) ) != NULL )
               {
                  ch_printf( victim, "The vessel is docked in the %s system.\n\r", starsystem->name);
                  if( (planet = planet_from_vnum(ship->location) ) != NULL )
                  {
                      ch_printf( victim, "The vessel is docked on planet %s.\n\r", planet->name);
                  }
               }
               else
               {
                  if( (planet = planet_from_vnum(ship->location) ) != NULL )
                  {
                     ch_printf( victim, "The vessel is docked on planet %s.\n\r", planet->name);
                  }
                  else
                  {
                     ch_printf( victim, "The vessel is docked.\n\r");
                  }
               }
            }
            found = TRUE; 
            break;
         }
      }
      if(!found)
         ch_printf( victim, "They could not be traced.\n\r");      
   }
   return;
}

/* Special Channel for Actual Transmissions, by Arcturus */
void do_transmit( CHAR_DATA *ch, char *argument )
{
   char arg[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
   OBJ_DATA *comlink, *obj, *comlink2;
   bool  ch_comlink = FALSE;
   DESCRIPTOR_DATA *d;
   char sender_name[MAX_INPUT_LENGTH];
   char *lbuf;
   int language;

   float comp_reception = 0.0;
   float test_reception = 0.0;

   argument = one_argument(argument, arg);
   if( arg[0] == '\0' || argument[0] == '\0' )
   {
       send_to_char("Syntax: transmit <comlink> <transmission>\n\r", ch);
       return;
   }
   if ( ( comlink = get_obj_carry( ch, arg ) ) == NULL )
   {
	       if( ( comlink = get_obj_wear( ch, arg ) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   if( comlink->item_type != ITEM_COMLINK && comlink->item_type != ITEM_CARMOR )
   {
       send_to_char("You can't transmit with that.\n\r", ch);
       return;
   }
   if( comlink->item_type == ITEM_CARMOR )
   {
      OBJ_DATA *tmp;
      bool found = FALSE;
      if(comlink->first_content != NULL )
      {
         for ( tmp = comlink->first_content ; tmp; tmp = tmp->next_content )
         {
            if(tmp->item_type == ITEM_COMLINK)
            {
                comlink = tmp;
                found = TRUE;
                break;
            }
         }
      }
      if(!found)
      {
         send_to_char("There is no comlink in that.\n\r", ch);
         return;
      }
   }
   separate_obj(comlink);
   if ( IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) )
   {
      send_to_char( "You can't do that here.\n\r", ch );
      return;
   }
   if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_SILENCE) )
   {
       ch_printf( ch, "You can't transmit.\n\r");
       return;
   }
   REMOVE_BIT(ch->deaf, CHANNEL_TRANSMIT);
   set_char_color( AT_GOSSIP, ch );
   argument = drunk_speech( argument, ch );
   ch_printf( ch, "&w&z[&GTransmission&Y&B %s&w&z]&O:&w %s&b\n\r", com_freq(comlink), argument);

   {
     bool foundlang = FALSE;
     for( language = 0; lang_array[language] != LANG_UNKNOWN; language++ )
     {
       if(lang_array[language] == ch->speaking)
       {
         foundlang = TRUE;
         break;
       }
     }
     if( !foundlang )
     {
        if(ch->speaking == ~LANG_CLAN)
           lbuf = "all";
        else
        {
           lbuf = "unknown";
           bug("Illegal language spoken.\n\r",0);
        }
     }
     else
        lbuf = lang_names[language];
   }

   for ( d = first_descriptor; d; d = d->next )
   {
       CHAR_DATA *och;
       CHAR_DATA *vch;

       och = d->original ? d->original : d->character;
       vch = d->character;

       if ( (d->connected == CON_PLAYING || d->connected == CON_EDITING || d->connected == CON_SELF_DESTRUCT || d->connected == CON_CRAFTING )
       &&   vch != ch
       &&  !IS_SET(och->deaf, CHANNEL_TRANSMIT) )
       {
          char *sbuf = argument;
          ch_comlink = FALSE;
          test_reception = 0.0;
          comp_reception = 0.0;
          {
             if ( IS_IMMORTAL( och ) )
             {
                ch_comlink = TRUE;
                comp_reception = 1.0;
             }
             else
             {
             for ( obj = och->last_carrying; obj; obj = obj->prev_content )
             {
                if (obj->item_type == ITEM_COMLINK || obj->item_type == ITEM_CARMOR)
                {
                   if( obj->item_type == ITEM_CARMOR )
                   {
                      OBJ_DATA *tmp;
                      bool found = FALSE;
                      if(obj->first_content != NULL )
                      {
                         for ( tmp = obj->first_content ; tmp; tmp = tmp->next_content )
                         {
                            if(tmp->item_type == ITEM_COMLINK)
                            {
                               comlink2 = tmp;
                               found    = TRUE;
                               break;
                            }
                         }
                      }
                      if(found)
                      {
                        if( (test_reception = calc_reception(comlink, comlink2)) > 0 )
                        {
                           ch_comlink = TRUE;
                           if( test_reception > comp_reception )
                              comp_reception = test_reception;
                           if( comp_reception == 1.0 ) /* Perfect reception, stop looking */
                              break;
                        }
                      }
                   }
                   else
                   {
                       if( (test_reception = calc_reception(comlink, obj)) > 0 )
                       {
                          ch_comlink = TRUE;
                          if( test_reception > comp_reception )
                             comp_reception = test_reception;
                          if( comp_reception == 1.0 ) /* Perfect reception stop looking */
                             break;
                       }
                   }
                }
             }
             }
             if ( !ch_comlink )
                continue;
          }

          if( comp_reception < 0.6 )
             strcpy(sender_name, "Unidentifiable");
          else
             strcpy(sender_name, NAME( ch ) );

          if ( !knows_language( vch, ch->speaking, ch )
          && (!IS_NPC(ch) || ch->speaking != 0)  )
             sbuf = scramble(argument, ch->speaking);
          else
             sbuf = argument;
          sbuf = static_speech( sbuf, comp_reception );
          if ( IS_SET( vch->act, PLR_SHOWLANG ) && !IS_NPC(vch) && knows_language(vch, ch->speaking, ch ) )
             sprintf( buf, "&w&z[&GTransmission&Y&B %s&w&z] &z{&c%s&z} &w(%s)&O:&w $t", muffle_freq(vch, comlink, 
                      comp_reception ), sender_name, lbuf );
          else
             sprintf( buf, "&w&z[&GTransmission&Y&B %s&w&z] &z{&c%s&z}&O:&w $t", muffle_freq(vch, comlink, comp_reception),
                      sender_name );
          act( AT_GOSSIP, buf, ch, sbuf, vch, TO_VICT );
          if ( IS_AFFECTED( vch, AFF_TRACING ) && !IS_IMMORTAL(ch) && comp_reception > 0.6)
             trace(ch, vch);
       }
   }
   return;
}


/* Tuning, by Arcturus, part of code ripped from SWFotE 
 * Modified for personal use.
 */
void do_tune( CHAR_DATA *ch, char *argument )
{
   char buf[MAX_STRING_LENGTH];
   char arg[MAX_INPUT_LENGTH];
   int frequency;
   OBJ_DATA *comlink;

   argument = one_argument(argument, arg);
   if(IS_NPC(ch)) 
      return;
   if( argument[0] == '\0' || arg[0] == '\0' )
   {
      send_to_char("Usage: 'tune <obj> ###.###'.\n\r", ch);
      return;
   }
   if( (strlen(argument) != 7) || isalpha(argument[0]) || isalpha(argument[1]) || isalpha(argument[2])
     || (argument[3] != '.') || isalpha(argument[4]) || isalpha(argument[5]) || isalpha(argument[6]))
   {
     send_to_char("Usage: 'tune <obj> ###.###'.\n\r", ch);
     return;
   }
   if ( ( comlink = get_obj_carry( ch, arg ) ) == NULL )
   {
       if ( (comlink = get_obj_wear(ch, arg) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   if( comlink->item_type != ITEM_COMLINK && comlink->item_type != ITEM_CARMOR )
   {
       send_to_char("You can't tune that.\n\r", ch);
       return;
   }
   if( comlink->item_type == ITEM_CARMOR )
   {
       OBJ_DATA *obj;
       bool found = FALSE;
       if(comlink->first_content != NULL )
       {
          for ( obj = comlink->first_content ; obj; obj = obj->next_content )
          {
             if(obj->item_type == ITEM_COMLINK)
             {
                comlink = obj;
                found = TRUE;
                break;
             }
          }
       }
       if(!found)
       {
          send_to_char("There is no comlink in that.\n\r", ch);
          return;
       }
   }
   separate_obj(comlink);
   ch_printf(ch, "&wYou precisely tune your comlink, and it displays &z(&gFrequency:&G %s&z)&w.\n\r", argument);
   frequency = number_argument( argument, buf );
   frequency *= 1000;
   frequency += atoi(buf);
   comlink->value[0] = frequency;
   return;
}

/* Comlink Frequency, by Arcturus */
char *com_freq(OBJ_DATA *comlink)
{
   char buf[7];
   static char buf_new[7];
   sprintf(buf, "%3.3d.%3.3d", comlink->value[0] / 1000, comlink->value[0] % 1000 );
   strcpy(buf_new, buf);
   return buf_new;
}

/* Comlink Frequency Check, by Arcturus */
void do_frequency(CHAR_DATA *ch, char *argument )
{
   OBJ_DATA *comlink;

   if ( ( comlink = get_obj_carry( ch, argument ) ) == NULL )
   {
       if ( (comlink = get_obj_wear( ch, argument ) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   if( comlink->item_type != ITEM_COMLINK && comlink->item_type != ITEM_CARMOR )
   {
       send_to_char("You can't check the frequency on that.\n\r", ch);
       return;
   }
   if( comlink->item_type == ITEM_CARMOR )
   {
       OBJ_DATA *obj;
       bool found = FALSE;
       if(comlink->first_content != NULL )
       {
          for ( obj = comlink->first_content ; obj; obj = obj->next_content )
          {
             if(obj->item_type == ITEM_COMLINK)
             {
                comlink = obj;
                found = TRUE;
                break;
             }
          }
       }
       if(!found)
       {
          send_to_char("There is no comlink in that.\n\r", ch);
          return;
       }
   }
   separate_obj(comlink);
   ch_printf(ch, "It is set to: &z(&gFrequency:&G %s&z)&w.", com_freq(comlink) );
   return;
}

/* Calculate the reception of one comlink to another.
 * -Lajos
 */
float calc_reception( OBJ_DATA *comlink, OBJ_DATA *test_comlink )
{
   float reception = 0.0;
   int difference;
   int overlap = 0;
   float send_recep = 0.0;
   float receive_recep = 0.0;

   /* The difference is the difference of the bands of frequencies used by the comlinks. */
   difference = abs( test_comlink->value[0] - comlink->value[0] );
   if( difference != 0 )
   {
      /* If the bandwitdth on a comlink is greater than 0, we must assume its clarity must be greater
       * than 0.
       * -Lajos
       */
      if( test_comlink->value[2] >= difference )
         send_recep = (float) difference / test_comlink->value[1];
      overlap = abs( test_comlink->value[0] > comlink->value[0] ? ( test_comlink->value[0] - test_comlink->value[2] )
                                                                - ( comlink->value[0] + comlink->value[2] )
                                                                : ( comlink->value[0] - comlink->value[2] )
                                                                - ( test_comlink->value[0] - test_comlink->value[2] ) );
      /* The overlap can be incredibly huge, but its only the ones that are within an absolute value range
       * of the other comlinks bandwidth that it picks up. So its just a different difference setup.
       */
      if( comlink->value[2] >= overlap )
         receive_recep = (float) overlap / comlink->value[1];
      reception = send_recep + receive_recep < 1.0 ? send_recep + receive_recep
                                                   : 1.0;
   }
   else
      reception = 1.0;
   /* Probably should add more here in for like the range check...
    * Add more here to continue to alter the reception value.
    * -Lajos
    */
   return reception;
}

/* Show only what parts of the frequency we want to. */
char *muffle_freq( CHAR_DATA *ch, OBJ_DATA *comlink, float reception )
{
   char buf[7];
   static char buf_new[7];
   sh_int x, y, z;
   if(IS_NPC(ch))
      return "";
   if( reception != 1 )
   {
      if( IS_AFFECTED(ch, AFF_TRACING) )
         x = ((int)(comlink->value[0]%1000/100));
      else
         x = number_range(1, 10) - 1; /* 0 on number_range causes crashes sometimes */
      y = number_range( 1, 10 ) - 1;
      z = number_range( 1, 10 ) - 1;
      sprintf(buf, "%3.3d.%d%d%d", comlink->value[0]/1000, x, y, z );
   }
   else
      sprintf(buf, "%3.3d.%3.3d", comlink->value[0] / 1000, comlink->value[0] % 1000 );
   strcpy(buf_new, buf);
   return buf_new;
}


/* Screw up transmissions based on a reception value.
 * A fairly simple idea, adapted from the drunk_speech function.
 */
char *static_speech( const char *argument, float reception )
{
  const char *arg = argument;
  static char buf[MAX_INPUT_LENGTH*2];
  sh_int static_rating;
  sh_int percent;
  char *txt;

  buf[0] = '\0';

  if ( !argument )
  {
     bug( "static_speech: NULL argument", 0 );
     return "";
  }
  txt = buf;
  static_rating = reception * 10; /* The lower the rating the more gets static */
  if( static_rating == 10 ) /* If they've got a static rating of 10, its got no static */
     return (char *) argument;

  while ( *arg != '\0' )
  {
     percent = number_range(1, 10);
     if( *arg != ' ' )
     {
        if( percent > static_rating ) /* Lets fuck with them */
           *txt++ = '*';
        else
           *txt++ = *arg;
     }
     else
        *txt++ = *arg;
     arg++;
  }
  *txt++ = '\0';
  return buf;
}

/* Comlink Bandwidth Adjustment, by Arcturus */
void do_bandwidth( CHAR_DATA *ch, char *argument )
{
   char arg[MAX_INPUT_LENGTH];
   OBJ_DATA *comlink;
   int value;

   argument = one_argument(argument, arg);
   if(IS_NPC(ch))
      return;

   if( argument[0] == '\0' || arg[0] == '\0' )
   {
      send_to_char("Usage: 'bandwidth <comlink> <range>'.\n\r", ch);
      return;
   }
   if ( ( comlink = get_obj_carry( ch, arg ) ) == NULL )
   {
       if ( (comlink = get_obj_wear(ch, arg) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   if( comlink->item_type != ITEM_COMLINK && comlink->item_type != ITEM_CARMOR )
   {
       send_to_char("You can't set the bandwidth on that.\n\r", ch);
       return;
   }
   if( comlink->item_type == ITEM_CARMOR )
   {
       OBJ_DATA *obj;
       bool found = FALSE;
       if(comlink->first_content != NULL )
       {
          for ( obj = comlink->first_content ; obj; obj = obj->next_content )
          {
             if(obj->item_type == ITEM_COMLINK)
             {
                comlink = obj;
                found = TRUE;
                break;
             }
          }
       }
       if(!found)
       {
          send_to_char("There is no comlink in that.\n\r", ch);
          return;
       }
   }
   separate_obj(comlink);
   value = atoi(argument);
   if( value < 0 || value > comlink->value[1] )
   {
      ch_printf(ch, "&RThat isn't within the valid range of your comlink, (0-%d).\n\r", comlink->value[1] );
      return;
   }
   comlink->value[2] = value;
   ch_printf(ch, "&wYou precisely adjust your comlink's bandwidth, and it displays %d.\n\r", value);
   return;
}

/* A command I created so that I can send speech in a radius without being shitty or wasteful.
 * -Arcturus
 */
void transfer_speech( CHAR_DATA *ch, char *argument, ROOM_INDEX_DATA *startroom, char speech[MAX_STRING_LENGTH],
                      char lang_speech[MAX_STRING_LENGTH], int range, int channel )
{
    EXIT_DATA *pexit;
    CHAR_DATA *rch;
    CHAR_DATA *rnext;
    char *sbuf = argument;

    if ( IS_SET( startroom->room_flags, BFS_MARK ) ) /* so that rooms don't repeat. */
        return;
    if ( IS_SET( startroom->room_flags, ROOM_SILENCE ) ) /* Don't cross into silent rooms... */
        return;

    SET_BIT( startroom->room_flags , BFS_MARK );

    for ( rch = startroom->first_person ; rch ;  rch = rnext )
    {
       rnext = rch->next_in_room;
       if ( rch != ch
       &&  !IS_SET(rch->deaf, channel) )
       {
         if ( !knows_language( rch, ch->speaking, ch ) &&
            ( !IS_NPC(ch) || ch->speaking != 0)   &&
            ( IS_IC_CHANNEL(channel) ) )
            sbuf = scramble(argument, ch->speaking);
         if( IS_IC_CHANNEL( channel ) )
         {
           if( !IS_NPC( rch ) && IS_SET( rch->act, PLR_SHOWLANG ) && knows_language( rch, ch->speaking, ch ) )
              act( AT_GOSSIP, lang_speech, ch, sbuf, rch, TO_VICT );
           else
              act( AT_GOSSIP, speech, ch, sbuf, rch, TO_VICT );
         }
         else
            act( AT_GOSSIP, speech, ch, sbuf, rch, TO_VICT );
      }
    }

    for ( pexit = startroom->first_exit; pexit; pexit = pexit->next )
    { /* Exit loop */
        if ( pexit->to_room
        &&   pexit->to_room != startroom )
        { /* If its an exit that hasn't been checked... */
             if ( range > 0 ) /* if its been used, and theres a range, keep going */
                transfer_speech( ch, argument, pexit->to_room, speech, lang_speech, range - 1, channel );
        }
    }
}

/* Just like any good code that uses a BFS_MARK, we have to be able to clear it.
 * -Arcturus
 */
void clear_bfs_mark( ROOM_INDEX_DATA *firstroom, int range ) /* Clear the bfs mark within radius */
{
    EXIT_DATA *pexit;
    if ( !IS_SET( firstroom->room_flags, BFS_MARK ) ) /* so that rooms don't repeat. */
        return;
    REMOVE_BIT( firstroom->room_flags , BFS_MARK );

    for ( pexit = firstroom->first_exit; pexit; pexit = pexit->next )
    { /* Exit loop */
        if ( pexit->to_room
        &&   pexit->to_room != firstroom )
        { /* If its an exit that hasn't been checked... */
             if ( range > 0 ) /* if its been used, and theres a range, keep going */
                clear_bfs_mark( pexit->to_room, range - 1 );
        }
    }
}
