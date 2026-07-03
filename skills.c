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
*			     Player skills module			   *
****************************************************************************/

#include <sys/types.h>
#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

extern int      top_affect; 

char * const spell_flag[] =
{ "water", "earth", "air", "astral", "area", "distant", "reverse",
"save_half_dam", "save_negates", "accumulative", "recastable", "noscribe",
"nobrew", "group", "object", "character", "secretskill", "pksensitive", 
"stoponfail", "poisonable" };

char * const spell_saves[] =
{ "none", "poison_death", "wands", "para_petri", "breath", "spell_staff" };

char * const spell_damage[] =
{ "none", "fire", "cold", "electricity", "energy", "acid", "poison", "drain" };

char * const spell_action[] =
{ "none", "create", "destroy", "resist", "suscept", "divinate", "obscure",
"change" };

char * const spell_power[] =
{ "none", "minor", "greater", "major" };

char * const spell_class[] =
{ "none", "lunar", "solar", "travel", "summon", "life", "death", "illusion" };

char * const target_type[] =
{ "ignore", "offensive", "defensive", "self", "objinv" };


void show_char_to_char( CHAR_DATA *list, CHAR_DATA *ch );
void show_list_to_char( OBJ_DATA *list, CHAR_DATA *ch, bool fShort, 
	bool fShowN );

int ris_save( CHAR_DATA *ch, int chance, int ris );
bool check_illegal_psteal( CHAR_DATA *ch, CHAR_DATA *victim );

/* from magic.c */
void failed_casting( struct skill_type *skill, CHAR_DATA *ch,
		     CHAR_DATA *victim, OBJ_DATA *obj );

int     xp_compute      args( ( CHAR_DATA *gch, CHAR_DATA *victim ) );

ROOM_INDEX_DATA *generate_exit( ROOM_INDEX_DATA *in_room, EXIT_DATA **pexit );
void do_unbind(CHAR_DATA *ch, char *argument);
void do_bind(CHAR_DATA *ch, char *argument);
void skill_use_xp( CHAR_DATA *ch, int sn );
bool ignore_skill_xp( int sn );
int get_skill_percent( CHAR_DATA *ch, int sn );
bool knows_skill( CHAR_DATA *ch, int sn );

/*
 * Dummy function
 */
void skill_notfound( CHAR_DATA *ch, char *argument )
{
    send_to_char( "Huh?\n\r", ch );
    return;
}


int get_ssave( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_saves) / sizeof(spell_saves[0]); x++ )
      if ( !str_cmp( name, spell_saves[x] ) )
        return x;
    return -1;
}

int get_starget( char *name )
{
    int x;

    for ( x = 0; x < sizeof(target_type) / sizeof(target_type[0]); x++ )
      if ( !str_cmp( name, target_type[x] ) )
        return x;
    return -1;
}

int get_sflag( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_flag) / sizeof(spell_flag[0]); x++ )
      if ( !str_cmp( name, spell_flag[x] ) )
        return x;
    return -1;
}

int get_sdamage( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_damage) / sizeof(spell_damage[0]); x++ )
      if ( !str_cmp( name, spell_damage[x] ) )
        return x;
    return -1;
}

int get_saction( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_action) / sizeof(spell_action[0]); x++ )
      if ( !str_cmp( name, spell_action[x] ) )
        return x;
    return -1;
}

int get_spower( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_power) / sizeof(spell_power[0]); x++ )
      if ( !str_cmp( name, spell_power[x] ) )
        return x;
    return -1;
}

int get_sclass( char *name )
{
    int x;

    for ( x = 0; x < sizeof(spell_class) / sizeof(spell_class[0]); x++ )
      if ( !str_cmp( name, spell_class[x] ) )
        return x;
    return -1;
}

bool is_legal_kill(CHAR_DATA *ch, CHAR_DATA *vch)
{
  if ( IS_NPC(ch) || IS_NPC(vch) )
    return TRUE;
  if ( is_safe(ch,vch) )
    return FALSE;
  return TRUE;
}


extern char *target_name;	/* from magic.c */

/*
 * Perform a binary search on a section of the skill table
 * Each different section of the skill table is sorted alphabetically
 * Only match skills player knows				-Thoric
 */
bool check_skill( CHAR_DATA *ch, char *command, char *argument )
{
    int sn, level = 1;
    int first = gsn_first_skill;
    int top   = gsn_first_weapon-1;
    struct timeval time_used;
    int mana;
/*    
    for (;;)
    {
	sn = (first + top) >> 1;

	if ( LOWER(command[0]) == LOWER(skill_table[sn]->name[0])
	&&  !str_prefix(command, skill_table[sn]->name)
	&&  (skill_table[sn]->skill_fun || skill_table[sn]->spell_fun != spell_null)
	&&  (IS_NPC(ch)
	||  ( ch->pcdata->learned[sn] > 0 )) )
		break;
	if (first >= top)
	    return FALSE;
    	if (strcmp( command, skill_table[sn]->name) < 1)
	    top = sn - 1;
    	else
	    first = sn + 1;
    }
 */
    sn = skill_lookup( command );
    if( sn == -1 )
        return FALSE;
    if( skill_table[sn]->skill_fun == do_disabled || skill_table[sn]->spell_fun == spell_null )
        return FALSE;
//    if( !IS_NPC(ch) && ch->pcdata->learned[sn] <= 0 )
    if( !knows_skill( ch, sn ) ) 
        return FALSE;
    if( skill_table[sn]->type == SKILL_SPELL )
       return FALSE; 
    if ( !check_pos( ch, skill_table[sn]->minimum_position ) )
	return TRUE;

    if ( IS_NPC(ch)
    &&  (IS_AFFECTED( ch, AFF_CHARM ) ) )
    {
        if( skill_table[sn]->skill_fun != do_snipe && skill_table[sn]->skill_fun != do_throw )
        {
   	   send_to_char( "For some reason, you seem unable to perform that...\n\r", ch );
	   act( AT_GREY,"$n looks around.", ch, NULL, NULL, TO_ROOM );
	   return TRUE;
        }
    }

    if(!IS_NPC(ch) && skill_table[sn]->type != SKILL_SPELL )
    {
       if(IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
       {
          send_to_char( "How do you intend to do that when bound?\n\r", ch);
          return TRUE;
       }
    }

    /* check if mana is required */
    if ( skill_table[sn]->min_mana )
    {
	mana = IS_NPC(ch) ? 0 : skill_table[sn]->min_mana;

	if ( !IS_NPC(ch) && ch->mana < mana )
	{
	    send_to_char( "You need to rest before using the Force any more.\n\r", ch );
	    return TRUE;
	}
    }
    else
    {
	mana = 0;
    }
    
    /*
     * Is this a real do-fun, or a really a spell?
     */
    if ( !skill_table[sn]->skill_fun )
    {
	ch_ret retcode = rNONE;
	void *vo = NULL;
	CHAR_DATA *victim = NULL;
	OBJ_DATA *obj = NULL;

	target_name = "";

	switch ( skill_table[sn]->target )
	{
	default:
	    bug( "Check_skill: bad target for sn %d.", sn );
	    send_to_char( "Something went wrong...\n\r", ch );
	    return TRUE;

	case TAR_IGNORE:
	    vo = NULL;
	    if ( argument[0] == '\0' )
	    {
		if ( (victim=who_fighting(ch)) != NULL )
		    target_name = victim->name;
	    }
	    else
		target_name = argument;
	    break;

	case TAR_CHAR_OFFENSIVE:
	    if ( argument[0] == '\0'
	    &&  (victim=who_fighting(ch)) == NULL )
	    {
		ch_printf( ch, "%s who?\n\r", capitalize( skill_table[sn]->name ) );
		return TRUE;
	    }
	    else
	    if ( argument[0] != '\0'
	    &&  (victim=get_char_room(ch, argument)) == NULL )
	    {
		send_to_char( "They aren't here.\n\r", ch );
		return TRUE;
	    }
	    if ( is_safe( ch, victim ) )
		return TRUE;
	    vo = (void *) victim;
	    break;

	case TAR_CHAR_DEFENSIVE:
	    if ( argument[0] != '\0'
	    &&  (victim=get_char_room(ch, argument)) == NULL )
	    {
		send_to_char( "They aren't here.\n\r", ch );
		return TRUE;
	    }
	    if ( !victim )
		victim = ch;
	    vo = (void *) victim;
	    break;

	case TAR_CHAR_SELF:
	    vo = (void *) ch;
	    break;

	case TAR_OBJ_INV:
	    if ( (obj=get_obj_carry(ch, argument)) == NULL )
	    {
		send_to_char( "You can't find that.\n\r", ch );
		return TRUE;
	    }
	    vo = (void *) obj;
	    break;
	}

	/* waitstate */
	WAIT_STATE( ch, skill_table[sn]->beats );
	/* check for failure */
	if ( (number_percent( ) + skill_table[sn]->difficulty * 5)
	   > (  get_skill_percent(ch, sn)
                /*IS_NPC(ch) ? 75 : ch->pcdata->learned[sn]*/ ) )
	{
	    failed_casting( skill_table[sn], ch, vo, obj );
	    learn_from_failure( ch, sn );
	    if ( mana )
	    {
		  ch->mana -= mana/2;
	    }
	    return TRUE;
	}
	if ( mana )
	{
		ch->mana -= mana;
	}
	start_timer(&time_used);
        level = IS_NPC(ch) ? ch->top_level
                           : ch->skill_level[skill_table[sn]->guild];

        if( !IS_NPC(ch) && skill_table[sn]->guild == FORCE_ABILITY && ch->subclass == SUBCLASS_PRODIGY )
           level += 50;

	retcode = (*skill_table[sn]->spell_fun) ( sn, level, ch, vo );
	end_timer(&time_used);
	update_userec(&time_used, &skill_table[sn]->userec);
	
	if ( retcode == rCHAR_DIED || retcode == rERROR )
	    return TRUE;

	if ( char_died(ch) )
	    return TRUE;

	if ( retcode == rSPELL_FAILED )
	{
            /* Avoid spamming the skill up when they're already using it */
            if( !is_affected( ch, sn ) )
  	       learn_from_failure( ch, sn );
	    retcode = rNONE;
	}
	else
	    learn_from_success( ch, sn );

	if ( skill_table[sn]->target == TAR_CHAR_OFFENSIVE
	&&   victim != ch
	&&  !char_died(victim) )
	{
	    CHAR_DATA *vch;
	    CHAR_DATA *vch_next;

	    for ( vch = ch->in_room->first_person; vch; vch = vch_next )
	    {
		vch_next = vch->next_in_room;
		if ( victim == vch && !victim->fighting && victim->master != ch )
		{
		    retcode = multi_hit( victim, ch, TYPE_UNDEFINED );
		    break;
		}
	    }
	}
	return TRUE;
    }

    if ( mana )
    {
	  ch->mana -= mana;
    }
    ch->prev_cmd = ch->last_cmd;    /* haus, for automapping */
    ch->last_cmd = skill_table[sn]->skill_fun;
    start_timer(&time_used);
    (*skill_table[sn]->skill_fun) ( ch, argument );
    end_timer(&time_used);
    update_userec(&time_used, &skill_table[sn]->userec);

    tail_chain( );
    return TRUE;
}

/*
 * Lookup a skills information
 * High god command
 */
void do_slookup( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char arg[MAX_INPUT_LENGTH];
    int sn;
    SKILLTYPE *skill = NULL;

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Slookup what?\n\r", ch );
	return;
    }

    if ( !str_cmp( arg, "all" ) )
    {
	for ( sn = 0; sn < top_sn && skill_table[sn] && skill_table[sn]->name; sn++ )
	    pager_printf( ch, "Sn: %4d Slot: %4d Skill/spell: '%-20s' Damtype: %s\n\r",
		sn, skill_table[sn]->slot, skill_table[sn]->name,
		spell_damage[SPELL_DAMAGE( skill_table[sn] )] );
    }
    else
    if ( !str_cmp( arg, "herbs" ) )
    {
	for ( sn = 0; sn < top_herb && herb_table[sn] && herb_table[sn]->name; sn++ )
	   pager_printf( ch, "%d) %s\n\r", sn, herb_table[sn]->name );
    }
    else
    if ( !str_cmp( arg, "explosives" ) )
    { 
       for( sn = 0; sn < top_explosive && explosive_table[sn] && explosive_table[sn]->name; sn++ )
          pager_printf( ch, "%d) %s\n\r", sn, explosive_table[sn]->name );
    }
    else
    if ( !str_cmp( arg, "medicines" ) || !str_cmp( arg, "medicine" ) )
    {
       for( sn = 0; sn < top_medicine && medicine_table[sn] && medicine_table[sn]->name; sn++ )
          pager_printf( ch, "%d) %s\n\r", sn, medicine_table[sn]->name );
    }
    else
    if ( !str_cmp( arg, "slot" ) || !str_cmp( arg, "slots" ) )
    {  /* Slots are important */
       for( sn = 0; sn < top_sn; sn++ )
       {
          if( skill_table[sn]->slot != 0 )
            pager_printf( ch, "Sn: %4d Slot: %4d Skill/spell: '%-20s' Damtype: %s\n\r",
                sn, skill_table[sn]->slot, skill_table[sn]->name,
                spell_damage[SPELL_DAMAGE( skill_table[sn] )] );
       }
    }
    else
    {
	SMAUG_AFF *aff;
	int cnt = 0;

	if ( arg[0] == 'h' && is_number(arg+1) )
	{
	    sn = atoi(arg+1);
	    if ( !IS_VALID_HERB(sn) )
	    {
		send_to_char( "Invalid herb.\n\r", ch );
		return;
	    }
	    skill = herb_table[sn];
	}
        else if( arg[0] == 'e' && is_number(arg+1) )
        {
           sn = atoi(arg+1);
           if( !IS_VALID_EXPLOSIVE(sn) )
           {
              send_to_char("Invalid explosive.\n\r", ch );
              return;
           }
        }
        else if( arg[0] == 'm' && is_number(arg+1) )
        {
           sn = atoi(arg+1);
           if( !IS_VALID_MEDICINE(sn) )
           {
              send_to_char("Invalid medicine.\n\r", ch );
              return;
           }
        }
	else
	if ( is_number(arg) )
	{
	    sn = atoi(arg);
	    if ( (skill=get_skilltype(sn)) == NULL )
	    {
		send_to_char( "Invalid sn.\n\r", ch );
		return;
	    }
	    sn %= 1000;
	}
	else
	if ( ( sn = skill_lookup( arg ) ) >= 0 )
	    skill = skill_table[sn];
	else
	if ( ( sn = herb_lookup( arg ) ) >= 0 )
	    skill = herb_table[sn];
        else
        if ( ( sn = explosive_lookup(arg) ) >= 0 )
            skill = explosive_table[sn];
        else
        if ( ( sn = medicine_lookup(arg) ) >= 0 )
            skill = medicine_table[sn];
	else
	{
	    send_to_char( "No such skill, spell, proficiency or tongue.\n\r", ch );
	    return;
	}
	if ( !skill )
	{
	    send_to_char( "Not created yet.\n\r", ch );
	    return;
	}

	ch_printf( ch, "Sn: %4d Slot: %4d %s: '%-20s'\n\r",
	    sn, skill->slot, skill_tname[skill->type], skill->name );
	if ( skill->flags )
	{
	    int x;

	    ch_printf( ch, "Damtype: %s  Acttype: %s   Classtype: %s   Powertype: %s\n\r",
		spell_damage[SPELL_DAMAGE( skill )],
		spell_action[SPELL_ACTION( skill )],
		spell_class[SPELL_CLASS( skill )],
		spell_power[SPELL_POWER( skill )] );
	    strcpy( buf, "Flags:" );
	    for ( x = 11; x < 32; x++ )
	      if ( SPELL_FLAG( skill, 1 << x ) )
	      {
		strcat( buf, " " );
		strcat( buf, spell_flag[x-11] );
	      }
	    strcat( buf, "\n\r" );
	    send_to_char( buf, ch );
	}
	ch_printf( ch, "Saves: %s\n\r", spell_saves[(int) skill->saves] );

	if ( skill->difficulty != '\0' )
	    ch_printf( ch, "Difficulty: %d\n\r", (int) skill->difficulty );

	ch_printf( ch, "Type: %s  Target: %s  Minpos: %d  Mana: %d  Beats: %d\n\r",
		skill_tname[skill->type],
		target_type[URANGE(TAR_IGNORE, skill->target, TAR_OBJ_INV)],
		skill->minimum_position,
		skill->min_mana,
		skill->beats );
	ch_printf( ch, "Flags: %d  Guild: %d  Alignment: %4d Value(VNUM): %d\n\rCode: %s\n\r",
		skill->flags,
		skill->guild,
                skill->alignment,
                skill->value,
		skill->skill_fun ? skill_name(skill->skill_fun)
					   : spell_name(skill->spell_fun) );
	ch_printf( ch, "Dammsg: %s\n\rWearoff: %s\n\r",
		skill->noun_damage,
		skill->msg_off ? skill->msg_off : "(none set)" );
	if ( skill->dice && skill->dice[0] != '\0' )
	    ch_printf( ch, "Dice: %s\n\r", skill->dice );
	if ( skill->teachers && skill->teachers[0] != '\0' )
	    ch_printf( ch, "Teachers: %s\n\r", skill->teachers );
	if ( skill->components && skill->components[0] != '\0' )
	    ch_printf( ch, "Components: %s\n\r", skill->components );
	if ( skill->participants )
	    ch_printf( ch, "Participants: %d\n\r", (int) skill->participants );
	if ( skill->userec.num_uses )
	    send_timer(&skill->userec, ch);
	for ( aff = skill->affects; aff; aff = aff->next )
	{
	    if ( aff == skill->affects )
	      send_to_char( "\n\r", ch );
	    sprintf( buf, "Affect %d", ++cnt );
	    if ( aff->location )
	    {
		strcat( buf, " modifies " );
		strcat( buf, a_types[aff->location % REVERSE_APPLY] );
		strcat( buf, " by '" );
		strcat( buf, aff->modifier );
		if ( aff->bitvector )
		  strcat( buf, "' and" );
		else
		  strcat( buf, "'" );
	    }
	    if ( aff->bitvector )
	    {
		int x;

		strcat( buf, " applies" );
		for ( x = 0; x < 32; x++ )
		  if ( IS_SET(aff->bitvector, 1 << x) )
		  {
		      strcat( buf, " " );
		      strcat( buf, a_flags[x] );
		  }
	    }
	    if ( aff->duration[0] != '\0' && aff->duration[0] != '0' )
	    {
		strcat( buf, " for '" );
		strcat( buf, aff->duration );
		strcat( buf, "' rounds" );
	    }
	    if ( aff->location >= REVERSE_APPLY )
		strcat( buf, " (affects caster only)" );
	    strcat( buf, "\n\r" );
	    send_to_char( buf, ch );
	    if ( !aff->next )
	      send_to_char( "\n\r", ch );
	}
	if ( skill->hit_char && skill->hit_char[0] != '\0' )
	    ch_printf( ch, "Hitchar   : %s\n\r", skill->hit_char );
	if ( skill->hit_vict && skill->hit_vict[0] != '\0' )
	    ch_printf( ch, "Hitvict   : %s\n\r", skill->hit_vict );
	if ( skill->hit_room && skill->hit_room[0] != '\0' )
	    ch_printf( ch, "Hitroom   : %s\n\r", skill->hit_room );
	if ( skill->miss_char && skill->miss_char[0] != '\0' )
	    ch_printf( ch, "Misschar  : %s\n\r", skill->miss_char );
	if ( skill->miss_vict && skill->miss_vict[0] != '\0' )
	    ch_printf( ch, "Missvict  : %s\n\r", skill->miss_vict );
	if ( skill->miss_room && skill->miss_room[0] != '\0' )
	    ch_printf( ch, "Missroom  : %s\n\r", skill->miss_room );
	if ( skill->die_char && skill->die_char[0] != '\0' )
	    ch_printf( ch, "Diechar   : %s\n\r", skill->die_char );
	if ( skill->die_vict && skill->die_vict[0] != '\0' )
	    ch_printf( ch, "Dievict   : %s\n\r", skill->die_vict );
	if ( skill->die_room && skill->die_room[0] != '\0' )
	    ch_printf( ch, "Dieroom   : %s\n\r", skill->die_room );
	if ( skill->imm_char && skill->imm_char[0] != '\0' )
	    ch_printf( ch, "Immchar   : %s\n\r", skill->imm_char );
	if ( skill->imm_vict && skill->imm_vict[0] != '\0' )
	    ch_printf( ch, "Immvict   : %s\n\r", skill->imm_vict );
	if ( skill->imm_room && skill->imm_room[0] != '\0' )
	    ch_printf( ch, "Immroom   : %s\n\r", skill->imm_room );
	if ( (skill->type != SKILL_HERB && skill->type != SKILL_EXPLOSIVE && skill->type != SKILL_MEDICINE ) 
        && skill->guild >= 0 && skill->guild < MAX_ABILITY)
	{
		sprintf(buf, "guild: %s   Align: %4d   lvl: %3d\n\r",
				ability_name[skill->guild], skill->alignment,    skill->min_level );
            send_to_char( buf, ch );
	}
	send_to_char( "\n\r", ch );
    }

    return;
}

