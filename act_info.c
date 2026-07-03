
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
*			     Informational module			   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "mud.h"


ROOM_INDEX_DATA *generate_exit( ROOM_INDEX_DATA *in_room, EXIT_DATA **pexit );

char *	const	where_name	[] =
{
    "<used as light>     ",
    "<worn on finger>    ",
    "<worn on finger>    ",
    "<worn around neck>  ",
    "<worn around neck>  ",
    "<worn on body>      ",
    "<worn on head>      ",
    "<worn on legs>      ",
    "<worn on feet>      ",
    "<worn on hands>     ",
    "<worn on arms>      ",
    "<energy shield>     ",
    "<worn about body>   ",
    "<worn about waist>  ",
    "<worn around wrist> ",
    "<worn around wrist> ",
    "<wielded>           ",
    "<held>              ",
    "<dual wielded>      ",
    "<worn on ears>      ",
    "<worn on eyes>      ",
    "<missile wielded>   ",
    "<worn as a trinket> ",
    "<worn behind ear>   " 
};


/*
 * Local functions.
 */
void	show_char_to_char_0	args( ( CHAR_DATA *victim, CHAR_DATA *ch ) );
void	show_char_to_char_1	args( ( CHAR_DATA *victim, CHAR_DATA *ch ) );
void	show_char_to_char	args( ( CHAR_DATA *list, CHAR_DATA *ch ) );
void	show_char_to_char	args( ( CHAR_DATA *list, CHAR_DATA *ch ) );
void	show_ships_to_char	args( ( SHIP_DATA *ship, CHAR_DATA *ch ) );
bool	check_blind		args( ( CHAR_DATA *ch ) );
void    show_condition          args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );


char *format_obj_to_char( OBJ_DATA *obj, CHAR_DATA *ch, bool fShort )
{
    static char buf[MAX_STRING_LENGTH];

    buf[0] = '\0';
    if ( IS_OBJ_STAT(obj, ITEM_RELIC)      )   strcat( buf, "&BS&ba&Cc&br&Be&bd&w "   );
    if ( IS_OBJ_STAT(obj, ITEM_INVIS)     )   strcat( buf, "&z&W(&zc&Wlo&za&zk&We&zd&W)  "     );
    if ( ( IS_AFFECTED(ch, AFF_DETECT_MAGIC) || IS_IMMORTAL(ch) )
	 && IS_OBJ_STAT(obj, ITEM_MAGIC)  )   strcat( buf, "&BA hazy blue aura casts over&w "   );
    if ( IS_OBJ_STAT(obj, ITEM_GLOW)      )   strcat( buf, "&G(&YGl&Oo&z&Ww&Oi&Yng&w&G)&w "   );
    if ( IS_OBJ_STAT(obj, ITEM_HUM)       )   strcat( buf, "(Humming) "   );
    if ( IS_OBJ_STAT(obj, ITEM_HIDDEN)	  )   strcat( buf, "Something hidden, you sense. It is "	  );
    if ( IS_OBJ_STAT(obj, ITEM_BURRIED)	  )   strcat( buf, "Buried here is "	  );
    if ( IS_IMMORTAL(ch)
	 && IS_OBJ_STAT(obj, ITEM_PROTOTYPE) ) strcat( buf, "(PROTO) "	  );
    if ( IS_AFFECTED(ch, AFF_DETECTTRAPS)
	 && is_trapped(obj)   )   strcat( buf, "(Trap) "  );

    if ( fShort )
    {
	if ( obj->short_descr )
	    strcat( buf, obj->short_descr );
    }
    else
    {
	if ( obj->description )
	    strcat( buf, obj->description );
    }

    return buf;
}


/*
 * Some increasingly freaky halucinated objects		-Thoric
 */
char *halucinated_object( int ms, bool fShort )
{
    int sms = URANGE( 1, (ms+10)/5, 20 );

    if ( fShort )
    switch( number_range( 6-URANGE(1,sms/2,5), sms ) )
    {
	case  1: return "a gnome smoking a hookah pipe";
	case  2: return "a vibration of colourful sound";
	case  3: return "a shiny bauble";
	case  4: return "an iridescant mushroom speaking in tongues";
	case  5: return "the round and round of it all";
	case  6: return "a tiny imp jumping up and down";
	case  7: return "a swirling mass of the force";
	case  8: return "a kaleidoscopic rift of time and space";
	case  9: return "a ravishing cape of blood-soaked sanguine";
	case 10: return "a dancing trail of neon smoke";
	case 11: return "a swarm of floating leeches";
	case 12: return "Arcturus' Gaderffii";
	case 13: return "a screaming book bound in flayed skin";
	case 14: return "a smoking gun blowing kisses at you";
	case 15: return "your long lost sanity";
	case 16: return "a glowing tome of arcane knowledge";
	case 17: return "a pound of sheared flesh";
	case 18: return "a bolt of red and blue lightning";
	case 19: return "the source of Immortal power";
	case 20: return "a ticking package wrapped in brown paper";
    }
    switch( number_range( 6-URANGE(1,sms/2,5), sms ) )
    {
	case  1: return "The happy death orb clicks and buzzes towards you.";
	case  2: return "Whisps of the force rise up before your very eyes.";
	case  3: return "A spinning mushroom cloud of dazzling radiation.";
	case  4: return "A battle axe revolves in slow motion by your head.";
	case  5: return "A cloaked gentleman requests you come with him.";
	case  6: return "Shifting colors flow into this dancing spiral of serpents.";
	case  7: return "Your mother tearfully mourns over your charred remains.";
	case  8: return "A chasm into Golgotha spews sulfuric fumes into the air.";
	case  9: return "A cloak of flowing colors asks you to wear it.";
	case 10: return "A mystical flaming sword awaits your grasp.";
	case 11: return "Everything breathes with a life force of its own!";
	case 12: return "Arcturus' Gaderffii calls to you from the desert.";
	case 13: return "The immortal eye of god collapsing in upon itself.";
	case 14: return "A massive wooden stake impales a writhing body... Wait, that's you!";
	case 15: return "A blinking thermal detonator harmlessly floats towards you.";
	case 16: return "A glowing tome of arcane knowledge hovers in the air before you.";
	case 17: return "(HIDDEN) The lifeless heart of Shiro still gushes blood here.";
	case 18: return "The meaning of it all, so simple, so clear... of course!";
	case 19: return "A burnished green knife is sticking from your forehead!";
	case 20: return "Everything spins and ebbs with the dead souls passing through you.";
    }
    return "Whoa!!!";
}


/*
 * Show a list to a character.
 * Can coalesce duplicated items.
 */
void show_list_to_char( OBJ_DATA *list, CHAR_DATA *ch, bool fShort, bool fShowNothing )
{
    char **prgpstrShow;
    int *prgnShow;
    int *pitShow;
    char *pstrShow;
    OBJ_DATA *obj;
    int nShow;
    int iShow;
    int count, offcount, tmp, ms, cnt;
    bool fCombine;

    if ( !ch->desc )
	return;
    /*
     * if there's no list... then don't do all this crap!  -Thoric
     */
    if ( !list )
    {
    	if ( fShowNothing )
    	{
	   if ( IS_NPC(ch) || IS_SET(ch->act, PLR_COMBINE) )
	      send_to_char( "     ", ch );
	   send_to_char( "Nothing.\n\r", ch );
	}
	return;
    }
    /*
     * Alloc space for output lines.
     */
    count = 0;
    for ( obj = list; obj; obj = obj->next_content )
	count++;

    ms  = (ch->mental_state ? ch->mental_state : 1)
	* (IS_NPC(ch) ? 1 : (ch->pcdata->condition[COND_DRUNK] ? (ch->pcdata->condition[COND_DRUNK]/12) : 1));

    /*
     * If not mentally stable...
     */
    if ( abs(ms) > 40 )
    {
	offcount = URANGE( -(count), (count * ms) / 100, count*2 );
	if ( offcount < 0 )
	  offcount += number_range(0, abs(offcount));
	else
	if ( offcount > 0 )
	  offcount -= number_range(0, offcount);
    }
    else
	offcount = 0;

    if ( count + offcount <= 0 )
    {
    	if ( fShowNothing )
    	{
	   if ( IS_NPC(ch) || IS_SET(ch->act, PLR_COMBINE) )
	      send_to_char( "     ", ch );
	   send_to_char( "Nothing.\n\r", ch );
	}
	return;
    }

    CREATE( prgpstrShow,	char*,	count + ((offcount > 0) ? offcount : 0) );
    CREATE( prgnShow,		int,	count + ((offcount > 0) ? offcount : 0) );
    CREATE( pitShow,		int,	count + ((offcount > 0) ? offcount : 0) );
    nShow	= 0;
    tmp		= (offcount > 0) ? offcount : 0;
    cnt		= 0;

    /*
     * Format the list of objects.
     */
    for ( obj = list; obj; obj = obj->next_content )
    {
	if ( offcount < 0 && ++cnt > (count + offcount) )
	    break;
	if ( tmp > 0 && number_bits(1) == 0 )
	{
	    prgpstrShow [nShow] = str_dup( halucinated_object(ms, fShort) );
	    prgnShow	[nShow] = 1;
	    pitShow	[nShow] = number_range( ITEM_LIGHT, ITEM_BOOK );
	    nShow++;
	    --tmp;
	}
	if ( obj->wear_loc == WEAR_NONE
	&& can_see_obj( ch, obj )
	&& (obj->item_type != ITEM_TRAP || (obj->item_type == ITEM_TRAP && obj->value[3] == 0 ) /* Traps have to be trapped first right? */
        || IS_AFFECTED(ch, AFF_DETECTTRAPS) ) ) 
	{
	    pstrShow = format_obj_to_char( obj, ch, fShort );
	    fCombine = FALSE;

	    if ( IS_NPC(ch) || IS_SET(ch->act, PLR_COMBINE) )
	    {
		/*
		 * Look for duplicates, case sensitive.
		 * Matches tend to be near end so run loop backwords.
		 */
		for ( iShow = nShow - 1; iShow >= 0; iShow-- )
		{
		    if ( !strcmp( prgpstrShow[iShow], pstrShow ) )
		    {
			prgnShow[iShow] += obj->count;
			fCombine = TRUE;
			break;
		    }
		}
	    }

	    pitShow[nShow] = obj->item_type;
	    /*
	     * Couldn't combine, or didn't want to.
	     */
	    if ( !fCombine )
	    {
		prgpstrShow [nShow] = str_dup( pstrShow );
		prgnShow    [nShow] = obj->count;
		nShow++;
	    }
	}
    }
    if ( tmp > 0 )
    {
	int x;
	for ( x = 0; x < tmp; x++ )
	{
	    prgpstrShow [nShow] = str_dup( halucinated_object(ms, fShort) );
	    prgnShow	[nShow] = 1;
	    pitShow	[nShow] = number_range( ITEM_LIGHT, ITEM_BOOK );
	    nShow++;
	}
    }

    /*
     * Output the formatted list.		-Color support by Thoric
     */
    for ( iShow = 0; iShow < nShow; iShow++ )
    {
	switch(pitShow[iShow]) {
	default:
	  set_char_color( AT_OBJECT, ch );
	  break;
	case ITEM_BLOOD:
	  set_char_color( AT_BLOOD, ch );
	  break;
	case ITEM_MONEY:
	case ITEM_TREASURE:
	  set_char_color( AT_YELLOW, ch );
	  break;
	case ITEM_FOOD:
	  set_char_color( AT_HUNGRY, ch );
	  break;
	case ITEM_DRINK_CON:
	case ITEM_FOUNTAIN:
	  set_char_color( AT_THIRSTY, ch );
	  break;
	case ITEM_FIRE:
	  set_char_color( AT_FIRE, ch );
	  break;
	case ITEM_SCROLL:
	case ITEM_WAND:
	case ITEM_STAFF:
	  set_char_color( AT_MAGIC, ch );
	  break;
	}
	if ( fShowNothing )
	    send_to_char( "     ", ch );
	send_to_char( prgpstrShow[iShow], ch );
/*	if ( IS_NPC(ch) || IS_SET(ch->act, PLR_COMBINE) ) */
	{
	    if ( prgnShow[iShow] != 1 )
		ch_printf( ch, " (%d)", prgnShow[iShow] );
	}

	send_to_char( "\n\r", ch );
	DISPOSE( prgpstrShow[iShow] );
    }

    if ( fShowNothing && nShow == 0 )
    {
	if ( IS_NPC(ch) || IS_SET(ch->act, PLR_COMBINE) )
	    send_to_char( "     ", ch );
	send_to_char( "Nothing.\n\r", ch );
    }

    /*
     * Clean up.
     */
    DISPOSE( prgpstrShow );
    DISPOSE( prgnShow	 );
    DISPOSE( pitShow	 );
    return;
}



/*
 * Show fancy descriptions for certain spell affects		-Thoric
 */
void show_visible_affects_to_char( CHAR_DATA *victim, CHAR_DATA *ch )
{
    if(!IS_IMMORTAL(ch) && IS_AFFECTED(victim, AFF_MASKED_AURA))
       return; /* Masked Aura Bit, Arcturus */ 
    if ( IS_AFFECTED(victim, AFF_SANCTUARY) )
    {
        if ( IS_GOOD(victim) )
        {
            set_char_color( AT_WHITE, ch );
            ch_printf( ch, "%s glows with an aura of divine radiance.\n\r", NAME(victim));
        }
        else if ( IS_EVIL(victim) )
        {
            set_char_color( AT_WHITE, ch );
            ch_printf( ch, "%s shimmers beneath an aura of dark energy.\n\r", NAME(victim));
        }
        else
        {
            set_char_color( AT_WHITE, ch );
            ch_printf( ch, "%s is shrouded in flowing shadow and light.\n\r", NAME(victim) );
        }
    }
/*Scryn 8/13*/
    if ( IS_AFFECTED(victim, AFF_CHARM)       )
    {
	set_char_color( AT_MAGIC, ch );
	ch_printf( ch, "%s looks ahead free of expression.\n\r",
            NAME(victim));
    }
    if ( get_trust(victim) >= 101 && !IS_NPC(victim))
    {
        set_char_color( AT_PURPLE, ch );
        ch_printf( ch, "%s emits a divine radiance of celestial power.\n\r",
            NAME(victim));
    }

}

