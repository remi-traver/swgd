/* Medic.c developed by Arcturus for medical type skills. */

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

/* copied over to be grouped and slightly modified. - Arcturus */
void do_aid( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    if ( IS_NPC(ch) && IS_AFFECTED( ch, AFF_CHARM ) )
    {
        send_to_char( "You can't concentrate enough for that.\n\r", ch );
        return;
    }

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
        send_to_char( "Aid whom?\n\r", ch );
        return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if ( ch->mount )
    {
        send_to_char( "You can't do that while mounted.\n\r", ch );
        return;
    }

    if ( victim == ch )
    {
        send_to_char( "Aid yourself?\n\r", ch );
        return;
    }
    if(ch->position == POS_FIGHTING && ch->subclass != SUBCLASS_PARAMEDIC)
    {
       send_to_char("Hard enough to get close, much less help.\n\r", ch);
       return;
    }
    if ( victim->position > POS_STUNNED )
    {
        act( AT_PLAIN, "$N doesn't need your help.", ch, NULL, victim,
             TO_CHAR);
        return;
    }

    if ( victim->position == POS_MORTAL )
    {
        act( AT_PLAIN, "$N's condition is beyond your aiding ability.", ch,
             NULL, victim, TO_CHAR);
        return;
    }

    WAIT_STATE( ch, skill_table[gsn_aid]->beats );
    if ( !IS_NPC(ch) && number_percent() > get_skill_percent(ch, gsn_aid) )
    {
        send_to_char( "You fail.\n\r", ch );
        learn_from_failure( ch, gsn_aid );
        return;
    }
    shift_alignment( ch, gsn_aid );
    act( AT_SKILL, "You aid $N!",  ch, NULL, victim, TO_CHAR    );
    act( AT_SKILL, "$n aids $N!",  ch, NULL, victim, TO_NOTVICT );
    learn_from_success( ch, gsn_aid );
    WAIT_STATE( ch, PULSE_PER_SECOND ); 
    if ( victim->hit < 1 )
    {
        victim->hit = 1;
        victim->blood = victim->blood + 5;
        victim->blood = URANGE( 0, victim->blood , 100 );
    }
    affect_strip( victim, gsn_stun );
    update_pos( victim );
    act( AT_SKILL, "$n aids you!", ch, NULL, victim, TO_VICT    );
    WAIT_STATE( victim, PULSE_VIOLENCE );
    return;
}

/* Copied over to be grouped, and slightly modified- Arcturus */
void do_first_aid( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA   *medpac;
   CHAR_DATA  *victim;
   int         heal;
   char        buf[MAX_STRING_LENGTH];
   int         healm;
   int         percent;

   if(ch->position == POS_FIGHTING && ch->subclass != SUBCLASS_PARAMEDIC)
   {
      send_to_char("You aren't trained being quick in combat.\n\r", ch);
      return;
   }
   if ( argument[0] == '\0' )
      victim = ch;
   else
      victim = get_char_room( ch, argument );
   if ( !victim )
   {
       ch_printf( ch, "I don't see any %s here...\n\r" , argument );
       return;
   }

   if( IS_DROID( victim ) )
   {
      ch_printf( ch, "They don't seem to be needing of any medical attention.\n\r" );
      return;
   }

   if ( victim->position == POS_MORTAL )
   {
       act( AT_PLAIN, "$N's condition is beyond first aid.", ch,
            NULL, victim, TO_CHAR);
       return;
   }

   medpac = get_eq_char( ch, WEAR_HOLD );
   if ( !medpac || medpac->item_type != ITEM_MEDPAC )
   {
         send_to_char( "You need to be holding a medpac.\n\r",ch );
         return;
   }

   if ( medpac->value[0] <= 0 )
   {
         send_to_char( "Your medpac seems to be empty.\n\r",ch );
         return;
   }
	
   heal = medpac->value[1] * 10;
   heal *= ch->subclass == SUBCLASS_DOCTOR ? 1.5 : 1;
   percent = IS_NPC(ch) ? ch->top_level : get_skill_percent(ch, gsn_first_aid);
   percent += ch->subclass == SUBCLASS_DOCTOR ? 50 : 0;
   if( number_percent() > percent)
   {
       send_to_char("You can't seem to find the necessary bandages.\n\r", ch);
       WAIT_STATE(ch, PULSE_PER_SECOND);
       learn_from_failure(ch, gsn_first_aid);
       return;
   }

   if ( victim == ch )
   {
       ch_printf( ch, "You tend to your wounds.\n\r");
       sprintf( buf , "$n uses %s to help heal $s wounds." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_ROOM );
   }
   else
   {
       sprintf( buf , "You tend to $N's wounds." );
       act( AT_ACTION, buf, ch, NULL, victim, TO_CHAR );
       sprintf( buf , "$n uses %s to help heal $N's wounds." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );
       sprintf( buf , "$n uses %s to help heal your wounds." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_VICT );
   }

   --medpac->value[0];
   victim->hit += URANGE ( 0, heal , victim->max_hit - victim->hit );
   healm = heal * 2;
   victim->move += URANGE ( 0, healm , victim->max_move - victim->move );
   WAIT_STATE(ch, PULSE_VIOLENCE); /* so they don't heal in 1 round. */
   learn_from_success( ch , gsn_first_aid );
}