/*
 * Set a skill's attributes or what skills a player has.
 * High god command, with support for creating skills/spells/herbs/etc
 */
void do_sset( CHAR_DATA *ch, char *argument )
{
    char arg1 [MAX_INPUT_LENGTH];
    char arg2 [MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int value;
    int sn;
    bool fAll;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    if ( arg1[0] == '\0' || arg2[0] == '\0' || argument[0] == '\0' )
    {
	send_to_char( "Syntax: sset <victim> <skill> <value>\n\r",	ch );
	send_to_char( "or:     sset <victim> all     <value>\n\r",	ch );
	if ( get_trust(ch) >= LEVEL_SUB_IMPLEM )
	{
	  send_to_char( "or:     sset save skill table\n\r",		ch );
	  send_to_char( "or:     sset save herb table\n\r",		ch );
          send_to_char( "or:     sset save explosive table\n\r",        ch );
          send_to_char( "or:     sset save medicine table\n\r",         ch );
	  send_to_char( "or:     sset create skill 'new skill'\n\r",	ch );
	  send_to_char( "or:     sset create herb 'new herb'\n\r",	ch );
          send_to_char( "or:     sset create explosive 'new explosive'\n\r", ch);
          send_to_char( "or:     sset create medicine 'new medicine'\n\r", ch );
	}
	if ( get_trust(ch) >= LEVEL_GREATER )
	{
	  send_to_char( "or:     sset <sn>     <field> <value>\n\r",	ch );
	  send_to_char( "\n\rField being one of:\n\r",			ch );
	  send_to_char( "  name code target minpos slot mana beats dammsg wearoff guild minlevel\n\r", ch );
	  send_to_char( "  type damtype acttype classtype powertype flag dice value difficulty affect\n\r", ch );
	  send_to_char( "  rmaffect level adept hit miss die imm (char/vict/room)\n\r", ch );
	  send_to_char( "  components teachers\n\r",			ch );
	  send_to_char( "Affect having the fields: <location> <modfifier> [duration] [bitvector]\n\r", ch );
	  send_to_char( "(See AFFECTTYPES for location, and AFFECTED_BY for bitvector)\n\r", ch );
	}
	send_to_char( "Skill being any skill or spell.\n\r",		ch );
	return;
    }

    if ( get_trust(ch) > LEVEL_SUB_IMPLEM
    &&  !str_cmp( arg1, "save" )
    &&	!str_cmp( argument, "table" ) )
    {
	if ( !str_cmp( arg2, "skill" ) )
	{
	    send_to_char( "Saving skill table...\n\r", ch );
	    save_skill_table();
	    return;
	}
	if ( !str_cmp( arg2, "herb" ) )
	{
	    send_to_char( "Saving herb table...\n\r", ch );
	    save_herb_table();
	    return;
	}
        if( !str_cmp( arg2, "explosive" ) )
        {
            send_to_char("Saving explosive table...\n\r", ch );
            save_explosive_table();
            return;
        }
        if( !str_cmp( arg2, "medicine" ) )
        {
           send_to_char( "Saving medicine table...\n\r", ch );
           save_medicine_table();
           return;
        }
    }
    if ( get_trust(ch) > LEVEL_SUB_IMPLEM
    &&  !str_cmp( arg1, "create" )
    && (!str_cmp( arg2, "skill" ) || !str_cmp( arg2, "herb" ) || !str_cmp(arg2, "explosive")) || !str_cmp(arg2, "medicine") )
    {
	struct skill_type *skill;
	sh_int type = SKILL_UNKNOWN;

	if ( !str_cmp( arg2, "herb" ) )
	{
	    type = SKILL_HERB;
	    if ( top_herb >= MAX_HERB )
	    {
		ch_printf( ch, "The current top herb is %d, which is the maximum.  "
			   "To add more herbs,\n\rMAX_HERB will have to be "
			   "raised in mud.h, and the mud recompiled.\n\r",
			   top_herb );
		return;
	    }
	}
	else
        if( !str_cmp(arg2, "explosive" ) )
        {
            type = SKILL_EXPLOSIVE;
            if( top_explosive >= MAX_EXPLOSIVE )
            {
                ch_printf( ch, "The current top explosive is %d, which is the maximum.  "
                           "To add more explosives,\n\rMAX_EXPLOSIVE will have to be "
                           "raised in mud.h, and the mud recompiled.\n\r",
                           top_explosive );
                return;
            }
        }
        if( !str_cmp( arg2, "medicine" ) )
        {
           type = SKILL_MEDICINE;
           if( top_medicine >= MAX_MEDICINE )
           {
                ch_printf( ch, "The current top medicine is %d, which is the maximum.  "
                           "To add more medicines,\n\rMAX_MEDICINE will have to be "
                           "raised in mud.h, and the mud recompiled.\n\r",
                           top_medicine );
                return;
            }
        }
	if ( top_sn >= MAX_SKILL )
	{
	    ch_printf( ch, "The current top sn is %d, which is the maximum.  "
			   "To add more skills,\n\rMAX_SKILL will have to be "
			   "raised in mud.h, and the mud recompiled.\n\r",
			   top_sn );
	    return;
	}
	CREATE( skill, struct skill_type, 1 );
	if ( type == SKILL_HERB )
	{
	    int max, x;

	    herb_table[top_herb++] = skill;
	    for ( max = x = 0; x < top_herb-1; x++ )
		if ( herb_table[x] && herb_table[x]->slot > max )
		    max = herb_table[x]->slot;
	    skill->slot = max+1;
	}
        else if( type == SKILL_EXPLOSIVE )
        {
            int max, x;

            explosive_table[top_explosive++] = skill;
            for ( max = x = 0; x < top_explosive-1; x++ )
                if ( explosive_table[x] && explosive_table[x]->slot > max )
                    max = explosive_table[x]->slot;
            skill->slot = max+1;
        }
        else if( type == SKILL_MEDICINE )
        {
            int max, x;

            medicine_table[top_medicine++] = skill;
            for ( max = x = 0; x < top_medicine-1; x++ )
                if ( medicine_table[x] && medicine_table[x]->slot > max )
                    max = medicine_table[x]->slot;
            skill->slot = max+1;
        }
  	else
        {
            int max, x;
            for( max = x = 0; x < top_sn; x++ )
               if( skill_table[x] && skill_table[x]->slot > max )
                   max = skill_table[x]->slot;
            skill->slot=max+1;
	    skill_table[top_sn++] = skill;
        }
	skill->name = str_dup( argument );
	skill->noun_damage = str_dup( "" );
	skill->msg_off = str_dup( "" );
	skill->spell_fun = spell_smaug;
	skill->type = type;
	send_to_char( "Done.\n\r", ch );
	return;
    }

    if ( arg1[0] == 'h' )
	sn = atoi( arg1+1 );
    else if(arg1[0] == 'e' )
        sn = atoi( arg1+1 );
    else if(arg1[0] == 'm' )
        sn = atoi( arg1+1 );
    else
	sn = atoi( arg1 );
    if ( get_trust(ch) >= LEVEL_GREATER
    && ((arg1[0] == 'h' && is_number(arg1+1) && (sn=atoi(arg1+1))>=0)
    ||  (is_number(arg1) && (sn=atoi(arg1)) >= 0)) )
    {
	struct skill_type *skill;

	if ( arg1[0] == 'h' )
	{
	    if ( sn >= top_herb )
	    {
		send_to_char( "Herb number out of range.\n\r", ch );
		return;
	    }
	    skill = herb_table[sn];
	}
        else if( arg1[0] == 'e' )
        {
            if ( sn >= top_explosive )
            {
                send_to_char( "Explosive number out of range.\n\r", ch );
                return;
            }
            skill = explosive_table[sn];
        }
        else if ( arg1[0] == 'm' )
        {
            if ( sn >= top_medicine )
            {
                send_to_char( "Medicine number out of range.\n\r", ch );
                return;
            }
            skill = medicine_table[sn];
        }
	else
	{
	    if ( (skill=get_skilltype(sn)) == NULL )
	    {
		send_to_char( "Skill number out of range.\n\r", ch );
		return;
	    }
	    sn %= 1000;
	}

	if ( !str_cmp( arg2, "difficulty" ) )
	{
	    skill->difficulty = atoi( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "participants" ) )
	{
	    skill->participants = atoi( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "alignment" ) )
	{
	    skill->alignment = atoi( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "damtype" ) )
	{
	    int x = get_sdamage( argument );

	    if ( x == -1 )
		send_to_char( "Not a spell damage type.\n\r", ch );
	    else
	    {
		SET_SDAM( skill, x );
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "acttype" ) )
	{
	    int x = get_saction( argument );

	    if ( x == -1 )
		send_to_char( "Not a spell action type.\n\r", ch );
	    else
	    {
		SET_SACT( skill, x );
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "classtype" ) )
	{
	    int x = get_sclass( argument );

	    if ( x == -1 )
		send_to_char( "Not a spell class type.\n\r", ch );
	    else
	    {
		SET_SCLA( skill, x );
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "powertype" ) )
	{
	    int x = get_spower( argument );

	    if ( x == -1 )
		send_to_char( "Not a spell power type.\n\r", ch );
	    else
	    {
		SET_SPOW( skill, x );
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "flag" ) )
	{
	    int x = get_sflag( argument );

	    if ( x == -1 )
		send_to_char( "Not a spell flag.\n\r", ch );
	    else
	    {
		TOGGLE_BIT( skill->flags, 1 << (x+11) );
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "saves" ) )
	{
	    int x = get_ssave( argument );

	    if ( x == -1 )
		send_to_char( "Not a saving type.\n\r", ch );
	    else
	    {
		skill->saves = x;
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}

	if ( !str_cmp( arg2, "code" ) )
	{
	    SPELL_FUN *spellfun;
	    DO_FUN    *dofun;
		
	    if ( (spellfun=spell_function(argument)) != spell_notfound )
	    {
		skill->spell_fun = spellfun;
		skill->skill_fun = NULL;
	    }
	    else
	    if ( (dofun=skill_function(argument)) != skill_notfound )
	    {
		skill->skill_fun = dofun;
		skill->spell_fun = NULL;
	    }
	    else
	    {
		send_to_char( "Not a spell or skill.\n\r", ch );
		return;
	    }
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}

	if ( !str_cmp( arg2, "target" ) )
	{
	    int x = get_starget( argument );

	    if ( x == -1 )
		send_to_char( "Not a valid target type.\n\r", ch );
	    else
	    {
		skill->target = x;
		send_to_char( "Ok.\n\r", ch );
	    }
	    return;
	}
	if ( !str_cmp( arg2, "minpos" ) )
	{
	    skill->minimum_position = URANGE( POS_DEAD, atoi( argument ), POS_DRAG );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "minlevel" ) )
	{
	    skill->min_level = URANGE( 1, atoi( argument ), MAX_LEVEL );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "slot" ) )
	{
	    skill->slot = URANGE( 0, atoi( argument ), 30000 );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "mana" ) )
	{
	    skill->min_mana = URANGE( 0, atoi( argument ), 2000 );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "beats" ) )
	{
	    skill->beats = URANGE( 0, atoi( argument ), 120 );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "guild" ) )
	{
	    skill->guild = atoi( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "value" ) )
	{
	    skill->value = atoi( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "type" ) )
	{
	    skill->type = get_skill( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "rmaffect" ) )
	{
	    SMAUG_AFF *aff = skill->affects;
	    SMAUG_AFF *aff_next;
	    int num = atoi( argument );
	    int cnt = 1;

	    if ( !aff )
	    {
		send_to_char( "This spell has no special affects to remove.\n\r", ch );
		return;
	    }
	    if ( num == 1 )
	    {
		skill->affects = aff->next;
		DISPOSE( aff->duration );
		DISPOSE( aff->modifier );
		DISPOSE( aff );
		send_to_char( "Removed.\n\r", ch );
		return;
	    }
	    for ( ; aff; aff = aff->next )
	    {
		if ( ++cnt == num && (aff_next=aff->next) != NULL )
		{
		    aff->next = aff_next->next;
		    DISPOSE( aff_next->duration );
		    DISPOSE( aff_next->modifier );
		    DISPOSE( aff_next );
		    send_to_char( "Removed.\n\r", ch );
		    return;
		}
	    }
	    send_to_char( "Not found.\n\r", ch );
	    return;
	}
	/*
	 * affect <location> <modifier> <duration> <bitvector>
	 */
	if ( !str_cmp( arg2, "affect" ) )
	{
	    char location[MAX_INPUT_LENGTH];
	    char modifier[MAX_INPUT_LENGTH];
	    char duration[MAX_INPUT_LENGTH];
	    char bitvector[MAX_INPUT_LENGTH];
	    int loc, bit, tmpbit;
	    SMAUG_AFF *aff;

	    argument = one_argument( argument, location );
	    argument = one_argument( argument, modifier );
	    argument = one_argument( argument, duration );
	    
	    if ( location[0] == '!' )
		loc = get_atype( location+1 ) + REVERSE_APPLY;
	    else
		loc = get_atype( location );
	    if ( (loc % REVERSE_APPLY) < 0
	    ||   (loc % REVERSE_APPLY) >= MAX_APPLY_TYPE )
	    {
		send_to_char( "Unknown affect location.  See AFFECTTYPES.\n\r", ch );
		return;
	    }
	    bit = 0;
	    while ( argument[0] != 0 )
	    {
		argument = one_argument( argument, bitvector );
		if ( (tmpbit=get_aflag( bitvector )) == -1 )
		  ch_printf( ch, "Unknown bitvector: %s.  See AFFECTED_BY\n\r", bitvector );
		else
		  bit |= (1 << tmpbit);
	    }
	    CREATE( aff, SMAUG_AFF, 1 );
	    if ( !str_cmp( duration, "0" ) )
	      duration[0] = '\0';
	    if ( !str_cmp( modifier, "0" ) )
	      modifier[0] = '\0';
	    aff->duration = str_dup( duration );
	    aff->location = loc;
	    aff->modifier = str_dup( modifier );
	    aff->bitvector = bit;
	    aff->next = skill->affects;
	    skill->affects = aff;
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "level" ) )
	{
	    skill->min_level = URANGE( 1, atoi( argument ), 151);
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "adept" ) )
	{
	    return;
	}
	if ( !str_cmp( arg2, "name" ) )
	{
	    DISPOSE(skill->name);
	    skill->name = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "dammsg" ) )
	{
	    DISPOSE(skill->noun_damage);
	    if ( !str_cmp( argument, "clear" ) )
	      skill->noun_damage = str_dup( "" );
	    else
	      skill->noun_damage = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "wearoff" ) )
	{
	    DISPOSE(skill->msg_off);
	    if ( str_cmp( argument, "clear" ) )
	      skill->msg_off = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "hitchar" ) )
	{
	    if ( skill->hit_char )
	      DISPOSE(skill->hit_char);
	    if ( str_cmp( argument, "clear" ) )
	      skill->hit_char = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "hitvict" ) )
	{
	    if ( skill->hit_vict )
	      DISPOSE(skill->hit_vict);
	    if ( str_cmp( argument, "clear" ) )
	      skill->hit_vict = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "hitroom" ) )
	{
	    if ( skill->hit_room )
	      DISPOSE(skill->hit_room);
	    if ( str_cmp( argument, "clear" ) )
	      skill->hit_room = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "misschar" ) )
	{
	    if ( skill->miss_char )
	      DISPOSE(skill->miss_char);
	    if ( str_cmp( argument, "clear" ) )
	      skill->miss_char = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "missvict" ) )
	{
	    if ( skill->miss_vict )
	      DISPOSE(skill->miss_vict);
	    if ( str_cmp( argument, "clear" ) )
	      skill->miss_vict = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "missroom" ) )
	{
	    if ( skill->miss_room )
	      DISPOSE(skill->miss_room);
	    if ( str_cmp( argument, "clear" ) )
	      skill->miss_room = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "diechar" ) )
	{
	    if ( skill->die_char )
	      DISPOSE(skill->die_char);
	    if ( str_cmp( argument, "clear" ) )
	      skill->die_char = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "dievict" ) )
	{
	    if ( skill->die_vict )
	      DISPOSE(skill->die_vict);
	    if ( str_cmp( argument, "clear" ) )
	      skill->die_vict = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "dieroom" ) )
	{
	    if ( skill->die_room )
	      DISPOSE(skill->die_room);
	    if ( str_cmp( argument, "clear" ) )
	      skill->die_room = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "immchar" ) )
	{
	    if ( skill->imm_char )
	      DISPOSE(skill->imm_char);
	    if ( str_cmp( argument, "clear" ) )
	      skill->imm_char = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "immvict" ) )
	{
	    if ( skill->imm_vict )
	      DISPOSE(skill->imm_vict);
	    if ( str_cmp( argument, "clear" ) )
	      skill->imm_vict = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "immroom" ) )
	{
	    if ( skill->imm_room )
	      DISPOSE(skill->imm_room);
	    if ( str_cmp( argument, "clear" ) )
	      skill->imm_room = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "dice" ) )
	{
	    if ( skill->dice )
	      DISPOSE(skill->dice);
	    if ( str_cmp( argument, "clear" ) )
	      skill->dice = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "components" ) )
	{
	    if ( skill->components )
	      DISPOSE(skill->components);
	    if ( str_cmp( argument, "clear" ) )
	      skill->components = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	if ( !str_cmp( arg2, "teachers" ) )
	{
	    if ( skill->teachers )
	      DISPOSE(skill->teachers);
	    if ( str_cmp( argument, "clear" ) )
	      skill->teachers = str_dup( argument );
	    send_to_char( "Ok.\n\r", ch );
	    return;
	}
	do_sset( ch, "" );
	return;
    }

    if ( ( victim = get_char_world( ch, arg1 ) ) == NULL )
    {
	if ( (sn = skill_lookup(arg1)) >= 0 )
	{
	    sprintf(arg1, "%d %s %s", sn, arg2, argument);
	    do_sset(ch, arg1);
	}
	else
	    send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "Not on NPC's.\n\r", ch );
	return;
    }

    fAll = !str_cmp( arg2, "all" );
    sn   = 0;
    if ( !fAll && ( sn = skill_lookup( arg2 ) ) < 0 )
    {
	send_to_char( "No such skill or spell.\n\r", ch );
	return;
    }

    /*
     * Snarf the value.
     */
    if ( !is_number( argument ) )
    {
	send_to_char( "Value must be numeric.\n\r", ch );
	return;
    }

    value = atoi( argument );
    if ( value < 0 || value > 100 )
    {
	send_to_char( "Value range is 0 to 100.\n\r", ch );
	return;
    }

    if ( fAll )
    {
	for ( sn = 0; sn < top_sn; sn++ )
	{
            /* Fix by Narn to prevent ssetting skills the player shouldn't have. */ 
	      if (skill_table[sn]->guild < 0 || skill_table[sn]->guild >= MAX_ABILITY )
               continue;
            if ( skill_table[sn]->name 
            && ( victim->skill_level[skill_table[sn]->guild] >= skill_table[sn]->min_level 
                      || value == 0 ) )
              victim->pcdata->learned[sn] = value;
	}
    }
    else
	victim->pcdata->learned[sn] = value;

    return;
}


