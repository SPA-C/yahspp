CFLAGS=		-O3 -Wall -fno-strict-aliasing -g
CPPFLAGS= -fsanitize=address -fno-omit-frame-pointer -Wno-format-security
INCLUDES=
OBJS=
PROG=		yahspp
PROG_EXTRA=
LIBS=#-lm -lz

.PHONY: all extra clean depend test
.SUFFIXES:.c .o

.cpp.o:
		$(CXX) -c $(CFLAGS) $(CPPFLAGS) $(INCLUDES) $< -o $@

all: $(PROG)

debug: $(PROG)
debug: CFLAGS += -DDEBUG

yahspp: telo.cpp yahspp.cpp
		$(CXX) $(CFLAGS) $(CPPFLAGS) telo.cpp yahspp.cpp -o $@

clean:
		rm -fr *.o a.out $(PROG) $(PROG_EXTRA)