/* Arcturus' Inoculations */
void do_inoculate( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA   *inoculator;
   CHAR_DATA  *victim;
   char        buf[MAX_STRING_LENGTH];
   int         percent;
   int         chance;
   ch_ret      retcode;

   if(ch->position == POS_FIGHTING && ch->subclass != SUBCLASS_PARAMEDIC)
   {
      send_to_char("No way, they're moving too fast.\n\r", ch);
      return;
   }

   inoculator = get_eq_char( ch, WEAR_HOLD );
   if ( !inoculator || inoculator->item_type != ITEM_INOCULATOR )
   {
      send_to_char( "You need to be holding an inoculator.\n\r",ch );
      return;
   }

   if ( inoculator->value[1] == 0 && inoculator->value[3] == 0)
   {
      send_to_char( "Your inoculator cartridge seems to be empty.\n\r",ch );
      return;
   }

   if ( argument[0] == '\0' )
      victim = ch;
   else
      victim = get_char_room( ch, argument );
   if ( !victim )
   {
      ch_printf( ch, "I don't see any %s here...\n\r" , argument );
      return;
   }

   if ( victim == ch )
   {
       percent = IS_NPC(ch) ? ch->top_level : get_skill_percent(ch, gsn_inoculate);
       percent += ch->subclass == SUBCLASS_DOCTOR ? 50 : 0;
       if( number_percent() > percent)
       {
         send_to_char("You fail to find a proper vein.\n\r", ch);
         WAIT_STATE(ch, PULSE_PER_SECOND);
         learn_from_failure(ch, gsn_inoculate);
         return;
       }
       ch_printf( ch, "You shoot yourself in the arm.\n\r");
       sprintf( buf , "$n uses %s to inoculate $n arm." , inoculator->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_ROOM );
       --inoculator->value[0];
       retcode = rNONE;
       /* New and easier version
        * -Lajos
        */
       if( inoculator->value[1] > 0 && IS_VALID_MEDICINE( inoculator->value[1] ) )
          retcode = obj_cast_spell( inoculator->value[1] + TYPE_MEDICINE, inoculator->value[2], ch, victim, NULL );
       if( retcode != rVICT_DIED && inoculator->value[3] > 0 && IS_VALID_MEDICINE( inoculator->value[3] ) )
          retcode = obj_cast_spell( inoculator->value[3] + TYPE_MEDICINE, inoculator->value[4], ch, victim, NULL );

       WAIT_STATE(ch, PULSE_VIOLENCE); /* so they don't heal in 1 round, and hurt.*/
       for(percent = 1; percent < 5; percent++)
          inoculator->value[percent] = 0;
       if(inoculator->value[0] < 1)
          send_to_char("The valve no longer has enough pressure to compact.\n\r", ch);
       learn_from_success( ch , gsn_inoculate);
       return;
   }

   if( !IS_NPC(victim) )
   {  
      if ( victim->desc->connected != CON_PLAYING )
      {
         send_to_char("Please wait until they can properly respond.\n\r", ch );
         return;
      }
   }

   /* Perception Check */
   percent  = number_percent( );
   chance =  number_percent() + ( (IS_NPC(ch) ? 80 : get_skill_percent(ch, gsn_inoculate) )/2);
   /* 75% cap for just the skill bonus */
   chance =  UMIN( chance, 75 );

   /* Apply other possible bonuses */
   if ( IS_AWAKE(victim) ) // awareness bonus
   {
     if ( !can_see(victim, ch) )
        percent -= 50; // vision penalty
     if(IS_AFFECTED(victim, AFF_SIT_AWARE))
        percent += 50;
     if( who_fighting( victim ) != NULL )
        percent += 25;
   }
   else
      percent -= 50; // vision penalty
   percent += victim->perm_frc + ( get_curr_wis(victim) + get_curr_lck(victim)) / 2; // perception bonus

     
    if( chance < percent  ) /* Detected */
    {
        act( AT_ACTION, "$N catches you trying to inoculate them." , ch, NULL, victim, TO_CHAR );
        act( AT_ACTION, "$n just tried to inoculate you.", ch, NULL, victim, TO_VICT );
        act( AT_ACTION, "$n failed to inoculate $N.", ch, NULL, victim,  TO_NOTVICT );
        return;
    }

    percent = IS_NPC(ch) ? ch->top_level : get_skill_percent(ch, gsn_inoculate);
    percent += ch->subclass == SUBCLASS_DOCTOR ? 50 : 0;
    if( number_percent() > percent)
    {
      send_to_char("You fail to find a proper vein.\n\r", ch);
      WAIT_STATE(ch, PULSE_PER_SECOND);
      learn_from_failure(ch, gsn_inoculate);
      return;
    }

     sprintf( buf , "You slip your inoculator into $N's arm and compress the valve, releasing a dosage." );
     act( AT_ACTION, buf, ch, NULL, victim, TO_CHAR );
     sprintf( buf , "$n uses %s to inoculate $N." , inoculator->short_descr );
     act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );
     sprintf( buf , "$n sinks %s into your flesh, injecting a dosage of chemicals." , inoculator->short_descr );
     act( AT_ACTION, buf, ch, NULL, victim, TO_VICT );

     --inoculator->value[0];
     retcode = rNONE;
    /* New and easier version
     * -Lajos
     */
     if( inoculator->value[1] > 0 && IS_VALID_MEDICINE( inoculator->value[1] ) )
        retcode = obj_cast_spell( inoculator->value[1] + TYPE_MEDICINE, inoculator->value[2], ch, victim, NULL );
     if( retcode != rVICT_DIED && inoculator->value[3] > 0 && IS_VALID_MEDICINE( inoculator->value[3] ) )
        retcode = obj_cast_spell( inoculator->value[3] + TYPE_MEDICINE, inoculator->value[4], ch, victim, NULL );

     WAIT_STATE(ch, PULSE_VIOLENCE); /* so they don't heal in 1 round, and hurt.*/
     for(percent = 1; percent < 5; percent++)
        inoculator->value[percent] = 0;
     if(inoculator->value[0] < 1)
        send_to_char("The valve no longer has enough pressure to compact.\n\r", ch);
     learn_from_success( ch , gsn_inoculate);
     return;
}