void show_char_to_char_0( CHAR_DATA *victim, CHAR_DATA *ch )
{
    char buf[MAX_STRING_LENGTH];
    char buf1[MAX_STRING_LENGTH];
    char message[MAX_STRING_LENGTH];

    buf[0] = '\0';

    if ( IS_NPC(victim) )
      strcat( buf, " "  );
      
    if ( !IS_NPC(victim) && !victim->desc )
    {
	if ( !victim->switched )		strcat( buf, "(Link Dead) "  );
    }
    if ( !IS_NPC(victim)
    && IS_SET(victim->act, PLR_AFK) )		strcat( buf, "[AFK] ");        

    if ( (!IS_NPC(victim) && IS_SET(victim->act, PLR_WIZINVIS))
      || (IS_NPC(victim) && IS_SET(victim->act, ACT_MOBINVIS)) ) 
    {
        if (!IS_NPC(victim))
	sprintf( buf1,"(Invis %d) ", victim->pcdata->wizinvis );
        else sprintf( buf1,"(Mobinvis %d) ", victim->mobinvis);
	strcat( buf, buf1 );
    }
    
    if ( victim->smoke_timer > 0 )
    {
       switch( victim->smoke_timer )
       {
       case 3: strcat(buf, "(Heavy smoke) "); break;
       case 2: strcat(buf, "(Smoke) ");  break;
       case 1: strcat(buf, "(Light Smoke) "); break;
       default: break;
       }
    }
    if ( IS_AFFECTED(victim, AFF_INVISIBLE)   ) strcat( buf, "(Invis) "      );
    if ( IS_AFFECTED(victim, AFF_HIDE)        ) strcat( buf, "(Hide) "       );
    if(IS_IMMORTAL(ch) || !IS_AFFECTED(victim, AFF_MASKED_AURA))
    {/*Masked Aura Bit, Arcturus */
    if ( IS_AFFECTED(victim, AFF_PASS_DOOR)   ) strcat( buf, "(Translucent) ");
  /*  if ( IS_AFFECTED(victim, AFF_FAERIE_FIRE) ) strcat( buf, "&P(Pink Aura)&w "  ); */
    if ( IS_EVIL(victim)
    &&   IS_AFFECTED(ch, AFF_DETECT_EVIL)     ) strcat( buf, "&R(Red Aura)&w "   );
    if ( ( victim->mana > 10 )
    &&   ( IS_AFFECTED( ch , AFF_DETECT_MAGIC ) || IS_IMMORTAL( ch ) ) )
                                                 strcat( buf, "&B(Blue Aura)&w "  );   
    if ( ( victim->mana < 10 ) && ( victim->max_mana > 10 )
    &&   ( IS_AFFECTED( ch , AFF_DETECT_MAGIC ) || IS_IMMORTAL( ch ) ) )
                                                 strcat( buf, "&C(Light Blue Aura)&w "  );   
    }
    if ( !IS_NPC(victim) && IS_SET(victim->act, PLR_LITTERBUG  ) )
						strcat( buf, "(LITTERBUG) "  );
    if ( IS_NPC(victim) && IS_IMMORTAL(ch)
	 && IS_SET(victim->act, ACT_PROTOTYPE) ) strcat( buf, "(PROTO) " );
    if ( victim->desc && victim->desc->connected == CON_EDITING )
						strcat( buf, "(Writing) " );

    set_char_color( AT_PERSON, ch );
    if ( victim->position == victim->defposition && victim->long_descr[0] != '\0' )
    {
	strcat( buf, victim->long_descr );
	send_to_char( buf, ch );
	show_visible_affects_to_char( victim, ch );
	return;
    }

   /*   strcat( buf, PERS( victim, ch ) );       old system of titles
    *    removed to prevent prepending of name to title     -Kuran  
    *
    *    But added back bellow so that you can see mobs too :P   -Durga 
    */
    

    if ( !IS_NPC(victim) && !IS_SET(ch->act, PLR_BRIEF) && victim->pcdata)
	strcat( buf, victim->pcdata->title );
    else
        strcat( buf, PERS( victim, ch ) );  

    if ( !IS_NPC(victim) )
    {
        if ( !nifty_is_name(victim->name, victim->pcdata->title) )
	{	
	  if ( ch->top_level >= LEVEL_IMMORTAL || IS_AFFECTED(ch, AFF_TRUESIGHT) )
	  {
		strcat( buf, " [" );
		strcat( buf, victim->name );
		strcat( buf, "] " );
	  }
	}
    }
	switch ( victim->position )
	{
		case POS_DEAD:     strcat( buf, " is DEAD!!" );			break;
		case POS_MORTAL:   strcat( buf, " is mortally wounded." );		break;
		case POS_INCAP:    strcat( buf, " is incapacitated." );		break;
		case POS_STUNNED:  strcat( buf, " is lying here stunned." );	break;
		/* Furniture ideas taken from ROT
		Furniture 1.01 is provided by Xerves
		Info rewrite for sleeping/resting/standing/sitting on Objects -- Xerves */
		case POS_SLEEPING:
		{
			if (victim->on != NULL)
			{
				if (IS_SET(victim->on->value[2],SLEEP_AT))
				{
					sprintf(message,"&P is sleeping at %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else if (IS_SET(victim->on->value[2],SLEEP_ON))
				{
					sprintf(message,"&P is sleeping on %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else
				{
					sprintf(message, "&P is sleeping in %s.", victim->on->short_descr);
					strcat(buf,message);
				}
			}
			else
			{
				if (ch->position == POS_SITTING || ch->position == POS_RESTING )
					strcat( buf, "&P is sleeping nearby.&G" );
				else
					strcat( buf, "&P is deep in slumber here, utterly defenseless.&G" );
			}
			break;
		}
		case POS_RESTING:
		{
			if (victim->on != NULL)
			{
				if (IS_SET(victim->on->value[2],REST_AT))
				{
					sprintf(message,"&P is resting at %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else if (IS_SET(victim->on->value[2],REST_ON))
				{
					sprintf(message,"&P is resting on %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else
				{
					sprintf(message, "&P is resting in %s.", victim->on->short_descr);
					strcat(buf,message);
				}
			}
			else
			{
				if (ch->position == POS_RESTING)
					strcat ( buf, "&P is sprawled out alongside you.&G" );
				else if (ch->position == POS_MOUNTED)
					strcat ( buf, "&P is sprawled out at the foot of your mount.&G" );
				else
					strcat (buf, "&P is sprawled out here.&G" );
			}
			break;
		}
		case POS_SITTING:
		{
			if (victim->on != NULL)
			{
				if (IS_SET(victim->on->value[2],SIT_AT))
				{
					sprintf(message,"&P is sitting at %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else if (IS_SET(victim->on->value[2],SIT_ON))
				{
					sprintf(message,"&P is sitting on %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else
				{
					sprintf(message, "&P is sitting in %s.", victim->on->short_descr);
					strcat(buf,message);
				}
			}
			else
				strcat(buf, "&P is sitting here.");
			break;
		}
		case POS_STANDING:
		{
			if (victim->on != NULL)
			{
				if (IS_SET(victim->on->value[2],STAND_AT))
				{
					sprintf(message,"&P is standing at %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else if (IS_SET(victim->on->value[2],STAND_ON))
				{
					sprintf(message,"&P is standing on %s.", victim->on->short_descr);
					strcat(buf,message);
				}
				else
				{
					sprintf(message, "&P is standing in %s.", victim->on->short_descr);
					strcat(buf,message);
				}
			}
			else if ( IS_IMMORTAL(victim) )
				strcat( buf, "&P is here before you.&G" );
			else if ( ( victim->in_room->sector_type == SECT_UNDERWATER ) && !IS_AFFECTED(victim, AFF_AQUA_BREATH) && !IS_NPC(victim) )
				strcat( buf, "&P is drowning here.&G" );
			else if ( victim->in_room->sector_type == SECT_UNDERWATER )
				strcat( buf, "&P is here in the water.&G" );
			else if ( ( victim->in_room->sector_type == SECT_OCEANFLOOR ) 
				&& !IS_AFFECTED(victim, AFF_AQUA_BREATH) && !IS_NPC(victim) )
					strcat( buf, "&P is drowning here.&G" );
			else if ( victim->in_room->sector_type == SECT_OCEANFLOOR )
				strcat( buf, "&P is standing here in the water.&G" );
			else if ( IS_AFFECTED(victim, AFF_FLOATING)
				|| IS_AFFECTED(victim, AFF_FLYING) )
					strcat( buf, "&P is hovering here.&G" );
			else
				strcat( buf, "&P is standing here.&G" );
			break;
		}
		case POS_SHOVE:    strcat( buf, " is being shoved around." );	break;
		case POS_DRAG:     strcat( buf, " is being dragged around." );	break;
		case POS_MOUNTED:
		{
			strcat( buf, " is here, upon " );
			if ( !victim->mount )
				strcat( buf, "thin air???" );
			else if ( victim->mount == ch )
				strcat( buf, "your back." );
			else if ( victim->in_room == victim->mount->in_room )
			{
				strcat( buf, PERS( victim->mount, ch ) );
				strcat( buf, "." );
			}
			else
				strcat( buf, "someone who left??" );
			break;
		}
		case POS_FIGHTING:
		{
			strcat( buf, " is here, fighting " );
			if ( !victim->fighting )
				strcat( buf, "thin air???" );
			else if ( who_fighting( victim ) == ch )
				strcat( buf, "YOU!" );
			else if ( victim->in_room == victim->fighting->who->in_room )
			{
				strcat( buf, PERS( victim->fighting->who, ch ) );
				strcat( buf, "." );
			}
			else
				strcat( buf, "someone who left??" );
			break;
		}
	}
    strcat( buf, "\n\r" );
    buf[0] = UPPER(buf[0]);
    send_to_char( buf, ch );
    show_visible_affects_to_char( victim, ch );
    return;
}



void show_char_to_char_1( CHAR_DATA *victim, CHAR_DATA *ch )
{
    OBJ_DATA *obj;
    int iWear;
    bool found;
    OBJ_DATA *shown_equipment[MAX_WEAR][MAX_LAYERS];
    int x, y;

    if ( can_see( victim, ch ) )
    {
    act( AT_ACTION, "$n looks at you.", ch, NULL, victim, TO_VICT    );
    act( AT_ACTION, "$n looks at $N.",  ch, NULL, victim, TO_NOTVICT );
    }

    if ( victim->description[0] != '\0' )
    {
	send_to_char( victim->description, ch );
    }
    else
    {
    act( AT_PLAIN, "You see nothing special about $M.", ch, NULL, victim, TO_CHAR );
    }

    show_condition( ch, victim );

    found = FALSE;
/* To show what is underneath some clothing, I must build a database of what is actually worn.
 * -Lajos
 */
    for ( x = 0; x < MAX_WEAR; x++ )
        for ( y = 0; y < MAX_LAYERS; y++ )
            shown_equipment[x][y] = NULL;
    for ( obj = victim->first_carrying; obj; obj = obj->next_content )
    {
        if ( obj->wear_loc > -1 && obj->wear_loc < MAX_WEAR )
        {
            for ( x = 0; x < MAX_LAYERS; x++ )
            if ( !shown_equipment[obj->wear_loc][x] && (IS_SET( obj->layers, (1 << x) ) || obj->layers == 0 ) )
            {
               shown_equipment[obj->wear_loc][x] = obj;
               break;
            }
        }
    }
    for( iWear = 0; iWear < MAX_WEAR; iWear++ )
    {
       for( x = MAX_LAYERS-1; x >= 0; x-- )
       {
           if( shown_equipment[iWear][x] == NULL )
               continue;
           if( !can_see_obj( ch, shown_equipment[iWear][x] ) )
               continue;
           if ( !found )
           {
               send_to_char( "\n\r", ch );
               act( AT_PLAIN, "$N is using:", ch, NULL, victim, TO_CHAR );
               found = TRUE;
           }
           send_to_char( "&g", ch );
           send_to_char( where_name[iWear], ch );
           send_to_char( format_obj_to_char( shown_equipment[iWear][x], ch, TRUE ), ch );
           send_to_char( "\n\r", ch );

           if( !IS_OBJ_STAT( shown_equipment[iWear][x], ITEM_EXPOSED ) )
               x = -1;
       }
    }
/*
 * Old way of doing it, I want to show what is underneath in some cases.
 * -Lajos
    for ( iWear = 0; iWear < MAX_WEAR; iWear++ )
    {
	if ( ( obj = get_eq_char( victim, iWear ) ) != NULL
	&&   can_see_obj( ch, obj ) )
	{
	    if ( !found )
	    {
		send_to_char( "\n\r", ch );
		act( AT_PLAIN, "$N is using:", ch, NULL, victim, TO_CHAR );
		found = TRUE;
	    }
	    send_to_char( "&g", ch );
	    send_to_char( where_name[iWear], ch );
	    send_to_char( format_obj_to_char( obj, ch, TRUE ), ch );
	    send_to_char( "\n\r", ch );
	}
    }
 */
    /*
     * Crash fix here by Thoric
     */
    if ( IS_NPC(ch) || victim == ch )
      return;

    if ( number_percent( ) < get_skill_percent(ch, gsn_peek) )
    {
	send_to_char( "\n\rYou peek at the inventory:\n\r", ch );
	show_list_to_char( victim->first_carrying, ch, TRUE, TRUE );
	learn_from_success( ch, gsn_peek );
    }
    else
        learn_from_failure( ch, gsn_peek );
    return;
}


void show_char_to_char( CHAR_DATA *list, CHAR_DATA *ch )
{
    CHAR_DATA *rch;

    for ( rch = list; rch; rch = rch->next_in_room )
    {
	if ( rch == ch )
	    continue;

	if ( can_see( ch, rch ) )
	{
	    show_char_to_char_0( rch, ch );
	}
	else if ( rch->race == RACE_DEFEL )
	{
	    set_char_color( AT_BLOOD, ch );
	    send_to_char( "You see a pair of red eyes staring back at you.\n\r", ch );	
	}
/*
	else if ( room_is_dark( ch->in_room )
	&&        IS_AFFECTED(rch, AFF_INFRARED ) )
	{
	    set_char_color( AT_BLOOD, ch );
	    send_to_char( "The red form of a living creature is here.\n\r", ch );
	}
*/
    }

    return;
}

void show_ships_to_char( SHIP_DATA *ship, CHAR_DATA *ch )
{
    SHIP_DATA *rship;
    SHIP_DATA *nship=NULL;

    for ( rship = ship; rship; rship = nship )
    {
        ch_printf( ch , "&C%-35s     ", rship->name );  
        if ( ( nship = rship->next_in_room ) !=NULL )
        {
            ch_printf( ch , "%-35s", nship->name );  
            nship = nship->next_in_room;
        }   
        ch_printf( ch, "\n\r&w");
    }

    return;
}



bool check_blind( CHAR_DATA *ch )
{
    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
	
    if ( IS_AFFECTED(ch, AFF_TRUESIGHT) )
      return TRUE;

    if ( IS_AFFECTED(ch, AFF_BLIND) )
    {
	send_to_char( "You can't see a thing!\n\r", ch );
	return FALSE;
    }

    return TRUE;
}

/*
 * Returns classical DIKU door direction based on text in arg	-Thoric
 */
int get_door( char *arg )
{
    int door;

	 if ( !str_cmp( arg, "n"  ) || !str_cmp( arg, "north"	  ) ) door = 0;
    else if ( !str_cmp( arg, "e"  ) || !str_cmp( arg, "east"	  ) ) door = 1;
    else if ( !str_cmp( arg, "s"  ) || !str_cmp( arg, "south"	  ) ) door = 2;
    else if ( !str_cmp( arg, "w"  ) || !str_cmp( arg, "west"	  ) ) door = 3;
    else if ( !str_cmp( arg, "u"  ) || !str_cmp( arg, "up"	  ) ) door = 4;
    else if ( !str_cmp( arg, "d"  ) || !str_cmp( arg, "down"	  ) ) door = 5;
    else if ( !str_cmp( arg, "ne" ) || !str_cmp( arg, "northeast" ) ) door = 6;
    else if ( !str_cmp( arg, "nw" ) || !str_cmp( arg, "northwest" ) ) door = 7;
    else if ( !str_cmp( arg, "se" ) || !str_cmp( arg, "southeast" ) ) door = 8;
    else if ( !str_cmp( arg, "sw" ) || !str_cmp( arg, "southwest" ) ) door = 9;
    else door = -1;
    return door;
}

void do_look( CHAR_DATA *ch, char *argument )
{
    char arg  [MAX_INPUT_LENGTH];
    char arg1 [MAX_INPUT_LENGTH];
    char arg2 [MAX_INPUT_LENGTH];
    char arg3 [MAX_INPUT_LENGTH];
    EXIT_DATA *pexit;
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    ROOM_INDEX_DATA *original;
    char *pdesc;
    bool doexaprog; 
    sh_int door;
    int number, cnt;

    if ( !ch->desc )
	return;

    if( !ch->in_room ) 
    {
        send_to_char( "You're nowhere!\n\r", ch );
        bug( "do_look: character is nowhere.", 0 );
        return;
    }

    if ( ch->position < POS_SLEEPING )
    {
	send_to_char( "You can't see anything but stars!\n\r", ch );
	return;
    }

    if ( ch->position == POS_SLEEPING )
    {
	send_to_char( "You can't see anything, you're sleeping!\n\r", ch );
	return;
    }

    if ( !check_blind( ch ) )
	return;

    if ( !IS_NPC(ch)
    &&   !IS_SET(ch->act, PLR_HOLYLIGHT)
    &&   !IS_AFFECTED(ch, AFF_TRUESIGHT)
    &&   !IS_AFFECTED(ch, AFF_INFRARED)
    &&   room_is_dark( ch->in_room ) )
    {
	set_char_color( AT_DGREY, ch );
	send_to_char( "It is pitch black ... \n\r", ch );
	show_char_to_char( ch->in_room->first_person, ch );
	return;
    }

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );
    argument = one_argument( argument, arg3 );

    doexaprog = str_cmp( "noprog", arg2 ) && str_cmp( "noprog", arg3 );

    if ( arg1[0] == '\0' || !str_cmp( arg1, "auto" ) )
    {
       SHIP_DATA * ship;
    
	/* 'look' or 'look auto' */
	set_char_color( AT_RMNAME, ch);
	send_to_char( ch->in_room->name, ch);
	send_to_char(" ", ch);

        if ( ! ch->desc->original )
        {
        
   if ((get_trust(ch) >= LEVEL_IMMORTAL) && (IS_SET(ch->pcdata->flags, PCFLAG_ROOM)))
	 {
	  set_char_color(AT_BLUE, ch);       /* Added 10/17 by Kuran of */
	  send_to_char("{", ch);                     /* SWReality */
	  ch_printf(ch, "%d", ch->in_room->vnum);
	  send_to_char("}", ch);
	  set_char_color(AT_CYAN, ch);	 
	  send_to_char("[", ch); 
	  send_to_char(flag_string(ch->in_room->room_flags, r_flags), ch);
	  send_to_char("]", ch);
	 }
         
        }

	send_to_char( "\n\r", ch );
	set_char_color( AT_RMDESC, ch ); 	
	
	if ( arg1[0] == '\0'
	|| ( !IS_NPC(ch) && !IS_SET(ch->act, PLR_BRIEF) ) )
	    send_to_char( ch->in_room->description, ch );

	
	if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_AUTOEXIT) )
	        do_exits( ch, "" );

	show_ships_to_char( ch->in_room->first_ship, ch );
	show_list_to_char( ch->in_room->first_content, ch, FALSE, FALSE );
	show_char_to_char( ch->in_room->first_person,  ch );
	
	if ( str_cmp( arg1, "auto" ) )
	if (   (ship = ship_from_cockpit(ch->in_room->vnum))  != NULL )
	{
	      set_char_color(  AT_WHITE, ch );
    	                 ch_printf( ch , "\n\rThrough the transparisteel windows you see:\n\r" );
    	           
	      if (ship->starsystem)
	      {
	           MISSILE_DATA *missile;
	           SHIP_DATA *target;
	           
    	           set_char_color(  AT_GREEN, ch );
    	           if ( ship->starsystem->star1 && str_cmp(ship->starsystem->star1,"") ) 
    	                 ch_printf(ch, "%s\n\r" , 
    	                        ship->starsystem->star1);
    	           if ( ship->starsystem->star2 && str_cmp(ship->starsystem->star2,"")  ) 
    	                 ch_printf(ch, "%s\n\r" , 
    	                        ship->starsystem->star2 );
    	           if ( ship->starsystem->planet1 && str_cmp(ship->starsystem->planet1,"") ) 
    	                 ch_printf(ch, "%s\n\r" , 
    	                        ship->starsystem->planet1 );
    	           if ( ship->starsystem->planet2 && str_cmp(ship->starsystem->planet2,"")  ) 
    	                 ch_printf(ch, "%s\n\r" , 
    	                        ship->starsystem->planet2 );
    	           if ( ship->starsystem->planet3 && str_cmp(ship->starsystem->planet3,"")  ) 
    	                 ch_printf(ch, "%s\n\r" , 
    	                        ship->starsystem->planet3 );
    	           for ( target = ship->starsystem->first_ship; target; target = target->next_in_starsystem )
                   {       
                        if ( target != ship && !IS_SET(target->flags, SHIPFLAG_CLOAKED)) 
                           ch_printf(ch, "%s\n\r", 
                           	target->name);
                   }
    	           for ( missile = ship->starsystem->first_missile; missile; missile = missile->next_in_starsystem )
                   {        
                           ch_printf(ch, "%s\n\r", 
                           	missile->missiletype == CONCUSSION_MISSILE ? "A Concusion Missile" : 
    			        ( missile->missiletype ==  PROTON_TORPEDO ? "A Torpedo" : 
    			        ( missile->missiletype ==  HEAVY_ROCKET ? "A Heavy Rocket" : "A Heavy Space Bomb" ) ) );
                   }
                     
	      }
	      else if ( ship->location == ship->lastdoc )
	      {
	          ROOM_INDEX_DATA *to_room;
	      
	          if ( (to_room = get_room_index( ship->location ) ) != NULL )
	          {
	            ch_printf( ch, "\n\r" );
	            original = ch->in_room;
                    char_from_room( ch );
                    char_to_room( ch, to_room );
                    do_glance( ch, "" );	
                    char_from_room( ch );
                    char_to_room( ch, original );
                  }    
	      }
	      
	      
	}
	
	return;
    }
    if ( !str_cmp( arg1, "sky" ) )
    {
      if ( !IS_OUTSIDE(ch) )
      {
       send_to_char( "You can't see the sky indoors.\n\r", ch );
       return;
      }
      else if(NO_WEATHER_SECT(ch->in_room->sector_type) )
      {
        send_to_char("You can't see the sky from here.\n\r", ch);
        return;
      }
      else
      {
       look_sky(ch);
       return;
      }
    }
    if ( !str_cmp( arg1, "under" ) )
    {
	int count;

	/* 'look under' */
	if ( arg2[0] == '\0' )
	{
	    send_to_char( "Look beneath what?\n\r", ch );
	    return;
	}

	if ( ( obj = get_obj_here( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not see that here.\n\r", ch );
	    return;
	}
	if ( ch->carry_weight + obj->weight > can_carry_w( ch ) )
	{
	    send_to_char( "It's too heavy for you to look under.\n\r", ch );
	    return;
	}
	count = obj->count;
	obj->count = 1;
	act( AT_PLAIN, "You lift $p and look beneath it:", ch, obj, NULL, TO_CHAR );
	act( AT_PLAIN, "$n lifts $p and looks beneath it:", ch, obj, NULL, TO_ROOM );
	obj->count = count;
	if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	   show_list_to_char( obj->first_content, ch, TRUE, TRUE );
	else
	   send_to_char( "Nothing.\n\r", ch );
	if ( doexaprog ) oprog_examine_trigger( ch, obj );
	return;
    }

    if ( !str_cmp( arg1, "i" ) || !str_cmp( arg1, "in" ) )
    {
	int count;

	/* 'look in' */
	if ( arg2[0] == '\0' )
	{
	    send_to_char( "Look in what?\n\r", ch );
	    return;
	}

	if ( ( obj = get_obj_here( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not see that here.\n\r", ch );
	    return;
	}

	switch ( obj->item_type )
	{
	default:
	    send_to_char( "That is not a container.\n\r", ch );
	    break;

	case ITEM_DRINK_CON:
	    if ( obj->value[1] <= 0 )
	    {
		send_to_char( "It is empty.\n\r", ch );
	        if ( doexaprog ) oprog_examine_trigger( ch, obj );
		break;
	    }
#ifndef LIQUIDSYSTEM
	      ch_printf( ch, "It's %s full of a %s liquid.\n\r",
		obj->value[1] <     obj->value[0] / 4
		    ? "less than" :
		obj->value[1] < 3 * obj->value[0] / 4
		    ? "about"     : "more than",
		liq_table[obj->value[2]].liq_color
		);
	    if ( doexaprog ) oprog_examine_trigger( ch, obj );
	    break;
#else
           {
              LIQUID_DATA *liq = NULL;
              if ( ( liq = get_liq_index( obj->value[2] ) ) == NULL )
              {
                 bug( "Do_look: bad liquid number %d.", obj->value[2] );
                 liq = get_liq_index( 0 );
              }
              ch_printf( ch, "It's %s full of a %s liquid.\n\r",
                obj->value[1] <     obj->value[0] / 4
                    ? "less than" :
                obj->value[1] < 3 * obj->value[0] / 4
                    ? "about"     : "more than",
                liq->color
                );
            if ( doexaprog ) oprog_examine_trigger( ch, obj );
                break;
        }
#endif
	case ITEM_PORTAL:
	    for ( pexit = ch->in_room->first_exit; pexit; pexit = pexit->next )
	    {
		if ( pexit->vdir == DIR_PORTAL
		&&   IS_SET(pexit->exit_info, EX_PORTAL) )
		{
		    if ( room_is_private( ch, pexit->to_room )
		    &&   get_trust(ch) < sysdata.level_override_private )
		    {
			set_char_color( AT_WHITE, ch );
			send_to_char( "That room is private buster!\n\r", ch );
			return;
		    }
		    original = ch->in_room;
		    char_from_room( ch );
		    char_to_room( ch, pexit->to_room );
		    do_look( ch, "auto" );
		    char_from_room( ch );
		    char_to_room( ch, original );
		    return;
		}
	    }
	    send_to_char( "You see a swirling chaos...\n\r", ch );
	    break;
	case ITEM_CONTAINER:
	case ITEM_CORPSE_NPC:
	case ITEM_CORPSE_PC:
	case ITEM_DROID_CORPSE:
        case ITEM_HOLSTER:
        case ITEM_KEYRING:
        case ITEM_SPEED_LOADER:
        case ITEM_GRENADE_LAUNCHER:
        case ITEM_WORKSPACE:
	    if ( IS_SET(obj->value[1], CONT_CLOSED) && obj->item_type == ITEM_CONTAINER )
	    {
		send_to_char( "It is closed.\n\r", ch );
		break;
	    }

	    count = obj->count;
	    obj->count = 1;
	    act( AT_PLAIN, "$p contains:", ch, obj, NULL, TO_CHAR );
	    obj->count = count;
	    show_list_to_char( obj->first_content, ch, TRUE, TRUE );
	    if ( doexaprog ) oprog_examine_trigger( ch, obj );
	    break;
	}
	return;
    }

    if ( (pdesc=get_extra_descr(arg1, ch->in_room->first_extradesc)) != NULL )
    {
	send_to_char( pdesc, ch );
	return;
    }

    door = get_door( arg1 );
    if ( ( pexit = find_door( ch, arg1, TRUE ) ) != NULL )
    {
      if ( pexit->keyword )
      {
	  if ( IS_SET(pexit->exit_info, EX_CLOSED)
	  &&  !IS_SET(pexit->exit_info, EX_WINDOW) )
	  {
	      if ( IS_SET(pexit->exit_info, EX_SECRET)
	      &&   door != -1 )
		send_to_char( "Nothing special there.\n\r", ch );
	      else
		act( AT_PLAIN, "The $d is closed.", ch, NULL, pexit->keyword, TO_CHAR );
	      return;
	  }
	  if ( IS_SET( pexit->exit_info, EX_BASHED ) )
	      act(AT_RED, "The $d has been bashed from its hinges!",ch, NULL, pexit->keyword, TO_CHAR);
      }

      if ( pexit->description && pexit->description[0] != '\0' )
  	send_to_char( pexit->description, ch );
      else
	send_to_char( "Nothing special there.\n\r", ch );

      /*
       * Ability to look into the next room			-Thoric
       */
      if ( pexit->to_room )
      {
         if ( room_is_private( ch, pexit->to_room )
         &&   get_trust(ch) < sysdata.level_override_private )
         {
	   set_char_color( AT_WHITE, ch );
	   send_to_char( "That room is private buster!\n\r", ch );
	   return;
         }
         original = ch->in_room;
         if ( pexit->distance > 1 )
         {  
            ROOM_INDEX_DATA * to_room;
            if ( (to_room=generate_exit(ch->in_room, &pexit)) != NULL )
            {
               char_from_room( ch );
               char_to_room( ch, to_room );
            }
            else
            {
              char_from_room( ch );
              char_to_room( ch, pexit->to_room );
            }
         }
         else
         {
            char_from_room( ch );
            char_to_room( ch, pexit->to_room );
         }
         do_look( ch, "auto" );
         char_from_room( ch );
         char_to_room( ch, original );
       }
       return;
    }
    else
    if ( door != -1 )
    {
	send_to_char( "Nothing special there.\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg1 ) ) != NULL )
    {
	show_char_to_char_1( victim, ch );
	return;
    }


    /* finally fixed the annoying look 2.obj desc bug	-Thoric */
    number = number_argument( arg1, arg );
    for ( cnt = 0, obj = ch->last_carrying; obj; obj = obj->prev_content )
    {
	if ( can_see_obj( ch, obj ) )
	{
	    if ( (pdesc=get_extra_descr_obj(arg, obj->first_extradesc)) != NULL )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		send_to_char( pdesc, ch );
	        if ( doexaprog ) oprog_examine_trigger( ch, obj );
		return;
	    }

	    if ( (pdesc=get_extra_descr_obj(arg, obj->pIndexData->first_extradesc)) != NULL )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		send_to_char( pdesc, ch );
	        if ( doexaprog ) oprog_examine_trigger( ch, obj );
		return;
	    }
	    
	    if ( nifty_is_name_prefix( arg, obj->name ) )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		pdesc = get_extra_descr_obj( obj->name, obj->pIndexData->first_extradesc );
		if ( !pdesc )
		  pdesc = get_extra_descr_obj( obj->name, obj->first_extradesc );
		if ( !pdesc )
		  send_to_char( "You see nothing special.\r\n", ch );
		else
		  send_to_char( pdesc, ch );
		if ( doexaprog ) oprog_examine_trigger( ch, obj );
		  return;
	    }
	}
    }

    for ( obj = ch->in_room->last_content; obj; obj = obj->prev_content )
    {
	if ( can_see_obj( ch, obj ) )
	{
	    if ( (pdesc=get_extra_descr_obj(arg, obj->first_extradesc)) != NULL )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		send_to_char( pdesc, ch );
	        if ( doexaprog ) oprog_examine_trigger( ch, obj );
		return;
	    }

	    if ( (pdesc=get_extra_descr_obj(arg, obj->pIndexData->first_extradesc)) != NULL )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		send_to_char( pdesc, ch );
	        if ( doexaprog ) oprog_examine_trigger( ch, obj );
		return;
	    }
	    if ( nifty_is_name_prefix( arg, obj->name ) )
	    {
		if ( (cnt += obj->count) < number )
		  continue;
		pdesc = get_extra_descr_obj( obj->name, obj->pIndexData->first_extradesc );
		if ( !pdesc )
		  pdesc = get_extra_descr_obj( obj->name, obj->first_extradesc );
		if ( !pdesc )
		  send_to_char( "You see nothing special.\r\n", ch );
		else
		  send_to_char( pdesc, ch );
		if ( doexaprog ) oprog_examine_trigger( ch, obj );
		  return;
	    }
	}
    }

    send_to_char( "You do not see that here.\n\r", ch );
    return;
}

void show_condition( CHAR_DATA *ch, CHAR_DATA *victim )
{
    char buf[MAX_STRING_LENGTH];
    double percent;

    if ( victim->max_hit > 0 )
        percent = ( 100 * victim->hit ) / victim->max_hit;
    else
        percent = -1;


    strcpy( buf, PERS(victim, ch) );

    if ( IS_NPC ( victim ) && IS_SET( victim->act , ACT_DROID ) )
    {
    
         if ( percent >= 100 ) strcat( buf, " is in perfect condition.\n\r"  );
    else if ( percent >=  90 ) strcat( buf, " has scratched plating.\n\r" );
    else if ( percent >=  80 ) strcat( buf, " has abashed dents.\n\r"     );
    else if ( percent >=  70 ) strcat( buf, " is dotted with broken plating.\n\r"         );
    else if ( percent >=  60 ) strcat( buf, " is dripping out oil.\n\r"    );
    else if ( percent >=  50 ) strcat( buf, " has a perforated plating.\n\r" );
    else if ( percent >=  40 ) strcat( buf, " has exposed and frayed circuitry.\n\r"    );
    else if ( percent >=  30 ) strcat( buf, " is jamming and malfunctioning.\n\r"   );
    else if ( percent >=  20 ) strcat( buf, " is pouring out black smoke.\n\r"       );
    else if ( percent >=  10 ) strcat( buf, " has infractured plating and failure.\n\r"        );
    else                       strcat( buf, " is hissing with blackout surges.\n\r"              );
    
    }
    else  
    { 
    
         if ( percent >= 100 ) strcat( buf, " is in perfect health.\n\r"  );
    else if ( percent >=  90 ) strcat( buf, " is bruised and nicked.\n\r" );
    else if ( percent >=  80 ) strcat( buf, " is somewhat battered.\n\r"     );
    else if ( percent >=  70 ) strcat( buf, " has several open wounds.\n\r"         );
    else if ( percent >=  60 ) strcat( buf, " is seeping blood from gashes.\n\r"    );
    else if ( percent >=  50 ) strcat( buf, " has bleeding contusions.\n\r" );
    else if ( percent >=  40 ) strcat( buf, " is pouring out blood.\n\r"    );
    else if ( percent >=  30 ) strcat( buf, " has visible organs.\n\r"   );
    else if ( percent >=  20 ) strcat( buf, " has entrails seeping out.\n\r"       );
    else if ( percent >=  10 ) strcat( buf, " is agonized in critical wounds.\n\r"        );
    else                       strcat( buf, " is twitching in death throes.\n\r"              );
    
    }
    buf[0] = UPPER(buf[0]);
    send_to_char( buf, ch );
    return;
}

/* A much simpler version of look, this function will show you only
the condition of a mob or pc, or if used without an argument, the
same you would see if you enter the room and have config +brief.
-- Narn, winter '96
*/
void do_glance( CHAR_DATA *ch, char *argument )
{
  char arg1 [MAX_INPUT_LENGTH];
  CHAR_DATA *victim;
  int save_act;

  if ( !ch->desc )
    return;

  if ( ch->position < POS_SLEEPING )
  {
    send_to_char( "You can't see anything but stars!\n\r", ch );
    return;
  }

  if ( ch->position == POS_SLEEPING )
  {
    send_to_char( "You can't see anything, you're sleeping!\n\r", ch );
    return;
  }

  if ( !check_blind( ch ) )
    return;

  argument = one_argument( argument, arg1 );

  if ( arg1[0] == '\0' )
  {
    save_act = ch->act;
    SET_BIT( ch->act, PLR_BRIEF );
    do_look( ch, "auto" );
    ch->act = save_act;
    return;
  }

  if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
  {
    send_to_char( "They're not here.", ch );
    return;
  }
  else
  {
    if ( can_see( victim, ch ) )
    {
      act( AT_ACTION, "$n glances at you.", ch, NULL, victim, TO_VICT    );
      act( AT_ACTION, "$n glances at $N.",  ch, NULL, victim, TO_NOTVICT );
    }

    show_condition( ch, victim );
    return;
  }

  return;
}


void do_examine( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    BOARD_DATA *board;
    int dam;
    sh_int sn = -1;
    sh_int type = 0;
    int lang;

    if ( !argument )
    {
	bug( "do_examine: null argument.", 0);
	return;
    }

    if ( !ch )
    {
	bug( "do_examine: null ch.", 0);
	return;
    }

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Examine what?\n\r", ch );
	return;
    }

    sprintf( buf, "%s noprog", arg );
    do_look( ch, buf );

    /*
     * Support for looking at boards, checking equipment conditions,
     * and support for trigger positions by Thoric
     */
    if ( ( obj = get_obj_here( ch, arg ) ) != NULL )
    {
	if ( (board = get_board( obj )) != NULL )
	{
	   if ( board->num_posts )
	     ch_printf( ch, "There are about %d notes posted here.  Type 'note list' to list them.\n\r", board->num_posts );
	   else
	     send_to_char( "There aren't any notes posted here.\n\r", ch );
	}
        separate_obj( obj );
	switch ( obj->item_type )
	{
	default:
	    break;
        case ITEM_CARMOR:
	case ITEM_ARMOR:
	    if ( obj->value[1] == 0 )
	      obj->value[1] = obj->value[0];
	    if ( obj->value[1] == 0 )
	      obj->value[1] = 1;
	    dam = (sh_int) ((obj->value[0] * 10) / obj->value[1]);
	    strcpy( buf, "As you look more closely, you notice that it is ");
	    if (dam >= 10) strcat( buf, "in superb condition.");
       else if (dam ==  9) strcat( buf, "in very good condition.");
       else if (dam ==  8) strcat( buf, "in good shape.");
       else if (dam ==  7) strcat( buf, "showing a bit of wear.");
       else if (dam ==  6) strcat( buf, "a little run down.");
       else if (dam ==  5) strcat( buf, "in need of repair.");
       else if (dam ==  4) strcat( buf, "in great need of repair.");
       else if (dam ==  3) strcat( buf, "in dire need of repair.");
       else if (dam ==  2) strcat( buf, "very badly worn.");
       else if (dam ==  1) strcat( buf, "practically worthless.");
       else if (dam <=  0) strcat( buf, "broken.");
       else                strcat( buf, "in superb condition." );
            strcat( buf, "\n\r" );
            send_to_char( buf, ch );
        if(obj->item_type == ITEM_ARMOR )
            break;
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
                   found = TRUE;
                   break;
                }
             } 
          }
          if(found)
          {
             separate_obj(obj);
             ch_printf( ch, "The comlink inside the armor is set to frequency: &z(&gFrequency:&G %s&z)&w.\n\r", com_freq(tmp) );
          }
        }
            break;
	case ITEM_WEAPON:
           if( obj->value[3] < 0 || obj->value[3] >= top_weapon )
               ch_printf( ch, "This weapon is unlike any you can identify.\n\r"); 
           else
           {
              ch_printf( ch, "This appears to be %s %s.\n\r", IS_VOWEL( weapons_table[obj->value[3]]->name[0] ) ? "an"
                                                                                                                : "a", weapons_table[obj->value[3]]->name );
              sn = obj->value[3];
              type = weapons_table[sn]->type; /* initialized to 0 earlier. */
           }
	    dam = INIT_WEAPON_CONDITION - obj->value[0];
	    strcpy( buf, "As you look more closely, you notice that it is ");
	    if (dam ==  0) strcat( buf, "in superb condition.");
       else if (dam ==  1) strcat( buf, "in excellent condition.");
       else if (dam ==  2) strcat( buf, "in very good condition.");
       else if (dam ==  3) strcat( buf, "in good shape.");
       else if (dam ==  4) strcat( buf, "showing a bit of wear.");
       else if (dam ==  5) strcat( buf, "a little run down.");
       else if (dam ==  6) strcat( buf, "in need of repair.");
       else if (dam ==  7) strcat( buf, "in great need of repair.");
       else if (dam ==  8) strcat( buf, "in dire need of repair.");
       else if (dam ==  9) strcat( buf, "very badly worn.");
       else if (dam == 10) strcat( buf, "practically worthless.");
       else if (dam == 11) strcat( buf, "almost broken.");
       else if (dam == 12) strcat( buf, "broken.");
       else                strcat( buf, "in superb condition.");
	    strcat( buf, "\n\r" );
	    send_to_char( buf, ch );       
       switch( type )
       {
       default:
       case FWEAPON_NONE:
       case FWEAPON_BLUDGEON:
           if( sn != -1 && weapons_table[sn]->requires_ammo == TRUE )
              ch_printf( ch, "It has %d/%d units of charge remaining.\n\r", obj->value[4] , obj->value[5] );
           if( IS_SET( obj->extra_flags, ITEM_POISONED ) )
              ch_printf( ch, "It drips with a deadly poison.\n\r");
           break;
       case FWEAPON_AXE:
       case FWEAPON_BLADE:
       case FWEAPON_LIGHTSABER:
       case FWEAPON_SWORD:
       case FWEAPON_SPEAR:
            if( sn != -1 && weapons_table[sn]->requires_ammo == TRUE ) /* The sn check is prob unnecessary error checking */
               ch_printf( ch, "It has %d/%d units of charge remaining.\n\r", obj->value[4] , obj->value[5] );
            if(IS_SET( obj->extra_flags, ITEM_POISONED))
               ch_printf( ch, "The edge of the weapon has been burnished with an ample venom.\n\r");
           break;
       case FWEAPON_BLASTER:
         if (obj->blaster_setting == BLASTER_FULL)
	    ch_printf( ch, "It is set on FULL power.\n\r");
	 else if (obj->blaster_setting == BLASTER_HIGH)
 	    ch_printf( ch, "It is set on HIGH power.\n\r");
	 else if (obj->blaster_setting == BLASTER_NORMAL)
	    ch_printf( ch, "It is set on NORMAL power.\n\r");
	 else if (obj->blaster_setting == BLASTER_HALF)
	    ch_printf( ch, "It is set on HALF power.\n\r");
	 else if (obj->blaster_setting == BLASTER_LOW)
	    ch_printf( ch, "It is set on LOW power.\n\r");
	 else if (obj->blaster_setting == BLASTER_STUN)
	    ch_printf( ch, "It is set on STUN.\n\r");
         if( sn != -1 && weapons_table[sn]->requires_ammo == TRUE )
  	     ch_printf( ch, "It has from %d to %d shots remaining.\n\r", obj->value[4]/5 , obj->value[4] );
         if(IS_SET( obj->extra_flags, ITEM_POISONED) )
             ch_printf( ch, "It's blasts are poisonous.\n\r");
         break;
       case FWEAPON_SLUGTHROWER:
          if(sn != -1 && weapons_table[sn]->requires_ammo == TRUE )
          { /* All slugs probably should.... */
             ch_printf( ch, "It has %d/%d rounds left in the clip.\n\r", obj->value[4], obj->value[5] );
             ch_printf( ch, "The rounds are of 0.%dmm.\n\r", obj->value[2] );
          }
          if(IS_SET( obj->extra_flags, ITEM_POISONED))
              ch_printf( ch, "The rounds appear to be poisonous.\n\r");
          break;
       case FWEAPON_FLAMETHROWER:
          if( sn != -1 && weapons_table[sn]->requires_ammo == TRUE )        
              ch_printf( ch, "It has %d/%d fuel cells remaining in the fuel tank.\n\r", obj->value[4], obj->value[5] );
          if(IS_SET( obj->extra_flags, ITEM_POISONED ))
              ch_printf( ch, "There appears to be a poisonous acid in the fuel cells.\n\r");
	   break;
        }
           break;
	case ITEM_FOOD:
	    if ( obj->timer > 0 && obj->value[1] > 0 )
	      dam = (obj->timer * 10) / obj->value[1];
	    else
	      dam = 10;
	    strcpy( buf, "As you examine it carefully you notice that it " );
	    if (dam >= 10) strcat( buf, "is fresh.");
       else if (dam ==  9) strcat( buf, "is nearly fresh.");
       else if (dam ==  8) strcat( buf, "is perfectly fine.");
       else if (dam ==  7) strcat( buf, "looks good.");
       else if (dam ==  6) strcat( buf, "looks ok.");
       else if (dam ==  5) strcat( buf, "is a little stale.");
       else if (dam ==  4) strcat( buf, "is a bit stale.");
       else if (dam ==  3) strcat( buf, "smells slightly off.");
       else if (dam ==  2) strcat( buf, "smells quite rank.");
       else if (dam ==  1) strcat( buf, "smells revolting.");
       else if (dam <=  0) strcat( buf, "is crawling with maggots.");
	    strcat( buf, "\n\r" );
	    send_to_char( buf, ch );
	    break;
	case ITEM_SWITCH:
	case ITEM_LEVER:
	case ITEM_PULLCHAIN:
	    if ( IS_SET( obj->value[0], TRIG_UP ) )
		send_to_char( "You notice that it is in the up position.\n\r", ch );
	    else
		send_to_char( "You notice that it is in the down position.\n\r", ch );
	    break;
	case ITEM_BUTTON:
	    if ( IS_SET( obj->value[0], TRIG_UP ) )
		send_to_char( "You notice that it is depressed.\n\r", ch );
	    else
		send_to_char( "You notice that it is not depressed.\n\r", ch );
	    break;

/* Not needed due to check in do_look already
	case ITEM_PORTAL:
	    sprintf( buf, "in %s noprog", arg );
	    do_look( ch, buf );
	    break;
*/

        case ITEM_CORPSE_PC:
	case ITEM_CORPSE_NPC:
            {
		sh_int timerfrac = obj->timer;
		if ( obj->item_type == ITEM_CORPSE_PC )
		timerfrac = (int)obj->timer / 8 + 1; 

		switch (timerfrac)
		{
		    default:
			send_to_char( "This corpse has recently been slain.\n\r", ch );
			break;
		    case 4:
			send_to_char( "This corpse was slain a little while ago.\n\r", ch );
			break;
		    case 3:
			send_to_char( "A foul smell rises from the corpse, and it is covered in flies.\n\r", ch );
			break;
		    case 2:
			send_to_char( "A writhing mass of maggots and decay, you can barely go near this corpse.\n\r", ch );
			break;
		    case 1:
		    case 0:
			send_to_char( "Little more than bones, there isn't much left of this corpse.\n\r", ch );
			break;
		}
            }
	    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	      break;
	    send_to_char( "When you look inside, you see:\n\r", ch );
	    sprintf( buf, "in %s noprog", arg );
	    do_look( ch, buf );
	    break;
	
	case ITEM_DROID_CORPSE:
            {
		sh_int timerfrac = obj->timer;
		
		switch (timerfrac)
		{
		    default:
			send_to_char( "These remains are still smoking.\n\r", ch );
			break;
		    case 4:
			send_to_char( "The parts of this droid have cooled down completely.\n\r", ch );
			break;
		    case 3:
			send_to_char( "The broken droid components are beginning to rust.\n\r", ch );
			break;
		    case 2:
			send_to_char( "The pieces are completely covered in rust.\n\r", ch );
			break;
		    case 1:
		    case 0:
			send_to_char( "All that remains of it is a pile of crumbling rust.\n\r", ch );
			break;
		}
            }
	case ITEM_CONTAINER:
        case ITEM_HOLSTER:
        case ITEM_GRENADE_LAUNCHER:
        case ITEM_WORKSPACE:
	    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
  	       break;
	case ITEM_DRINK_CON:
	    send_to_char( "When you look inside, you see:\n\r", ch );
	    sprintf( buf, "in %s noprog", arg );
	    do_look( ch, buf );
            break;
        case ITEM_MAGAZINE:
            switch( obj->value[0] )
            {
            default:            sprintf( buf, "It has %d/%d unknown rounds.\n\r", obj->value[2], obj->value[1] ); break;
            case ITEM_AMMO:     sprintf( buf, "It has %d/%d charges of ammo.\n\r", obj->value[2], obj->value[1] ); break;
            case ITEM_BOLT:     sprintf( buf, "It has %d/%d energy bolts.\n\r", obj->value[2], obj->value[1] ); break;
            case ITEM_BATTERY:  sprintf( buf, "It has %d/%d battery charges.\n\r", obj->value[2], obj->value[1] ); break;
            case ITEM_FUELCELL: sprintf( buf, "It has %d/%d fuel cells.\n\r",       obj->value[2], obj->value[1] ); break;
            case ITEM_SLUGAMMO: sprintf( buf, "It has %d/%d slugammo rounds.\n\rThe rounds are of 0.%dmm\n\r", obj->value[2], obj->value[1], obj->value[3] ); break;
            }
            ch_printf( ch, buf );
            break;
        case ITEM_AMMO:
           ch_printf( ch, "It has %d charges.\n\r",
              obj->value[0] );
           break;
        case ITEM_BOLT:
           ch_printf( ch, "It has %d energy bolts.\n\r",
              obj->value[0] );
           break;
        case ITEM_BATTERY:
           ch_printf( ch, "It has %d units of charge.\n\r",
              obj->value[0] );
           break;
        case ITEM_SLUGAMMO:
           ch_printf( ch, "It has %d rounds in the clip.\n\r", obj->value[0] );
           ch_printf( ch, "The rounds are 0.%dmm.\n\r", obj->value[1] );
           break;
        case ITEM_FUELCELL:
           ch_printf( ch, "It has %d fuel cells.\n\r", obj->value[0] );
           break;
        case ITEM_INOCULATOR:
           ch_printf( ch, "It has %d uses left.\n\r", obj->value[0] );
           if( obj->value[1] || obj->value[3] )
               ch_printf( ch, "It is loaded.\n\r");
           else
               ch_printf( ch, "It is not loaded.\n\r" );
           break;
        case ITEM_MEDPAC:
           ch_printf( ch, "It has %d uses left.\n\r", obj->value[0] );
           break;
        case ITEM_COMLINK:
           ch_printf( ch, "It is set to frequency: &z(&gFrequency:&G %s&z)&w.", com_freq(obj) );
           break;
        case ITEM_HERB:
           ch_printf( ch, "There are %d ounces.\n\r", obj->value[1]);
           break;
        case ITEM_ZIGZAG:
           ch_printf( ch, "There are %d papers.\n\r", obj->value[1]);
           break;
        case ITEM_LANDMINE:
           if( obj->value[2] >= 0 && obj->value[2] < top_explosive )
              ch_printf( ch, "It appears to be a %s explosive.\n\r", explosive_table[obj->value[2]]->name );
           else
              ch_printf( ch, "It appears to be a %s explosive.\n\r", explosive_table[0]->name );
           if( obj->value[5] != 0 )
              ch_printf( ch, "It appears to be armed.\n\r" );
           break;
        case ITEM_GRENADE:
           if( obj->value[2] >= 0 && obj->value[2] < top_explosive )
              ch_printf( ch, "It appears to be a %s explosive.\n\r", explosive_table[obj->value[2]]->name );
           else
              ch_printf( ch, "It appears to be a %s explosive.\n\r", explosive_table[0]->name );
           if( obj->value[5] != 0 )
              ch_printf( ch, "It appears to be armed.\n\r" );
           ch_printf( ch, "Triggering mechanisms: %s \n\r", flag_string( obj->value[4], trigger_flags ) );
           break;
        case ITEM_DETONATOR:
           ch_printf( ch, "It appears to be linked to %d explosives.\n\r", obj->value[5] );
           break;
        case ITEM_CHEMICAL:
           if( obj->value[2] >= 0 && obj->value[2] < top_explosive )
              ch_printf( ch, "It appears to be a %s chemical.\n\r", explosive_table[obj->value[2]]->name );
           else
              ch_printf( ch, "It appears to be a %s chemical.\n\r", explosive_table[0]->name );
           break;
        case ITEM_DIAGRAM:
             ch_printf( ch, "This appears to be a %s diagram for ", obj->value[0] == WEAPON_LIST ? "weapon" 
                                                                                                 : "schematic" );
             if( obj->value[0] == WEAPON_LIST )
             {
                 if( obj->value[1] >= 0 && obj->value[1] < top_weapon )
                     ch_printf( ch, "ID: %d, %s.\n\r", obj->value[1], weapons_table[obj->value[1]]->name );
                 else
                     ch_printf( ch, "unknown.\n\r" );
             }
             else if( obj->value[0] == SCHEMATIC_LIST )
             {
                 if( obj->value[1] >= 0 && obj->value[1] < top_schematic ) 
                     ch_printf(ch, "ID: %d, %s.\n\r", obj->value[1], schematics_table[obj->value[1]]->name );
                 else
                     ch_printf(ch, "unknown.\n\r" );  
             }
             else
                 ch_printf( ch, "unknown.\n\r" );
              
            lang = find_lang(obj->value[3] );
            if( lang != -1 )
               ch_printf( ch, "It is written in the %s language.\n\r", lang_names[lang] );
            if( obj->value[5] > 0 )
               ch_printf( ch, "It has %d uses remaining.\n\r", obj->value[5] );
            break;
	}
	if ( IS_OBJ_STAT( obj, ITEM_COVERING ) )
	{
	    sprintf( buf, "under %s noprog", arg );
	    do_look( ch, buf );
	}
	oprog_examine_trigger( ch, obj );
	if( char_died(ch) || obj_extracted(obj) )
	  return;

	check_for_trap( ch, obj, TRAP_EXAMINE );
    }
    return;
}


void do_exits( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    EXIT_DATA *pexit;
    bool found;
    bool fAuto;

    set_char_color( AT_EXITS, ch );
    buf[0] = '\0';
    fAuto  = !str_cmp( argument, "auto" );

    if ( !check_blind( ch ) )
	return;

    strcpy( buf, fAuto ? "Exits:" : "Obvious exits:\n\r" );

    found = FALSE;
    for ( pexit = ch->in_room->first_exit; pexit; pexit = pexit->next )
    {
	if ( pexit->to_room
	&&  !IS_SET(pexit->exit_info, EX_HIDDEN) )
	{
	    found = TRUE;
	    if ( !fAuto )
	    {	
		if ( IS_SET(pexit->exit_info, EX_CLOSED) )
		{
		    sprintf( buf + strlen(buf), "&W%-5s - (closed)&w\n\r",
		    capitalize( dir_name[pexit->vdir] ) );
		}
		else if ( IS_SET(pexit->exit_info, EX_WINDOW) )
		{
		    sprintf( buf + strlen(buf), "&W%-5s - (window)&w\n\r",
		    capitalize( dir_name[pexit->vdir] ) );
		}
		else if ( IS_SET(pexit->exit_info, EX_xAUTO) )
		{
		   sprintf( buf + strlen(buf), "&W%-5s - %s&w\n\r",
		    capitalize( pexit->keyword ),
		    room_is_dark( pexit->to_room )
			?  "Too dark to tell"
			: pexit->to_room->name );
		}
		else
		    sprintf( buf + strlen(buf), "&W%-5s - %s&w\n\r",
		    capitalize( dir_name[pexit->vdir] ),
		    room_is_dark( pexit->to_room )
			?  "Too dark to tell"
			: pexit->to_room->name );
	    }
	    else
	    {
	        sprintf( buf + strlen(buf), "&W %s&w",
		    capitalize( dir_name[pexit->vdir] ) );
	    }
	}
    }

    if ( !found )
	strcat( buf, fAuto ? " none.\n\r" : "None.\n\r" );
    else
      if ( fAuto )
	strcat( buf, ".&w\n\r" );
    send_to_char( buf, ch );
    return;
}

char *	const	day_name	[] =
{
    "Atunda", "Katunda", "Satunda", "Datunda", "Natunda",
};

char *	const	month_name	[] =
{
    "Elona", "Kelona", "Selona", "Telona", "Nelona",
    "Helona", "Melona", "Yelona", "Relona", "Welona"
};

void do_time( CHAR_DATA *ch, char *argument )
{
    extern char str_boot_time[];
    extern char reboot_time[];
    char *suf;
    int day;

    day     = time_info.day + 1;

	 if ( day > 4 && day <  20 ) suf = "th";
    else if ( day % 10 ==  1       ) suf = "st";
    else if ( day % 10 ==  2       ) suf = "nd";
    else if ( day % 10 ==  3       ) suf = "rd";
    else                             suf = "th";

    set_char_color( AT_YELLOW, ch );
    ch_printf( ch,
        "Coruscant Standard Time:\n\r"
	"It is %d:%2.2d %s, Today is %s, %d%s of %s, of year %d.\n\r"  
        "The mud started up at :   %s\r"
        "The system time is    :   %s\r"
        "Next Reboot is set for:   %s\r",

	(time_info.hour % 12 == 0) ? 12 : time_info.hour % 12,
        time_info.minute, 
	time_info.hour >= 12 ? "pm" : "am",
	day_name[day % 5],
	day, suf,
	month_name[time_info.month],
        time_info.year,
	str_boot_time,
	(char *) ctime( &current_time ),
	reboot_time
	);

    return;
}


/*
void do_weather( CHAR_DATA *ch, char *argument )
{
    static char * const sky_look[4] =
    {
	"cloudless",
	"cloudy",
	"rainy",
	"lit by flashes of lightning"
    };

    if ( !IS_OUTSIDE(ch) )
    {
	send_to_char( "You can't see the sky from here.\n\r", ch );
	return;
    }
    if(NO_WEATHER_SEC(ch->in_room->sector_type) )
    {
        send_to_char( "You can't see the sky from here.\n\r", ch);
        return;
     }
    set_char_color( AT_BLUE, ch );
    ch_printf( ch, "The sky is %s and %s.\n\r",
	sky_look[weather_info.sky],
	weather_info.change >= 0
	? "a warm southerly breeze blows"
	: "a cold northern gust blows"
	);
    return;
}
*/
/*
 * Produce a description of the weather based on area weather using
 * the following sentence format:
 *		<combo-phrase> and <single-phrase>.
 * Where the combo-phrase describes either the precipitation and
 * temperature or the wind and temperature. The single-phrase
 * describes either the wind or precipitation depending upon the
 * combo-phrase.
 * Last Modified: July 31, 1997
 * Fireblade - Under Construction
 */
void do_weather(CHAR_DATA *ch, char *argument)
{
	char *combo, *single;
	char buf[MAX_INPUT_LENGTH];
	int temp, precip, wind;	

	if ( !IS_OUTSIDE(ch) || NO_WEATHER_SECT(ch->in_room->sector_type))
	{
	    ch_printf(ch, "You can't see the sky from here.\n\r");
	    return;
	}

 	temp = (ch->in_room->area->weather->temp + 3*weath_unit - 1)/
		weath_unit;
	precip = (ch->in_room->area->weather->precip + 3*weath_unit - 1)/
		weath_unit;
	wind = (ch->in_room->area->weather->wind + 3*weath_unit - 1)/
		weath_unit;
	
	if ( precip >= 3 )
	{
	    combo = preciptemp_msg[precip][temp];
	    single = wind_msg[wind];
	}
	else
	{
	    combo = windtemp_msg[wind][temp];
	    single = precip_msg[precip];
	}
	
	sprintf(buf, "%s and %s.\n\r", combo, single);
	
	set_char_color(AT_BLUE, ch);
	
	ch_printf(ch, buf);
}

/*
 * Moved into a separate function so it can be used for other things
 * ie: online help editing				-Thoric
 */
HELP_DATA *get_help( CHAR_DATA *ch, char *argument )
{
    char argall[MAX_INPUT_LENGTH];
    char argone[MAX_INPUT_LENGTH];
    char argnew[MAX_INPUT_LENGTH];
    HELP_DATA *pHelp;
    int lev;

    if ( argument[0] == '\0' )
	argument = "summary";

    if ( isdigit(argument[0]) )
    {
	lev = number_argument( argument, argnew );
	argument = argnew;
    }
    else
	lev = -2;
    /*
     * Tricky argument handling so 'help a b' doesn't match a.
     */
    argall[0] = '\0';
    while ( argument[0] != '\0' )
    {
	argument = one_argument( argument, argone );
	if ( argall[0] != '\0' )
	    strcat( argall, " " );
	strcat( argall, argone );
    }

    for ( pHelp = first_help; pHelp; pHelp = pHelp->next )
    {
	if ( pHelp->level > get_trust( ch ) )
	    continue;
	if ( lev != -2 && pHelp->level != lev )
	    continue;

	if ( is_name( argall, pHelp->keyword ) )
	    return pHelp;
    }

    return NULL;
}


/*
 * Now this is cleaner
 */
void do_help( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;

    if ( (pHelp = get_help( ch, argument )) == NULL )
    {
	send_to_char( "No help on that word.\n\r", ch );
	return;
    }

    if ( pHelp->level >= 0 && str_cmp( argument, "imotd" ) )
    {
	send_to_pager( pHelp->keyword, ch );
	send_to_pager( "\n\r", ch );
    }

    if ( !IS_NPC(ch) && IS_SET( ch->act , PLR_SOUND ) )
        send_to_pager( "!!SOUND(help.wav)\n\r", ch );
        send_to_pager( "\n\r", ch );
    /*
     * Strip leading '.' to allow initial blanks.
     */
    if ( pHelp->text[0] == '.' )
	send_to_pager_color( pHelp->text+1, ch );
    else
	send_to_pager_color( pHelp->text  , ch );
    return;
}

/*
 * Help editor							-Thoric
 */
void do_hedit( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;

    if ( !ch->desc )
    {
	send_to_char( "You have no descriptor.\n\r", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_HELP_EDIT:
	  if ( (pHelp = ch->dest_buf) == NULL )
	  {
		bug( "hedit: sub_help_edit: NULL ch->dest_buf", 0 );
		stop_editing( ch );
		return;
	  }
	  STRFREE( pHelp->text );
	  pHelp->text = copy_buffer( ch );
	  stop_editing( ch );
	  return;
    }
    if ( (pHelp = get_help( ch, argument )) == NULL )	/* new help */
    {
	char argnew[MAX_INPUT_LENGTH];
	int lev;

	if ( isdigit(argument[0]) )
	{
	    lev = number_argument( argument, argnew );
	    argument = argnew;
	}
	else
	    lev = get_trust(ch);
	CREATE( pHelp, HELP_DATA, 1 );
	pHelp->keyword = STRALLOC( strupper(argument) );
	pHelp->text    = STRALLOC( "" );
	pHelp->level   = lev;
	add_help( pHelp );
    }
    ch->substate = SUB_HELP_EDIT;
    ch->dest_buf = pHelp;
    start_editing( ch, pHelp->text );
}

/*
 * Stupid leading space muncher fix				-Thoric
 */
char *help_fix( char *text )
{
    char *fixed;

    if ( !text )
      return "";
    fixed = strip_cr(text);
    if ( fixed[0] == ' ' )
      fixed[0] = '.';
    return fixed;
}

void do_hset( CHAR_DATA *ch, char *argument )
{
    HELP_DATA *pHelp;
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];

    smash_tilde( argument );
    argument = one_argument( argument, arg1 );
    if ( arg1[0] == '\0' )
    {
	send_to_char( "Syntax: hset <field> [value] [help page]\n\r",	ch );
	send_to_char( "\n\r",						ch );
	send_to_char( "Field being one of:\n\r",			ch );
	send_to_char( "  level keyword remove save\n\r",		ch );
	return;
    }

    if ( !str_cmp( arg1, "save" ) )
    {
	FILE *fpout;

	log_string_plus( "Saving help.are...", LOG_NORMAL, LEVEL_GREATER );

	rename( "help.are", "help.are.bak" );
	fclose( fpReserve );
	if ( ( fpout = fopen( "help.are", "w" ) ) == NULL )
	{
	   bug( "hset save: fopen", 0 );
	   perror( "help.are" );
	   fpReserve = fopen( NULL_FILE, "r" );
	   return;
	}
    
	fprintf( fpout, "#HELPS\n\n" );
	for ( pHelp = first_help; pHelp; pHelp = pHelp->next )
	    fprintf( fpout, "%d %s~\n%s~\n\n",
			pHelp->level, pHelp->keyword, help_fix(pHelp->text) );

	fprintf( fpout, "0 $~\n\n\n#$\n" );
	fclose( fpout );
	fpReserve = fopen( NULL_FILE, "r" );
	if(ch)
	  send_to_char( "Saved.\n\r", ch );
	return;
    }
    if ( str_cmp( arg1, "remove" ) )
	argument = one_argument( argument, arg2 );

    if ( (pHelp = get_help( ch, argument )) == NULL )
    {
	send_to_char( "Cannot find help on that subject.\n\r", ch );
	return;
    }
    if ( !str_cmp( arg1, "remove" ) )
    {
	UNLINK( pHelp, first_help, last_help, next, prev );
	STRFREE( pHelp->text );
	STRFREE( pHelp->keyword );
	DISPOSE( pHelp );
	send_to_char( "Removed.\n\r", ch );
	return;
    }
    if ( !str_cmp( arg1, "level" ) )
    {
	pHelp->level = atoi( arg2 );
	send_to_char( "Done.\n\r", ch );
	return;
    }
    if ( !str_cmp( arg1, "keyword" ) )
    {
	STRFREE( pHelp->keyword );
	pHelp->keyword = STRALLOC( strupper(arg2) );
	send_to_char( "Done.\n\r", ch );
	return;
    }

    do_hset( ch, "" );
}

/*
 * Show help topics in a level range				-Thoric
 * Idea suggested by Gorog
 */
void do_hlist( CHAR_DATA *ch, char *argument )
{
    int min, max, minlimit, maxlimit, cnt;
    char arg[MAX_INPUT_LENGTH];
    HELP_DATA *help;

    maxlimit = get_trust(ch);
    minlimit = maxlimit >= LEVEL_GREATER ? -1 : 0;
    argument = one_argument( argument, arg );
    if ( arg[0] != '\0' )
    {
	min = URANGE( minlimit, atoi(arg), maxlimit );
	if ( argument[0] != '\0' )
	    max = URANGE( min, atoi(argument), maxlimit );
	else
	    max = maxlimit;
    }
    else
    {
	min = minlimit;
	max = maxlimit;
    }
    set_pager_color( AT_GREEN, ch );
    pager_printf( ch, "Help Topics in level range %d to %d:\n\r\n\r", min, max );
    for ( cnt = 0, help = first_help; help; help = help->next )
	if ( help->level >= min && help->level <= max )
	{
	    pager_printf( ch, "  %3d %s\n\r", help->level, help->keyword );
	    ++cnt;
	}
    if ( cnt )
	pager_printf( ch, "\n\r%d pages found.\n\r", cnt );
    else
	send_to_char( "None found.\n\r", ch );
}


/* 
 * New do_who with WHO REQUEST, clan, race and homepage support.  -Thoric
 *
 * Latest version of do_who eliminates redundant code by using linked lists.
 * Shows imms separately, indicates guest and retired immortals.
 * Narn, Oct/96
 */
void do_who( CHAR_DATA *ch, char *argument )
{
    char foo[MAX_STRING_LENGTH];
    char nhelper[MAX_STRING_LENGTH];
    char fsaken[MAX_STRING_LENGTH];
    char stupido[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH];
    bool matchingclan;
    char clan_name[MAX_INPUT_LENGTH];
    char invis_str[MAX_INPUT_LENGTH];
    char char_name[MAX_INPUT_LENGTH];
    char extra_title[MAX_STRING_LENGTH];
    char race_text[MAX_INPUT_LENGTH];
    DESCRIPTOR_DATA *d;
    int iRace;
    int iLevelLower;
    int iLevelUpper;
    int nNumber;
    int nMatch;
    bool rgfRace[MAX_RACE];
    bool fRaceRestrict;
    bool fImmortalOnly;
    bool fShowHomepage;
    bool fClanMatch; /* SB who clan */
    CLAN_DATA *pClan;

    WHO_DATA *cur_who = NULL;
    WHO_DATA *next_who = NULL;
 
    WHO_DATA *first_mortal = NULL;
    WHO_DATA *first_newbie = NULL;
    WHO_DATA *first_imm = NULL;

    /*
     * Set default arguments.
     */
    iLevelLower    = 0;
    iLevelUpper    = MAX_LEVEL;
    fRaceRestrict  = FALSE;
    fImmortalOnly  = FALSE;
    fShowHomepage  = FALSE;
    fClanMatch	   = FALSE; /* SB who clan  */
 
    if( ch == NULL )
        return;

    for ( iRace = 0; iRace < MAX_RACE; iRace++ )
	rgfRace[iRace] = FALSE;

    /*
     * Parse arguments.
     */
    nNumber = 0;
    for ( ;; )
    {
	char arg[MAX_STRING_LENGTH];

	argument = one_argument( argument, arg );
	if ( arg[0] == '\0' )
	    break;

	if ( is_number( arg ) )
	{
	    switch ( ++nNumber )
	    {
	    case 1: iLevelLower = atoi( arg ); break;
	    case 2: iLevelUpper = atoi( arg ); break;
	    default:
		send_to_char( "Only two level numbers allowed.\n\r", ch );
		return;
	    }
	}
	else
	{
	    if ( strlen(arg) < 3 )
	    {
		send_to_char( "Be a little more specific please.\n\r", ch );
		return;
	    }

	    /*
	     * Look for classes to turn on.
	     */
            
	    if ( !str_cmp( arg, "imm" ) || !str_cmp( arg, "gods" ) )
		fImmortalOnly = TRUE;
	    else
	    {
		for ( iRace = 0; iRace < MAX_RACE; iRace++ )
		{
		    if ( !str_cmp( arg, race_table[iRace]->name ) )
		    {
			rgfRace[iRace] = TRUE;
			break;
		    }
		}
		if ( iRace != MAX_RACE )
		  fRaceRestrict = TRUE;

		if ( iRace == MAX_RACE 
 		 && fClanMatch == FALSE )
		{
		    send_to_char( "That's not a race, or organization.\n\r", ch );
		    return;
		}
	    }
	}
    }

    /*
     * Now find matching chars.
     */
    nMatch = 0;
    buf[0] = '\0';
    set_pager_color( AT_PLAIN, ch );

/* start from last to first to get it in the proper order */
    for ( d = last_descriptor; d; d = d->prev )
    {
	CHAR_DATA *wch;
	char const *race;

	if ( (d->connected != CON_PLAYING && d->connected != CON_EDITING && d->connected != CON_CRAFTING && d->connected != CON_SELF_DESTRUCT )
	|| ( !is_wizvis( ch, d->character ) )
	|| d->original)
	    continue;
	wch   = d->original ? d->original : d->character;
	if ( wch->top_level < iLevelLower
	||   wch->top_level > iLevelUpper 
	|| ( fImmortalOnly  && wch->top_level < LEVEL_IMMORTAL )
	|| ( fRaceRestrict && !rgfRace[wch->race] )
	|| ( fClanMatch && ( pClan != wch->pcdata->clan ))  /* SB */ )
	    continue;

	nMatch++;

	if ( fShowHomepage
	&&   wch->pcdata->homepage
	&&   wch->pcdata->homepage[0] != '\0' )
	  sprintf( char_name, "<A HREF=\"%s\">%s</A>",
		show_tilde( wch->pcdata->homepage ), wch->name );
	else
	  strcpy( char_name, "" );

	sprintf( race_text, "(%s) ", race_table[wch->race]->name);
	race = race_text;

	switch ( wch->top_level )
	{
	default: break;
	case 200: race = "The Ghost in the Machine";	break;
	case MAX_LEVEL -  0: race = "&W(&CExecutive&W)";	break;
	case MAX_LEVEL -  1: race = "&W(&cAdministrator&W)";	break;
	case MAX_LEVEL -  2: race = "&W(&BSupervisor&W)";	break;
	case MAX_LEVEL -  3: race = "&W(&bBuilder&W)";   	break;
	case MAX_LEVEL -  4: race = "&W(&zEnforcer&W)"; 	break;
	case MAX_LEVEL -  5: race = "&W(&wIntern&W)";           break;
        case MAX_LEVEL -  6: race = "&W(&wIntern&W)";            break;
	}
        strcpy( foo, wch->pcdata->title );
        if ( !nifty_is_name(wch->name, stripclr(foo) ) && (ch->top_level >= LEVEL_IMMORTAL || IS_AFFECTED(ch, AFF_TRUESIGHT) ) )
  	    sprintf( extra_title , " [%s]" , wch->name );
          else
            strcpy(extra_title, "");
        
        if ( IS_RETIRED( wch ) )
          race = "Retired"; 
        else if ( IS_GUEST( wch ) )
          race = "Guest"; 
	else if ( wch->pcdata->rank && wch->pcdata->rank[0] != '\0' )
	  race = wch->pcdata->rank;

	if ( wch->pcdata->clan )
	{
          CLAN_DATA *pclan = wch->pcdata->clan;
	    
	  strcpy( clan_name, " (" );

          {
             sh_int sn;
             if (wch->pcdata->rank_sn != -1 )
                sn = wch->pcdata->rank_sn;
             else
                sn = rank_slot_to_sn( pclan, wch->pcdata->clanlevel );
             if( sn != -1 )
                strcat( clan_name, pclan->ranks[sn]->name );
             else
                strcat( clan_name, "Default" );
          }
	  strcat( clan_name, ", " );
	  strcat( clan_name, pclan->name );
	  strcat( clan_name, ")" );
	}
	else
	  clan_name[0] = '\0';

	if ( IS_SET(wch->pcdata->flags, PCFLAG_PCOUNCIL ) )
	  strcpy( nhelper, " &z&b(&cP&Clayer&z&cC&Council&z&b)&w " );
	else
	  nhelper[0] = '\0';	

	if ( IS_SET(wch->pcdata->flags, PCFLAG_FORSAKEN) )
	  strcpy( fsaken, " &z(&RHERETIC&z)&w " );
	else
	  fsaken[0] = '\0';	

	if ( IS_SET(wch->pcdata->flags, PCFLAG_STUPID) )
	  strcpy( stupido, " &z(&GSee:&R HELP ROCK&z)&w " );
	else
	  stupido[0] = '\0';	
	
/*added by Shriak for Omikron, if your not in that clan,
 keep it secret, and if your not in any clan then you dont
 need to know who's in what clan 
*/
	   matchingclan = FALSE; 

	if (IS_IMMORTAL(ch))
	   matchingclan = TRUE;
	else if (!ch->pcdata || !wch->pcdata)
        {
		matchingclan = FALSE;
        }
	else if (!ch->pcdata->clan || !wch->pcdata->clan )
        {
		matchingclan = FALSE;
        }     
	else if ( ch->pcdata->clan == wch->pcdata->clan )
        {
			matchingclan = TRUE;
        }
       else if ( ch->pcdata->clan->mainclan )
	{
		if ( ch->pcdata->clan->mainclan == wch->pcdata->clan)
			matchingclan = TRUE;
		else
			matchingclan = FALSE;
	}
       else if ( wch->pcdata->clan->mainclan )
	{
		if ( ch->pcdata->clan == wch->pcdata->clan->mainclan)
			matchingclan = TRUE;
		else
			matchingclan = FALSE;
	}
	if( matchingclan == FALSE)
	  clan_name[0] = '\0';


	if ( IS_SET(wch->act, PLR_WIZINVIS) )
	  sprintf( invis_str, "(%d) ", wch->pcdata->wizinvis );
	else
	  invis_str[0] = '\0';
	
	sprintf( buf, "&G&W%s&W^x %s%s%s%s&W^x %s%s%s%s%s%s^x\n\r",
            race,
	    invis_str,
	    IS_SET(wch->act, PLR_AFK ) ? "[AFK]  " : "",
	    char_name,
	    wch->pcdata->title,
            extra_title,
	    clan_name,
	    nhelper,
	    fsaken,
            stupido,
       IS_SET(wch->act, PLR_KILLER) ? " &z<&GW&ganted &Gf&gor &GM&gurder&z>&w " : "&w" );
          /*  
           * This is where the old code would display the found player to the ch.
           * What we do instead is put the found data into a linked list
           */ 

          /* First make the structure. */
          CREATE( cur_who, WHO_DATA, 1 );
          cur_who->text = str_dup( buf );
          if ( IS_IMMORTAL( wch ) )
            cur_who->type = WT_IMM;
          else if ( IS_SET(wch->act, PLR_KILLER) )
            cur_who->type = WT_MORTAL;
          else if ( get_trust( wch ) <= 51 )
            cur_who->type = WT_NEWBIE;
          else
            cur_who->type = WT_MORTAL;
          
          /* Then put it into the appropriate list. */
          switch ( cur_who->type )
          {
            case WT_MORTAL:
              cur_who->next = first_mortal;
              first_mortal = cur_who;
              break;
            case WT_IMM:
              cur_who->next = first_imm;
              first_imm = cur_who;
              break;
            case WT_NEWBIE:
              cur_who->next = first_newbie;
              first_newbie = cur_who;
              break;
            
          }

    }


    /* Ok, now we have three separate linked lists and what remains is to 
     * display the information and clean up.
     */

     /* Deadly list removed for swr ... now only 2 lists */

    if ( first_newbie )
    {
       send_to_pager( "\n\r&b------------------------------&w&r[ &GProtected Citizens&w&r ]&b-------------------------------&w\n\r\n\r", ch );
    }

    for ( cur_who = first_newbie; cur_who; cur_who = next_who )
    {
      send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      DISPOSE( cur_who->text );
      DISPOSE( cur_who ); 
    } 


    if ( first_mortal )
    {
       send_to_pager( "\n\r&b------------------------------&w&r[ &GGalactic Citizens&w&r ]&b-------------------------------&w\n\r\n\r", ch );
    }

    for ( cur_who = first_mortal; cur_who; cur_who = next_who )
    {
      send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      DISPOSE( cur_who->text );
      DISPOSE( cur_who ); 
    } 

    if ( first_imm )
    {
       send_to_pager(  "\n\r&b------------------------------&w&r[ &GOmnipresent Beings&w&r ]&b-------------------------------&w\n\r\n\r", ch );
    }

    for ( cur_who = first_imm; cur_who; cur_who = next_who )
    {
      send_to_pager( cur_who->text, ch );
      next_who = cur_who->next;
      DISPOSE( cur_who->text );
      DISPOSE( cur_who );
    }

    set_char_color( AT_YELLOW, ch );
    ch_printf( ch, "%d player%s.\n\r", nMatch, nMatch == 1 ? "" : "s" );
    return;
}


void do_compare( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    OBJ_DATA *obj1;
    OBJ_DATA *obj2;
    int value1;
    int value2;
    char *msg;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );
    if ( arg1[0] == '\0' )
    {
	send_to_char( "Compare what to what?\n\r", ch );
	return;
    }

    if ( ( obj1 = get_obj_carry( ch, arg1 ) ) == NULL )
    {
	send_to_char( "You do not have that item.\n\r", ch );
	return;
    }

    if ( arg2[0] == '\0' )
    {
	for ( obj2 = ch->first_carrying; obj2; obj2 = obj2->next_content )
	{
	    if ( obj2->wear_loc != WEAR_NONE
	    &&   can_see_obj( ch, obj2 )
	    &&   obj1->item_type == obj2->item_type
	    && ( obj1->wear_flags & obj2->wear_flags & ~ITEM_TAKE) != 0 )
		break;
	}

	if ( !obj2 )
	{
	    send_to_char( "You aren't wearing anything comparable.\n\r", ch );
	    return;
	}
    }
    else
    {
	if ( ( obj2 = get_obj_carry( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n\r", ch );
	    return;
	}
    }

    msg		= NULL;
    value1	= 0;
    value2	= 0;

    if ( obj1 == obj2 )
    {
	msg = "You compare $p to itself.  It looks about the same.";
    }
    else if ( obj1->item_type != obj2->item_type )
    {
	msg = "You can't compare $p and $P.";
    }
    else
    {
	switch ( obj1->item_type )
	{
	default:
	    msg = "You can't compare $p and $P.";
	    break;
        case ITEM_CARMOR:
	case ITEM_ARMOR:
	    value1 = obj1->value[0];
	    value2 = obj2->value[0];
	    break;

	case ITEM_WEAPON:
	    value1 = obj1->value[1] + obj1->value[2];
	    value2 = obj2->value[1] + obj2->value[2];
	    break;
	}
    }

    if ( !msg )
    {
	     if ( value1 == value2 ) msg = "$p and $P look about the same.";
	else if ( value1  > value2 ) msg = "$p looks better than $P.";
	else                         msg = "$p looks worse than $P.";
    }

    act( AT_PLAIN, msg, ch, obj1, obj2, TO_CHAR );
    return;
}



void do_where( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    DESCRIPTOR_DATA *d;
    bool found;

    if (get_trust(ch) < LEVEL_IMMORTAL)
    {
       send_to_char( "If only life were really that simple...\n\r" , ch);
       return;
    }    

    one_argument( argument, arg );

    set_pager_color( AT_PERSON, ch );
    if ( arg[0] == '\0' )
    {
        if (get_trust(ch) >= LEVEL_IMMORTAL)
            send_to_pager( "&WPlayers logged in:\n\r", ch );
        else
           pager_printf( ch, "Players near you in %s:\n\r", ch->in_room->area->name );
	found = FALSE;
	for ( d = first_descriptor; d; d = d->next )
	    if ( (d->connected == CON_PLAYING || d->connected == CON_EDITING || d->connected == CON_SELF_DESTRUCT || d->connected == CON_CRAFTING )
	    && ( victim = d->character ) != NULL
	    &&   !IS_NPC(victim)
	    &&   victim->in_room
	    &&   (victim->in_room->area == ch->in_room->area || get_trust(ch) >= LEVEL_IMMORTAL )
	    &&   can_see( ch, victim ) )
	    {
		found = TRUE;
		pager_printf( ch, "%-28s %s(%d)\n\r",
		    victim->name, victim->in_room->name, victim->in_room->vnum );
	    }
	if ( !found )
	    send_to_char( "None\n\r", ch );
    }
    else
    {
	found = FALSE;
	for ( victim = first_char; victim; victim = victim->next )
	    if ( victim->in_room
	    &&   victim->in_room->area == ch->in_room->area
	    &&   !IS_AFFECTED(victim, AFF_HIDE)
	    &&   !IS_AFFECTED(victim, AFF_SNEAK)
	    &&   can_see( ch, victim )
	    &&   is_name( arg, victim->name ) )
	    {
		found = TRUE;
		pager_printf( ch, "%-28s %s\n\r",
		    PERS(victim, ch), victim->in_room->name );
		break;
	    }
	if ( !found )
	    act( AT_PLAIN, "You didn't find any $T.", ch, NULL, arg, TO_CHAR );
    }

    return;
}




void do_consider( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    char *msg;
    int diff;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Consider killing whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They're not here.\n\r", ch );
	return;
    }

    diff = ( victim->top_level - ch->top_level ) * 10 ;

    diff += (int) (victim->max_hit - ch->max_hit) / 10;

	 if ( diff <= -200) msg = "$N looks like a feather!";
    else if ( diff <= -150) msg = "Hey! Where'd $N go?";
    else if ( diff <= -100) msg = "Easy as picking off womp rats at beggers canyon!";
    else if ( diff <=  -50) msg = "$N is a wimp.";
    else if ( diff <=    0) msg = "$N looks weaker than you.";
    else if ( diff <=   50) msg = "$N looks about as strong as you.";
    else if ( diff <=  100) msg = "It would take a bit of luck...";
    else if ( diff <=  150) msg = "It would take a lot of luck, and a really big blaster!";
    else if ( diff <=  200) msg = "Why don't you just attack a star destoyer with a vibroblade?";
    else                    msg = "$N is built like an AT-AT!";
    act( AT_CONSIDER, msg, ch, NULL, victim, TO_CHAR );

    return;
}



/*
 * Place any skill types you don't want them to be able to practice
 * normally in this list.  Separate each with a space.
 * (Uses an is_name check). -- Altrag
 */
#define CANT_PRAC "Tongue"

void do_practice( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    int sn;
    bool skillSpell = FALSE;
    if ( IS_NPC(ch) )
	return;
    int percent;
    int weapon_mastery;

    if ( argument[0] == '\0' )
    {
	int	col;
	sh_int	lasttype, cnt;

        weapon_mastery = knows_skill(ch, gsn_weapons_master) ? WEAPON_MASTER_BONUS : 0;

	col = cnt = 0;	lasttype = SKILL_UNKNOWN;
	for ( sn = 0; sn < top_sn; sn++ )
	{
	    if ( !skill_table[sn]->name )
		break;

            if ( skill_table[sn]->guild < 0 || skill_table[sn]->guild >= MAX_ABILITY ) //|| !str_cmp(skill_table[sn]->name, "unknown"))
                continue;
/*            if( firstRun == TRUE ) 
	    {
		if ( col % 3 != 0 )
		    send_to_pager( "\n\r", ch );
	      send_to_pager(
"&z&c--------------------------------&O[&zSpells&O]&c---------------------------------&C\n\r", ch);
		col = 0;
                firstRun = FALSE;
	    }
 */
	    if ( skill_table[sn]->type != lasttype )
	    {
		if ( skillSpell && !cnt )
		    send_to_pager( "                                (none)\n\r", ch );
		else
		if ( col % 3 != 0 )
		    send_to_pager( "\n\r", ch );
		pager_printf( ch,
"&z&c--------------------------------&O[&z%ss&O]&c---------------------------------\n\r&C",
			 skill_tname[skill_table[sn]->type]);
		col = cnt = 0;
                if( skillSpell == FALSE && skill_table[sn]->type == SKILL_SPELL ) 
                    skillSpell = TRUE;
	    }
	    lasttype = skill_table[sn]->type;
            
            if ( skill_table[sn]->guild < 0 || skill_table[sn]->guild >= MAX_ABILITY )
                continue;
                
	    if (  ch->pcdata->learned[sn] <= 0  &&  ch->skill_level[skill_table[sn]->guild] < skill_table[sn]->min_level )
 	        continue;

            if( IS_SET(ch->pcdata->flags, PCFLAG_HIDE_SKILLS ) && ( skill_table[sn]->alignment - ch->alignment > 1000 ) )
                continue;  
	    if ( ch->pcdata->learned[sn] == 0
	    &&   SPELL_FLAG(skill_table[sn], SF_SECRETSKILL) )
		continue;

	    ++cnt;
            percent = ch->pcdata->learned[sn] + ch->pcdata->item_bonus[sn];

            percent = ch->pcdata->learned[sn] == 0 ? 0
                                                   : UMAX(1, percent);
            if( skill_table[sn]->type == SKILL_WEAPON ) 
                percent += weapon_mastery;

            if(!str_cmp(skill_tname[skill_table[sn]->type], "Spell") )
            {
               if(skill_table[sn]->alignment >= 400)
                  pager_printf( ch, "&B+%17s &G%3d%%  ",
                      skill_table[sn]->name, percent );
               else if(skill_table[sn]->alignment <= -400)
                  pager_printf( ch, "&R-%17s &G%3d%%  ",
                      skill_table[sn]->name, percent );
               else
                  pager_printf( ch, "&C%18s &G%3d%%  ",
                      skill_table[sn]->name, percent );
            }
            else
  	       pager_printf( ch, "&C%18s &G%3d%%  ",
	 	   skill_table[sn]->name, percent );
	    if ( ++col % 3 == 0 )
		send_to_pager( "\n\r", ch );
	}
        // end of for loop
	if ( col % 3 != 0 )
	    send_to_pager( "\n\r", ch );
        // new loop for added skills
        col = 0;
        pager_printf( ch,
"&z&c--------------------------------&O[&z%ss&O]&c---------------------------------\n\r&C",
                         "Extra");
        for( sn = 0; sn < top_sn; sn++ )
        {
           if( skill_table[sn]->type != SKILL_SPELL && skill_table[sn]->type != SKILL_SKILL && skill_table[sn]->type != SKILL_DESIGN )
               continue;
           if( ch->pcdata->item_skill[sn] > 0 )
           {      
               percent = UMAX(1, 100 + ch->pcdata->item_bonus[sn] );     
               if(!str_cmp(skill_tname[skill_table[sn]->type], "Spell") )
               {
                  if(skill_table[sn]->alignment >= 400)
                      pager_printf( ch, "&B+%17s &G%3d%%  ",
                          skill_table[sn]->name, percent );
                  else if(skill_table[sn]->alignment <= -400)
                      pager_printf( ch, "&R-%17s &G%3d%%  ",
                          skill_table[sn]->name, percent );
                  else
                      pager_printf( ch, "&C%18s &G%3d%%  ",
                          skill_table[sn]->name, percent );
              } 
              else
                  pager_printf( ch, "&C%18s &G%3d%%  ",
                      skill_table[sn]->name, percent );
              if ( ++col % 3 == 0 )
                  send_to_pager( "\n\r", ch );
           }
       }

    }
   else
    {
	CHAR_DATA *mob;
	int adept;
	bool can_prac = TRUE;

	if ( !IS_AWAKE(ch) )
	{
	    send_to_char( "In your dreams, or what?\n\r", ch );
	    return;
	}

	for ( mob = ch->in_room->first_person; mob; mob = mob->next_in_room )
	    if ( IS_NPC(mob) && IS_SET(mob->act, ACT_PRACTICE) )
		break;

	if ( !mob )
	{
	    send_to_char( "You can't do that here.\n\r", ch );
	    return;
	}

	
	sn = skill_lookup( argument );
   
        if ( sn == -1 )
        {
            act( AT_TELL, "$n tells you 'I've never heard of that one...'",
		mob, NULL, ch, TO_VICT );
	    return;
        }
	
	if ( skill_table[sn]->guild < 0  || skill_table[sn]->guild >= MAX_ABILITY )
        {
	    act( AT_TELL, "$n tells you 'I cannot teach you that...'",
		mob, NULL, ch, TO_VICT );
	    return;
	}
	
	if ( can_prac &&  !IS_NPC(ch)
	&&   ch->skill_level[skill_table[sn]->guild] < skill_table[sn]->min_level )
	{
	    act( AT_TELL, "$n tells you 'You're not ready to learn that yet...'",
		mob, NULL, ch, TO_VICT );
	    return;
	}

	if ( is_name( skill_tname[skill_table[sn]->type], CANT_PRAC ) )
	{
	    act( AT_TELL, "$n tells you 'I do not know how to teach that.'",  
		  mob, NULL, ch, TO_VICT );
	    return;
	}

	/*
	 * Skill requires a special teacher
	 */
	if ( skill_table[sn]->teachers && skill_table[sn]->teachers[0] != '\0' )
	{
	    sprintf( buf, "%d", mob->pIndexData->vnum );
	    if ( !is_name( buf, skill_table[sn]->teachers ) )
	    {
		act( AT_TELL, "$n tells you, 'I know not know how to teach that.'",
		    mob, NULL, ch, TO_VICT );
		return;
	    }
	}
        else
        {
                act( AT_TELL, "$n tells you, 'I know not know how to teach that.'",
		    mob, NULL, ch, TO_VICT );
		return;
        }
	
	adept = 20;

        if ( ch->gold < skill_table[sn]->min_level*10 )
	{
	    sprintf ( buf , "$n tells you, 'I charge %d credits to teach that. You don't have enough.'" , skill_table[sn]->min_level*10 );
	    act( AT_TELL, "$n tells you 'You don't have enough credits.'",
		mob, NULL, ch, TO_VICT );
	    return;
	}

	if ( ch->pcdata->learned[sn] >= adept )
	{
	    sprintf( buf, "$n tells you, 'I've taught you everything I can about %s.'",
		skill_table[sn]->name );
	    act( AT_TELL, buf, mob, NULL, ch, TO_VICT );
	    act( AT_TELL, "$n tells you, 'You'll have to practice it on your own now...'",
		mob, NULL, ch, TO_VICT );
	}
	else
	{
	    ch->gold -= skill_table[sn]->min_level*10;
	    ch->pcdata->learned[sn] += int_app[get_curr_int(ch)].learn;
	    act( AT_ACTION, "You practice $T.",
		    ch, NULL, skill_table[sn]->name, TO_CHAR );
	    act( AT_ACTION, "$n practices $T.",
		    ch, NULL, skill_table[sn]->name, TO_ROOM );
	    if ( ch->pcdata->learned[sn] >= adept )
	    {
		ch->pcdata->learned[sn] = adept;
		act( AT_TELL,
		 "$n tells you. 'You'll have to practice it on your own now...'",
		 mob, NULL, ch, TO_VICT );
	    }
	}
    }
    return;
}

void do_teach( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    int sn;
    char arg[MAX_INPUT_LENGTH];

/*    
    if ( IS_NPC(ch) )
	return;
 */
    argument = one_argument(argument, arg);

    if ( argument[0] == '\0' )
    {
        send_to_char( "Teach who, what?\n\r", ch );
	return;
    }
    else
    {
	CHAR_DATA *victim;
	int adept;

	if ( !IS_AWAKE(ch) )
	{
	    send_to_char( "In your dreams, or what?\n\r", ch );
	    return;
	}
        
        if ( ( victim = get_char_room( ch, arg ) ) == NULL )  
        {
	    send_to_char( "They don't seem to be here...\n\r", ch );
	    return;
	}
                
        if (IS_NPC(victim))
        {
	    send_to_char( "You can't teach that to them!\n\r", ch );
	    return;
	}
        
	sn = skill_lookup( argument );
   
        if ( sn == -1 )
        {
            act( AT_TELL, "You have no idea what that is.",
		victim, NULL, ch, TO_VICT );
	    return;
        }
        if( !IS_NPC(ch) )
        {	
	   if ( skill_table[sn]->guild < 0  || skill_table[sn]->guild >= MAX_ABILITY )
           {
	       act( AT_TELL, "Thats just not going to happen.",
	  	   victim, NULL, ch, TO_VICT );
	       return;
	   }
        }
	
	if ( victim->skill_level[skill_table[sn]->guild] < skill_table[sn]->min_level )
	{
	    act( AT_TELL, "$n isn't ready to learn that yet.",
		victim, NULL, ch, TO_VICT );
	    return;
	}

	if ( is_name( skill_tname[skill_table[sn]->type], CANT_PRAC ) )
	{
	    act( AT_TELL, "You are unable to teach that skill.",  
		  victim, NULL, ch, TO_VICT );
	    return;
	}

	adept = 20;

	if ( victim->pcdata->learned[sn] >= adept )
	{
	    act( AT_TELL, "$n must practice that on their own.", victim, NULL, ch, TO_VICT );
	    return;
	}
	if ( !IS_NPC(ch) && ch->pcdata->learned[sn] < 100 )
	{
	    act( AT_TELL, "You must perfect that yourself before teaching others.", victim, NULL, ch, TO_VICT );
	    return;
	}
	else
	{
	    victim->pcdata->learned[sn] += int_app[get_curr_int(ch)].learn;
            victim->pcdata->learned[sn] = UMIN(99, victim->pcdata->learned[sn]);
	    sprintf( buf, "You teach %s $T.", victim->name );
	    act( AT_ACTION, buf,
		    ch, NULL, skill_table[sn]->name, TO_CHAR );
	    sprintf( buf, "%s teaches you $T.", ch->name );
	    act( AT_ACTION, buf,
		    victim, NULL, skill_table[sn]->name, TO_CHAR );
	}
    }
    return;
}


void do_wimpy( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int wimpy;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
	wimpy = (int) ch->max_hit / 5;
    else
	wimpy = atoi( arg );

    if ( wimpy < 0 )
    {
	send_to_char( "Your courage exceeds your wisdom.\n\r", ch );
	return;
    }

    if ( wimpy > ch->max_hit )
    {
	send_to_char( "Such cowardice ill becomes you.\n\r", ch );
	return;
    }

    ch->wimpy	= wimpy;
    ch_printf( ch, "Wimpy set to %d hit points.\n\r", wimpy );
    return;
}



void do_password( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char *pArg;
    char *pwdnew;
    char *p;
    char cEnd;

    if ( IS_NPC(ch) )
	return;

    /*
     * Can't use one_argument here because it smashes case.
     * So we just steal all its code.  Bleagh.
     */
    pArg = arg1;
    while ( isspace(*argument) )
	argument++;

    cEnd = ' ';
    if ( *argument == '\'' || *argument == '"' )
	cEnd = *argument++;

    while ( *argument != '\0' )
    {
	if ( *argument == cEnd )
	{
	    argument++;
	    break;
	}
	*pArg++ = *argument++;
    }
    *pArg = '\0';

    pArg = arg2;
    while ( isspace(*argument) )
	argument++;

    cEnd = ' ';
    if ( *argument == '\'' || *argument == '"' )
	cEnd = *argument++;

    while ( *argument != '\0' )
    {
	if ( *argument == cEnd )
	{
	    argument++;
	    break;
	}
	*pArg++ = *argument++;
    }
    *pArg = '\0';

    if ( arg1[0] == '\0' || arg2[0] == '\0' )
    {
	send_to_char( "Syntax: password <old> <new>.\n\r", ch );
	return;
    }

    if ( strcmp( crypt( arg1, ch->pcdata->account->password ), ch->pcdata->account->password ) )
    {
	WAIT_STATE( ch, 40 );
	send_to_char( "Wrong password.  Wait 10 seconds.\n\r", ch );
	return;
    }

    if ( strlen(arg2) < 5 )
    {
	send_to_char(
	    "New password must be at least five characters long.\n\r", ch );
	return;
    }

    /*
     * No tilde allowed because of player file format.
     */
    pwdnew = crypt( arg2, ch->pcdata->account->name );
    for ( p = pwdnew; *p != '\0'; p++ )
    {
	if ( *p == '~' )
	{
	    send_to_char(
		"New password not acceptable, try again.\n\r", ch );
	    return;
	}
    }

    DISPOSE( ch->pcdata->account->password );
    ch->pcdata->account->password = str_dup( pwdnew );
    if ( IS_SET(sysdata.save_flags, SV_PASSCHG) )
	save_char_obj( ch );
    send_to_char( "Ok.\n\r", ch );
    return;
}



void do_socials( CHAR_DATA *ch, char *argument )
{
    int iHash;
    int col = 0;
    SOCIALTYPE *social;

    set_pager_color( AT_PLAIN, ch );
    for ( iHash = 0; iHash < 27; iHash++ )
	for ( social = social_index[iHash]; social; social = social->next )
	{
	    pager_printf( ch, "%-12s", social->name );
	    if ( ++col % 6 == 0 )
		send_to_pager( "\n\r", ch );
	}

    if ( col % 6 != 0 )
	send_to_pager( "\n\r", ch );
    return;
}


void do_commands( CHAR_DATA *ch, char *argument )
{
    int col;
    bool found;
    int hash;
    CMDTYPE *command;
    int category;

    col = 0;
    set_pager_color( AT_LBLUE, ch );

    if ( argument[0] == '\0' )
    {
        for( category = 0; category <= MAX_CMD_CATEGORY; category++ )
        {
           switch( category )
           {
           case CMD_MPCOMMAND:
           case CMD_IMMORTAL:
               if( !IS_IMMORTAL(ch) )
                  continue;
           default:
              break;
           }
           if( col %4 != 0 )
               pager_printf( ch, "\n\r" );
          
           pager_printf( ch, "\n\r&w&zCategory&w: %s\n\r", cmd_category_names[category] );
           col = 0;
   	   for ( hash = 0; hash < 126; hash++ )
	       for ( command = command_hash[hash]; command; command = command->next )
	   	  if ( command->level <= get_trust( ch )
                  &&   command->category == category )
		  {
		      pager_printf( ch, "&w%-20s", command->name );
		      if ( ++col % 4 == 0 )
		  	  send_to_pager( "\n\r", ch );
		  }
        }
	if ( col % 4 != 0 )
	    send_to_pager( "\n\r", ch );
    }
    else
    {
	found = FALSE;
	for ( hash = 0; hash < 126; hash++ )
	    for ( command = command_hash[hash]; command; command = command->next )
		if ( command->level <= get_trust( ch )
		&&  !str_prefix(argument, command->name) 
                && ( IS_IMMORTAL(ch) || (command->category != CMD_IMMORTAL && command->category != CMD_MPCOMMAND) ) )
		{
                    if( !found )
                       pager_printf( ch, "&w&zCommands: &w%s\n\r", argument );
		    pager_printf( ch, "&w%-20s", command->name );
		    found = TRUE;
		    if ( ++col % 4 == 0 )
			send_to_pager( "\n\r", ch );
		}

	if ( col % 4 != 0 )
	    send_to_pager( "\n\r", ch );
	if ( !found )
	    pager_printf( ch, "No command found under %s.\n\r", argument);
    }
    return;
}

void do_channels( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_SILENCE) )
	{
	    send_to_char( "You are silenced.\n\r", ch );
	    return;
	}

	send_to_char( "Channels:", ch );

        if ( get_trust( ch ) > 2 && !NOT_AUTHED( ch ) )
        {
	 send_to_char( !IS_SET(ch->deaf, CHANNEL_AUCTION)
	    ? " +AUCTION"
	    : " -auction",
	    ch );
        }

	send_to_char( !IS_SET(ch->deaf, CHANNEL_CHAT)
	    ? " +CHAT"
	    : " -chat",
	    ch );
        
        send_to_char( !IS_SET(ch->deaf, CHANNEL_OOC)
	    ? " +OOC"
	    : " -ooc",
	    ch );

	if ( !IS_NPC( ch ) && ch->pcdata->clan )
	{
 	    send_to_char( !IS_SET(ch->deaf, CHANNEL_CLAN)
	        ? " +CLAN"
	        : " -clan",
	        ch );
	}
	
	send_to_char( !IS_SET(ch->deaf, CHANNEL_QUEST)
	    ? " +QUEST"
	    : " -quest",
	    ch );

	send_to_char( !IS_SET( ch->deaf, CHANNEL_TELLS )
	    ? " +TELLS"
	    : " -tells",
	    ch );

        send_to_char( !IS_SET( ch->deaf, CHANNEL_TRANSMIT )
            ? " +TRANSMIT"
            : " -transmit",
            ch );

	if ( IS_HERO(ch) )
	{
	    send_to_char( !IS_SET(ch->deaf, CHANNEL_AVTALK)
		? " +AVATAR"
		: " -avatar",
		ch );
	}

	if ( IS_IMMORTAL(ch) )
	{
	    send_to_char( !IS_SET(ch->deaf, CHANNEL_IMMTALK)
		? " +IMMTALK"
		: " -immtalk",
		ch );
	}

	send_to_char( !IS_SET(ch->deaf, CHANNEL_MUSIC)
	    ? " +MUSIC"
	    : " -music",
	    ch );

	send_to_char( !IS_SET(ch->deaf, CHANNEL_ASK)
	    ? " +ASK"
	    : " -ask",
	    ch );

	send_to_char( !IS_SET(ch->deaf, CHANNEL_SHOUT)
	    ? " +SHOUT"
	    : " -shout",
	    ch );

	send_to_char( !IS_SET(ch->deaf, CHANNEL_YELL)
	    ? " +YELL"
	    : " -yell",
	    ch );

        if( IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL ) )
        {
            send_to_char( !IS_SET(ch->deaf, CHANNEL_PLAYERCOUNCIL )
                ? " +PLAYERCOUNCIL"
                : " -playercouncil",
                ch );
        }

        if( IS_SET(ch->pcdata->flags, PCFLAG_ULTALK ) )
        {
            send_to_char( !IS_SET(ch->deaf, CHANNEL_ULTALK )
                ? " +ULTALK"
                : " -ultalk",
                ch );
        }

	if ( IS_IMMORTAL(ch) )
	{
	    send_to_char( !IS_SET(ch->deaf, CHANNEL_MONITOR)
		? " +MONITOR"
		: " -monitor",
		ch );
	}

	send_to_char( !IS_SET(ch->deaf, CHANNEL_NEWBIE)
	      	? " +NEWBIE"
		: " -newbie",
		ch );

	if ( get_trust(ch) >= sysdata.log_level )
	{
	    send_to_char( !IS_SET(ch->deaf, CHANNEL_LOG)
		? " +LOG"
		: " -log",
		ch );

	    send_to_char( !IS_SET(ch->deaf, CHANNEL_BUILD)
		? " +BUILD"
		: " -build",
		ch );

            send_to_char( !IS_SET(ch->deaf, CHANNEL_COMM)
	        ? " +COMM"
	        : " -comm",
	        ch );

            if(ch->top_level == MAX_LEVEL )
            {
                send_to_char( !IS_SET(ch->deaf, CHANNEL_107)
                ? " +i107"
                : " -i107",
                ch );
            }
	}
	send_to_char( ".\n\r", ch );
    }
    else
    {
	bool fClear = FALSE;
	bool ClearAll = FALSE;
	bool ClearDiag = FALSE;
	int bit;

        bit=0;
        ClearAll = FALSE;

	     if ( arg[0] == '+' ) fClear = TRUE;
	else if ( arg[0] == '-' ) fClear = FALSE;
	else
	{
	    send_to_char( "Channels -channel or +channel?\n\r", ch );
	    return;
	}

	     if ( !str_cmp( arg+1, "auction"  ) ) bit = CHANNEL_AUCTION;
	else if ( !str_cmp( arg+1, "chat"     ) ) bit = CHANNEL_CHAT;
	else if ( !str_cmp( arg+1, "ooc"      ) ) bit = CHANNEL_OOC;
	else if ( !str_cmp( arg+1, "clan"     ) ) bit = CHANNEL_CLAN;
	else if ( !str_cmp( arg+1, "quest"    ) ) bit = CHANNEL_QUEST;
	else if ( !str_cmp( arg+1, "tells"    ) ) bit = CHANNEL_TELLS;
	else if ( !str_cmp( arg+1, "immtalk"  ) ) bit = CHANNEL_IMMTALK;
	else if ( !str_cmp( arg+1, "log"      ) ) bit = CHANNEL_LOG;
	else if ( !str_cmp( arg+1, "build"    ) ) bit = CHANNEL_BUILD;
	else if ( !str_cmp( arg+1, "avatar"   ) ) bit = CHANNEL_AVTALK;
	else if ( !str_cmp( arg+1, "monitor"  ) ) bit = CHANNEL_MONITOR;
	else if ( !str_cmp( arg+1, "newbie"   ) ) bit = CHANNEL_NEWBIE;
	else if ( !str_cmp( arg+1, "music"    ) ) bit = CHANNEL_MUSIC;
	else if ( !str_cmp( arg+1, "ask"      ) ) bit = CHANNEL_ASK;
	else if ( !str_cmp( arg+1, "shout"    ) ) bit = CHANNEL_SHOUT;
	else if ( !str_cmp( arg+1, "yell"     ) ) bit = CHANNEL_YELL;
	else if ( !str_cmp( arg+1, "comm"     ) ) bit = CHANNEL_COMM;
        else if ( !str_cmp( arg+1, "transmit" ) ) bit = CHANNEL_TRANSMIT;
        else if ( !str_cmp( arg+1, "i107"     ) ) bit = CHANNEL_107;
        else if ( !str_cmp( arg+1, "playercouncil" ) ) bit = CHANNEL_PLAYERCOUNCIL;
        else if ( !str_cmp( arg+1, "ultalk"   ) ) bit = CHANNEL_ULTALK;
	else if ( !str_cmp( arg+1, "all"      ) ) ClearAll = TRUE;
	else if ( !str_cmp( arg+1, "diag"     ) ) ClearDiag = TRUE;
	else
	{
	    send_to_char( "Set or clear which channel?\n\r", ch );
	    return;
	}

        if( bit == CHANNEL_107 && (get_trust(ch) < LEVEL_IMPLEMENTOR) )
        {
            send_to_char( "Set or clear which channel?\n\r", ch );
            return;
        }

        if( bit == CHANNEL_PLAYERCOUNCIL && !IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL ) )
        {
            send_to_char( "Set or clear which channel?\n\r", ch );
            return;
        }

        if( bit == CHANNEL_ULTALK && !IS_SET(ch->pcdata->flags, PCFLAG_ULTALK ) )        
        {
            send_to_char( "Set or clear which channel?\n\r", ch );
            return;
        }

	if (( fClear ) && ( ClearDiag ) && (IS_IMMORTAL(ch) ))
	{
	      REMOVE_BIT (ch->deaf, CHANNEL_COMM);
	      REMOVE_BIT (ch->deaf, CHANNEL_BUILD);
	      REMOVE_BIT (ch->deaf, CHANNEL_LOG);
        } 
        else if ((!fClear ) && ( ClearDiag ) && (IS_IMMORTAL(ch)))
        {
	      SET_BIT (ch->deaf, CHANNEL_COMM);
	      SET_BIT (ch->deaf, CHANNEL_BUILD);
	      SET_BIT (ch->deaf, CHANNEL_LOG);
	} 
        else if (( fClear ) && ( ClearAll ))
	{
            REMOVE_BIT (ch->deaf, CHANNEL_AUCTION);
            REMOVE_BIT (ch->deaf, CHANNEL_CHAT);
            REMOVE_BIT (ch->deaf, CHANNEL_QUEST);
            REMOVE_BIT (ch->deaf, CHANNEL_MUSIC);
            REMOVE_BIT (ch->deaf, CHANNEL_ASK);
            REMOVE_BIT (ch->deaf, CHANNEL_SHOUT);
            REMOVE_BIT (ch->deaf, CHANNEL_YELL);
            if ( IS_HERO(ch) )
               REMOVE_BIT (ch->deaf, CHANNEL_AVTALK);
	    if (ch->top_level >= sysdata.log_level )
	    {
               REMOVE_BIT (ch->deaf, CHANNEL_COMM);
               REMOVE_BIT (ch->deaf, CHANNEL_BUILD);
               REMOVE_BIT (ch->deaf, CHANNEL_LOG);
               if(ch->top_level == MAX_LEVEL)
                   REMOVE_BIT (ch->deaf, CHANNEL_107);
            }
            if(IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL ) )
            {
               REMOVE_BIT (ch->deaf, CHANNEL_PLAYERCOUNCIL );
            }
        } 
        else if ((!fClear) && (ClearAll))
        {
            SET_BIT (ch->deaf, CHANNEL_AUCTION);
            SET_BIT (ch->deaf, CHANNEL_CHAT);
            SET_BIT (ch->deaf, CHANNEL_QUEST);
            SET_BIT (ch->deaf, CHANNEL_MUSIC);
            SET_BIT (ch->deaf, CHANNEL_ASK);
            SET_BIT (ch->deaf, CHANNEL_SHOUT);
            SET_BIT (ch->deaf, CHANNEL_YELL);
          
            if (ch->top_level >= LEVEL_IMMORTAL)
              SET_BIT (ch->deaf, CHANNEL_AVTALK);

	    if (ch->top_level >= sysdata.log_level)
	    {
               SET_BIT (ch->deaf, CHANNEL_COMM);
               SET_BIT (ch->deaf, CHANNEL_BUILD);
               SET_BIT (ch->deaf, CHANNEL_LOG);
               if(ch->top_level == MAX_LEVEL)
                   SET_BIT (ch->deaf, CHANNEL_107);
            }
            if(IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL ) )
            {
               SET_BIT (ch->deaf, CHANNEL_PLAYERCOUNCIL );
            }
         }
         else if (fClear)
         {
	    REMOVE_BIT (ch->deaf, bit);
         }
         else
         {
	    SET_BIT    (ch->deaf, bit);
         }
         send_to_char( "Ok.\n\r", ch );
    }
    return;
}




