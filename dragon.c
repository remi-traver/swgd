/***************************************************************************

Star Wars Life 3.0a
Dragon Skills and other Racial Shit

For credits please see 'help credits' in game.

(c) FRPG Ltd; 2001, 2002
All rights reserved
****************************************************************************/

#include <math.h> 
#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

ch_ret  one_hit             args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );

void do_dbreath( CHAR_DATA *ch, char *argument )
{
	CHAR_DATA *victim;
    char arg1 [MAX_INPUT_LENGTH];
    int dam;
    
    if ( ch->race != RACE_DUINUOGWUIN )
    {
      send_to_char( "And how do you propose to do that?\n\r" , ch );
      return;
    }
        if ( get_age(ch) <= 40)
    {
      send_to_char( "Try as you might, you cannot disdend your inner-septum.\n\r" , ch );
      return;
    }

    argument = one_argument( argument, arg1 );

    if ( arg1[0] == '\0' )
    {
   send_to_char( "Whom shall burn?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
    {
      send_to_char( "They aren't here.\n\r", ch );
      return;
    }

    if ( victim == ch )
    {
      send_to_char( "That's pointless.\n\r", ch );
      return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
    {
      set_char_color( AT_MAGIC, ch );
      send_to_char( "This isn't a good place to do that.\n\r", ch );
      return;
    }

    if ( ch->position <= POS_SLEEPING )
    {
      send_to_char( "In your dreams or what?\n\r" , ch );
      return;
    }

    
    if ( ch->move < ( ( ch->max_move / 10 ) + 1) )
    {
      send_to_char( "You feel too tired for that.\n\r" , ch );
      return;
    }

    WAIT_STATE( ch,( skill_table[gsn_dbreath]->beats ));
    dam = (ch->hit / 2.5) ;
    dam = ( dam * ( ( number_percent() * 2 ) / 100 ) ) - ( ch->hit / 8 );
    ch->move = ch->move - ( ch->max_move / 10 );
    damage( ch, victim, dam, gsn_dbreath );
    return;
}


void do_slash( CHAR_DATA *ch, char *argument )
{
	CHAR_DATA *victim;
    char arg1 [MAX_INPUT_LENGTH];
    int dam;

    if ( ch->race != RACE_DUINUOGWUIN )
    {
      send_to_char( "And with what claws?\n\r" , ch );
      return;
    }
    
    if (get_age(ch) <= 30 )
    {
      send_to_char( "Your claws are too brittle.\n\r" , ch );
      return;
    }


    argument = one_argument( argument, arg1 );

    if ( arg1[0] == '\0' )
    {
   send_to_char( "Slash whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
    {
      send_to_char( "They aren't here.\n\r", ch );
      return;
    }

    if ( victim == ch )
    {
      send_to_char( "That's pointless.\n\r", ch );
      return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
    {
      set_char_color( AT_MAGIC, ch );
      send_to_char( "This isn't a good place to do that.\n\r", ch );
      return;
    }

    if ( ch->position <= POS_SLEEPING )
    {
      send_to_char( "In your dreams or what?\n\r" , ch );
      return;
    }

    
    if ( ch->move < ( ( ch->max_move / 30 ) + 1) )
    {
      send_to_char( "You're too tired to swing hard enough!\n\r" , ch );
      return;
    }

    WAIT_STATE( ch,( skill_table[gsn_dclaws]->beats));

    dam = ( ch->hit / 4);
    dam = ( dam * ( ( number_percent() * 2 ) / 100 ) ) - ( ch->hit / 8 );
    ch->move = ch->move - ( ch->max_move / 30 );
    damage( ch, victim, dam, gsn_dclaws );
    return;
}

