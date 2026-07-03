CC      = gcc
PROF    = 
NOCRYPT =
#Uncomment the next line if you want request support
#DBUGFLG = -DREQUESTS
C_FLAGS = -g -g3 -Wall $(PROF) $(NOCRYPT) $(DBUGFLG)
L_FLAGS = $(PROF)

O_FILES = act_comm.o act_info.o act_move.o act_obj.o act_wiz.o boards.o \
	  build.o clans.o comm.o comments.o const.o db.o fight.o \
	  handler.o hashstr.o id.o interp.o magic.o makeobjs.o \
	  misc.o mud_comm.o mud_prog.o player.o requests.o \
	  reset.o save.o shops.o skills.o special.o tables.o track.o update.o \
	  space.o bounty.o dragon.o engineering.o combat.o \
	  smuggling.o leadership.o diplomacy.o \
	  honour.o medic.o starmap.o liquids.o webwho.o makehelp.o random.o

C_FILES = act_comm.c act_info.c act_move.c act_obj.c act_wiz.c boards.c \
	  build.c clans.c comm.c comments.c const.c db.c fight.c \
	  handler.c hashstr.c id.c interp.c magic.c makeobjs.c \
	  misc.c mud_comm.c mud_prog.c player.c requests.c \
	  reset.c save.c shops.c skills.c special.c tables.c track.c update.c \
	  space.c bounty.c dragon.c engineering.c combat.c \
	  smuggling.c leadership.c diplomacy.c \
	  honour.c medic.c starmap.c liquids.c webwho.c makehelp.c random.c

H_FILES = mud.h bet.h alias.h liquids.h

all:
#	co $(H_FILES)
	make swreality
#	rm -f $(H_FILES)

swreality: $(O_FILES)
	rm -f swreality
	$(CC) $(L_FLAGS) -o swreality $(O_FILES) -lm  -lcrypt
	chmod 771 swreality
	chmod 660 $(O_FILES)

.c.o: mud.h
	$(CC) -c $(C_FLAGS) $<

clean:
	rm -f $(O_FILES)