/*
 * display WIZLIST file						-Thoric
 */
void do_wizlist( CHAR_DATA *ch, char *argument )
{
    set_pager_color( AT_IMMORT, ch );
    show_file( ch, WIZLIST_FILE );
}

/*
 * Contributed by Grodyn.
 */

void do_config( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];

    if ( IS_NPC(ch) )
        return;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
        /* General configurable options */
        send_to_pager_color("\n\r&w&WGeneral Options:&w\n\r", ch);

        send_to_pager_color( IS_SET(ch->act, PLR_ANSI)
            ? "&w[+ANSI     ] You receive ANSI color sequences.\n\r"
            : "&w[-ansi     ] You don't receive receive ANSI colors.\n\r"
            , ch );

/*
        send_to_pager_color(  IS_SET( ch->pcdata->flags, PCFLAG_AUTOAFK )
             ? "&w[+AUTOAFK  ] You go afk after ten minutes of idling.\n\r"
             : "&w[-autoafk  ] You do not go afk after ten minutes of idling.\n\r"
             , ch );
 */
        send_to_pager_color(  IS_SET(ch->act, PLR_AUTOEXIT)
            ? "&w[+AUTOEXIT ] You automatically see exits.\n\r"
            : "&w[-autoexit ] You don't automatically see exits.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_BLANK)
            ? "&w[+BLANK    ] You have a blank line before your prompt.\n\r"
            : "&w[-blank    ] You have no blank line before your prompt.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_BRIEF)
            ? "&w[+BRIEF    ] You see brief descriptions.\n\r"
            : "&w[-brief    ] You see long descriptions.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_COMBINE)
            ? "&w[+COMBINE  ] You see object lists in combined format.\n\r"
            : "&w[-combine  ] You see object lists in single format.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->pcdata->flags, PCFLAG_NOINTRO)
            ? "&w[+NOINTRO  ] You don't see the ascii intro screen on login.\n\r"
            : "&w[-nointro  ] You see the ascii intro screen on login.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->pcdata->flags, PCFLAG_PAGERON)
            ? "&w[+PAGER    ] Long output is page-paused.\n\r"
            : "&w[-pager    ] Long output scrolls to the end.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_PROMPT)
            ? "&w[+PROMPT   ] You have a prompt.\n\r"
            : "&w[-prompt   ] You don't have a prompt.\n\r"
            , ch );

        send_to_pager_color( IS_SET( ch->act, PLR_SHOWLANG )
            ? "&w[+SHOWLANG ] You identify known languages.\n\r"
            : "&w[-SHOWLANG ] You do not identify known languages.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_SOUND)
            ? "&w[+SOUND    ] You have MSP support.\n\r"
            : "&w[-sound    ] You don't have MSP support.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_TELNET_GA)
            ? "&w[+TELNETGA ] You receive a telnet GA sequence.\n\r"
            : "&w[-telnetga ] You don't receive a telnet GA sequence.\n\r"
            , ch );


        send_to_pager_color( IS_SET( ch->pcdata->flags, PCFLAG_HIDE_SKILLS ) 
              ? "&w[+Alignment] Hide skills restricted by alignment.\n\r"
              : "&w[-Alignment] You do not hide skills restricted by alignment.\n\r"
              , ch );
        /* Combat related configurations */
        send_to_pager_color("\n\r&WCombat Options:&w\n\r", ch);

        send_to_pager_color(  IS_SET(ch->act, PLR_AGGRESSIVE )
            ? "&w[+AGGRESSOR] Your aggressive area actions are always aggressive.\n\r"
            : "&w[-aggressor] Your aggressive area actions ignore players.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_AUTOGOLD)
            ? "&w[+AUTOCRED ] You automatically loot credits from kills.\n\r"
            : "&w[-autocred ] You don't automatically loot credits from kills.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_AUTOLOOT)
            ? "&w[+AUTOLOOT ] You automatically loot corpses.\n\r"
            : "&w[-autoloot ] You don't automatically loot corpses.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->act, PLR_AUTOSAC)
            ? "&w[+AUTOSAC  ] You automatically sacrifice corpses.\n\r"
            : "&w[-autosac  ] You don't automatically sacrifice corpses.\n\r"
            , ch );
