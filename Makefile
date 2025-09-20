
LIBS=`pkgconf --libs ncurses` -lm

calendar: main.c calendar.c calendar.h config.h
	$(CC) -O2 -o calendar main.c calendar.c $(LIBS)


#test: test.c
# $(CC) -O2 -o test test.c $(LIBS)