void learn_style ( CHAR_DATA *ch )
{
    int maxstyle;

    maxstyle = ch->skill_level[COMBAT_ABILITY];
    if ( ch->subclass == SUBCLASS_MARTIST) maxstyle += 50;
    if ( ch->main_ability == COMBAT_ABILITY) maxstyle += 25;

    if (ch->fstyle == STYLE_EVASIVE && ch->evasive_skill < maxstyle )
    {
	ch->evasive_skill += 1;
	gain_exp( ch, ( ch->evasive_skill * 1.5 ), COMBAT_ABILITY );
    }

    if (ch->fstyle == STYLE_DEFENSIVE && ch->defensive_skill < maxstyle )
    {
	ch->defensive_skill += 1;
	gain_exp( ch, ( ch->defensive_skill * 1.5 ), COMBAT_ABILITY );
    }

    if (ch->fstyle == STYLE_OFFENSIVE && ch->offensive_skill < maxstyle )
    {
	ch->offensive_skill += 1;
	gain_exp( ch, ( ch->offensive_skill * 1.5 ), COMBAT_ABILITY );
    }

    if (ch->fstyle == STYLE_AGRESSIVE && ch->agressive_skill < maxstyle )
    {
	ch->agressive_skill += 1;
	gain_exp( ch, ( ch->agressive_skill * 1.5 ), COMBAT_ABILITY );
    }    
}

void learn_from_success( CHAR_DATA *ch, int sn )
{
    int adept, gain, sklvl, learn, percent, chance;
    int skill;

    if( !IS_VALID_SN( sn ) )
      return;
    if ( IS_NPC(ch) ) 
      return;
           
    if ( sn == gsn_meditate && ch->skill_level[FORCE_ABILITY] < 2 )
    {
         gain_exp( ch, 500, FORCE_ABILITY );
    }
 
    /* Award xp for skill use by Lajos */
    if( skill_table[sn]->type == SKILL_DESIGN )
        crafting_skill_xp( ch, sn );
    else if( skill_table[sn]->type == SKILL_SKILL || skill_table[sn]->type == SKILL_SPELL )
        skill_use_xp( ch, sn );   
    /* changed skllvl to cap skill experience gains to level 150, in cases of skills 
     * available to items only, which are above 150 to stay off of the skill list 
     * -Lajos 
     */
    sklvl = URANGE( 1, skill_table[sn]->min_level, 150);
    
    if (skill_table[sn]->guild < 0 || skill_table[sn]->guild >= MAX_ABILITY )
            return;
            
    // adept = ( ch->skill_level[skill_table[sn]->guild] - 
    // skill_table[sn]->min_level )* 5 + 50;
    // old code backup         
    adept = 100;    

    /* This was moved here to allow skills to give experience from added skills. They cannot 
     * master a skill if they have not learned it however. -Lajos
     */
    if( ch->pcdata->learned[sn] <= 0 ) 
        return;
    /* In the old skill code, it was possible to train past perfect without adjusting the adept
     * because skill bonuses were applied directly to skills. This is no longer the case. 
     * However, I find that training past perfect is a valuable feature, so I'm going to include 
     * it here by adjusting the adept based on the item bonus received. -Lajos
     */
    if (ch->subclass == SUBCLASS_BLADEMASTER && (sn == gsn_swords || sn == gsn_lightsabers ) )
    {
       adept = UMAX(adept, 150);
    }
    if( ch->subclass == SUBCLASS_SITH_HUNTER )
    {
       if( sn == gsn_lightsabers || sn == gsn_parry )
          adept = 200;   
       else if( sn == gsn_lightsaber_crafting || sn == gsn_doublelightsaber_crafting || sn == gsn_disarm )
          adept = 110;
    }

    if( ch->subclass == SUBCLASS_MERCENARY ) 
    {
       if( sn == gsn_spray ) 
           adept = 150;
    }

    adept -= ch->pcdata->item_bonus[sn];

    if ( ch->pcdata->learned[sn] >= adept )
       return;
    
    if ( sklvl == 0 || sklvl > ch->skill_level[skill_table[sn]->guild] )
      sklvl = ch->skill_level[skill_table[sn]->guild];

    if ( ch->pcdata->learned[sn] < adept )
    {
	skill = ch->pcdata->learned[sn];
        chance = skill + (5 * skill_table[sn]->difficulty);
	percent = number_percent();
        if( adept > 100 ) /* Give people a fair chance for training past perfect */
        {
            while( skill > 100 )
            {
                percent += number_percent();
                skill -= 100;
            }
        }
	if ( percent >= chance )
	  learn = 2;
	else
	if ( chance - percent > 25 )
	  return;
	else
	  learn = 1;
        ch->pcdata->learned[sn] = UMIN( adept, ch->pcdata->learned[sn] + learn );

	if ( ch->pcdata->learned[sn] == 100 )	 /* fully learned! */
	{
	    gain = 3 * sklvl;
     	    set_char_color( AT_WHITE, ch );
	    ch_printf( ch, "You are now an adept of %s!  You gain %d bonus experience!\n\r",
		skill_table[sn]->name, gain );
	}
	else
	{
	    gain = 2 * sklvl;
            if ( !ch->fighting && sn != gsn_hide && sn != gsn_sneak )
	    {
		set_char_color( AT_WHITE, ch );
		ch_printf( ch, "You gain %d experience points from your success!\n\r", gain );
	    }
	}
	gain_exp( ch, gain, skill_table[sn]->guild );
    }
}


void learn_from_failure( CHAR_DATA *ch, int sn )
{
    int adept, gain, sklvl, learn, percent, chance;

    if ( IS_NPC(ch) || ch->pcdata->learned[sn] == 0 )
      return;
                    
    sklvl = skill_table[sn]->min_level;
    
    if (skill_table[sn]->guild < 0 || skill_table[sn]->guild >= MAX_ABILITY )
            return;
            
    adept = 50;
 
    if ( ch->pcdata->learned[sn] >= adept )
       return;
    
    if ( sklvl == 0 || sklvl > ch->skill_level[skill_table[sn]->guild] )
      sklvl = ch->skill_level[skill_table[sn]->guild];
    if ( ch->pcdata->learned[sn] < adept )
    {
	chance = ch->pcdata->learned[sn];
	percent = number_percent();
	if ( percent >= (chance * 2) )
	  learn = 2;
	else
	if ( ((chance - percent) * 2) > 25 )
	  return;
	else
	  learn = 1;
	ch->pcdata->learned[sn] = UMIN( adept, ch->pcdata->learned[sn] + learn );
	{
	    gain = sklvl;
            if ( !ch->fighting && sn != gsn_hide && sn != gsn_sneak )
	    {
		set_char_color( AT_WHITE, ch );
		ch_printf( ch, "You gain %d experience points and learn from your short comings.\n\r", gain );
	    }
	}
	gain_exp( ch, gain, skill_table[sn]->guild );
    }
}