/*
        send_to_pager_color(   IS_SET(ch->act, PLR_AUTOSPLIT)
            ? "&w[+AUTOSPLIT] You automatically split looted credits from kills.\n\r"
            : "&w[-autosplit] You don't automatically split looted credits from kills.\n\r"
            , ch );
 */
        send_to_pager_color(  IS_SET(ch->act, PLR_FLEE)
            ? "&w[+FLEE     ] You flee if you get attacked.\n\r"
            : "&w[-flee     ] You fight back if you get attacked.\n\r"
            , ch );

        send_to_pager_color(  IS_SET(ch->pcdata->flags, PCFLAG_GAG)
            ? "&w[+GAG      ] You see only necessary battle text.\n\r"
            : "&w[-gag      ] You see full battle text.\n\r"
            , ch );

        send_to_pager_color(  IS_SET( ch->pcdata->flags, PCFLAG_SPARRING )
              ? "&w[+SPAR     ] You have sparring mode engaged.\n\r"
              : "&w[-spar     ] You have sparring mode off.\n\r"
              , ch );


        /* Immortal options */
        if(IS_IMMORTAL(ch))
        {
          send_to_pager_color("\n\r&WImmortal Options:&w\n\r", ch);

          send_to_pager_color(  IS_SET(ch->act, PLR_HOLYLIGHT )
              ? "&w[+HOLYLIGHT] Your holy light reveals everything.\n\r"
              : "&w[-holylight] Your holy light does not detect anything.\n\r"
              , ch );

          send_to_pager_color(  IS_SET(ch->act, PLR_AUTOMAP)    /* maps */
              ? "&w[+MAP      ] You can see the MAP of a room.\n\r"
              : "&w[-map      ] You do not see the MAP of a room.\n\r"
              , ch );

          send_to_pager_color( IS_SET(ch->pcdata->flags, PCFLAG_ROOM)
              ? "&w[+ROOMFLAGS] You will see room flags.\n\r"
              : "&w[-roomflags] You will not see room flags.\n\r"
              , ch );

           send_to_pager_color(  IS_SET(ch->act, PLR_ROOMVNUM)
              ? "&w[+VNUM     ] You can see the VNUM of a room.\n\r"
              : "&w[-vnum     ] You do not see the VNUM of a room.\n\r"
              , ch );

          send_to_pager_color(  IS_SET(ch->act, PLR_WIZINVIS)
              ? "&w[+WIZINVIS ] You are wizinvis.\n\r"
              : "&w[-wizinvis ] You are not wizinvis.\n\r"
              , ch );
         }

        /* Configurations given by immortals as punishments */
        send_to_pager_color("\n\r&WImmortal Punishments:\n\r", ch);

        if( ch->pcdata->release_date != 0 )
           send_to_pager_color("&w[+HELL      ] You are currently helled.\n\r", ch);

        if(IS_SET(ch->act, PLR_NO_EMOTE) )
           send_to_pager_color("&w[-emote     ] You can't emote.\n\r", ch);

        if(IS_SET(ch->pcdata->flags, PCFLAG_FORSAKEN) )
           send_to_pager_color("&w[+FORSAKEN ] You have been forsaken by the gods.\n\r", ch);

        if(IS_SET(ch->act, PLR_FREEZE) )
           send_to_pager_color("&w[+FREEZE   ] You are firmly frozen in place.\n\r", ch);

        if(IS_SET(ch->act, PLR_LITTERBUG) )
           send_to_pager_color("&w[-litter   ] A convicted litterbug. You cannot drop anything.\n\r", ch);

        if(IS_SET(ch->act, PLR_NOOC ) )
           send_to_pager_color("&w[-ooc      ] You cannot use ooc channels.\n\r", ch);

        if(IS_SET(ch->act, PLR_NO_TELL) )
           send_to_pager_color("&w[-otell     ] You can't use 'otell'.\n\r", ch);

        if(IS_SET(ch->act, PLR_SILENCE) )
           send_to_pager_color("&w[+SILENCE   ] You are silenced.\n\r", ch);

        if(IS_SET(ch->pcdata->flags, PCFLAG_STUPID) )
           send_to_pager_color("&w[+STUPID   ] You have been convicted of being an inquisitive idiot.\n\r", ch);

        if(IS_SET(ch->pcdata->flags, PCFLAG_NOTITLE) )
           send_to_pager_color("&w[-title    ] You cannot title yourself.\n\r", ch);
       
        if(IS_SET(ch->pcdata->flags, PCFLAG_PCOUNCIL) )
           send_to_pager_color("&w[+PCOUNCIL ] You have been condemned to serve the player council.\n\r", ch);
 
        if(IS_SET(ch->pcdata->flags, PCFLAG_ULTALK ) )
           send_to_pager_color("&w[+ULTALK   ] You have been condemned to listen to ultimate channel spam.\n\r", ch);

        if(IS_SET(ch->pcdata->flags, PCFLAG_IMMORTAL_ALT) )
           send_to_pager_color("&w[+IMMALT   ] You are marked as an immortal alt, better behave.\n\r", ch );
    }
    else
    {
        bool fSet;
        int bit = 0;

             if ( arg[0] == '+' ) fSet = TRUE;
        else if ( arg[0] == '-' ) fSet = FALSE;
        else
        {
            send_to_char( "Config -option or +option?\n\r", ch );
            return;
        }
             if ( !str_prefix( arg+1, "ansi"     ) ) bit = PLR_ANSI;
        else if ( !str_prefix( arg+1, "aggressor") ) bit = PLR_AGGRESSIVE;
        else if ( !str_prefix( arg+1, "autoexit" ) ) bit = PLR_AUTOEXIT;
        else if ( !str_prefix( arg+1, "autocred" ) ) bit = PLR_AUTOGOLD;
        else if ( !str_prefix( arg+1, "autoloot" ) ) bit = PLR_AUTOLOOT;
        else if ( !str_prefix( arg+1, "autosac"  ) ) bit = PLR_AUTOSAC;
/*        else if ( !str_prefix( arg+1, "autosplit" )) bit = PLR_AUTOSPLIT; */
        else if ( !str_prefix( arg+1, "blank"    ) ) bit = PLR_BLANK;
        else if ( !str_prefix( arg+1, "brief"    ) ) bit = PLR_BRIEF;
        else if ( !str_prefix( arg+1, "combine"  ) ) bit = PLR_COMBINE;
        else if ( !str_prefix( arg+1, "flee"     ) ) bit = PLR_FLEE;
        else if ( !str_prefix( arg+1, "prompt"   ) ) bit = PLR_PROMPT;
        else if ( !str_prefix( arg+1, "showlang" ) ) bit = PLR_SHOWLANG; 
        else if ( !str_prefix( arg+1, "sound"    ) ) bit = PLR_SOUND;
        else if ( !str_prefix( arg+1, "telnetga" ) ) bit = PLR_TELNET_GA;

        if(!bit && IS_IMMORTAL(ch) )
        {
             if ( !str_prefix( arg+1, "holylight") ) bit = PLR_HOLYLIGHT;
             if ( !str_prefix( arg+1, "wizinvis" ) ) bit = PLR_WIZINVIS;
             if ( !str_prefix( arg+1, "map"      ) ) bit = PLR_AUTOMAP;     /* maps */
             if ( !str_prefix( arg+1, "vnum"     ) ) bit = PLR_ROOMVNUM;
        }

        if (bit)
        {

          if ( fSet )
            SET_BIT    (ch->act, bit);
          else
            REMOVE_BIT (ch->act, bit);
          send_to_char( "Ok.\n\r", ch );
          return;
        }
        else
        {
          /*     if ( !str_prefix( arg+1, "autoafk"  ) ) bit = PCFLAG_AUTOAFK; */
          if ( !str_prefix( arg+1, "gag"      ) ) bit = PCFLAG_GAG;
          else if ( !str_prefix( arg+1, "nointro"  ) ) bit = PCFLAG_NOINTRO;
          else if ( !str_prefix( arg+1, "pager"    ) ) bit = PCFLAG_PAGERON;
          else if ( !str_prefix( arg+1, "spar"     ) ) bit = PCFLAG_SPARRING;
          else if ( !str_prefix( arg+1, "alignment") ) bit = PCFLAG_HIDE_SKILLS;
          if (!bit  && IS_IMMORTAL(ch) )
          {
                  if ( !str_prefix( arg+1, "roomflags") ) bit = PCFLAG_ROOM;
          }
          if( !bit )
          {
            send_to_char( "Config which option?\n\r", ch );
            return;
          }
          if ( fSet )
            SET_BIT    (ch->pcdata->flags, bit);
          else
            REMOVE_BIT (ch->pcdata->flags, bit);
          send_to_char( "Ok.\n\r", ch );
          update_account_config( ch );
          return;
        }
    }
    return;
}