/* Loading the Inoculator- Arcturus */
void do_loadinoculator( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *inoculator;
    OBJ_DATA *obj;
    bool checkammo = FALSE;
    bool old = FALSE;
    char arg[MAX_INPUT_LENGTH];
    char argd[MAX_INPUT_LENGTH];
    obj = NULL;

    argument = one_argument( argument, argd );
    argument = one_argument( argument, arg );

    if( argd[0] == '\0' ) // first argument
    {
        send_to_char( "&w&RSyntax: loadinoculator <shot>&w\n\r", ch );
        send_to_char( "&w&RSyntax: loadinoculator <inoculator> <shot>&w\n\r", ch );
        return;
    }
    /* The old style had the first argument as a shot, not the inoculator 
     * To maintain compatibility if they don't have a second argument run 
     * the old way, where the inoculator is held.
     */
    if ( arg[0] == '\0' ) 
    {
       old = TRUE;
       inoculator = get_eq_char(ch, WEAR_HOLD);
    }
    else
    {
       inoculator = get_obj_wear( ch, argd );
       old = FALSE;
    }
    if(!inoculator || inoculator->item_type != ITEM_INOCULATOR )
    {
       send_to_char("What inoculator are you trying to load up?\n\r", ch);
       return;
    }
    if(inoculator->value[0] < 1)
    {
       send_to_char("That inoculator is useless.\n\r", ch);
       return;
    }
    obj = old ? get_obj_carry( ch, argd) 
              : get_obj_carry( ch, arg);
    if ( obj == NULL )
    {
        send_to_char("&RYou do not have that item.&w\n\r", ch );
        return;
    }
    if(obj->item_type == ITEM_SHOT)
    {
      checkammo = TRUE;
      separate_obj( obj );
      inoculator->value[1] = obj->value[0];
      inoculator->value[2] = obj->value[1];
      inoculator->value[3] = obj->value[2];
      inoculator->value[4] = obj->value[3];
      obj_from_char( obj );
      extract_obj( obj );
   }
   if(checkammo)
   {
      send_to_char("You slip the shot within the valve and puncture the vial cleanly.\n\r", ch);
   }
   else
   {
      send_to_char("That wouldn't do at all.\n\r", ch);
   }
   return;
}