void do_gouge( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    AFFECT_DATA af;
    int dam;
    int percent;
    int martist = 1;
    char arg[MAX_INPUT_LENGTH];

    if(ch->subclass == SUBCLASS_MARTIST)
       martist = 2;

    if ( !knows_skill(ch, gsn_gouge) )
    {
	send_to_char("You do not yet know of this skill.\n\r", ch );
	return;
    }
    one_argument( argument, arg );

    if ( ch->mount )
    {
	send_to_char( "You can't get close enough while mounted.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Gouge whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
       send_to_char( "You always hurt the one you love.\n\r", ch );

    percent = number_percent( ) - (get_curr_lck(ch) - 13);

    if ( IS_NPC(ch) || percent < get_skill_percent( ch, gsn_gouge ) )
    {
        if(IS_NPC(ch))
        {
           dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
           dam += ch->damplus;
        }
        else
           dam = number_range( 1, ch->skill_level[COMBAT_ABILITY] );
	global_retcode = damage( ch, victim, dam, gsn_gouge );
	if ( global_retcode == rNONE )
	{
		if ( !IS_AFFECTED( victim, AFF_BLIND ) )
		{
		  af.type      = gsn_blindness;
		  af.location  = APPLY_HITROLL;
		  af.modifier  = -6;
		  af.duration  = 3 + (ch->skill_level[COMBAT_ABILITY] / 20);
		  af.bitvector = AFF_BLIND;
		  affect_to_char( victim, &af );
		  act( AT_SKILL, "You can't see a thing!", victim, NULL, NULL, TO_CHAR );
		}
		WAIT_STATE( ch,     PULSE_VIOLENCE );
		WAIT_STATE( victim, PULSE_VIOLENCE );
		/* Taken out by request - put back in by Thoric
		 * This is how it was designed.  You'd be a tad stunned
		 * if someone gouged you in the eye.
		 */
	}
	else
	if ( global_retcode == rVICT_DIED )
	{
		act( AT_BLOOD, "Your fingers plunge into your victim's brain, causing immediate death!",
		     ch, NULL, NULL, TO_CHAR );
	}
	if ( global_retcode != rCHAR_DIED && global_retcode != rBOTH_DIED )
	  learn_from_success( ch, gsn_gouge );
    }
    else
    {
	WAIT_STATE( ch, skill_table[gsn_gouge]->beats );
	global_retcode = damage( ch, victim, 0, gsn_gouge );
	learn_from_failure( ch, gsn_gouge );
    }

    return;
}

void do_detrap( CHAR_DATA *ch, char *argument )
{
    char arg  [MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    OBJ_DATA *trap;
    int percent;
    bool found;

    switch( ch->substate )
    {
	default:
	    argument = one_argument( argument, arg );
	    if ( !IS_NPC(ch) && !ch->pcdata->learned[gsn_detrap] )
	    {
		send_to_char("You do not yet know of this skill.\n\r", ch );
		return;
	    }
	    if ( arg[0] == '\0' )
	    {
		send_to_char( "Detrap what?\n\r", ch );
		return;
	    }
	    if ( ms_find_obj(ch) )
		return;
	    found = FALSE;
	    if ( ch->mount )
	    {
		send_to_char( "You can't do that while mounted.\n\r", ch );
		return;
	    }
	    if ( !ch->in_room->first_content )
	    {
	       send_to_char( "You can't find that here.\n\r", ch );
	       return;
	    }
	    for ( obj = ch->in_room->first_content; obj; obj = obj->next_content )
	    {
	       if ( can_see_obj( ch, obj ) && nifty_is_name( arg, obj->name ) )
	       {
		  found = TRUE;
		  break;
	       }
	    }
	    if ( !found )
	    {
	       send_to_char( "You can't find that here.\n\r", ch );
	       return;
	    }
	    act( AT_ACTION, "You carefully begin your attempt to remove a trap from $p...", ch, obj, NULL, TO_CHAR );
	    act( AT_ACTION, "$n carefully attempts to remove a trap from $p...", ch, obj, NULL, TO_ROOM );
	    ch->dest_buf = str_dup( obj->name );
	    add_timer( ch, TIMER_DO_FUN, 3, do_detrap, 1 );
/*	    WAIT_STATE( ch, skill_table[gsn_detrap]->beats ); */
	    return;
	case 1:
	    if ( !ch->dest_buf )
	    {
		send_to_char( "Your detrapping was interrupted!\n\r", ch );
		bug( "do_detrap: ch->dest_buf NULL!", 0 );
		return;
	    }
	    strcpy( arg, ch->dest_buf );
	    DISPOSE( ch->dest_buf );
	    ch->dest_buf = NULL;
	    ch->substate = SUB_NONE;
	    break;
	case SUB_TIMER_DO_ABORT:
	    DISPOSE(ch->dest_buf);
	    ch->substate = SUB_NONE;
	    send_to_char( "You carefully stop what you were doing.\n\r", ch );
	    return;
    }

    if ( !ch->in_room->first_content )
    {
       send_to_char( "You can't find that here.\n\r", ch );
       return;
    }
    found = FALSE;
    for ( obj = ch->in_room->first_content; obj; obj = obj->next_content )
    {
       if ( can_see_obj( ch, obj ) && nifty_is_name( arg, obj->name ) )
       {
	  found = TRUE;
	  break;
       }
    }
    if ( !found )
    {
       send_to_char( "You can't find that here.\n\r", ch );
       return;
    }
    if ( (trap = get_trap( obj )) == NULL )
    {
       send_to_char( "You find no trap on that.\n\r", ch );
       return;
    }

    percent  = number_percent(  ) - (get_curr_lck(ch) - 16);

    separate_obj(obj);
    if ( percent > get_skill_percent(ch, gsn_detrap) )
    {
       send_to_char( "Ooops!\n\r", ch );
       spring_trap( ch, trap );
       learn_from_failure( ch, gsn_detrap );
       return;
    }

    extract_obj( trap );

    send_to_char( "You successfully remove a trap.\n\r", ch );
    learn_from_success( ch, gsn_detrap );
    return;
}

void do_dig( CHAR_DATA *ch, char *argument )
{
    char arg [MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    OBJ_DATA *startobj;
    bool found, shovel;
    EXIT_DATA *pexit;
   
    switch( ch->substate )
    {
	default:
          if ( ch->mount )
	  {
	    send_to_char( "You can't do that while mounted.\n\r", ch );
	    return;
	  }
	  one_argument( argument, arg );
	  if ( arg[0] != '\0' )
	  {
	      if ( ( pexit = find_door( ch, arg, TRUE ) ) == NULL
	      &&     get_dir(arg) == -1 )
	      {
		  send_to_char( "What direction is that?\n\r", ch );
		  return;
	      }
	      if ( pexit )
	      {
		  if ( !IS_SET(pexit->exit_info, EX_DIG)
		  &&   !IS_SET(pexit->exit_info, EX_CLOSED) )
		  {
		      send_to_char( "There is no need to dig out that exit.\n\r", ch );
		      return;
		  }
	      }
	  }
	  else
	  {
	      switch( ch->in_room->sector_type )
	      {
		  case SECT_CITY:
		  case SECT_INSIDE:
		    send_to_char( "The floor is too hard to dig through.\n\r", ch );
		    return;
		  case SECT_WATER_SWIM:
		  case SECT_WATER_NOSWIM:
		  case SECT_UNDERWATER:
		    send_to_char( "You cannot dig here.\n\r", ch );
		    return;
		  case SECT_AIR:
		    send_to_char( "What?  In the air?!\n\r", ch );
		    return;
	      }
	  }
	  add_timer( ch, TIMER_DO_FUN, UMIN(skill_table[gsn_dig]->beats / 10, 3), 	
		do_dig, 1);
	  ch->dest_buf = str_dup( arg );
	  send_to_char( "You begin digging...\n\r", ch );
 	  act( AT_PLAIN, "$n begins digging...", ch, NULL, NULL, TO_ROOM );
	  return;

	case 1:
	  if ( !ch->dest_buf )
	  {
	      send_to_char( "Your digging was interrupted!\n\r", ch );
	      act( AT_PLAIN, "$n's digging was interrupted!", ch, NULL, NULL, TO_ROOM );
	      bug( "do_dig: dest_buf NULL", 0 );
	      return;
	  }
	  strcpy( arg, ch->dest_buf );  
	  DISPOSE( ch->dest_buf );	
	  break;

	case SUB_TIMER_DO_ABORT:
	  DISPOSE( ch->dest_buf );
	  ch->substate = SUB_NONE;
	  send_to_char( "You stop digging...\n\r", ch );
	  act( AT_PLAIN, "$n stops digging...", ch, NULL, NULL, TO_ROOM );
	  return;
    }

    ch->substate = SUB_NONE;

    /* not having a shovel makes it harder to succeed */
    shovel = FALSE;
    for ( obj = ch->first_carrying; obj; obj = obj->next_content )
      if ( obj->item_type == ITEM_SHOVEL )
      {
	  shovel = TRUE;
	  break;
      }

    /* dig out an EX_DIG exit... */
    if ( arg[0] != '\0' )
    {
	if ( ( pexit = find_door( ch, arg, TRUE ) ) != NULL
	&&     IS_SET( pexit->exit_info, EX_DIG )
	&&     IS_SET( pexit->exit_info, EX_CLOSED ) )
	{
	    /* 4 times harder to dig open a passage without a shovel */
	    if ( number_percent() < ( get_skill_percent(ch, gsn_dig) / (shovel ? 1 : 4)  ) )
	    {
		REMOVE_BIT( pexit->exit_info, EX_CLOSED );
		send_to_char( "You dig open a passageway!\n\r", ch );
		act( AT_PLAIN, "$n digs open a passageway!", ch, NULL, NULL, TO_ROOM );
		learn_from_success( ch, gsn_dig );
		return;
	    }
	}
	learn_from_failure( ch, gsn_dig );
	send_to_char( "Your dig did not discover any exit...\n\r", ch );
	act( AT_PLAIN, "$n's dig did not discover any exit...", ch, NULL, NULL, TO_ROOM );
	return;
    }

    startobj = ch->in_room->first_content;
    found = FALSE;
    
    for ( obj = startobj; obj; obj = obj->next_content )
    {
	/* twice as hard to find something without a shovel */
	if ( IS_OBJ_STAT( obj, ITEM_BURRIED )
	&&  (number_percent() < ( get_skill_percent(ch, gsn_dig) / (shovel ? 1 : 2 ) ) ) )
	{
	  found = TRUE;
	  break;
	}
    }

    if ( !found )
    {
	send_to_char( "Your dig uncovered nothing.\n\r", ch );
	act( AT_PLAIN, "$n's dig uncovered nothing.", ch, NULL, NULL, TO_ROOM );
	learn_from_failure( ch, gsn_dig );
	return;
    }

    separate_obj(obj);
    REMOVE_BIT( obj->extra_flags, ITEM_BURRIED );
    act( AT_SKILL, "Your dig uncovered $p!", ch, obj, NULL, TO_CHAR );
    act( AT_SKILL, "$n's dig uncovered $p!", ch, obj, NULL, TO_ROOM );
    learn_from_success( ch, gsn_dig );
    
    return;
} 

    
void do_search( CHAR_DATA *ch, char *argument )
{
    char arg  [MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    OBJ_DATA *container;
    OBJ_DATA *startobj;
    int percent, door;
    bool found, room;

    door = -1;
    switch( ch->substate )
    {
	default:
	    if ( ch->mount )
	    {
		send_to_char( "You can't do that while mounted.\n\r", ch );
		return;
	    }
	    argument = one_argument( argument, arg );
	    if ( arg[0] != '\0' && (door = get_door( arg )) == -1 )
	    {
		container = get_obj_here( ch, arg );
		if ( !container )
		{
		  send_to_char( "You can't find that here.\n\r", ch );
		  return;
		}
		if ( container->item_type != ITEM_CONTAINER )
		{
		  send_to_char( "You can't search in that!\n\r", ch );
		  return;
		}
		if ( IS_SET(container->value[1], CONT_CLOSED) )
		{
		  send_to_char( "It is closed.\n\r", ch );
		  return;
		}
	    }
	    add_timer( ch, TIMER_DO_FUN, UMIN(skill_table[gsn_search]->beats / 10, 3),
		       do_search, 1 );
	    send_to_char( "You begin your search...\n\r", ch );
	    ch->dest_buf = str_dup( arg );
	    return;

	case 1:
	    if ( !ch->dest_buf )
	    {
		send_to_char( "Your search was interrupted!\n\r", ch );
		bug( "do_search: dest_buf NULL", 0 );
		return;
	    }
	    strcpy( arg, ch->dest_buf );
	    DISPOSE( ch->dest_buf );
	    break;
	case SUB_TIMER_DO_ABORT:
	    DISPOSE( ch->dest_buf );
	    ch->substate = SUB_NONE;
	    send_to_char( "You stop your search...\n\r", ch );
	    return;
    }
    ch->substate = SUB_NONE;
    if ( arg[0] == '\0' )
    {
	room = TRUE;
	startobj = ch->in_room->first_content;
    }
    else
    {
	if ( (door = get_door( arg )) != -1 )
	  startobj = NULL;
	else
	{
	    container = get_obj_here( ch, arg );
	    if ( !container )
	    {
		send_to_char( "You can't find that here.\n\r", ch );
		return;
	    }
	    startobj = container->first_content;
	}
    }

    found = FALSE;
    percent = number_percent( );
    /* No arguments, and no starting objects. */
    /* Check for all doors, only locate at max 1. */
    if ( (!startobj && door == -1) )
    {
        EXIT_DATA *pexit;
        for( door = DIR_NORTH; door <= MAX_DIR; door++ )
        {
           if ( (pexit = get_exit( ch->in_room, door )) != NULL
           &&   IS_SET( pexit->exit_info, EX_SECRET )
           &&   IS_SET( pexit->exit_info, EX_xSEARCHABLE )
           &&   percent < ( get_skill_percent( ch, gsn_search) ) )
           {
               act( AT_SKILL, "Your search reveals the $d!", ch, NULL, pexit->keyword, TO_CHAR );
               act( AT_SKILL, "$n finds the $d!", ch, NULL, pexit->keyword, TO_ROOM );
               REMOVE_BIT( pexit->exit_info, EX_SECRET );
               if(IS_SET( pexit->exit_info, EX_HIDDEN ) )
                  REMOVE_BIT( pexit->exit_info, EX_HIDDEN );
               learn_from_success( ch, gsn_search );
               return;
           }
        }
	send_to_char( "You find nothing.\n\r", ch );
	learn_from_failure( ch, gsn_search );
	return;
    }
    /* Door specified, search only for this door. */
    if ( door != -1 )
    {
	EXIT_DATA *pexit;
	
	if ( (pexit = get_exit( ch->in_room, door )) != NULL
	&&   IS_SET( pexit->exit_info, EX_SECRET )
	&&   IS_SET( pexit->exit_info, EX_xSEARCHABLE )
	&&   percent < ( get_skill_percent(ch, gsn_search) ) )
	{
	    act( AT_SKILL, "Your search reveals the $d!", ch, NULL, pexit->keyword, TO_CHAR );
	    act( AT_SKILL, "$n finds the $d!", ch, NULL, pexit->keyword, TO_ROOM );
	    REMOVE_BIT( pexit->exit_info, EX_SECRET );
            if(IS_SET( pexit->exit_info, EX_HIDDEN ) )
               REMOVE_BIT( pexit->exit_info, EX_HIDDEN );
	    learn_from_success( ch, gsn_search );
	    return;
	}
        else
        {
           send_to_char("You find nothing.\n\r", ch);
           learn_from_failure(ch, gsn_search);
           return;
        }
    }
    else /* Since there is an object, go with them first. */
    for ( obj = startobj; obj; obj = obj->next_content )
    {
       if ( IS_OBJ_STAT( obj, ITEM_HIDDEN )
       &&   percent < get_skill_percent(ch, gsn_search) )
       {
	  found = TRUE;
	  break;
       }
    }
    /* If there is no hidden objects, or just none found, go ahead with door searching. */
    /* Else find the hidden object. */
    if ( !found )
    {
        EXIT_DATA *pexit;
        for( door = DIR_NORTH; door <= MAX_DIR; door++ )
        {
           if ( (pexit = get_exit( ch->in_room, door )) != NULL
           &&   IS_SET( pexit->exit_info, EX_SECRET )
           &&   IS_SET( pexit->exit_info, EX_xSEARCHABLE )
           &&   percent < (get_skill_percent(ch, gsn_search) ) )
           {
               act( AT_SKILL, "Your search reveals the $d!", ch, NULL, pexit->keyword, TO_CHAR );
               act( AT_SKILL, "$n finds the $d!", ch, NULL, pexit->keyword, TO_ROOM );
               REMOVE_BIT( pexit->exit_info, EX_SECRET );
               if(IS_SET( pexit->exit_info, EX_HIDDEN ) )
                  REMOVE_BIT( pexit->exit_info, EX_HIDDEN );
               learn_from_success( ch, gsn_search );
               return;
            }
        }
        send_to_char( "You find nothing.\n\r", ch );
        learn_from_failure( ch, gsn_search );
        return;
    }
    /* Only get to here if there was an object found. */
    separate_obj(obj);
    REMOVE_BIT( obj->extra_flags, ITEM_HIDDEN );
    act( AT_SKILL, "Your search reveals $p!", ch, obj, NULL, TO_CHAR );
    act( AT_SKILL, "$n finds $p!", ch, obj, NULL, TO_ROOM );
    learn_from_success( ch, gsn_search );
    return;
}


void do_steal( CHAR_DATA *ch, char *argument )
{
    char logbuf  [MAX_STRING_LENGTH];
    char arg1 [MAX_INPUT_LENGTH];
    char arg2 [MAX_INPUT_LENGTH];
    CHAR_DATA *victim, *mst;
    OBJ_DATA *obj , *obj_next;
    int percent, xp, stealChance;
    OBJ_DATA *stolen_obj;
    AFFECT_DATA af;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );
    
    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    if ( arg1[0] == '\0' || arg2[0] == '\0' )
    {
	send_to_char( "Steal what from whom?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( victim = get_char_room( ch, arg2 ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "That's pointless.\n\r", ch );
	return;
    }

    if ( check_illegal_psteal( ch, victim ) )
    {
	send_to_char( "You can't steal from that player.\n\r", ch );
	return;
    }
    
    WAIT_STATE( ch, skill_table[gsn_steal]->beats );
    percent  = number_percent( );
    stealChance =  number_percent() + ( (get_skill_percent(ch, gsn_steal) )/2);
    /* 75% cap for just the skill bonus */
    stealChance =  UMIN( stealChance, 75 );

    /* Apply other possible bonuses */
    if ( IS_AWAKE(victim) ) // awareness bonus
    {
       if ( !can_see(victim, ch) )
          percent -= 50; // vision penalty
       if(IS_AFFECTED(victim, AFF_SIT_AWARE))
          percent += 50;
       if( who_fighting( victim ) != NULL ) 
          percent += 25;
       if( IS_NPC( victim ) && ( is_hating( ch, victim ) || is_hunting( ch, victim ) || is_fearing( ch, victim ) ) )
          percent += 25; /* Hostile mobs get a bonus to detection */
    }
    else
       percent -= 50; // vision penalty
    percent += victim->perm_frc + ( get_curr_wis(victim) + get_curr_lck(victim)) / 2; // perception bonus

    if( IS_NPC(victim) && !IS_AFFECTED( victim, AFF_CHARM) && victim->pIndexData->pShop != NULL )
       percent += 25; /* Make shops harder to steal from */
 
    if (ch->subclass == SUBCLASS_SNEAK)  //Subclass bonus -- 50%!
       stealChance += 50;
    stealChance = UMIN( stealChance, 95 );

    sprintf (logbuf, "%s stealing from %s (%d/%d)", ch->name, victim->name, percent, stealChance);
    log_string (logbuf);
    if ( percent >= stealChance ) 
    {
	/*
	 * Failure.
	 */
        act( AT_ACTION, "Ahh shit....\n\r", ch, NULL, victim, TO_CHAR );
	act( AT_ACTION, "You catch $n's fingers in your pocket.", ch, NULL, victim, TO_VICT    );
        act( AT_ACTION, "$N catches $n's fingers in $S pocket.", ch, NULL, victim, TO_NOTVICT );

        if( !IS_AFFECTED( victim, AFF_SIT_AWARE ) )
        {
           af.type      = gsn_aware;
           af.location  = APPLY_AC;
           af.modifier  = -10;
           af.duration  = URANGE( 100, victim->top_level*5+30, 300 );
           af.bitvector = AFF_SIT_AWARE;
           affect_to_char( victim, &af );
        }

	learn_from_failure( ch, gsn_steal );
	if ( !IS_NPC(ch) )
	{
	    if ( legal_loot( ch, victim ) )
	    {
		if ( IS_NPC(victim) )
		global_retcode = multi_hit( victim, ch, TYPE_UNDEFINED );
	    }
	    else
	    {
		if ( IS_NPC( ch ) )
		{
		  if ( (mst = ch->master) == NULL )
		    return;
		}
		else
		  mst = ch;
		if ( IS_NPC( mst ) )
		  return;
	    }
	}

	return;
    }
    
    if ( !str_cmp( arg1, "credits"  )
    ||   !str_cmp( arg1, "credit" )
    ||   !str_cmp( arg1, "money"  ) )
    {
	int amount;

        if (ch->subclass == SUBCLASS_SNEAK)  //Subclass bonus -- 50%!
           amount = (int) (victim->gold * number_range(5, 15) / 100 );
        else 
  	   amount = (int) (victim->gold * number_range(1, 10) / 100);

        if( amount > victim->gold )
           amount = victim->gold;
	if ( amount <= 0 )
	{
	    send_to_char( "You couldn't get any credits.\n\r", ch );
	    learn_from_failure( ch, gsn_steal );
	    return;
	}

	ch->gold     += amount;
	victim->gold -= amount;
	ch_printf( ch, "Aha!  You got %d credits.\n\r", amount );
	learn_from_success( ch, gsn_steal );
	if ( IS_NPC( victim ) );
        {
          ch_printf( ch, "&WYou gain %ld smuggling experience!\n\r", xp );
        }
	return;
    }

    if ( ( obj = get_obj_carry( victim, arg1 ) ) == NULL )
    {
        if ( victim->position <= POS_SLEEPING )
        {   
           if ( ( obj = get_obj_wear( victim, arg1 ) ) != NULL ) 
           {
             if ( (obj_next=get_eq_char(victim, obj->wear_loc)) != obj )
             {
	       ch_printf( ch, "They are wearing %s on top of %s.\n\r", obj_next->short_descr, obj->short_descr);
	       send_to_char( "You'll have to steal that first.\n\r", ch );	
	       learn_from_failure( ch, gsn_steal );
	       return;
             }
             else
             {
               if ( !can_drop_obj( ch, obj )
                 || IS_OBJ_STAT(obj, ITEM_PROTOTYPE)
                 || IS_OBJ_STAT(obj, ITEM_NOREMOVE) )
               {
                   send_to_char( "You can't manage to pry it away.\n\r", ch );
                   learn_from_failure( ch, gsn_steal );
                   return;
               }
               ch_printf(ch, "You carefully unequip %s.\n\r", obj->short_descr);
               learn_from_success( ch, gsn_steal );
               separate_obj( obj );
               unequip_char( victim, obj );
               return;
             }
           }
        }
	send_to_char( "You can't seem to find it.\n\r", ch );
	learn_from_failure( ch, gsn_steal );
	return;
    }

    if ( !can_drop_obj( ch, obj )
    ||	 IS_OBJ_STAT(obj, ITEM_PROTOTYPE))
    {
	send_to_char( "You can't manage to pry it away.\n\r", ch );
	learn_from_failure( ch, gsn_steal );
	return;
    }

    if ( ch->carry_number + (get_obj_number(obj)/obj->count) > can_carry_n( ch ) )
    {
	send_to_char( "You have your hands full.\n\r", ch );
	learn_from_failure( ch, gsn_steal );
	return;
    }

    if ( ch->carry_weight + (get_obj_weight(obj)/obj->count) > can_carry_w( ch ) )
    {
	send_to_char( "You can't carry that much weight.\n\r", ch );
	learn_from_failure( ch, gsn_steal );
	return;
    }
    /* Maintain shop code
     * -Lajos
     */
    if( IS_OBJ_STAT( obj, ITEM_INVENTORY ) && IS_NPC( victim ) && !IS_AFFECTED( victim, AFF_CHARM ) && victim->pIndexData->pShop != NULL ) 
    {
        stolen_obj = create_object( obj->pIndexData, obj->level );
        lower_economy( ch->in_room->area, obj->cost*3 );
        obj = stolen_obj;
        if( !IS_AFFECTED( victim, AFF_SIT_AWARE ) ) /* Raise awareness for a bit */
        {
           af.type      = gsn_aware;
           af.location  = APPLY_AC;
           af.modifier  = -10;
           af.duration  = URANGE( 100, victim->top_level*5+30, 300 );
           af.bitvector = AFF_SIT_AWARE;
           affect_to_char( victim, &af );
        }
        act( AT_ACTION, "$n starts looking around suspiciously.", victim, NULL, NULL, TO_ROOM );
    }
    else
    {
        separate_obj( obj );
        obj_from_char( obj );
    }
    if( !IS_OBJ_STAT( obj, ITEM_STOLEN ) )
        SET_BIT( obj->extra_flags, ITEM_STOLEN );
    obj->stolen_from = victim;
    obj_to_char( obj, ch );

    send_to_char( "Ok.\n\r", ch );
    learn_from_success( ch, gsn_steal );
    return;
}


void do_backstab( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    int percent;
    int chance;
    int sn, type;

    one_argument( argument, arg );

    if ( ch->mount )
    {
	send_to_char( "You can't get close enough while mounted.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
	send_to_char( "Backstab whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "How can you sneak up on yourself?\n\r", ch );
	return;
    }

    if ( is_safe( ch, victim ) )
      return;

    /* Added stabbing weapon. -Narn */
    if ( ( obj = get_eq_char( ch, WEAR_WIELD ) ) == NULL )
    {
	send_to_char( "You need to wield a stabbing weapon.\n\r", ch );
	return;
    }
    if( obj->value[3] >= 0 && obj->value[3] < top_weapon )
    {
       sn = obj->value[3];
       type = weapons_table[sn]->type;
    }
    else
    {
       sn = -1;
       type = 0;
    }
    if( type != FWEAPON_BLADE )
    {
       send_to_char( "You need to wield a stabbing weapon.\n\r", ch );
       return;
    }

    if( who_fighting(ch) != NULL )
    {
        send_to_char( "You're a little busy right now.\n\r", ch );
        return;
    }

    if ( who_fighting(victim) == ch )
    {
	send_to_char( "You can't backstab someone who is in combat with you.\n\r", ch );
	return;
    }

    /* Can backstab a char even if it's hurt as long as it's sleeping. -Narn */
/*
    if ( victim->hit < victim->max_hit && IS_AWAKE( victim ) )
    {
    act( AT_PLAIN, "$N is hurt and suspicious ... you can't sneak up.",
	    ch, NULL, victim, TO_CHAR );
	return;
    }
 */

    percent = number_percent();
    if ( IS_AWAKE(victim) ) // awareness bonus
    {
       if ( !can_see(victim, ch) )
          percent -= 50; // vision penalty
       if(IS_AFFECTED(victim, AFF_SIT_AWARE))
          percent += 50;
       if( who_fighting( victim ) != NULL ) // Make it harder to catch someone who is already alert.
          percent += 25;
    }
    else
       percent -= 50; // vision penalty
    percent += victim->perm_frc + get_curr_wis(victim); // Perception bonus

    chance =  number_percent() + get_skill_percent(ch, gsn_backstab);
    chance = chance + get_curr_lck( ch ) - get_curr_lck( victim );
    chance = UMIN( 95, chance );

    WAIT_STATE( ch, skill_table[gsn_backstab]->beats );
    if( percent > chance && IS_AWAKE(victim) )
    {
       if( victim->position != POS_FIGHTING )
           victim->position = POS_STANDING;
       act( AT_ACTION, "$N senses your approach and sidesteps your blow!\n\r", ch, NULL, victim, TO_CHAR );
       act( AT_ACTION, "You sense $n's approach and sidestep his blow!", ch, NULL, victim, TO_VICT    );
       act( AT_ACTION, "$n tries to sneak up on $N but is deftly avoided.", ch, NULL, victim, TO_NOTVICT );
       learn_from_failure( ch, gsn_backstab );
       global_retcode = damage( ch, victim, 0, gsn_backstab );
       return;
    }
    else if( percent >= chance && !IS_AWAKE( victim ) )
    {
       victim->position = POS_STANDING;
       act( AT_ACTION, "$N leaps to $S feet and scrambles out from under you.\n\r", ch, NULL, victim, TO_CHAR );
       act( AT_ACTION, "Sensing immediate danger you leap to your feet and evade $N's attack.", ch, NULL, victim, TO_VICT );
       act( AT_ACTION, "$N leaps to $S feet and swiftly evades $n's attack.", ch, NULL, victim, TO_NOTVICT );
       learn_from_failure( ch, gsn_backstab );
       global_retcode = damage( ch, victim, 0, gsn_backstab );
       return;
    }
    learn_from_success( ch, gsn_backstab );
    global_retcode = multi_hit( ch, victim, gsn_backstab );
    return;
}

void do_cheap( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int percent, chance;

    one_argument( argument, arg );

    if ( ch->mount )
    {
      send_to_char( "You can't get close enough while mounted.\n\r", ch );
      return;
    }

    if ( arg[0] == '\0' )
    {
      send_to_char( "Cheapattack whom?\n\r", ch );
      return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
      send_to_char( "They aren't here.\n\r", ch );
      return;
    }

    if ( victim == ch )
    {
      send_to_char( "How can you sneak up on yourself?\n Strange you are\n\r", ch );
      return;
    }

    if ( is_safe( ch, victim ) )
      return;

    if ( victim->fighting )
    {
      send_to_char( "You can't cheapattack someone who is in combat.\n\r", ch );
      return;
    }

    /*  Can cheapattack even if it's hurt as long as it's sleeping.
    if ( victim->hit < victim->max_hit && IS_AWAKE( victim ) )
    {
    act( AT_PLAIN, "$N is hurt and suspicious ... you can't sneak up.", ch, NULL, victim, TO_CHAR );
      return;
    }
    */
    percent = number_percent();
    if ( IS_AWAKE(victim) ) // awareness bonus
    {
       if ( !can_see(victim, ch) )
          percent -= 50; // vision penalty
       if(IS_AFFECTED(victim, AFF_SIT_AWARE))
          percent += 50;
       if( who_fighting( victim ) != NULL ) // Make it harder to catch someone who is already alert.
          percent += 25;
    }
    else
       percent -= 50; // vision penalty
    percent += victim->perm_frc + get_curr_wis(victim); // Perception bonus

    chance = number_percent() + (get_skill_percent(ch, gsn_cheap) );
    chance = chance + get_curr_lck( ch ) - get_curr_lck( victim );
    chance = UMIN( 95, chance );

    WAIT_STATE( ch, skill_table[gsn_cheap]->beats );
    if ( !IS_AWAKE(victim)
    ||   IS_NPC(ch)
    ||   percent < chance )
    {
      learn_from_success( ch, gsn_cheap );
      global_retcode = multi_hit( ch, victim, gsn_cheap );
    }
    else
    {
      learn_from_failure( ch, gsn_cheap );
      global_retcode = damage( ch, victim, 0, gsn_cheap );
    }
    return;
}

void do_rescue( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    CHAR_DATA *fch;
    int percent;

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Rescue whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "You try and rescue yourself, but fail miserably.\n\r", ch );
	return;
    }

    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    if ( ( fch = who_fighting( victim) ) == NULL )
    {
	send_to_char( "They are not fighting right now.\n\r", ch );
	return;
    }
    if( fch == ch )
    {
        send_to_char( "What would be the point of rescuing them from yourself?\n\r", ch);
        return;
    }
    if( who_fighting( fch ) != victim )
    {
        send_to_char( "They aren't in any danger.\n\r", ch);
        return;
    }
    
    percent = number_percent( ) - (get_curr_lck(ch) - 14) 
	      - (get_curr_lck(victim) - 16);

    WAIT_STATE( ch, skill_table[gsn_rescue]->beats );
    if ( percent > get_skill_percent(ch, gsn_rescue) )
    {
	send_to_char( "You fail the rescue.\n\r", ch );
	act( AT_SKILL, "$n tries to rescue you!", ch, NULL, victim, TO_VICT   );
	act( AT_SKILL, "$n tries to rescue $N!", ch, NULL, victim, TO_NOTVICT );
	learn_from_failure( ch, gsn_rescue );
	return;
    }

    act( AT_SKILL, "You rescue $N!",  ch, NULL, victim, TO_CHAR    );
    act( AT_SKILL, "$n rescues you!", ch, NULL, victim, TO_VICT    );
    act( AT_SKILL, "$n moves in front of $N!",  ch, NULL, victim, TO_NOTVICT );
    
    ch->alignment += 5;
    ch->alignment = URANGE( -1000, ch->alignment, 1000 );
    
    learn_from_success( ch, gsn_rescue );
    stop_fighting( fch, FALSE );
    stop_fighting( victim, FALSE );
    if ( ch->fighting )
      stop_fighting( ch, FALSE );

    /* check_killer( ch, fch ); */
    set_fighting( ch, fch );
    set_fighting( fch, ch );
    return;
}



void do_kick( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    char arg[MAX_INPUT_LENGTH];
    int martist = 1;
    int dam = 0;
    if(ch->subclass == SUBCLASS_MARTIST)
       martist = 2;

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Kick whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
    {
        send_to_char( "You kick your heel to your ass.\n\r", ch );
        return;
    }

    if(IS_NPC(ch))
    {
       dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
       dam += ch->damplus;
    }
    else
        dam = number_range( 1, ch->skill_level[COMBAT_ABILITY] );
    WAIT_STATE( ch, skill_table[gsn_kick]->beats );

    if ( number_percent( ) < get_skill_percent(ch, gsn_kick) )
    {
	learn_from_success( ch, gsn_kick );
	global_retcode = damage( ch, victim, dam, gsn_kick );
    }
    else
    {
	learn_from_failure( ch, gsn_kick );
	global_retcode = damage( ch, victim, 0, gsn_kick );
    }
    return;
}

void do_punch( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    int martist = 1;
    int dam = 0;
    char arg[MAX_INPUT_LENGTH];

    if(ch->subclass == SUBCLASS_MARTIST)
       martist = 2;
    one_argument( argument, arg );

    if ( !IS_NPC(ch)
    &&   ch->pcdata->learned[gsn_punch] <= 0 )
    {
	send_to_char(
	    "Your mind races as you realize you have no idea how to do that.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Punch whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
        send_to_char( "You always hurt the ones you love.\n\r", ch );

    if(IS_NPC(ch))
    {
       dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
       dam += ch->damplus;
    }
    else
         dam = number_range( 1, ch->skill_level[COMBAT_ABILITY]*martist );
    WAIT_STATE( ch, skill_table[gsn_punch]->beats );
    WAIT_STATE( ch, PULSE_VIOLENCE );

    if ( number_percent( ) < get_skill_percent(ch, gsn_punch) )
    {
	learn_from_success( ch, gsn_punch );
	global_retcode = damage( ch, victim, dam, gsn_punch );
    }
    else
    {
	learn_from_failure( ch, gsn_punch );
	global_retcode = damage( ch, victim, 0, gsn_punch );
    }
    return;
}

void do_haymaker( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    int martist = 1;
    int dam = 0;
    char arg[MAX_INPUT_LENGTH];
    AFFECT_DATA af;
    int level;
    int cap = 60;

    if(ch->subclass == SUBCLASS_MARTIST)
    {
       martist = 2;
       cap = 80;
    }
    one_argument( argument, arg );

    if ( !IS_NPC(ch)
    &&   ch->pcdata->learned[gsn_haymaker] <= 0 )
    {
        send_to_char(
            "Your mind races as you realize you have no idea how to do that.\n\r", ch );
        return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Swing a haymaker at whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
    {
       send_to_char( "A novel idea, but you'd fall over first.\n\r", ch );
       return;
    }

    level = get_skill_percent(ch, gsn_haymaker);
    if(IS_NPC(ch))
    {
       dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
       dam += ch->damplus;
    }
    else
         dam = number_range( ch->skill_level[COMBAT_ABILITY]/2, ch->skill_level[COMBAT_ABILITY] );

    dam += ch->damroll + level;
    dam *= martist;
    WAIT_STATE( ch, skill_table[gsn_haymaker]->beats );
    WAIT_STATE( ch, PULSE_VIOLENCE );

    if ( IS_NPC(ch) || number_percent( ) < UMIN(cap, level) )
    {
        learn_from_success( ch, gsn_haymaker);
        if( check_save( gsn_haymaker, level, ch, victim ) )
            dam /= 2;
        global_retcode = damage( ch, victim, dam, gsn_haymaker );
    }
    else
    {
        af.type      = gsn_haymaker;
        af.location  = APPLY_SUSCEPTIBLE;
        af.modifier  = RIS_NONMAGIC + RIS_MAGIC;
        af.duration  = number_range(1, 3);
        af.bitvector = AFF_NONE;
        affect_join( ch, &af );
        learn_from_failure( ch, gsn_haymaker );
        global_retcode = damage( ch, victim, 0, gsn_haymaker );
    }
    return;
}


void do_bite( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    int dam;

    if ( !IS_NPC(ch)
    && ch->pcdata->learned[gsn_bite] <= 0 )
    {
	send_to_char(
	    "That isn't quite one of your natural skills.\n\r", ch );
	return;
    }

    if ( ( victim = who_fighting( ch ) ) == NULL )
    {
	send_to_char( "You aren't fighting anyone.\n\r", ch );
	return;
    }
    if(IS_NPC(ch))
    {
       dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
       dam += ch->damplus;
    }
    else
       dam = number_range( 1, ch->skill_level[COMBAT_ABILITY] );
    WAIT_STATE( ch, skill_table[gsn_bite]->beats );
    if( number_percent( ) < get_skill_percent(ch, gsn_bite) )
    {
	learn_from_success( ch, gsn_bite );
	global_retcode = damage( ch, victim, dam, gsn_bite );
    }
    else
    {
	learn_from_failure( ch, gsn_bite );
	global_retcode = damage( ch, victim, 0, gsn_bite );
    }
    return;
}


void do_claw( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    int dam;
    char arg[MAX_INPUT_LENGTH];

      if(IS_NPC(ch))
      {
         dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
         dam += ch->damplus;
      }
      else
         dam = number_range( 1, ch->skill_level[DIPLOMACY_ABILITY] );

    one_argument( argument, arg );

    if ( !knows_skill(ch, gsn_claw) )
    {
	send_to_char(
	    "Your mind races as you realize you have no idea how to do that.\n\r", ch );
	return;
    }
    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Claw whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
        send_to_char( "You always hurt the ones you love.\n\r", ch );

    WAIT_STATE( ch, skill_table[gsn_claw]->beats );
    if ( number_percent( ) < get_skill_percent(ch, gsn_claw) )
    {
	learn_from_success( ch, gsn_claw );
	global_retcode = damage( ch, victim, dam, gsn_claw );
    }
    else
    {
	learn_from_failure( ch, gsn_claw );
	global_retcode = damage( ch, victim, 0, gsn_claw );
    }
        
    return;
}


void do_sting( CHAR_DATA *ch, char *argument )
{
}


void do_tail( CHAR_DATA *ch, char *argument )
{
}


void do_bash( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    int chance;
    int martist = 1;
    int dam;
    char arg[MAX_INPUT_LENGTH];

    if(ch->subclass == SUBCLASS_MARTIST)
       martist = 2;

    one_argument( argument, arg );

    if ( !knows_skill( ch, gsn_bash )  )
    {
	send_to_char(
	    "Your mind races as you realize you have no idea how to do that.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Bash whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
    {
        send_to_char( "Great idea, what are you going to use for momentum?\n\r", ch );
        return;
    }

      if(IS_NPC(ch))
      {
         dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
         dam += ch->damplus;
      }
      else
         dam = number_range( 1, ch->skill_level[COMBAT_ABILITY] );
   chance = (((get_curr_dex(victim) + get_curr_str(victim))
	   -   (get_curr_dex(ch)     + get_curr_str(ch))) * 10) + 10;
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
      chance += 25;
    if ( victim->fighting && victim->fighting->who != ch )
      chance += 19;
    WAIT_STATE( ch, skill_table[gsn_bash]->beats );
    if ( IS_NPC(ch)
    || (number_percent( ) + chance) < get_skill_percent(ch, gsn_bash) )
    {
	learn_from_success( ch, gsn_bash );
	/* do not change anything here!  -Thoric */
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	WAIT_STATE( victim, 2 * PULSE_VIOLENCE );
	victim->position = POS_SITTING;
	global_retcode = damage( ch, victim, dam, gsn_bash );
    }
    else
    {
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	learn_from_failure( ch, gsn_bash );
	global_retcode = damage( ch, victim, 0, gsn_bash );
    }
    return;
}


/* Modified to be a skill only for MARTISTS, with no mastery level by Arcturus */

void do_stun( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    AFFECT_DATA af;
    int chance;
    bool fail;
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );

    if ( ch->subclass != SUBCLASS_MARTIST && !knows_skill( ch, gsn_stun )  )
    {
	send_to_char(
	    "Your mind races as you realize you have no idea how to do that.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Stun whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
    {
        send_to_char( "There are better ways to knock yourself out.\n\r", ch );
        return;
    }

    if ( ch->move < 16 )
    {
	set_char_color( AT_SKILL, ch );
	send_to_char( "You are far too tired to do that.\n\r", ch );
	return;		/* missing return fixed March 11/96 */
    }

    fail = FALSE;

    if( ch->subclass == SUBCLASS_MARTIST ) 
        chance = URANGE( 5, ch->skill_level[COMBAT_ABILITY] - get_curr_con(victim), 95 );
    else
        chance = URANGE( 5, get_skill_percent(ch, gsn_stun) - get_curr_con(victim), 95 );

    chance = ris_save(victim, chance, RIS_PARALYSIS );

    if( chance == 1000 )
       fail = TRUE;
    else
       fail = check_save( gsn_stun, chance, ch, victim );

    /* System settings. */
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
      chance -= sysdata.stun_plr_vs_plr;
    else
      chance -= sysdata.stun_regular;

    if ( !fail
    && ( (number_percent() < chance ) ) )
    {
	/*    DO *NOT* CHANGE!    -Thoric    */
	ch->move -= 15;
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	WAIT_STATE( victim, PULSE_VIOLENCE );
	act( AT_SKILL, "$N smashes $S palm into your face, stunning you in a dazzling strike!\n\r", victim, NULL, ch, TO_CHAR );
	act( AT_SKILL, "You smash $N with a palm strike directly in the face!\n\r", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n smashes $N with a stunning palm strike to the nose, choking $M on $S own tears!\n\r", ch, NULL, victim, TO_NOTVICT );
        learn_from_success( ch, gsn_stun );
        stop_fighting( victim, TRUE );
	if ( !IS_AFFECTED( victim, AFF_PARALYSIS ) )
	{
	  af.type      = gsn_stun;
	  af.location  = APPLY_AC;
	  af.modifier  = 20;
	  af.duration  = number_range(1, 3);
	  af.bitvector = AFF_PARALYSIS;
	  affect_to_char( victim, &af );
	  update_pos( victim );
	}
    }
    else
    {
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	ch->move -= 15;
	act( AT_SKILL, "$N thrusts a palm towards your face and you wisely side-step from it.\n\r", victim, NULL, ch, TO_CHAR );
	act( AT_SKILL, "You thrust out at $N with a palm strike but miss, and $E taunts you.\n\r", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n jams a stunning palm strike towards $N but misses entirely.\n\r", ch, NULL, victim, TO_NOTVICT );
        learn_from_failure( ch, gsn_stun );
        if( who_fighting(victim) != ch )
           multi_hit( victim, ch, TYPE_UNDEFINED );
    }
    return;
}


void do_feed( CHAR_DATA *ch, char *argument )
{
	  send_to_char( "It is not of your nature to feed on living creatures.\n\r", ch );
	  return;
}


/*
 * Disarm a creature.
 * Caller must check for successful attack.
 * Check for loyalty flag (weapon disarms to inventory) for pkillers -Blodkai
 */
void disarm( CHAR_DATA *ch, CHAR_DATA *victim )
{
    OBJ_DATA *obj, *tmpobj;

    if ( ( obj = get_eq_char( victim, WEAR_WIELD ) ) == NULL )
	return;

    if ( ( tmpobj = get_eq_char( victim, WEAR_DUAL_WIELD ) ) != NULL
    &&     number_bits( 1 ) == 0 )
	obj = tmpobj;

    if ( get_eq_char( ch, WEAR_WIELD ) == NULL && number_bits( 1 ) == 0 )
    {
	learn_from_failure( ch, gsn_disarm );
	return;
    }

    if ( IS_NPC( ch ) && !can_see_obj( ch, obj ) && number_bits( 1 ) == 0)
    {
	learn_from_failure( ch, gsn_disarm );
	return;
    }
 
    if ( check_grip( ch, victim, obj ) )
    {
	learn_from_failure( ch, gsn_disarm );
	return;
    }

    act( AT_SKILL, "$n DISARMS you!", ch, NULL, victim, TO_VICT    );
    act( AT_SKILL, "You disarm $N!",  ch, NULL, victim, TO_CHAR    );
    act( AT_SKILL, "$n disarms $N!",  ch, NULL, victim, TO_NOTVICT );
    learn_from_success( ch, gsn_disarm );

    if ( obj == get_eq_char( victim, WEAR_WIELD )
    &&  (tmpobj = get_eq_char( victim, WEAR_DUAL_WIELD)) != NULL )
       tmpobj->wear_loc = WEAR_WIELD;

    obj_from_char( obj );
    if( IS_SET(obj->extra_flags, ITEM_NODROP ) )
        obj_to_char( obj, victim );
    else
        obj_to_room( obj, victim->in_room );
    return;
}


void do_disarm( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    int percent;
    int chance;
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );

    if ( !knows_skill( ch, gsn_disarm ) )
    {
	send_to_char( "You don't know how to disarm opponents.\n\r", ch );
	return;
    }

    if ( get_eq_char( ch, WEAR_WIELD ) == NULL && ch->subclass != SUBCLASS_MARTIST )
    {
	send_to_char( "You must wield a weapon to disarm.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
        if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Disarm whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if( victim == ch )
    {
        send_to_char( "If you want to disarm yourself, try removing your weapon instead.\n\r", ch );
        return;
    }
    if ( ( obj = get_eq_char( victim, WEAR_WIELD ) ) == NULL )
    {
	send_to_char( "Your opponent is not wielding a weapon.\n\r", ch );
	return;
    }

    WAIT_STATE( ch, skill_table[gsn_disarm]->beats );
    percent = number_percent( ) + get_curr_str( victim ) - get_curr_str( ch )
                                + get_curr_dex( victim ) - get_curr_dex( ch );
    if ( !can_see_obj( ch, obj ) )
      percent += 10;
    chance = get_skill_percent(ch, gsn_disarm);
    if ( percent < chance )
	disarm( ch, victim );
    else
    {
       act( AT_SKILL, "You dodge $n's clumsy attempt to disarm you.", ch, NULL, victim, TO_VICT    );
       act( AT_SKILL, "You miss $N's weapon completely in a spectacular blunder.",
            ch, NULL, victim, TO_CHAR    );
	learn_from_failure( ch, gsn_disarm );
    }
    if( who_fighting(victim) != ch )
       multi_hit( victim, ch, TYPE_UNDEFINED );
    return;
}


/*
 * Trip a creature.
 * Caller must check for successful attack.
 */
void trip( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( IS_AFFECTED( victim, AFF_FLYING )
    ||   IS_AFFECTED( victim, AFF_FLOATING ) )
      return;
    if ( victim->mount )
    {
	if ( IS_AFFECTED( victim->mount, AFF_FLYING )
	||   IS_AFFECTED( victim->mount, AFF_FLOATING ) )
	  return;
	act( AT_SKILL, "$n trips your mount and you fall off!", ch, NULL, victim, TO_VICT    );
	act( AT_SKILL, "You trip $N's mount and $N falls off!", ch, NULL, victim, TO_CHAR    );
	act( AT_SKILL, "$n trips $N's mount and $N falls off!", ch, NULL, victim, TO_NOTVICT );
	REMOVE_BIT( victim->mount->act, ACT_MOUNTED );
	victim->mount = NULL;
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	WAIT_STATE( victim, 2 * PULSE_VIOLENCE );
	victim->position = POS_RESTING;
	return;		
    }
    if ( victim->wait == 0 )
    {
	act( AT_SKILL, "$n trips you and you go down!", ch, NULL, victim, TO_VICT    );
	act( AT_SKILL, "You trip $N and $N goes down!", ch, NULL, victim, TO_CHAR    );
	act( AT_SKILL, "$n trips $N and $N goes down!", ch, NULL, victim, TO_NOTVICT );

	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	WAIT_STATE( victim, 2 * PULSE_VIOLENCE );
	victim->position = POS_RESTING;
    }

    return;
}


void do_pick( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *gch;
    OBJ_DATA *obj;
    EXIT_DATA *pexit;
    SHIP_DATA *ship;
    
    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Pick what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    WAIT_STATE( ch, skill_table[gsn_pick_lock]->beats );

    /* look for guards */
    for ( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
    {
	if ( IS_NPC(gch) && IS_AWAKE(gch) && ch->skill_level[SMUGGLING_ABILITY]   < gch->top_level )
	{
	act( AT_PLAIN, "$N is standing too close to the lock.",
		ch, NULL, gch, TO_CHAR );
	    return;
	}
    }

    
    if ( ( pexit = find_door( ch, arg, TRUE ) ) != NULL )
    {
	/* 'pick door' */
/*	ROOM_INDEX_DATA *to_room; */ /* Unused */
	EXIT_DATA *pexit_rev;

	if ( !IS_SET(pexit->exit_info, EX_CLOSED) )
	    { send_to_char( "It's not closed.\n\r",        ch ); return; }
	if ( pexit->key < 0 )
	    { send_to_char( "It can't be picked.\n\r",     ch ); return; }
	if ( !IS_SET(pexit->exit_info, EX_LOCKED) )
	    { send_to_char( "It's already unlocked.\n\r",  ch ); return; }
	if ( IS_SET(pexit->exit_info, EX_PICKPROOF) )
	{
	   send_to_char( "You failed.\n\r", ch );
	   learn_from_failure( ch, gsn_pick_lock );
	   check_room_for_traps( ch, TRAP_PICK | trap_door[pexit->vdir] );
	   return;
	}
        
        if ( number_percent( ) > get_skill_percent(ch, gsn_pick_lock) )
        {
	  send_to_char( "You failed.\n\r", ch);
	  learn_from_failure( ch, gsn_pick_lock );
	  return;
        }

	REMOVE_BIT(pexit->exit_info, EX_LOCKED);
	send_to_char( "*Click*\n\r", ch );
	act( AT_ACTION, "$n picks the $d.", ch, NULL, pexit->keyword, TO_ROOM );
	learn_from_success( ch, gsn_pick_lock );
	/* pick the other side */
	if ( ( pexit_rev = pexit->rexit ) != NULL
	&&   pexit_rev->to_room == ch->in_room )
	{
	    REMOVE_BIT( pexit_rev->exit_info, EX_LOCKED );
	}
	check_room_for_traps( ch, TRAP_PICK | trap_door[pexit->vdir] );
        return;
    }

    if ( ( obj = get_obj_here( ch, arg ) ) != NULL )
    {
	if ( obj->item_type != ITEM_CONTAINER )
	    { send_to_char( "You can't pick that.\n\r", ch ); return; }
	if ( !IS_SET(obj->value[1], CONT_CLOSED) )
	    { send_to_char( "It's not closed.\n\r",        ch ); return; }
	if ( obj->value[2] < 0 )
	    { send_to_char( "It can't be unlocked.\n\r",   ch ); return; }
	if ( !IS_SET(obj->value[1], CONT_LOCKED) )
	    { send_to_char( "It's already unlocked.\n\r",  ch ); return; }
	if ( IS_SET(obj->value[1], CONT_PICKPROOF) )
	{
	   send_to_char( "The lock is too complex to pick.\n\r", ch );
	   learn_from_failure( ch, gsn_pick_lock );
	   check_for_trap( ch, obj, TRAP_PICK );
	   return;
	}
                  
        if ( !IS_NPC(ch) && number_percent( ) > get_skill_percent(ch, gsn_pick_lock) )
        {
	  send_to_char( "You failed.\n\r", ch);
	  learn_from_failure( ch, gsn_pick_lock );
	  return;
        }

	separate_obj( obj );
	REMOVE_BIT(obj->value[1], CONT_LOCKED);
	send_to_char( "*Click*\n\r", ch );
	act( AT_ACTION, "$n picks $p.", ch, obj, NULL, TO_ROOM );
	learn_from_success( ch, gsn_pick_lock );
	check_for_trap( ch, obj, TRAP_PICK );
	return;
    }
    
    if ( ( ship = ship_in_room(ch->in_room, arg ) ) != NULL )
    {
             if ( check_pilot( ch , ship ) )
    	     {
    	            send_to_char("&RWhat would be the point of that!\n\r",ch);
    	            return;
    	     }
    	        
	     if ( ship->shipstate != SHIP_DOCKED && ship->shipstate != SHIP_DISABLED )
   	     {
        	send_to_char( "&RThat ship has already started to launch",ch);
        	return;
   	     }
   
   	     WAIT_STATE( ch, skill_table[gsn_pickshiplock]->beats );

   	     if ( (number_percent( ) > get_skill_percent(ch, gsn_pickshiplock) )
               || ship->sdestnum >= 0 )
             {
		send_to_char( "You failed.\n\r", ch);
        	/* sprintf ( buf , "[ALARM] %s attempting to pick %s.", ch->name, ship->name ); 
        	echo_to_all ( AT_RED , buf, 0 ); */
		learn_from_failure( ch, gsn_pickshiplock );
		return;
             }
 	     
   	     if ( !ship->hatchopen)
             {
   		ship->hatchopen = TRUE;
   		act( AT_PLAIN, "You pick the lock and open the hatch on $T.", ch, NULL, ship->name, TO_CHAR );
   		act( AT_PLAIN, "$n picks open the hatch on $T.", ch, NULL, ship->name, TO_ROOM );
   		echo_to_room( AT_YELLOW , get_room_index(ship->entrance) , "The hatch opens from the outside." );
   		learn_from_success( ch, gsn_pickshiplock );
	     }
       	     return;
    }
    ch_printf( ch, "You see no %s here.\n\r", arg );
    return;
}


void do_trace_comlink( CHAR_DATA *ch, char *argument )
{
    AFFECT_DATA af;

    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    send_to_char( "You begin messing with some wires on your comlink.\n\r", ch );
    affect_strip( ch, gsn_trace_comlink );

    if ( number_percent( ) < get_skill_percent( ch, gsn_trace_comlink )  )
    {
	af.type      = gsn_trace_comlink;
	af.duration  = ch->skill_level[ESPIONAGE_ABILITY]  * DUR_CONV;
	af.location  = APPLY_NONE;
	af.modifier  = 0;
	af.bitvector = AFF_TRACING;
	affect_to_char( ch, &af );
	learn_from_success( ch, gsn_trace_comlink );
    }
    else
	learn_from_failure( ch, gsn_trace_comlink );

    return;
}


void do_sneak( CHAR_DATA *ch, char *argument )
{
    AFFECT_DATA af;

    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    send_to_char( "You attempt to move silently.\n\r", ch );
    affect_strip( ch, gsn_sneak );

    if ( number_percent( ) < get_skill_percent(ch, gsn_sneak) )
    {
	af.type      = gsn_sneak;
	af.duration  = ch->skill_level[SMUGGLING_ABILITY]  * DUR_CONV;
	af.location  = APPLY_NONE;
	af.modifier  = 0;
	af.bitvector = AFF_SNEAK;
	affect_to_char( ch, &af );
	learn_from_success( ch, gsn_sneak );
    }
    else
	learn_from_failure( ch, gsn_sneak );

    return;
}



void do_hide( CHAR_DATA *ch, char *argument )
{
    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    send_to_char( "You attempt to hide.\n\r", ch );

    if ( IS_AFFECTED(ch, AFF_HIDE) )
	REMOVE_BIT(ch->affected_by, AFF_HIDE);

    if ( number_percent( ) < get_skill_percent(ch, gsn_hide) )
    {
	SET_BIT(ch->affected_by, AFF_HIDE);
	learn_from_success( ch, gsn_hide );
    }
    else
	learn_from_failure( ch, gsn_hide );
    return;
}



/*
 * Contributed by Alander.
 */
void do_visible( CHAR_DATA *ch, char *argument )
{
    affect_strip ( ch, gsn_invis			);
    affect_strip ( ch, gsn_mass_invis			);
    affect_strip ( ch, gsn_sneak			);
    REMOVE_BIT   ( ch->affected_by, AFF_HIDE		);
    if (ch->race != RACE_DEFEL) /* Defel has perm invis */
    REMOVE_BIT   ( ch->affected_by, AFF_INVISIBLE	);
    if (ch->race != RACE_NOGHRI) /* Noghri has perm sneak */
    REMOVE_BIT   ( ch->affected_by, AFF_SNEAK		);
    send_to_char( "Ok.\n\r", ch );
    return;
}


void do_recall( CHAR_DATA *ch, char *argument )
{
    ROOM_INDEX_DATA *location;
    CHAR_DATA *opponent;

    location = NULL;

    location = get_room_index( wherehome(ch) ); 
    
    if ( get_trust( ch ) < LEVEL_IMMORTAL )
    {
        AREA_DATA * pArea;
    
        if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
        {
	   send_to_char( "Only builders can recall.\n\r", ch );
	   return;
        }   
        
        if  ( ch->in_room->vnum < pArea->low_r_vnum
        || ch->in_room->vnum > pArea->hi_r_vnum )
        {
	   send_to_char( "You can only recall from your assigned area.\n\r", ch );
	   return;
        }   
    }
    
    if ( !location )
    {
	send_to_char( "You are completely lost.\n\r", ch );
	return;
    }

    if ( ch->in_room == location )
	return;

    if ( IS_SET(ch->in_room->room_flags, ROOM_NO_RECALL) )
    {
	send_to_char( "For some strange reason... nothing happens.\n\r", ch );
	return;
    }

    if ( ( opponent = who_fighting( ch ) ) != NULL )
    {

	if ( number_bits( 1 ) == 0 || ( !IS_NPC( opponent ) && number_bits( 3 ) > 1 ) )
	{
	    WAIT_STATE( ch, 4 );
	    ch_printf( ch, "You failed!\n\r" );
	    return;
	}

	ch_printf( ch, "You recall from combat!\n\r" );
	stop_fighting( ch, TRUE );
    }

    act( AT_ACTION, "$n disappears in a swirl of the Force.", ch, NULL, NULL, TO_ROOM );
    char_from_room( ch );
    char_to_room( ch, location );
    if ( ch->mount )
    {
	char_from_room( ch->mount );
	char_to_room( ch->mount, location );
    }
    act( AT_ACTION, "$n appears in a swirl of the Force.", ch, NULL, NULL, TO_ROOM );
    do_look( ch, "auto" );

    return;
}

void do_mount( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;

    if ( !knows_skill(ch, gsn_mount) )
    {
	send_to_char(
	    "I don't think that would be a good idea...\n\r", ch );
	return;
    }

    if ( ch->mount )
    {
	send_to_char( "You're already mounted!\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, argument ) ) == NULL )
    {
	send_to_char( "You can't find that here.\n\r", ch );
	return;
    }

    if ( !IS_NPC(victim) || !IS_SET(victim->act, ACT_MOUNTABLE ) )
    {
	send_to_char( "You can't mount that!\n\r", ch );
	return;
    }

    if ( IS_SET(victim->act, ACT_MOUNTED ) )
    {
	send_to_char( "That mount already has a rider.\n\r", ch );
	return;
    }

    if ( victim->position < POS_STANDING )
    {
	send_to_char( "Your mount must be standing.\n\r", ch );
	return;
    }

    if ( victim->position == POS_FIGHTING || victim->fighting )
    {
	send_to_char( "Your mount is moving around too much.\n\r", ch );
	return;
    }

    WAIT_STATE( ch, skill_table[gsn_mount]->beats );
    if ( number_percent( ) < get_skill_percent( ch, gsn_mount)  )
    {
	SET_BIT( victim->act, ACT_MOUNTED );
	ch->mount = victim;
	act( AT_SKILL, "You mount $N.", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n skillfully mounts $N.", ch, NULL, victim, TO_NOTVICT );
	act( AT_SKILL, "$n mounts you.", ch, NULL, victim, TO_VICT );
	learn_from_success( ch, gsn_mount );
	ch->position = POS_MOUNTED;
    }
    else
    {
	act( AT_SKILL, "You unsuccessfully try to mount $N.", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n unsuccessfully attempts to mount $N.", ch, NULL, victim, TO_NOTVICT );
	act( AT_SKILL, "$n tries to mount you.", ch, NULL, victim, TO_VICT );
	learn_from_failure( ch, gsn_mount );
    }
    return;
}


void do_dismount( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;

    if ( (victim = ch->mount) == NULL )
    {
	send_to_char( "You're not mounted.\n\r", ch );
	return;	
    }

    WAIT_STATE( ch, skill_table[gsn_mount]->beats );
    if ( number_percent( ) < get_skill_percent(ch, gsn_mount)  )
    {
	act( AT_SKILL, "You dismount $N.", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n skillfully dismounts $N.", ch, NULL, victim, TO_NOTVICT );
	act( AT_SKILL, "$n dismounts you.  Whew!", ch, NULL, victim, TO_VICT );
	REMOVE_BIT( victim->act, ACT_MOUNTED );
	ch->mount = NULL;
	ch->position = POS_STANDING;
	learn_from_success( ch, gsn_mount );
    }
    else
    {
	act( AT_SKILL, "You fall off while dismounting $N.  Ouch!", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n falls off of $N while dismounting.", ch, NULL, victim, TO_NOTVICT );
	act( AT_SKILL, "$n falls off your back.", ch, NULL, victim, TO_VICT );
	learn_from_failure( ch, gsn_mount );
	REMOVE_BIT( victim->act, ACT_MOUNTED );
	ch->mount = NULL;
	ch->position = POS_SITTING;
	global_retcode = damage( ch, ch, 1, gsn_mount );
    }
    return;
}


/**************************************************************************/


/*
 * Check for parry.
 */
bool check_parry( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn )
{

    int chances;
    OBJ_DATA *wield;
    bool can_parry = FALSE;
    int reflexes = 0;
    int skill_cap;
    bool ranged_parry = FALSE;
    bool can_parry_ranged = FALSE;

    char ch_msg[MAX_STRING_LENGTH];
    char vict_msg[MAX_STRING_LENGTH];

    int selection;
    char *ch_sub, *vict_sub;

    if ( !IS_AWAKE(victim) )
    {
       return FALSE;
    }

    if ( IS_NPC(victim) && !IS_SET(victim->defenses, DFND_PARRY) )
      return FALSE;

    /* Validate the arguments sent to the function */
    if( type < 0 || type >= FWEAPON_MAX )
        return FALSE;

    if( sn < 0 || sn >= top_weapon )
        return FALSE;

    if( attack < 0 || attack >= weapons_table[sn]->top_weapon_msg ) 
        return FALSE;

    /* Lets see if the weapon can be parried first */
    if( type == FWEAPON_FLAMETHROWER || type == FWEAPON_FLECHETTE )
       return FALSE;

    /* find a weapon that can parry */
    wield = get_eq_char( victim, WEAR_WIELD );

    if( wield != NULL ) 
       can_parry = parryable_weapon( wield );
    
    if( !can_parry ) /* Try the offhand */
    {
        wield = get_eq_char( victim, WEAR_DUAL_WIELD );
        if( wield != NULL ) 
            can_parry = parryable_weapon( wield );
    }

    if( !can_parry ) /* Neither weapon can parry */
       return FALSE; 

    /* Are we doing a ranged parry? */
    ranged_parry = is_melee_weapon( type ) ? FALSE
                                           : TRUE;

    if ( IS_NPC(victim) )
        chances  = UMIN( 60, victim->top_level );
    else
        chances  = (int) (get_skill_percent(victim, gsn_parry) / 2);

    if(victim->subclass == SUBCLASS_BLADEMASTER)
    {
       chances += 25;
       skill_cap = 75;
       can_parry_ranged = TRUE;
    }
    else if( victim->subclass == SUBCLASS_SITH_HUNTER )
    {
       can_parry_ranged = TRUE;
       skill_cap = 75;
    }
    else    
       skill_cap = 50;

    reflexes   = check_reflexes( victim );
    if( reflexes > 0 ) 
        can_parry_ranged = TRUE;
    chances   += reflexes;
    skill_cap += reflexes;
    skill_cap  = URANGE( 50, skill_cap, 75 );
    chances    = URANGE( 10, chances, skill_cap );

    /* Can this character parry a ranged attack? */
    if( ranged_parry && !can_parry_ranged )
        return FALSE;

    if ( number_percent() > chances )
    {
      learn_from_failure( victim, gsn_parry );
      improve_reflexes( victim, FALSE );
      return FALSE;
    }
    if ( victim->move <= 100 )
    {
        if( !IS_NPC(victim) )
            act( AT_SKILL, "You're too tired to parry $n's attack!", ch, NULL, victim, TO_VICT    );
        return FALSE;
    }
    selection = number_range( 1, 5 );

    switch( selection )
    {
       default: 
       case 1: 
          ch_sub   = "You naturally parry $n's"; 
          vict_sub = "$N naturally parries your";
          break;
       case 2: 
          ch_sub   = "You casually parry $n's"; 
          vict_sub = "$N casually parries your"; 
          break;
       case 3: 
          ch_sub   = "You barely parry $n's"; 
          vict_sub = "$N barely parries your"; 
          break;
       case 4: 
          ch_sub   = "You skillfully parry $n's"; 
          vict_sub = "$N skillfully parries your"; 
          break;
       case 5: 
          ch_sub   = "You brush aside $n's"; 
          vict_sub = "$N brushes aside your"; 
          break;
    }
    
    sprintf( ch_msg, "%s %s.", ch_sub, weapons_table[sn]->attackmsg[attack] );
    sprintf( vict_msg, "%s %s.", vict_sub, weapons_table[sn]->attackmsg[attack] );
 
    if ( !IS_NPC(victim) && !IS_SET( victim->pcdata->flags, PCFLAG_GAG) )    
       act( AT_SKILL, ch_msg, ch, NULL, victim, TO_VICT    );
    if ( !IS_NPC(ch) && !IS_SET( ch->pcdata->flags, PCFLAG_GAG) ) 
       act( AT_SKILL, vict_msg, ch, NULL, victim, TO_CHAR    );
    
    learn_from_success( victim, gsn_parry );
    improve_reflexes( victim, TRUE );

    if (victim->subclass == SUBCLASS_BLADEMASTER )
       victim->move -= encumbrance( victim,  5 );
    else
       victim->move -= encumbrance( victim, 15 );
    if ( victim->move <= 0 )
       victim->move = 0;
    return TRUE;
}



/*
 * Check for dodge.
 */
bool check_dodge( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn )
{
    int chances;
    int reflexes = 0;
    char ch_msg[MAX_STRING_LENGTH];
    char vict_msg[MAX_STRING_LENGTH];
    int selection = 1;

    char *ch_sub, *vict_sub;

    if ( !IS_AWAKE(victim) )
	return FALSE;

    if ( IS_NPC(victim) && !IS_SET(victim->defenses, DFND_DODGE) )
      return FALSE;

    /* Validate the arguments sent to the function */
    if( type < 0 || type >= FWEAPON_MAX )
        return FALSE;

    if( sn < 0 || sn >= top_weapon )
        return FALSE;

    if( attack < 0 || attack >= weapons_table[sn]->top_weapon_msg )
        return FALSE;

    if ( IS_NPC(victim) )
	chances  = UMIN( 60, victim->top_level );
    else
        chances  = (int) (get_skill_percent(victim, gsn_dodge) / 2);

    if ( !IS_NPC(victim) && victim->pcdata->learned[gsn_dodge] < 1 )
	return FALSE;

    reflexes = check_reflexes( victim );
    chances += reflexes;
    chances  = URANGE ( 10 , chances , 50+reflexes );


    if ( number_percent() > chances )
    {
	learn_from_failure( victim, gsn_dodge );
        improve_reflexes( victim, FALSE );
        return FALSE;
    }

    if ( victim->move <= 100 && !IS_NPC(victim))
    {
       act( AT_SKILL, "You're too tired to dodge $n's attack!", ch, NULL, victim, TO_VICT    );
       return FALSE;
    }
    
    selection = number_range( 1, 8 );
    switch( selection )
    {
       default:
       case 1: 
           ch_sub   = "You dodge $n's"; 
           vict_sub = "$N dodges your"; 
           break;
       case 2: 
           ch_sub   = "You sidestep $n's"; 
           vict_sub = "$N sidesteps your"; 
           break;
       case 3: 
           ch_sub   = "You spin around $n's"; 
           vict_sub = "$N spins around your"; 
           break;
       case 4: 
           ch_sub   = "You hop over $n's"; 
           vict_sub = "$N hops over your"; 
           break;
       case 5: 
           ch_sub   = "You carefully dodge $n's"; 
           vict_sub = "$N carefully dodges your"; 
           break;
       case 6:
           ch_sub   = "You skillfully dodge $n's"; 
           vict_sub = "$N skillfully dodges your"; 
           break;
       case 7: 
           ch_sub   = "You barely dodge $n's"; 
           vict_sub = "$N barely dodges your"; 
           break;
       case 8: 
           ch_sub   = "You shift around $n's"; 
           vict_sub = "$N shifts around your"; 
           break;
    }
    sprintf( ch_msg, "%s %s.", ch_sub, weapons_table[sn]->attackmsg[attack] );
    sprintf( vict_msg, "%s %s.", vict_sub, weapons_table[sn]->attackmsg[attack] );

    if ( !IS_NPC(victim) && !IS_SET( victim->pcdata->flags, PCFLAG_GAG) )    
        act( AT_SKILL, ch_msg, ch, NULL, victim, TO_VICT    );
    
    if ( !IS_NPC(ch) && !IS_SET( ch->pcdata->flags, PCFLAG_GAG) ) 
        act( AT_SKILL, vict_msg, ch, NULL, victim, TO_CHAR    );

    learn_from_success( victim, gsn_dodge );
    improve_reflexes( victim, TRUE );

    victim->move -= encumbrance( victim, 20 );

    if ( victim->move <= 0 )
       victim->move = 0;
    return TRUE;
}


bool check_duck( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn )
{
    int chances;
    int reflexes = 0;

    char ch_msg[MAX_STRING_LENGTH];
    char vict_msg[MAX_STRING_LENGTH];
    char *ch_sub, *vict_sub;
    int selection;

    if ( !IS_AWAKE(victim) )
	return FALSE;

    if ( IS_NPC(victim) && !IS_SET(victim->defenses, DFND_DUCK) )
      return FALSE;

    if ( !IS_NPC(victim) && victim->pcdata->learned[gsn_duck] < 1 )
	return FALSE;

    /* Validate the arguments sent to the function */
    if( type < 0 || type >= FWEAPON_MAX )
        return FALSE;

    if( sn < 0 || sn >= top_weapon )
        return FALSE;

    if( attack < 0 || attack >= weapons_table[sn]->top_weapon_msg )
        return FALSE;

    if ( IS_NPC(victim) )
	chances  = UMIN( 60, victim->top_level );
    else
        chances  = (int) (get_skill_percent(victim, gsn_duck) / 2);

    reflexes = check_reflexes(victim);
    chances += reflexes;

    chances = URANGE ( 10 , chances , 50+reflexes );

    if ( number_percent() > chances )
    {
	learn_from_failure( victim, gsn_duck );
        improve_reflexes( victim, FALSE );
        return FALSE;
    }

    if ( victim->move <= 100 && !IS_NPC(victim))
    {
       act( AT_SKILL, "You're too tired to duck $n's attack!", ch, NULL, victim, TO_VICT    );
       return FALSE;
    }

    selection = number_range( 1, 2 );

    switch( selection )
    {
       default: 
       case 1: 
          ch_sub   = "You duck under $n's"; 
          vict_sub = "$N ducks under your"; 
          break;
       case 2: 
          ch_sub   = "You drop below $n's"; 
          vict_sub = "$N drops below your";
          break;
    }
    sprintf( ch_msg, "%s %s.", ch_sub, weapons_table[sn]->attackmsg[attack] );
    sprintf( vict_msg, "%s %s.", vict_sub,  weapons_table[sn]->attackmsg[attack] );

    if ( !IS_NPC(victim) && !IS_SET( victim->pcdata->flags, PCFLAG_GAG) )    
        act( AT_SKILL, ch_msg, ch, NULL, victim, TO_VICT    );
    
    if ( !IS_NPC(ch) && !IS_SET( ch->pcdata->flags, PCFLAG_GAG) ) 
        act( AT_SKILL, vict_msg, ch, NULL, victim, TO_CHAR    );

    learn_from_success( victim, gsn_duck );
    improve_reflexes( victim, TRUE );

    victim->move -= encumbrance( victim, 18 );

    if ( victim->move <= 0 )
       victim->move = 0;
    return TRUE;
}

/*
bool check_evade( CHAR_DATA *ch, CHAR_DATA *victim )
{

    if ( !IS_AWAKE(victim) )
      return FALSE;

    if ( IS_NPC(victim) )
      return FALSE;

    if ( GET_EVADE(victim) <1)
	return FALSE;

    if ( number_range( 1, 100 ) > UMIN (GET_EVADE(victim),15) )
    {
	return FALSE;
    }

    if ( !IS_NPC(victim) && !IS_SET( victim->pcdata->flags, PCFLAG_GAG) )
    act( AT_CYAN, "You evade $n's attack.", ch, NULL, victim, TO_VICT );

    if ( !IS_NPC(ch) && !IS_SET( ch->pcdata->flags, PCFLAG_GAG) )
    act( AT_CYAN, "$N evades your attack.", ch, NULL, victim, TO_CHAR);

    return TRUE;
}
*/

/* Old version
void do_poison_weapon( CHAR_DATA *ch, char *argument )
{
  OBJ_DATA *obj;
  OBJ_DATA *pobj;
  OBJ_DATA *wobj;
  char      arg [ MAX_INPUT_LENGTH ];
  int       percent;

  if ( !IS_NPC( ch )
  &&  ch->pcdata->learned[gsn_poison_weapon] <= 0  )
    {
    send_to_char( "What do you think you are, a hunter?!?\n\r", ch );
    return;
    }

  one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "What are you trying to poison?\n\r",    ch );
	return;
    }
    if ( ch->fighting )
    {
	send_to_char( "While you're fighting?  Nice try.\n\r", ch );
	return;
    }
    if ( ms_find_obj(ch) )
	return;

    if ( !( obj = get_obj_carry( ch, arg ) ) )
    {
	send_to_char( "You do not have that weapon.\n\r",      ch );
	return;
    }
    if ( obj->item_type != ITEM_WEAPON )
    {
	send_to_char( "That item is not a weapon.\n\r",        ch );
	return;
    }
    if ( IS_OBJ_STAT( obj, ITEM_POISONED ) )
    {
	send_to_char( "That weapon is already poisoned.\n\r",  ch );
	return;
    }
    for ( pobj = ch->first_carrying; pobj; pobj = pobj->next_content )
    {
	if ( pobj->pIndexData->vnum == OBJ_VNUM_BLACK_POWDER )
	break;
    }
    if ( !pobj )
    {
	send_to_char( "You do not have the black poison powder.\n\r", ch );
	return;
    }
    for ( wobj = ch->first_carrying; wobj; wobj = wobj->next_content )
    {
	if ( wobj->item_type == ITEM_DRINK_CON
	&& wobj->value[1]  >  0
	&& wobj->value[2]  == 0 )
	break;
    }
    if ( !wobj )
    {
	send_to_char( "You have no water to mix with the powder.\n\r", ch );
	return;
    }
    if ( !IS_NPC( ch )
    &&  ( ch->pcdata->condition[COND_DRUNK] > 0 ) ) 
    {
	send_to_char("Your hands aren't steady enough to properly mix the poison.\n\r", ch );
	return;
    }
    WAIT_STATE( ch, skill_table[gsn_poison_weapon]->beats );
  
    percent = (number_percent( ) - get_curr_lck(ch) - 14);

    separate_obj( pobj );
    separate_obj( wobj );
    if ( !IS_NPC( ch )
    && percent > ch->pcdata->learned[gsn_poison_weapon] )
    {
	set_char_color( AT_RED, ch );
	send_to_char( "You failed and spill some on yourself.  Ouch!\n\r", ch );
	set_char_color( AT_GREY, ch );
	damage( ch, ch, ch->skill_level[HUNTING_ABILITY] , gsn_poison_weapon );
	act(AT_RED, "$n spills the poison all over!", ch, NULL, NULL, TO_ROOM );
	extract_obj( pobj );
	extract_obj( wobj );
	learn_from_failure( ch, gsn_poison_weapon );
	return;
    }
    separate_obj( obj );
    act(AT_RED, "You mix $p in $P, creating a deadly poison!", ch, pobj, wobj, TO_CHAR );
    act(AT_RED, "$n mixes $p in $P, creating a deadly poison!",ch, pobj, wobj, TO_ROOM );
    act(AT_GREEN, "You pour the poison over $p, which glistens wickedly!",ch, obj, NULL, TO_CHAR  );
    act(AT_GREEN, "$n pours the poison over $p, which glistens wickedly!",ch, obj, NULL, TO_ROOM  );
    SET_BIT( obj->extra_flags, ITEM_POISONED );
    obj->cost *= ch->skill_level[HUNTING_ABILITY]/2;
    if( ch->subclass != SUBCLASS_STEALTH_HUNT )
       obj->timer = 10 + ch->skill_level[HUNTING_ABILITY] ;

    if ( IS_OBJ_STAT( obj, ITEM_BLESS ) )
    obj->timer *= 2;

    if ( IS_OBJ_STAT( obj, ITEM_MAGIC ) )
    obj->timer *= 2;

   act(AT_BLUE, "The remainder of the poison eats through $p.", ch, wobj, NULL, TO_CHAR );
   act(AT_BLUE, "The remainder of the poison eats through $p.", ch, wobj, NULL, TO_ROOM );
   extract_obj( pobj );
   extract_obj( wobj );
   learn_from_success( ch, gsn_poison_weapon );
   return;
}

*/

void do_poison_weapon( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *weapon;
    OBJ_DATA *poison;
    char      arg [ MAX_INPUT_LENGTH];
    int       percent;
    bool      poisonable_weapon = FALSE;
    bool      valid_poison      = FALSE;
    int       sn;
    int       drunk = 0;

    if( IS_NPC(ch) )
        return;
    if ( !knows_skill(ch, gsn_poison_weapon ) )
    {
        send_to_char( "You'll need a bit more skill with poison first.\n\r", ch );
        return;
    }
      
    argument = one_argument( argument, arg );

    if ( arg[0] == '\0' || argument[0] == '\0' )
    {
        send_to_char( "&w&rSyntax: poison_weapon <weapon> <poison>\n\r",    ch );
        return;
    }
    if ( ch->fighting )
    {
        send_to_char( "While you're fighting?  Nice try.\n\r", ch );
        return;
    }
    if ( ms_find_obj(ch) )
        return;

    if ( !( weapon = get_obj_carry( ch, arg ) ) )
    {
        send_to_char( "You do not have that weapon.\n\r",      ch );
        return;
    }
    if ( weapon->item_type != ITEM_WEAPON )
    {
        send_to_char( "That item is not a weapon.\n\r",        ch );
        return;
    }
    if ( IS_OBJ_STAT( weapon, ITEM_POISONED ) )
    {
        if( !weapon->first_content ) /* Correction for the old style of poisoning */
            REMOVE_BIT( weapon->extra_flags, ITEM_POISONED );
        else
        {
           send_to_char( "That weapon is already poisoned.\n\r",  ch );
           return;
        }
    }
    if( weapon->value[3] < 0 || weapon->value[3] >= top_weapon )
        poisonable_weapon = FALSE;
    else
    {
       if( IS_SET( weapons_table[weapon->value[3]]->flags, WEAPON_POISONABLE ) )
           poisonable_weapon = TRUE;
       else
           poisonable_weapon = FALSE;
    }
    
    if( !poisonable_weapon )
    {
        send_to_char( "How do you expect to poison that?\n\r", ch );
        return;
    }   

    poison = get_obj_carry( ch, argument );
    if( !poison )
    {
        send_to_char( "With what poison?\n\r", ch );
        return;
    }

    if( poison->item_type == ITEM_MEDICINE )
    {
        send_to_char( "You'll need to prepare the poison first.\n\r", ch );
        return;
    }
    if( poison->item_type != ITEM_POTION && poison->item_type != ITEM_SHOT  
    &&  poison->item_type != ITEM_ELIXIR )
    {
        send_to_char( "That isn't a valid poison.\n\r", ch );
        return;
    }
    drunk = ch->pcdata->condition[COND_DRUNK];
    if( drunk >= 40 )
    {
        send_to_char("You have absolutely no hand-eye coordination, better not even attempt it.\n\r", ch );
        return;
    }
    if( drunk >= 20 )
    {
        send_to_char("Your coordination is just good enough to tell that you'd only poison yourself, sober up first.\n\r", ch );
        return;
    }

    WAIT_STATE( ch, skill_table[gsn_poison_weapon]->beats );

    percent = (number_percent( ) - get_curr_lck(ch) - 14) + drunk;

    /* Check the skill percentage */
    separate_obj( poison );
    if ( percent > get_skill_percent(ch, gsn_poison_weapon) )
    {
        set_char_color( AT_RED, ch );
        send_to_char( "You failed and spill some on yourself.  Ouch!\n\r", ch );
        set_char_color( AT_GREY, ch );
        /* Change this to actual poisoning */
        damage( ch, ch, ch->skill_level[HUNTING_ABILITY] , gsn_poison_weapon );
        act(AT_RED, "$n spills the poison all over!", ch, NULL, NULL, TO_ROOM );
        extract_obj( poison );
        learn_from_failure( ch, gsn_poison_weapon );
        return;
    }
    separate_obj( weapon );
    act( AT_RED, "You carefully coat $p in $P and grin.", ch, weapon, poison, TO_CHAR );
    act( AT_RED, "$n carefully coats $p with $P, and smirks.", ch, weapon, poison, TO_ROOM );

    SET_BIT( weapon->extra_flags, ITEM_POISONED );
    obj_from_char( poison );
    obj_to_obj( poison, weapon );

    if( ch->subclass != SUBCLASS_STEALTH_HUNT )
    {
        act( AT_GREEN, "$p begins to erode through $P.", ch, poison, weapon, TO_ROOM );
        act( AT_GREEN, "$p begins to erode through $P.", ch, poison, weapon, TO_CHAR );
        damage_obj( weapon );
    }
    else
    {
        act( AT_GREEN, "$p glistens on the blade of $P.", ch, poison, weapon, TO_CHAR );
        act( AT_GREEN, "$p glistens on the blade of $P.", ch, poison, weapon, TO_ROOM );
    }
    learn_from_success( ch, gsn_poison_weapon );
    return;
}

void do_scribe( CHAR_DATA *ch, char *argument )
{
}

bool check_grip( CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *weapon )
{
    int chance;

    if ( !IS_AWAKE(victim) )
	return FALSE;

    if( IS_SET( weapon->extra_flags, ITEM_NOREMOVE ) )
       return FALSE;
    if ( IS_NPC(victim) && !IS_SET(victim->defenses, DFND_GRIP) )
       return FALSE;
    if ( IS_NPC(victim) )
	chance  = UMIN( 60, 2 * victim->top_level );
    else
        chance  = (int) (get_skill_percent(victim, gsn_grip) / 2);

    /* Consider luck as a factor */
    chance += (2 * (get_curr_lck(victim) - 13 ) );

    chance = URANGE( 10, chance, 85 );

    if ( number_percent( ) >= chance + victim->top_level - ch->top_level
     && !IS_SET(weapon->extra_flags, ITEM_NOREMOVE) )
    {
	learn_from_failure( victim, gsn_grip );
        return FALSE;
    }
    act( AT_SKILL, "You evade $n's attempt to disarm you.", ch, NULL, victim, TO_VICT    );
    act( AT_SKILL, "$N holds $S weapon strongly, and is not disarmed.", 
  	 ch, NULL, victim, TO_CHAR    );
    learn_from_success( victim, gsn_grip );
    return TRUE;
}

void do_circle( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    int percent;
    int sn, type;

    one_argument( argument, arg );

    if ( ch->mount )
    {
	send_to_char( "You can't circle while mounted.\n\r", ch );
	return;
    }
    if ( arg[0] == '\0' )
    {
	if( ( victim = who_fighting ( ch )) == NULL)
        {
           send_to_char( "Circle around whom?\n\r", ch );
           return;
        }
    }
    else if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "How can you sneak up on yourself?\n\r", ch );
	return;
    }

    if ( is_safe( ch, victim ) )
      return;
    if ( ( obj = get_eq_char( ch, WEAR_WIELD ) ) == NULL )
    {
        send_to_char( "You need to wield a stabbing weapon.\n\r", ch );
        return;
    }
    if( obj->value[3] >= 0 && obj->value[3] < top_weapon )
    {
       sn = obj->value[3];
       type = weapons_table[sn]->type;
    }
    else
    {
       sn = -1;
       type = 0;
    }
    if( type != FWEAPON_BLADE )
    {
       send_to_char( "You need to wield a stabbing weapon.\n\r", ch );
       return;
    }

    if ( victim->num_fighting < 2 && who_fighting(ch) == victim )
    {
    act( AT_PLAIN, "You can't circle around them without a distraction.",
	    ch, NULL, victim, TO_CHAR );
	return;
    }

    percent = number_percent( ) - (get_curr_lck(ch) - 13) 
	                        + (get_curr_lck(victim) - 13);
    
    WAIT_STATE( ch, skill_table[gsn_circle]->beats );
    if ( percent < get_skill_percent(ch, gsn_circle) )
    {
	learn_from_success( ch, gsn_circle );
	global_retcode = multi_hit( ch, victim, gsn_circle );
		
    }
    else
    {
	learn_from_failure( ch, gsn_circle );
	global_retcode = damage( ch, victim, 0, gsn_circle );
    }
    return;
}

/* Berserk and HitAll. -- Altrag */
void do_berserk( CHAR_DATA *ch, char *argument )
{
  sh_int percent;
  AFFECT_DATA af;
  
  if ( !ch->fighting )
  {
    send_to_char( "But you aren't fighting!\n\r", ch );
    return;
  }
  
  if ( IS_AFFECTED(ch, AFF_BERSERK) )
  {
    send_to_char( "Your rage is already at its peak!\n\r", ch );
    return;
  }
  
  percent = get_skill_percent(ch, gsn_berserk);
  WAIT_STATE(ch, skill_table[gsn_berserk]->beats);
  if ( !chance(ch, percent) )
  {
    send_to_char( "You couldn't build up enough rage.\n\r", ch);
    learn_from_failure(ch, gsn_berserk);
    return;
  }
  af.type = gsn_berserk;
  /* Hmmm.. 10-20 combat rounds at level 50.. good enough for most mobs,
     and if not they can always go berserk again.. shrug.. maybe even
     too high. -- Altrag */
  af.duration = number_range(ch->top_level/5, ch->top_level*2/5);
  /* Hmm.. you get stronger when yer really enraged.. mind over matter
     type thing.. */
  af.location = APPLY_STR;
  af.modifier = 5;
  af.bitvector = AFF_BERSERK;
  affect_to_char(ch, &af);
  send_to_char( "You start to lose control..\n\r", ch );
  learn_from_success(ch, gsn_berserk);
  return;
}

/* External from fight.c */
ch_ret one_hit	args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );

void do_hitall( CHAR_DATA *ch, char *argument )
{
  CHAR_DATA *vch;
  CHAR_DATA *vch_next;
  sh_int nvict = 0;
  sh_int nhit = 0;
  sh_int percent;
  
  if ( IS_SET(ch->in_room->room_flags, ROOM_SAFE) )
  {
    send_to_char( "You cannot do that here.\n\r", ch);
    return;
  }

  if ( !ch->in_room->first_person )
  {
    send_to_char( "There's no one here!\n\r", ch );
    return;
  }
  percent = get_skill_percent(ch, gsn_hitall);
  for ( vch = ch->in_room->first_person; vch; vch = vch_next )
  {
    vch_next = vch->next_in_room;
    
    if( !IS_NPC(ch) && !IS_NPC(vch) && !IS_SET( ch->act, PLR_AGGRESSIVE ) )
       continue;

    if ( is_same_group(ch, vch) || !is_legal_kill(ch, vch) 
      || !can_see(ch, vch) || is_safe(ch, vch) )
       continue;

    if ( ++nvict > ch->skill_level[COMBAT_ABILITY]  / 5 )
       break;
    if ( chance(ch, percent) )
    {
      nhit++;
      global_retcode = one_hit(ch, vch, TYPE_UNDEFINED);
    }
    /* Fireshield, etc. could kill ch too.. :>.. -- Altrag */
    if ( global_retcode == rCHAR_DIED || global_retcode == rBOTH_DIED
    ||   char_died(ch) )
      return;
  }
  if ( !nvict )
  {
    send_to_char( "There's no one here!\n\r", ch );
    return;
  }
  ch->move = UMAX(0, ch->move-nvict*3+nhit);
  if ( nhit )
    learn_from_success(ch, gsn_hitall);
  else
    learn_from_failure(ch, gsn_hitall);
  return;
}
    
  

bool check_illegal_psteal( CHAR_DATA *ch, CHAR_DATA *victim )
{
    return FALSE;
}

void do_scan( CHAR_DATA *ch, char *argument )
{
  ROOM_INDEX_DATA *was_in_room;
  ROOM_INDEX_DATA *to_room;
  EXIT_DATA *pexit;
  sh_int dir = -1;
  sh_int dist;
  sh_int max_dist = 5;

  if ( argument[0] == '\0' )
  {
    send_to_char( "Scan in a direction...\n\r", ch );
    return;
  }

  if ( ( dir = get_door( argument ) ) == -1 )
  {
    send_to_char( "Scan in WHAT direction?\n\r", ch );
    return;
  }

  was_in_room = ch->in_room;
  act( AT_GREY, "Scanning $t...", ch, dir_name[dir], NULL, TO_CHAR );
  act( AT_GREY, "$n scans $t.", ch, dir_name[dir], NULL, TO_ROOM );

  if ( number_percent() > get_skill_percent(ch, gsn_scan) )  
  {
    act( AT_GREY, "You stop scanning $t as your vision blurs.", ch,
	dir_name[dir], NULL, TO_CHAR );
    learn_from_failure( ch, gsn_scan );
    return;
  }

  
  if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
  {
    act( AT_GREY, "You can't see $t.", ch, dir_name[dir], NULL, TO_CHAR );
    return;
  }

  if ( ch->top_level < 50 ) max_dist--;
  if ( ch->top_level < 20 ) max_dist--;
  if ( ch->subclass == SUBCLASS_SNIPER )
	max_dist = 10;
  for ( dist = 1; dist <= max_dist; )
  {
    if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
    {
      if ( IS_SET( pexit->exit_info, EX_SECRET ) )
	act( AT_GREY, "Your view $t is blocked by a wall.", ch,
	  dir_name[dir], NULL, TO_CHAR );
       else
        act( AT_GREY, "Your view $t is blocked by a door.", ch, 
	  dir_name[dir], NULL, TO_CHAR );
      break;
    }
    
    to_room = NULL;
    if ( pexit->distance > 1 )
       to_room = generate_exit( ch->in_room , &pexit );
    
    if ( to_room == NULL )
       to_room = pexit->to_room;
    
    if ( room_is_private( ch, to_room )
	&& get_trust(ch) < LEVEL_GREATER )
    {
      act( AT_GREY, "Your view $t is blocked by a private room.", ch, 
	dir_name[dir], NULL, TO_CHAR );
      break;
    }
    char_from_room( ch );
    char_to_room( ch, to_room );    
    set_char_color( AT_RMNAME, ch );
    send_to_char( ch->in_room->name, ch );
    send_to_char( "\n\r", ch );
    show_list_to_char( ch->in_room->first_content, ch, FALSE, FALSE );
    show_char_to_char( ch->in_room->first_person, ch );

    switch( ch->in_room->sector_type )
    {
      default: dist++; break;
      case SECT_AIR:
	       if ( number_percent() < 80 ) dist++; break;
      case SECT_INSIDE:
      case SECT_FIELD:
      case SECT_UNDERGROUND:
	       dist++; break;
      case SECT_FOREST:
      case SECT_CITY:
      case SECT_DESERT:
      case SECT_HILLS:
	       dist += 2; break;
      case SECT_WATER_SWIM:
      case SECT_WATER_NOSWIM:
	       dist += 3; break;
      case SECT_MOUNTAIN:
      case SECT_UNDERWATER:
      case SECT_OCEANFLOOR:
      	       dist += 4; break;
    }

    if ( dist >= max_dist )
    {
      act( AT_GREY, "Your vision blurs with distance and you see no "
	"farther $t.", ch, dir_name[dir], NULL, TO_CHAR );
      break;
    }
    if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
    {
      act( AT_GREY, "Your view $t is blocked by a wall.", ch, 
	dir_name[dir], NULL, TO_CHAR );
      break;
    }
  }
  
  char_from_room( ch );
  char_to_room( ch, was_in_room );
  learn_from_success( ch, gsn_scan );

  return;
}
 
// Blackjack (instant stun) by Parnic
void do_blackjack( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    OBJ_DATA *obj;
    int chance;
    AFFECT_DATA af;
    bool fail;
    int sn, type;

    one_argument( argument, arg );

    if ( ch->mount )
    {
	send_to_char( "You can't get close enough while mounted.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
	send_to_char( "Blackjack whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "Dumbass....\n\r", ch);
    }

    if ( is_safe( ch, victim ) )
      return;
    if ( ( obj = get_eq_char( ch, WEAR_WIELD ) ) == NULL )
    {
       send_to_char( "You need to wield a blunt weapon.\n\r", ch );
       return;
    }
    if( obj->value[3] >= 0 && obj->value[3] < top_weapon )
    {
       sn = obj->value[3];
       type = weapons_table[sn]->type;
    }
    else
    {
       sn = -1;
       type = 0;
    }
    if( type != FWEAPON_BLUDGEON )
    {
       send_to_char( "You need to wield a blunt weapon.\n\r", ch );
       return;
    }


    if ( victim->fighting )
    {
	send_to_char( "You can't blackjack someone who is in combat.\n\r", ch );
	return;
    }

    if ( victim->position <= POS_STUNNED )
    {
        send_to_char("You can't blackjack someone who's already stunned.\n\r", ch);
	return;
    }

    if ( !IS_AFFECTED(ch, AFF_HIDE) )
    {
	send_to_char("You need to be hidden to blackjack someone.\n\r", ch);
	return;
    }


//situational awareness check added by Raijen, fixed by Arcturus

    if (! ( !IS_AFFECTED( victim, AFF_SIT_AWARE ) || !IS_AWAKE(victim) )  )
    {
	if ( number_percent() < 60 )
	{
		send_to_char( "Your opponent senses you approach and sidesteps your blow!\n\r",ch);
		learn_from_failure( ch, gsn_blackjack );
		global_retcode = damage( ch, victim, 0, gsn_blackjack );
		return;
	}
    }		

    WAIT_STATE( ch, skill_table[gsn_blackjack]->beats );
    fail = FALSE;

    chance = URANGE( 5, get_skill_percent(ch, gsn_blackjack) - get_curr_lck(victim), 95 );
    chance = ris_save(victim, chance, RIS_SLEEP );

    if( chance == 1000 )
       fail = TRUE;
    else
       fail = check_save( gsn_sleep, chance, ch, victim );

    if ( !fail && number_percent() < chance )
    {
	learn_from_success( ch, gsn_blackjack );

        act( AT_ACTION, "You have been knocked unconscious.", ch, NULL, victim, TO_VICT );
        act( AT_ACTION, "You knocked $N unconscious!", ch, NULL, victim, TO_CHAR );

        if ( !IS_AFFECTED( victim, AFF_SLEEP ) )
        {
            af.type      = gsn_sleep;
            af.location  = APPLY_AC;
            af.modifier  = 20;
            af.duration  = (ch->pcdata->learned[gsn_blackjack] / 10);
            af.bitvector = AFF_SLEEP;
            affect_to_char( victim, &af );
            update_pos( victim );
        }
	act( AT_ACTION, "$N crumples to the ground.", ch, NULL, victim, TO_NOTVICT );
    }
    else
    {
	learn_from_failure( ch, gsn_blackjack );
	send_to_char("You failed!\n\r", ch);
	global_retcode = damage( ch, victim, 0, gsn_blackjack );
    }
    return;
}

/* combat cure poison by Arcturus */
void do_flushpoison( CHAR_DATA *ch, char *argument )
{
    sh_int percent;
    OBJ_DATA *wobj;
    if ( ch->fighting )
    {
        send_to_char("You can't concentrate enough while you are fighting.\n\r", ch);
        return;
    }
        for ( wobj = ch->first_carrying; wobj; wobj = wobj->next_content )
    {
        if ( wobj->item_type == ITEM_DRINK_CON
        && wobj->value[1]  >  0
        && wobj->value[2]  == 0 )
        break;
    }
    if ( !wobj )
    {
        send_to_char( "With what water?\n\r", ch );
        return;
    }
    if ( is_affected( ch, gsn_poison ) )
    {   
        wobj->value[1] -= 1;
	percent = get_skill_percent(ch, gsn_flushpoison);
        percent = UMIN(75, percent);
        if( number_percent() >= percent )
        {
           send_to_char( "You fail to concentrate.", ch); 
           learn_from_failure( ch, gsn_flushpoison);
           return;
        }
        affect_strip( ch, gsn_poison );
	set_char_color( AT_MAGIC, ch);
	send_to_char( "You concentrate and flush the poison from your body.\n\r", ch );
	ch->mental_state = URANGE( -100, ch->mental_state, -10 );
        learn_from_success(ch, gsn_flushpoison);
	return;
    }
    else
    {
       send_to_char("You aren't poisoned.\n\r", ch);
       return;
    }
}
/* BINDING BY ARCTURUS */
void do_unbind(CHAR_DATA *ch, char *argument)
{
    char arg1 [MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    argument = one_argument( argument, arg1 );

    if(!IS_NPC(ch))
    {
       if(IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
       {
          send_to_char( "Not when your bound you aren't.\n\r", ch);
          return;
       }
    }

    if ( ch->mount )
    {
        send_to_char( "You can't do that while mounted.\n\r", ch );
        return;
    }
    if(ch->fighting)
    {
        send_to_char("You are a little occupied at the moment.\n\r", ch);
        return;
    }

    if ( arg1[0] == '\0')
    {

        send_to_char( "Unbind Who?\n\r", ch );
        return;
    }

    if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if ( victim == ch )
    {
        send_to_char( "How do you intend to do that?\n\r", ch );
        return;
    }
    if(IS_NPC(victim))
    {
       send_to_char("You can't unbind a mob.\n\r", ch);
       return;
    }
    else
    {
       if(IS_SET(victim->pcdata->flags, PCFLAG_BOUND))
       {
          REMOVE_BIT(victim->pcdata->flags, PCFLAG_BOUND);
          send_to_char("You carefully remove the bindings.\n\r", ch);
          act( AT_ACTION, "$n has removed your bindings!\n\r", ch, NULL, victim, TO_VICT    );
          act( AT_ACTION, "$n has removed $N's bindings.\n\r",  ch, NULL, victim, TO_NOTVICT );
          return;
       }
       send_to_char("They aren't bound.\n\r", ch);
       return;
    }
}

/* BINDING BY ARCTURUS */
void do_bind( CHAR_DATA *ch, char *argument )
{
    char logbuf  [MAX_STRING_LENGTH];
    char arg1 [MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int percent, bindchance;

    argument = one_argument( argument, arg1 );

    if(!IS_NPC(ch))
    {
       if(IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
       {
          send_to_char( "Nice try, your already bound.\n\r", ch);
          return;
       }
    }

    if ( ch->mount )
    {
        send_to_char( "You can't do that while mounted.\n\r", ch );
        return;
    }

    if ( arg1[0] == '\0')
    {

        send_to_char( "Bind whom?\n\r", ch );
        return;
    }

    if ( ( victim = get_char_room( ch, arg1  ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }
    if(ch->fighting)
    {
        send_to_char("You can't get away from the fight long enough.\n\r", ch);
        return;
    }

    if ( victim == ch )
    {
        send_to_char( "That's pointless.\n\r", ch );
        return;
    }
    if(IS_NPC(victim))
    {
       send_to_char("You can't bind a mob.\n\r", ch);
       return;
    }
    if(IS_SET(victim->pcdata->flags, PCFLAG_BOUND))
    {
       send_to_char("They already appear to be bound.\n\r", ch);
       return;
    }
    if(victim->fighting)
    {
       send_to_char("You can't get in close enough while they are fighting.\n\r", ch);
       return;
    }    
    percent  = number_percent( );
    bindchance =  get_skill_percent(ch, gsn_bind);
    bindchance *= .6;
    sprintf (logbuf, "%s binding %s (%d/%d)", ch->name, victim->name, percent, bindchance);
    log_string (logbuf);


    if ( victim->position <= POS_SLEEPING ) //sleeping/stunned bonus.
    {
       bindchance += 75;
       sprintf (logbuf, "Sleeping penalty  for %s", victim->name);
       log_string (logbuf);
    }
    if ( !can_see(victim, ch) )
    {
       bindchance += 50;
       sprintf (logbuf, "Invis penalty  for %s", victim->name);
       log_string (logbuf);
    }
    if (victim->perm_frc > 0)  //forceuser penalty (5 frc(forcechosen) == 15% bonus)
    {
       bindchance -= (victim->perm_frc * 3);
       sprintf (logbuf, "Forcer Bonus for %s -- %d frc (%d)", victim->name, victim->perm_frc, bindchance);
       log_string (logbuf);
    }

    sprintf (logbuf, "%s binding %s (%d/%d)", ch->name, victim->name, percent, bindchance);
    log_string (logbuf);
    WAIT_STATE( ch, PULSE_VIOLENCE);
    if ( percent > bindchance )
    {
        /*
         * Failure.
         */
        send_to_char( "Ahh shit....\n\r", ch );
        act( AT_ACTION, "$n tried to put you in binders!\n\r", ch, NULL, victim, TO_VICT    );
        act( AT_ACTION, "$n tried to bind $N.\n\r",  ch, NULL, victim, TO_NOTVICT );
        learn_from_failure(ch, gsn_bind);
        sprintf(logbuf, "%s failed binding %s", ch->name, victim->name);
        log_string(logbuf);
        return;
    }
    WAIT_STATE( victim, PULSE_VIOLENCE);
    SET_BIT(victim->pcdata->flags, PCFLAG_BOUND);
    sprintf(logbuf, "%s successfully bound %s", ch->name, victim->name);
    log_string(logbuf);
    learn_from_success(ch, gsn_bind);
    return;
}

void skill_use_xp( CHAR_DATA *ch, int sn )
{
   int xp, guild, level, cap;
   char buf[MAX_STRING_LENGTH];

   if( IS_NPC(ch) ) 
      return;

   if( !IS_VALID_SN( sn ) )
   {
      bug( "%d sent to skill_use_xp, invalid SN.", sn );
      return;
   }

   if( ignore_skill_xp( sn ) ) 
      return;

   level = skill_table[sn]->min_level;
   level = UMAX( 1, level );
   guild = skill_table[sn]->guild;
   if( guild == DIPLOMACY_ABILITY || guild == ESPIONAGE_ABILITY )
       level += 15;
   /* Give slightly more xp for people well beyond the level of the skill, 
    * but do not penalize people who are on the level.
    * - Lajos
    */
   cap = UMAX( 500, (exp_level(ch->skill_level[guild]+1) - exp_level(ch->skill_level[guild])) );
   xp = level*SKILL_MOD;
   xp = UMIN( xp, cap );
   xp = UMAX( xp, MIN_EXP_WORTH ); /* No more 0 xp gains */
   gain_exp( ch, xp, guild );
   return;
}

bool ignore_skill_xp( int sn )
{
   
   if( sn == gsn_dodge           || sn == gsn_duck           || sn == gsn_parry
   ||  sn == gsn_enhanced_damage || sn == gsn_second_attack  || sn == gsn_third_attack 
   ||  sn == gsn_fourth_attack   || sn == gsn_fifth_attack   || sn == gsn_speedload
   ||  sn == gsn_dual_wield      || sn == gsn_force_reflexes || sn == gsn_combat_reflexes )
       return TRUE;
   return FALSE;
}

/* do_trap: espionage skill that allows players to use traps to their advantage.
 * This is similar in a sense to using landmines, but traps offer greater flexibility, including
 * being able to be disarmed without significant problems.
 * 
 * Syntax: trap <object> <direction> *This is for tripwires and other direciton entry specific traps
 *         trap <object> <inobj>     *For trapping bags and such 
 *         trap <object>             *For everything else.
 * Current setup does not use substates and timers, but instead the far simpler wait states. Since setting
 * up a trap can be a complex process, perhaps the timers would be more useful. However, the timer is currently
 * relatively small and just complicates the command.
 * -Lajos
 */
void do_trap( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj, *target;
    char  buf[MAX_STRING_LENGTH];
    sh_int chance;
    char arg[MAX_INPUT_LENGTH];
    char argd[MAX_INPUT_LENGTH];
    OBJ_DATA *detonator;
    sh_int dir;
    EXIT_DATA       * pexit;
    bool target_room = TRUE;
    bool target_door = FALSE;

    argument = one_argument( argument, argd );
    argument = one_argument( argument, arg );

    if (!knows_skill(ch, gsn_traps ) )
    {
      ch_printf( ch, "You have no idea how to do that.\n\r" );
      return;
    }

    chance = get_skill_percent(ch, gsn_traps);

    obj = get_obj_carry( ch, argd );

    if ( !obj )
    {
       ch_printf( ch, "You are not carrying that item.\n\r" );
       return;
    }
    if( obj->item_type != ITEM_TRAP_KIT )
    {
       ch_printf( ch, "That isn't a trap kit.\n\r" );
       return;
    }

    if( obj->value[4] != TRAP_MECHANISM_TRIPWIRE ) /* We don't need to have a specific exit, but let them attach traps to doors */
    {
        target = get_obj_here( ch, arg ); 
        if( target != NULL )
        {
            separate_obj(target);
            if( target == obj || target->item_type == ITEM_TRAP )
            {
                send_to_char( "You can't trap a trap. Trap something else.\n\r", ch );
                return;
            }           
            target_room = FALSE;
        }
        else
        {
            dir = get_door(arg);
            if( dir != -1 )
            {
               target_room = FALSE; 
               target_door  = TRUE;
               if( dir == DIR_SOMEWHERE )
               {
                  send_to_char( "There isn't room for a trap there.\n\r", ch );
                  return;
               }
               if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
               {
                   send_to_char( "There isn't anything there to trap.\n\r", ch );
                   return;
               }
            }
        }
        if( number_percent() > chance )
        {
           send_to_char( "Careful now, you're going to hurt yourself.\n\r", ch );
           learn_from_failure( ch, gsn_traps );
           return;
        }
        separate_obj( obj );
        obj->item_type = ITEM_TRAP;
        obj->value[3]  = 0;
        if( obj->value[4] == TRAP_MECHANISM_HEAT )
            SET_BIT( obj->value[3], TRAP_EXAMINE ); /* Don't get too to these ones. */
        WAIT_STATE( ch, PULSE_VIOLENCE ); 
        if( target_room ) 
        {   
            SET_BIT( obj->value[3], TRAP_ROOM );
            SET_BIT( obj->value[3], TRAP_ENTER_ROOM );
            /* Exceptionally tempting to add TRAP_LEAVE_ROOM, but then this option would be probably the dumbest
             * trap to place; because it leaves you victim to your own trap.
             * -Lajos
             */
             obj_from_char( obj );
             obj_to_room( obj, ch->in_room );
             ch_printf( ch, "You successfully place the trap.\n\r" );
        }
        else if( target_door )
        {
           SET_BIT( obj->value[3], TRAP_ROOM );
           switch(dir)
           {
           default:
           case DIR_NORTH:      SET_BIT( obj->value[3], TRAP_N );  break;
           case DIR_EAST:       SET_BIT( obj->value[3], TRAP_E );  break;
           case DIR_SOUTH:      SET_BIT( obj->value[3], TRAP_S );  break;
           case DIR_WEST:       SET_BIT( obj->value[3], TRAP_W );  break;
           case DIR_UP:         SET_BIT( obj->value[3], TRAP_U );  break;
           case DIR_DOWN:       SET_BIT( obj->value[3], TRAP_D );  break;
           case DIR_NORTHEAST:  SET_BIT( obj->value[3], TRAP_NE ); break;
           case DIR_NORTHWEST:  SET_BIT( obj->value[3], TRAP_NW ); break;
           case DIR_SOUTHEAST:  SET_BIT( obj->value[3], TRAP_SE ); break;
           case DIR_SOUTHWEST:  SET_BIT( obj->value[3], TRAP_SW ); break;
           }
           /* Since these are not tripwires, we can pretty much assume they'll go off as soon as someone fucks with them
            * -Lajos
            */
           SET_BIT( obj->value[3], TRAP_PICK );
           SET_BIT( obj->value[3], TRAP_UNLOCK );
           SET_BIT( obj->value[3], TRAP_OPEN );
           SET_BIT( obj->value[3], TRAP_CLOSE );
           ch_printf( ch, "You successfully trap the %s exit.\n\r", dir_name[dir] );
           obj_from_char( obj );
           obj_to_room( obj, ch->in_room );     
        }
        else if( target != NULL )
        {
           SET_BIT( obj->value[3], TRAP_OBJ );
           SET_BIT( obj->value[3], TRAP_OPEN );
           SET_BIT( obj->value[3], TRAP_PUT );
           SET_BIT( obj->value[3], TRAP_CLOSE );
           SET_BIT( obj->value[3], TRAP_GET );
           obj_from_char( obj );
           obj_to_obj( obj, target );
           ch_printf(ch, "You successfully place your trap.\n\r" );
        }       
        learn_from_success( ch, gsn_traps );
        return;
    }
   
    /* Now we do need an exit */
   if ( ( dir = get_door( arg ) ) == -1 )
   {
     send_to_char( "Syntax: set_trap <trapkit> <direction>\n\r", ch );
     return;
   }
   if( dir == DIR_SOMEWHERE )
   {
     send_to_char( "There isn't room for a trap there.\n\r", ch );
     return;
   }

   if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
   {
     send_to_char( "There isn't anything there to trap.\n\r", ch );
     return;
   }
   if( number_percent() > chance )
   {
     send_to_char( "Careful now, you might hurt yourself.\n\r", ch );
     learn_from_failure( ch, gsn_traps );
     return;
   }
   separate_obj( obj );
   obj->item_type = ITEM_TRAP;
   obj->value[3] = 0;
   SET_BIT( obj->value[3], TRAP_ROOM );
   switch(dir)
   {
   default:
   case DIR_NORTH:      SET_BIT( obj->value[3], TRAP_N );  break;
   case DIR_EAST:       SET_BIT( obj->value[3], TRAP_E );  break;
   case DIR_SOUTH:      SET_BIT( obj->value[3], TRAP_S );  break;
   case DIR_WEST:       SET_BIT( obj->value[3], TRAP_W );  break;
   case DIR_UP:         SET_BIT( obj->value[3], TRAP_U );  break;
   case DIR_DOWN:       SET_BIT( obj->value[3], TRAP_D );  break;
   case DIR_NORTHEAST:  SET_BIT( obj->value[3], TRAP_NE ); break;
   case DIR_NORTHWEST:  SET_BIT( obj->value[3], TRAP_NW ); break;
   case DIR_SOUTHEAST:  SET_BIT( obj->value[3], TRAP_SE ); break;
   case DIR_SOUTHWEST:  SET_BIT( obj->value[3], TRAP_SW ); break;
   }
   WAIT_STATE( ch, PULSE_VIOLENCE ); 
   ch_printf( ch, "You successfully trap the %s exit.\n\r", dir_name[dir] );
   obj_from_char( obj );
   obj_to_room( obj, ch->in_room );
   learn_from_success( ch, gsn_traps );
   return;
}

/* Some generic skill handling macros added by Lajos */
int get_skill_percent( CHAR_DATA *ch, int sn )
{
    int percent;

    /* Check for a valid serial number */
    if( !IS_VALID_SN(sn) )
        return 0;

    /* NPCs get automatic mastery */
    if( IS_NPC(ch) )
        return 100;

    percent = ch->pcdata->learned[sn];

    if( ch->pcdata->item_skill[sn] >= 1 && percent < 100 )
        percent = 100;
    if( percent > 0 ) // apply item bonus
        percent = UMAX( 1, percent + ch->pcdata->item_bonus[sn] );
    if( skill_table[sn]->type == SKILL_WEAPON ) // weapons master bonus
    {
        if( get_skill_percent( ch, gsn_weapons_master) > 0 ) 
            percent += WEAPON_MASTER_BONUS;
    }
    return percent;
}

bool knows_skill( CHAR_DATA *ch, int sn )
{
    int percent = 0;

    /* Grab a skill percent */
    percent = get_skill_percent(ch, sn);

    if( percent > 0 )
        return TRUE;
    return FALSE;
}