void do_credits( CHAR_DATA *ch, char *argument )
{
  do_help( ch, "credits" );
}


extern int top_area;

/*
void do_areas( CHAR_DATA *ch, char *argument )
{
    AREA_DATA *pArea1;
    AREA_DATA *pArea2;
    int iArea;
    int iAreaHalf;

    iAreaHalf = (top_area + 1) / 2;
    pArea1    = first_area;
    pArea2    = first_area;
    for ( iArea = 0; iArea < iAreaHalf; iArea++ )
	pArea2 = pArea2->next;

    for ( iArea = 0; iArea < iAreaHalf; iArea++ )
    {
	ch_printf( ch, "%-39s%-39s\n\r",
	    pArea1->name, pArea2 ? pArea2->name : "" );
	pArea1 = pArea1->next;
	if ( pArea2 )
	    pArea2 = pArea2->next;
    }

    return;
}
*/

/* 
 * New do_areas with soft/hard level ranges 
 */

void do_areas( CHAR_DATA *ch, char *argument )
{
    AREA_DATA *pArea;

    set_pager_color( AT_PLAIN, ch );
    send_to_pager("\n\r   Author    |             Area                     | Recommended |  Enforced\n\r", ch);
    send_to_pager("-------------+--------------------------------------+-------------+-----------\n\r", ch);

    for ( pArea = first_area; pArea; pArea = pArea->next )
	pager_printf(ch, "%-12s | %-36s | %4d - %-4d | %3d - %-3d \n\r", 
	 	pArea->author, pArea->name, pArea->low_soft_range, 
		pArea->hi_soft_range, pArea->low_hard_range, 
		pArea->hi_hard_range);
    return;
}