/* Concentrate Medicinal Strength-Arcturus */
void do_concentrate( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int level, chance;
    bool checktool, checkoven, checkboose;
    OBJ_DATA *obj; LIQUID_DATA *liquid;
    strcpy( arg , argument );

    switch( ch->substate )
    {
        default:

                if ( arg[0] == '\0' )
                {
                  send_to_char( "&RUsage: concentrate <obj>\n\r&w", ch);
                  return;
                }

                checktool = FALSE;
                checkoven = FALSE;
                if ( !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) )
                {
                   send_to_char( "&RYou should head to a workplace.\n\r", ch);
                   return;
                }

                for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
                {
                  if (obj->item_type == ITEM_TOOLKIT)
                    checktool = TRUE;
                  if (obj->item_type == ITEM_OVEN)
                    checkoven = TRUE;
                  if ( obj->item_type == ITEM_DRINK_CON && obj->value[1] > 1)
                  {
                     if ( (liquid = get_liq_index( obj->value[2] ) ) != NULL )
                     {
                        if( liquid->mod[COND_DRUNK] > 2 )
                           checkboose = TRUE;
                     }
                     else
                        bug("Invalid liquid type %d detected in %s's inventory.", obj->value[2], ch->name );
                  }
                }

                if ( !checktool )
                {
                   send_to_char( "&RA toolkit would be handy, you don't want to touch the chems.\n\r", ch);
                   return;
                }
                if ( !checkoven )
                {
                   send_to_char( "&RThermal expansion is a necessary step to the extraction process.\n\r", ch);
                   return;
                }
                if ( !checkboose )
                {
                   send_to_char( "&RAn extract requires some strong alcohol to remove the active chemical compounds.\n\r", ch);
                   return;
                }
                if ( ( obj = get_obj_carry( ch, argument ) ) == NULL )
                {
                   send_to_char("&RYou do not have that item.&w\n\r", ch );
                   return;
                }
                else if(obj->item_type != ITEM_MEDICINE )
                {
                   send_to_char("&RThat isn't a medicine.&w\n\r", ch);
                   return;
                }
                if(obj->value[5] == 1)
                {
                   send_to_char("&RIt's already been processed for its dosage.\n\r", ch);
                   return;
                }
                chance = IS_NPC(ch) ? ch->top_level
                         : get_skill_percent(ch, gsn_concentrate);
                if ( number_percent( ) < chance )
                {
                   send_to_char( "&GCarefully you arrange a crucible and filter within the oven, and begin the extraction process.\n\r", ch);
                   act( AT_PLAIN, "$n begins preparing something.", ch,
                        NULL, argument , TO_ROOM );
                   if(IS_IMMORTAL(ch))
                   add_timer( ch, TIMER_DO_FUN, 1, do_concentrate, 1 );
                   else if (ch->subclass == SUBCLASS_DOCTOR )
                   add_timer ( ch , TIMER_DO_FUN , 9 , do_concentrate , 1 );
                   else
                   add_timer ( ch , TIMER_DO_FUN , 10 , do_concentrate , 1 );
                   ch->dest_buf = str_dup(arg);
                   return;
                }
                send_to_char("&RYou don't feel so confident, and don't want to ruin it.\n\r", ch);
                return;
        case 1:
                if ( !ch->dest_buf )
                     return;
                strcpy(arg, ch->dest_buf);
                DISPOSE( ch->dest_buf);
                break;
        case SUB_TIMER_DO_ABORT:
                DISPOSE( ch->dest_buf );
                ch->substate = SUB_NONE;
                send_to_char("&RAlways interrupting your work.\n\r", ch);
                return;
    }
    ch->substate = SUB_NONE;

    level = IS_NPC(ch) ? ch->skill_level[MEDICAL_ABILITY]
          : get_skill_percent(ch, gsn_concentrate);
    checktool = FALSE;
    checkoven = FALSE;
    checkboose = FALSE;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
    {
       if (obj->item_type == ITEM_TOOLKIT)
          checktool = TRUE;
       if (obj->item_type == ITEM_OVEN)
          checkoven = TRUE;
       if ( obj->item_type == ITEM_DRINK_CON && obj->value[1] > 1 && checkboose == FALSE )
      {
         if ( (liquid = get_liq_index( obj->value[2] ) ) != NULL )
         {
            if( liquid->mod[COND_DRUNK] > 2 )
            obj->value[1]--;
            checkboose = TRUE;
         }
         else
             bug("Invalid liquid type %d detected in %s's inventory.", obj->value[2], ch->name );
      }
  
   }
   if ( ( obj = get_obj_carry( ch, arg ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      return;
   }
    chance = IS_NPC(ch) ? ch->top_level
                : (int) (get_skill_percent(ch, gsn_concentrate));
    level = chance;
    if(ch->subclass == SUBCLASS_DOCTOR)
    {
       level += 50;
       chance += 50;
    }
    if( knows_skill(ch, gsn_improved_concentration ) )
    {
       chance += 50;
    }
    if ( number_percent( ) > chance*2  || ( !checktool )
       || ( !checkoven )  )
    {
       send_to_char( "&RYou inspect your medicine concentration.\n\r", ch);
       send_to_char( "&RThere was a fatal mistake, and the medicine is useless.\n\r", ch);
       send_to_char( "&RIt is unsatisfactory, so you trash it.\n\r", ch);
       learn_from_failure( ch, gsn_concentrate);
       separate_obj(obj); 
       obj_from_char(obj);
       extract_obj(obj);
       return;
    }
    separate_obj( obj );
    obj->value[1] *= 2;
    obj->value[3] *= 2;
    obj->value[5] = 1;
    obj->cost = level + obj->value[1] + obj->value[3] + obj->cost;   
    send_to_char( "&GThe clarity and composition of your concentration is pure. It is a success.&w\n\r", ch);
    act( AT_PLAIN, "$n finishes concentrating the medicine.", ch,
         NULL, argument , TO_ROOM );
    learn_from_success( ch, gsn_concentrate);
}

/* Mix, By Arcturus */
void do_mix( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
    char buf[MAX_STRING_LENGTH];
    int level, chance;
    bool checktool, checkdrink, checkmed, checkoven;
    OBJ_DATA *obj, *med, *med2;
    OBJ_INDEX_DATA *pObjIndex;
    int vnum;
    argument = one_argument(argument, arg);
    strcpy(arg2, argument);

    switch( ch->substate )
    {
        default:

                if ( arg2[0] == '\0' )
                {
                  send_to_char( "&RUsage: Mix <obj> <obj>\n\r&w", ch);
                  return;
                }

                checktool = FALSE;
                checkmed = FALSE;
                checkoven = FALSE;
                checkdrink = FALSE;
                if ( !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) )
                {
                   send_to_char( "&RGet to your workstation.\n\r", ch);
                   return;
                }
                for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
                {
                  if (obj->item_type == ITEM_TOOLKIT)
                    checktool = TRUE;
                  if (obj->item_type == ITEM_OVEN)
                    checkoven = TRUE;
                  if ( obj->item_type == ITEM_DRINK_CON && obj->value[1] == 0)
                    checkdrink = TRUE;
                }

                if ( !checktool )
                {
                   send_to_char( "&RWhat, with just your hands? Get a toolkit.\n\r", ch);
                   return;
                }
                if ( ( med = get_obj_carry( ch, arg) ) == NULL )
                {
                   send_to_char("&RYou do not have that item.&w\n\r", ch );
                   return;
                }
                if(med->item_type == ITEM_MEDICINE)
                   checkmed = TRUE;
                else
                {
                   send_to_char("That isn't a medicine.\n\r", ch);
                   return;
                }
                if( med->value[5] != 0 )
                {
                   send_to_char("You can't mix concentrated medicines.\n\r", ch);
                   return;
                }
                if ( ( med2 = get_obj_carry( ch, arg2) ) == NULL )
                {
                   send_to_char("&RYou do not have that item.&w\n\r", ch );
                   return;
                }
                if(med2->item_type == ITEM_MEDICINE)
                   checkmed = TRUE;
                else
                {
                   send_to_char("That isn't a medicine.\n\r", ch);
                   return;
                }
                if(med2->value[5] != 0)
                {
                   send_to_char("That's a contraindication, don't mix that.\n\r", ch);
                   return;
                }
                if(med == med2)
                {
                   send_to_char("You can't mix the same object with itself.\n\r", ch);
                   return;
                }
                /* See if they are mixed already. */
                if(med->value[0] && med->value[2])
                {
                   send_to_char("The first medicine has already been mixed.\n\r", ch);
                   return;
                }
                if(med2->value[0] && med2->value[2])
                {
                   send_to_char("The second medicine has already been mixed.\n\r", ch);
                   return;
                }
                /* Make Sure that the medicines match up ok. */
                if(med->value[0] == 0)
                {
                    med->value[0] = med->value[2];
                    med->value[1] = med->value[3];
                }
                if(med2->value[0] == 0)
                {
                    med2->value[0] = med2->value[2];
                    med2->value[1] = med2->value[3];
                }
                /* Check to make sure it isn't two of the same type. */
                if( med->value[0] == med2->value[0] )
                {
                   send_to_char("You can't mix two medicines of the same type.\n\r", ch);
                   return;
                }                
                if ( !checkdrink )
                {
                   send_to_char( "&RYou need some empty vials to mix the medicines.\n\r", ch);
                   return;
                }
                if ( !checkoven )
                {
                   send_to_char( "&RHaven't we been over thermal expansion?\n\r", ch);
                   return;
                }
                chance = IS_NPC(ch) ? ch->top_level
                         : get_skill_percent(ch, gsn_mix);
                if ( number_percent( ) < chance )
                {
                   send_to_char( "&GYou heat your medicines and begin to carefully mix their soluble contents.\n\r", ch);
                   act( AT_PLAIN, "$n begins mixing something.", ch,
                        NULL, argument , TO_ROOM );
                   if(IS_IMMORTAL(ch))
                   add_timer( ch, TIMER_DO_FUN, 1, do_mix, 1 );
                   else if (ch->subclass == SUBCLASS_DOCTOR )
                   add_timer ( ch , TIMER_DO_FUN , 9 , do_mix , 1 );
                   else
                   add_timer ( ch , TIMER_DO_FUN , 10 , do_mix , 1 );
                   ch->dest_buf = str_dup(arg); 
                   ch->dest_buf_2 = str_dup(arg2);
                   return;
                }
                send_to_char("&RYou cannot figure out how to handle the medicine.\n\r", ch);
                return;
        case 1:
                if ( !ch->dest_buf )
                     return;
                if ( !ch->dest_buf_2 )
                     return;
                strcpy(arg, ch->dest_buf);
                DISPOSE( ch->dest_buf);
                strcpy(arg2, ch->dest_buf_2);
                DISPOSE( ch->dest_buf_2);
                break;

        case SUB_TIMER_DO_ABORT:
                DISPOSE( ch->dest_buf );
                ch->substate = SUB_NONE;
                send_to_char("&RThis is delicate work!\n\r", ch);
                return;
    }
    ch->substate = SUB_NONE;

    level = IS_NPC(ch) ? ch->skill_level[MEDICAL_ABILITY]
          : get_skill_percent(ch, gsn_mix);
    vnum = 10442;

    if ( ( pObjIndex = get_obj_index( vnum ) ) == NULL )
    {
         send_to_char( "&RThe item you are trying to create is missing from the database.\n\rPlease inform the administration.\n\r", ch);
         bug("NULL OBJ, MIX!\n\r");
         return;
    }
    checktool = FALSE;
    checkoven = FALSE;
    checkdrink = FALSE;
    checkmed = FALSE;
    if ( ( obj = get_obj_carry( ch, arg ) ) == NULL )
    {
       send_to_char("&RYou do not have that item.&w\n\r", ch );
       return;
    }
    if(obj->item_type != ITEM_MEDICINE)
    {
       send_to_char("That isn't a medicine. BUG OR LACK OF OBJ.\n\r", ch);
       return;
    }
    med = obj;
    checkmed = TRUE;
    if ( ( obj = get_obj_carry( ch, arg2 ) ) == NULL )
    {
       send_to_char("&RYou do not have that item.&w\n\r", ch );
       return;
    }
    if(obj->item_type != ITEM_MEDICINE)
    {
       send_to_char("That isn't a medicine. BUG OR LACK OF OBJ.\n\r", ch);
       return;
    }
    med2 = obj;
    checkmed = TRUE;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
    {
       if (obj->item_type == ITEM_TOOLKIT)
           checktool = TRUE;
       if (obj->item_type == ITEM_OVEN)
           checkoven = TRUE;
      if ( obj->item_type == ITEM_DRINK_CON && obj->value[1] == 0 && checkdrink == FALSE)
      {
           checkdrink = TRUE;
           separate_obj( obj );
           obj_from_char( obj );
           extract_obj( obj );
      }
    }

    chance = IS_NPC(ch) ? ch->top_level
                : (int) (get_skill_percent(ch, gsn_mix));
    level = chance;
    if(ch->subclass == SUBCLASS_DOCTOR)
    {
       level += 50;
       chance += 50;
    }
    if ( number_percent( ) > chance*2  || ( !checktool ) || (!checkmed)
       || ( !checkoven )  || ( !checkdrink ) )
    {
       send_to_char( "&RYou test a small quantity of your medicine.\n\r", ch);
       send_to_char( "&RThere appears to be unexpected side effects.\n\r", ch);
       send_to_char( "&RIt is unsatisfactory, so you trash it.\n\r", ch);
       learn_from_failure( ch, gsn_mix);
       separate_obj(med);
       obj_from_char(med);
       extract_obj(med);
       separate_obj(med2);
       obj_from_char(med2); 
       extract_obj(med2);
       return;
    }

    obj = create_object( pObjIndex, level );

    obj->item_type = ITEM_MEDICINE;
    SET_BIT( obj->wear_flags, ITEM_HOLD );
    SET_BIT( obj->wear_flags, ITEM_TAKE );
    obj->level = level;
    obj->weight = 1;
    STRFREE( obj->name );
    strcpy( buf, "mixture of " );
    strcat( buf, med->short_descr );
    strcat( buf, " and ");
    strcat( buf, med2->short_descr );
    obj->name = STRALLOC( stripclr( buf ) );
    STRFREE( obj->short_descr );
    obj->short_descr = STRALLOC( buf );
    STRFREE( obj->description );
    strcat( buf, " was left here." );
    obj->description = STRALLOC( buf );
    /* Mix Medicinal Values */
    obj->value[0] = med->value[0];
    obj->value[1] = med->value[1];
    obj->value[2] = med2->value[0];
    obj->value[3] = med2->value[1];
    obj->cost = level + obj->value[1] + obj->value[3] + 2000;
    obj = obj_to_char( obj, ch );
    /* Extract Old Objs */
    separate_obj(med);
    obj_from_char(med);
    extract_obj(med);
    separate_obj(med2);
    obj_from_char(med2);
    extract_obj(med2);
    send_to_char( "&GCarefully you blend the mixtures with a pipette, until they are of an equal consistency and concentration.&w\n\r", ch);
    act( AT_PLAIN, "$n finishes preparing a mixture.", ch,
         NULL, argument , TO_ROOM );
    learn_from_success( ch, gsn_mix);
}

