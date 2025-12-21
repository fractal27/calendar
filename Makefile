
PREFIX ?= ~/.local
LIBS   :=`pkgconf --libs ncurses` -lm
TARGET := calendar
SOURCES:= main.c calendar.c
HEADERS:= 		 calendar.h config.h

all: ${TARGET} test


${TARGET}: ${SOURCES} ${HEADERS}
	${CC} -fsanitize=address -fPIC -O2 -o ${TARGET} ${SOURCES} ${LIBS}

install:${TARGET}
	install ${TARGET} ${PREFIX}/bin
	
clean:
	rm -f ${TARGET}

# TO IMPLEMENT
#
# test: ${TARGET_TEST}
# 	./target_test -d 14 -v

.PHONY: clean all