void do_afk( CHAR_DATA *ch, char *argument )
{
     if ( IS_NPC(ch) )
     return;
     
     if IS_SET(ch->act, PLR_AFK)
     {
    	REMOVE_BIT(ch->act, PLR_AFK);
	send_to_char( "You are no longer afk.\n\r", ch );
	act(AT_GREY,"$n is no longer afk.", ch, NULL, NULL, TO_ROOM);
     }
     else
     {
	SET_BIT(ch->act, PLR_AFK);
	send_to_char( "You are now afk.\n\r", ch );
	act(AT_GREY,"$n is now afk.", ch, NULL, NULL, TO_ROOM);
	return;
     }
         
}

void do_slist( CHAR_DATA *ch, char *argument )
{
   int sn, i, lFound;
   char skn[MAX_INPUT_LENGTH];
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH]; 
   char arg3[MAX_INPUT_LENGTH];
   int lowlev, hilev;
   int col = 0;
   int ability;
   int chosenability;  
   if ( IS_NPC(ch) )
     return;

   argument = one_argument( argument, arg1 );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );
   chosenability = MAX_ABILITY + 1;

   if(arg1[0] != '\0')
   {
    switch(arg1[0])
    {
     case 'b': if(!str_prefix(arg1, "bounty hunting")) chosenability = HUNTING_ABILITY;break;
     case 'c': if(!str_prefix(arg1, "combat")) chosenability = COMBAT_ABILITY; break;
     case 'd': if(!str_prefix(arg1, "diplomacy")) chosenability = DIPLOMACY_ABILITY; break;
     case 'e': if(!str_prefix(arg1, "engineering")) chosenability = ENGINEERING_ABILITY;
               if(!str_prefix(arg1, "espionage")) chosenability = ESPIONAGE_ABILITY; break;
     case 'f': if(!str_prefix(arg1, "force")) chosenability = FORCE_ABILITY; break;
     case 'g': if(!str_prefix(arg1, "general")) chosenability = -1; break;
     case 'l': if(!str_prefix(arg1, "leadership")) chosenability = LEADERSHIP_ABILITY; break;
     case 'm': if(!str_prefix(arg1, "medical")) chosenability = MEDICAL_ABILITY; break;
     case 'p': if(!str_prefix(arg1, "piloting")) chosenability = PILOTING_ABILITY; break;
     case 's': if(!str_prefix(arg1, "smuggling")) chosenability = SMUGGLING_ABILITY; break;
     default: chosenability = MAX_ABILITY+1; break;
    }
   }
   lowlev=1;
   if( IS_IMMORTAL(ch) ) 
      hilev = 200;
   else
      hilev = 150;
   if(chosenability > MAX_ABILITY)
   {/* if First Argument Was not an ability. */

      if (arg1[0]!='\0')
         lowlev=atoi(arg1);

     if (lowlev < 1)
         lowlev=1;
     if( lowlev > 150 && !IS_IMMORTAL(ch) )
         lowlev = 150;
     if (arg2[0]!='\0')
         hilev=atoi(arg2);

     if (hilev < lowlev )
         hilev = lowlev;
     else if( hilev > 150 && !IS_IMMORTAL(ch) )
         hilev = 150;

   }
   else /* If it WAS an ability */
   {
      if (arg2[0]!='\0')
         lowlev=atoi(arg2);


     if (lowlev < 1)
         lowlev=1;
     if( lowlev > 150 && !IS_IMMORTAL(ch) )
         lowlev = 150;

     if (arg3[0]!='\0')
         hilev=atoi(arg3);

     if (hilev < lowlev )
         hilev = lowlev;
     else if( hilev > 150 && !IS_IMMORTAL(ch) )
         hilev = 150;

   }
   set_pager_color( AT_MAGIC, ch );
   send_to_pager("SPELL & SKILL LIST\n\r",ch);
   send_to_pager("------------------\n\r",ch);

  if( chosenability == FORCE_ABILITY && !IS_IMMORTAL( ch ) && !(ch->skill_level[FORCE_ABILITY] > 1 ) )
  {
      sprintf(skn, "\n\r&z&W%s\n\r", ability_name[chosenability] );
      send_to_pager( skn, ch );
      return;
  }
   
  for ( ability = -1 ; ability < MAX_ABILITY ; ability++ )
  {
   if(chosenability < MAX_ABILITY)
      ability = chosenability;
   if ( ability == FORCE_ABILITY && !IS_IMMORTAL(ch) && !(ch->skill_level[FORCE_ABILITY] > 1))
      continue;
   if ( ability >= 0 )
      sprintf(skn, "\n\r&z&W%s\n\r", ability_name[ability] );
   else
      sprintf(skn, "\n\rGeneral Skills\n\r" );
      
   send_to_pager(skn,ch);

   for (i=lowlev; i <= hilev; i++)
   {
	lFound= 0;
	for ( sn = 0; sn < top_sn; sn++ )
	{
	    if ( !skill_table[sn]->name )
		break;
            
            if ( skill_table[sn]->guild != ability)
		continue;

	    if ( ch->pcdata->learned[sn] == 0
	    &&   SPELL_FLAG(skill_table[sn], SF_SECRETSKILL) )
		continue;
	
	    if(i==skill_table[sn]->min_level  )
	    {
	        pager_printf(ch, "&Y(&R%3d&Y)&C %-24.24s  ",
                       i,  skill_table[sn]->name );
                if ( ++col == 3 )
                {
                  pager_printf(ch, "\n\r");
	          col = 0;
	        }
	    }
	}
   }
   if ( col != 0 )
   {
                  pager_printf(ch, "\n\r");
	          col = 0;   
   }
   if(chosenability < MAX_ABILITY)
     break;
  }
  return;
}