void do_loremedicine(CHAR_DATA *ch, char *argument)
{
    OBJ_DATA *obj;
    int mixed = 0;
    int chance;
    if ( argument[0] == '\0' )
    {
      send_to_char( "What medical object would you like to lore?\n\r", ch );
      return;
    }

    if ( ( obj = get_obj_carry( ch, argument ) ) != NULL )
    {
        switch( obj->item_type )
        {
        default: send_to_char("That hasn't got anything to do with medicine.\n\r", ch );
                 return;
        case ITEM_MEDICINE:
        case ITEM_SHOT:
        case ITEM_INOCULATOR:
        case ITEM_ELIXIR:
        case ITEM_DART:
             break;
        }
        chance = IS_NPC(ch) ? ch->top_level
                : (int) (get_skill_percent(ch, gsn_loremedicine));
        if(ch->subclass == SUBCLASS_DOCTOR)
           chance += 50;
        if(number_percent( ) > chance )
        {
           send_to_char("You can't seem to identify it at all.\n\r", ch);
           learn_from_failure(ch, gsn_loremedicine);
           return;
        }
        set_char_color( AT_LBLUE, ch );
        ch_printf( ch,
        "Object '%s' is %s\n\rIts weight is %d, value is %d.\n\r",
        obj->name,
        aoran( item_type_name( obj ) ),
        obj->weight,
        obj->cost
        );
        switch(obj->item_type)
        {
        case ITEM_MEDICINE: 
        case ITEM_SHOT: 
        case ITEM_ELIXIR: 
        case ITEM_DART:
           /* The new and easier method.
            * -Lajos
            */
           if( obj->value[0] > 0 && IS_VALID_MEDICINE( obj->value[0] ) )
           {
              mixed++;
              ch_printf( ch, "It is %s with potency %d.\n\r", medicine_table[obj->value[0]]->name, obj->value[1] );
           }
           if( obj->value[2] > 0 && IS_VALID_MEDICINE( obj->value[2] ) )
           {
              mixed++;
              ch_printf( ch, "It is %s with potency %d.\n\r", medicine_table[obj->value[2]]->name, obj->value[3] );
           }
           if(mixed == 2)
           {
               send_to_char("It is a mixture of two medicines.\n\r", ch);
           }
           if(obj->value[5] != 0)
           {
               send_to_char("It is concentrated.\n\r", ch);
           }
           else
           {
               send_to_char("It is not concentrated.\n\r", ch);
           } 
           learn_from_success(ch, gsn_loremedicine);
           break;
        case ITEM_INOCULATOR: 
           if(obj->value[0] == 0)
           {
              send_to_char("This inoculator is worthless.\n\r", ch);
              learn_from_success(ch, gsn_loremedicine);
              return;
           }
           else
           {
              ch_printf(ch, "This inoculator has %d uses left on it.\n\r", obj->value[0]);
           }
          /* The new and easier method.
           * -Lajos
           */
           if( obj->value[1] > 0 && IS_VALID_MEDICINE( obj->value[2] ) )
           {
             mixed++;
             ch_printf( ch, "It is %s of potency %d.\n\r", medicine_table[obj->value[1]]->name, obj->value[2] );
           }
           if( obj->value[3] > 0 && IS_VALID_MEDICINE( obj->value[4] ) )
           {
             mixed++;
             ch_printf( ch, "It is %s of potency %d.\n\r", medicine_table[obj->value[3]]->name, obj->value[4] );
           }
           if(mixed == 2)
              send_to_char("It has a combination of two medicines.\n\r", ch);
           learn_from_success(ch, gsn_loremedicine);
           break;
        }
        return;        
    }
    send_to_char("You do not possess that item.\n\r", ch);
    return;
}