/* To make sure we only get a PC, run through the descriptor list.
 * Much more effecient, and mobs can't have descriptors. Have
 * to be careful about making it check for pcflags where they
 * may not be though. Crash fixes made.
 * -Arcturus
 */
CHAR_DATA *get_char_world_pc( CHAR_DATA *ch, char *argument )
{
    DESCRIPTOR_DATA *d;
    char arg[MAX_INPUT_LENGTH];
    int number, count;

    number = number_argument( argument, arg );
    count  = 0;
    if ( !str_cmp( arg, "self" ) )
        return ch;
    /* check for an exact match. */
    for ( d = first_descriptor; d; d = d->next )
    {
       if(d->connected != CON_PLAYING 
       && d->connected != CON_EDITING 
       && d->connected != CON_SELF_DESTRUCT 
       && d->connected != CON_CRAFTING )
           continue;
       if(nifty_is_name(arg, NAME(d->character)) || nifty_is_name(arg, d->character->name) )
       {
          if( number == 0 && is_wizvis(ch,d->character))
              return d->character;
          else if( ++count == number && is_wizvis(ch, d->character) )
              return d->character;
       }
    }
    /* Now check for a prefix match. */
    for ( d = first_descriptor; d; d = d->next )
    {
       if(d->connected != CON_PLAYING 
       && d->connected != CON_EDITING 
       && d->connected != CON_SELF_DESTRUCT 
       && d->connected != CON_CRAFTING )
           continue;
       if(nifty_is_name_prefix(arg, NAME(d->character)) || nifty_is_name_prefix(arg, d->character->name) )
       {
          if( number == 0 && is_wizvis(ch,d->character))
              return d->character;
          else if(  ++count == number && is_wizvis(ch, d->character) )
              return d->character;
       }
    }
    return NULL;
}

void do_whois( CHAR_DATA *ch, char *argument)
{
  CHAR_DATA *victim;
  char buf[MAX_STRING_LENGTH];
  char buf2[MAX_STRING_LENGTH];

  buf[0] = '\0';

  if(IS_NPC(ch))
    return;

  if(argument[0] == '\0')
  {
    send_to_char("You must input the name of a player online.\n\r", ch);
    return;
  }

  if( ( ( victim = get_char_world_pc(ch, argument) ) == NULL ))
  {
    send_to_char("No such player online.\n\r", ch);
    return;
  }

  if(IS_NPC(victim))
  {
    send_to_char("That's not a player!\n\r", ch);
    return;
  }

  if (victim->race == RACE_DUINUOGWUIN )
  {
	if (GET_AGE(victim) < 20)
	  ch_printf(ch, "%s is a %s level %d Hatchling Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) < 30 && GET_AGE(victim) >= 20 )
	  ch_printf(ch, "%s is a %s level %d Young Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) < 40 && GET_AGE(victim) >= 30 )
	  ch_printf(ch, "%s is a %s level %d Juvenine Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) < 75 && GET_AGE(victim) >= 40 )
	  ch_printf(ch, "%s is a %s level %d Adult Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) < 100 && GET_AGE(victim) >= 75 )
	  ch_printf(ch, "%s is a %s level %d Elder Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) < 150 && GET_AGE(victim) >= 100 )
	  ch_printf(ch, "%s is a %s level %d Ancient Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
	if (GET_AGE(victim) >= 150 )
	  ch_printf(ch, "%s is a %s level %d Great Wyrm Duinuogwuin", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral", victim->top_level);
  }
  else
	ch_printf(ch, "%s is a %s level %d %s", victim->name, victim->sex == SEX_MALE ? "male" : victim->sex == SEX_FEMALE ? "female" : "neutral",victim->top_level, npc_race[victim->race]);


	

  if (IS_IMMORTAL(ch))
    ch_printf(ch, " in room %d.\n\r",
	victim->in_room->vnum);
  else
    ch_printf(ch, ".\n\r");

/* we dont wana show clans in whois cause of the changes we made*/

/*
  if ( victim->pcdata->clan )
  {
	if ( victim->pcdata->clan->clan_type == CLAN_CRIME )
	   send_to_char( ", and belongs to the crime family ", ch );
	else if ( victim->pcdata->clan->clan_type == CLAN_GUILD )
	   send_to_char( ", and belongs to the guild ", ch );
	else
	   send_to_char( ", and belongs to organization ", ch );
	send_to_char( victim->pcdata->clan->name, ch );
  }
  send_to_char( ".\n\r", ch );

*/

  if(victim->pcdata->status >= 1)
    ch_printf(ch, "%s has an honour rating of %d.\n\r",
	victim->name,
	victim->pcdata->status);

  if(victim->pcdata->homepage && victim->pcdata->homepage[0] != '\0')
    ch_printf(ch, "%s's homepage can be found at %s.\n\r", 
	victim->name,
	victim->pcdata->homepage);
  if(victim->desc->connected != CON_EDITING)
  {
    if(victim->pcdata->bio && victim->pcdata->bio[0] != '\0')
       ch_printf(ch, "%s's personal bio:\n\r%s",
  	  victim->name,
	  victim->pcdata->bio);
  }
  if(IS_IMMORTAL(ch))
  {  
    send_to_char("----------------------------------------------------\n\r", ch);

    send_to_char("Info for immortals:\n\r", ch);

    if ( victim->pcdata->authed_by && victim->pcdata->authed_by[0] != '\0' )
	ch_printf(ch, "%s was authorized by %s.\n\r",
		victim->name, victim->pcdata->authed_by);

    ch_printf(ch, "%s has killed %d mobiles, and been killed by a mobile %d times.\n\r",
		victim->name, victim->pcdata->mkills, victim->pcdata->mdeaths );
    if ( victim->pcdata->pkills || victim->pcdata->pdeaths )
	ch_printf(ch, "%s has killed %d players, and been killed by a player %d times.\n\r",
		victim->name, victim->pcdata->pkills, victim->pcdata->pdeaths );
    if ( victim->pcdata->illegal_pk )
	ch_printf(ch, "%s has committed %d illegal player kills.\n\r",
		victim->name, victim->pcdata->illegal_pk );

    if( victim->pcdata->account_name )
       ch_printf( ch, "Account: %s\n\r", victim->pcdata->account_name );

    ch_printf(ch, "%s is %shelled at the moment.\n\r",
	victim->name, 
	(victim->pcdata->release_date == 0) ? "not " : "");

    if(victim->pcdata->release_date != 0)
      ch_printf(ch, "%s was helled by %s, and will be released on %24.24s.\n\r",
	victim->sex == SEX_MALE ? "He" :
	victim->sex == SEX_FEMALE ? "She" : "It",
        victim->pcdata->helled_by,
	ctime(&victim->pcdata->release_date));

    if(get_trust(victim) < get_trust(ch))
    {
      sprintf(buf2, "list %s", buf);
      do_comment(ch, buf2);
    }

    if(IS_SET(victim->act, PLR_SILENCE) || IS_SET(victim->act, PLR_NO_EMOTE) 
    || IS_SET(victim->act, PLR_NO_TELL) )
    {
      sprintf(buf2, "This player has the following flags set:");
      if(IS_SET(victim->act, PLR_SILENCE)) 
        strcat(buf2, " silence");
      if(IS_SET(victim->act, PLR_NO_EMOTE)) 
        strcat(buf2, " noemote");
      if(IS_SET(victim->act, PLR_NO_TELL) )
        strcat(buf2, " notell");
      strcat(buf2, ".\n\r");
      send_to_char(buf2, ch);
    }
    if ( victim->desc && victim->desc->host[0]!='\0' )   /* added by Gorog */
    {
      sprintf (buf2, "%s's IP info: %s ", victim->name, victim->desc->hostip);
      if (get_trust(ch) >= LEVEL_GOD)
      {
        strcat (buf2, victim->desc->user);
        strcat (buf2, "@");
        strcat (buf2, victim->desc->host);
      }
      strcat (buf2, "\n\r");
      send_to_char(buf2, ch);
    }
    if (get_trust(ch) >= LEVEL_GOD && get_trust(ch) >= get_trust( victim ) && victim->pcdata )
    {
        sprintf (buf2, "Email: %s\n\r" , victim->pcdata->email );
        send_to_char(buf2, ch);
    }
  }
}

void do_pager( CHAR_DATA *ch, char *argument )
{
  char arg[MAX_INPUT_LENGTH];
  
  if ( IS_NPC(ch) )
    return;
  argument = one_argument(argument, arg);
  if ( !*arg )
  {
    if ( IS_SET(ch->pcdata->flags, PCFLAG_PAGERON) )
      do_config(ch, "-pager");
    else
      do_config(ch, "+pager");
    return;
  }
  if ( !is_number(arg) )
  {
    send_to_char( "Set page pausing to how many lines?\n\r", ch );
    return;
  }
  ch->pcdata->pagerlen = atoi(arg);
  if ( ch->pcdata->pagerlen < 5 )
    ch->pcdata->pagerlen = 5;
  ch_printf( ch, "Page pausing set to %d lines.\n\r", ch->pcdata->pagerlen );
  return;
}

void do_version( CHAR_DATA *ch, char *argument )
{
    send_to_char( "SW:GD Re-Release Version 1.01\n\r", ch );
    send_to_char( "Base SW:GD modified by Lajos.", ch );
    return;
}

void do_watch( CHAR_DATA *ch, char *argument )
{
    char arg1 [MAX_INPUT_LENGTH];
    EXIT_DATA *pexit; 
    sh_int door;

    if ( !ch->desc )
        return;

    if ( ch->position < POS_SLEEPING )
    {
        send_to_char( "You can't see anything but stars!\n\r", ch );
        return;
    }

    if ( ch->position == POS_SLEEPING )
    {
        send_to_char( "You can't see anything, you're sleeping!\n\r", ch );
        return;
    }

    if ( !check_blind( ch ) )
        return;

    argument = one_argument( argument, arg1 );

    if( !str_cmp( arg1, "stop") )
    {
       if( ch->watching )
          stop_watching( ch );
       else
          ch_printf( ch, "You aren't watching anyplace.\n\r");
       return;
    }

    door = get_door(arg1);

    if ( ( pexit = find_door( ch, arg1, TRUE ) ) != NULL )
    {
      if ( pexit->keyword )
      {
          if ( IS_SET(pexit->exit_info, EX_CLOSED)
          &&  !IS_SET(pexit->exit_info, EX_WINDOW) )
          {
              if ( IS_SET(pexit->exit_info, EX_SECRET)
              &&   door != -1 )
                send_to_char( "Can't watch anything there.\n\r", ch );
              else
                act( AT_PLAIN, "The $d is closed.", ch, NULL, pexit->keyword, TO_CHAR );
              return;
          }
      }
    }
    else
    {
       send_to_char( "Can't watch anything there.\n\r", ch );
       return;
    }
    if ( room_is_private( ch, pexit->to_room )
    &&   get_trust(ch) < sysdata.level_override_private )
    {
       send_to_char("That room is private.\n\r", ch );
       return;
    }
    if( ch->watching )
       stop_watching( ch );
    start_watching( ch, pexit->to_room );
    return;
}

    