void do_revive( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int percent;
    OBJ_DATA *defibulator;

    if ( IS_NPC(ch) && IS_AFFECTED( ch, AFF_CHARM ) )
    {
        send_to_char( "You can't concentrate enough for that.\n\r", ch );
        return;
    }
    if ( ch->mount )
    {
        send_to_char( "You can't do that while mounted.\n\r", ch );
        return;
    }

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
        send_to_char( "Revive whom?\n\r", ch );
        return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }

    if ( victim == ch )
    {
        send_to_char( "Wouldn't it be nice if you could pull that one off?\n\r", ch );
        return;
    }

    if(ch->position == POS_FIGHTING && ch->subclass != SUBCLASS_PARAMEDIC)
    {
       send_to_char("Hard enough to get close, much less help.\n\r", ch);
       return;
    }

    if ( victim->position > POS_MORTAL )
    {
        act( AT_PLAIN, "$N doesn't need to be revived.", ch, NULL, victim,
             TO_CHAR);
        return;
    }

   defibulator = get_eq_char( ch, WEAR_HOLD );
   if ( !defibulator || defibulator->item_type != ITEM_DEFIBULATOR)
   {
         send_to_char( "You need to be holding a defibulator.\n\r",ch );
         return;
   }

   if ( defibulator->value[0] <= 0 )
   {
         send_to_char( "Your defibulator lacks charge.\n\r",ch );
         return;
   }

   defibulator->value[0]--;
   
    WAIT_STATE( ch, PULSE_PER_SECOND );
    act( AT_SKILL, "You charge up $p and place it on $N's chest.", ch, defibulator, victim, TO_CHAR );
    act( AT_SKILL, "$n charges up $p and places it on $N's chest.", ch, defibulator, victim, TO_NOTVICT );

    percent = number_percent();

    WAIT_STATE( ch, PULSE_PER_SECOND );
    if ( !IS_NPC(ch) && percent > (get_skill_percent(ch, gsn_revive) / 2) )
    {
        act( AT_SKILL, "$N's body tenses up, but fails to revive from the shock of $p.", ch, defibulator, victim, TO_CHAR );
        act( AT_SKILL, "$N's body tenses up, but fails to revive from the shock of $p.", ch, defibulator, victim, TO_NOTVICT );
        learn_from_failure( ch, gsn_revive );
        return;
    }

    shift_alignment( ch, gsn_revive );
    victim->hit = 1;
    victim->blood = victim->blood + 5;
    victim->blood = URANGE( 0, victim->blood , 100 );
    affect_strip( ch, gsn_stun );
    affect_strip( ch, gsn_sleep );
    update_pos( victim );

    act( AT_SKILL, "$N's body tenses up, and revives from the shock of $p.",  ch, defibulator, victim, TO_CHAR    );
    act( AT_SKILL, "$N's body tenses up, and revives from the shock of $p.",  ch, defibulator, victim, TO_NOTVICT );
    act( AT_SKILL, "You awaken to a sharp pain in your chest.", ch, defibulator, victim, TO_VICT );

    WAIT_STATE( victim, PULSE_VIOLENCE );

    learn_from_success( ch, gsn_revive );
    return;
}

ch_ret medicine_cure_blindness( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    SKILLTYPE *skill = get_skilltype(sn);

    if( !victim )
        return rSPELL_FAILED;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) )
    {
        immune_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    if ( !is_affected( victim, gsn_blindness ) )
    {
        failed_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    affect_strip( victim, gsn_blindness );
    successful_casting( skill, ch, victim, NULL );
    return rNONE;
}

ch_ret medicine_cure_poison( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    SKILLTYPE *skill = get_skilltype(sn);

    if( !victim )
        return rSPELL_FAILED;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) )
    {
        immune_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    if ( !is_affected( victim, gsn_poison ) )
    {
        failed_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    affect_strip( victim, gsn_poison );
    better_mental_state( victim, 20 );
    successful_casting( skill, ch, victim, NULL );
    return rNONE;
}

ch_ret medicine_revitalize( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    SKILLTYPE *skill = get_skilltype(sn);

    if( !victim )
        return rSPELL_FAILED;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) )
    {
        immune_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    affect_strip( victim, gsn_weaken );
    affect_strip( victim, gsn_stun );
    affect_strip( victim, gsn_sleep );
    better_mental_state( victim, level/5 );
    update_pos( victim );
    successful_casting( skill, ch, victim, NULL );
    return rNONE;
}

ch_ret medicine_adrenaline( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    SKILLTYPE *skill = get_skilltype(sn);

    if( !victim )
        return rSPELL_FAILED;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) )
    {
        immune_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }
    affect_strip( victim, gsn_stun );
    affect_strip( victim, gsn_sleep );
    worsen_mental_state( victim, level/5 );
    /* Even if this part fails, which it shouldn't if it gets to this point,
     * we want a success message, because the drug already did its main intention.
     * So we can ignore the retcode. 
     * -Lajos
     */
    spell_affectchar( sn, level, ch, victim );
    update_pos( victim );
    successful_casting( skill, ch, victim, NULL );
    return rNONE;
}

ch_ret medicine_dryout( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    int cnt;
    SKILLTYPE *skill = get_skilltype(sn);
    AFFECT_DATA *paf, *paf_next;
    AFFECT_DATA *spec_paf, *spec_paf_next;

    int stripped_sn;

    SKILLTYPE *stripped = NULL;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) )
    {
        immune_casting( skill, ch, victim, NULL );
        return rSPELL_FAILED;
    }

    if( skill->saves && (ch != victim || skill->type != SKILL_MEDICINE ) )
    {
        if( check_save( sn, level, ch, victim ) )
        {
           failed_casting( skill, ch, victim, NULL );
           return rSPELL_FAILED;
        }
    }
    cnt = 0;
    for ( paf = victim->first_affect; paf; paf = paf_next )
    {
        paf_next = paf->next;
        stripped_sn = paf->type;
        stripped = get_skilltype(paf->type);
        if( stripped == NULL )
            continue;
        if( stripped->type != SKILL_MEDICINE )
           continue;
        cnt++;
    
        if ( paf->type > 0 && stripped && stripped->msg_off )
        {
           set_char_color( AT_WEAROFF, victim );
           send_to_char( stripped->msg_off, victim );
           send_to_char( "\n\r", victim );
        }
        for( spec_paf = victim->first_affect; spec_paf; spec_paf = spec_paf_next )
        {
           spec_paf_next = spec_paf->next;

           if( spec_paf->type == paf->type )
           {
              if( spec_paf == paf )
                 continue;
              if( spec_paf == paf_next )
                 paf_next = paf_next->next;
              affect_remove( victim, spec_paf );
           }
        }
        affect_remove( victim, paf );
    }
    if( cnt > 0 )
    {
       SET_BIT(victim->affected_by, race_table[victim->race]->affected);
       SET_BIT(victim->susceptible, race_table[victim->race]->suscept);
       SET_BIT(victim->immune, race_table[victim->race]->immune);
       SET_BIT(victim->resistant, race_table[victim->race]->resist );
    }
    if( !IS_NPC(victim) )
       victim->pcdata->condition[COND_DRUNK] = 0;
    update_pos( victim );
    successful_casting( skill, ch, victim, NULL );
    return rNONE;
}

ch_ret medicine_sleep( int sn, int level, CHAR_DATA *ch, void *vo )
{
    CHAR_DATA *victim = (CHAR_DATA *) vo;
    SKILLTYPE *skill = get_skilltype(sn);
    ch_ret retcode;
    AFFECT_DATA af;

    if( !victim )
        return rSPELL_FAILED;
    retcode = rNONE;

    if ( IS_SET( victim->immune, RIS_NONMAGIC ) || IS_SET( victim->immune, RIS_SLEEP) )
    {
        immune_casting( skill, ch, victim, NULL );
        if ( ch != victim && !victim->fighting )
           retcode = multi_hit( victim, ch, TYPE_UNDEFINED );
        if( retcode == rNONE )
            return rSPELL_FAILED;
        return retcode;
    }
    if( skill->saves && ch != victim )
    {
        if( check_save( sn, level, ch, victim ) )
        {
           failed_casting( skill, ch, victim, NULL );
           if ( ch != victim && !victim->fighting )
              retcode = multi_hit( victim, ch, TYPE_UNDEFINED );
           if( retcode == rNONE )
              return rSPELL_FAILED;
           return retcode;
        }
    }
    af.type      = gsn_sleep;
    af.duration  = level*5;
    af.location  = APPLY_NONE;
    af.modifier  = 0;
    af.bitvector = AFF_SLEEP;
    affect_join( victim, &af );

    /* Added by Narn at the request of Dominus. */
    if ( !IS_NPC( victim ) )
    {
        sprintf( log_buf, "%s has inflicted sleep on %s.", ch->name, victim->name );
        log_string_plus( log_buf, LOG_NORMAL, ch->top_level );
        to_channel( log_buf, CHANNEL_MONITOR, "Monitor", UMAX( LEVEL_IMMORTAL, ch->top_level ) );
    }
    successful_casting( skill, ch, victim, NULL );
    update_pos( victim );
    return rNONE;
}

