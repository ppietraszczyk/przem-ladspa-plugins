
INSTALL_PLUGINS_DIR	=	/usr/lib64/ladspa/

CC	= g++
CFLAGS	= -I. -O3 -Wall -fomit-frame-pointer -fstrength-reduce -funroll-loops -ffast-math -c -fPIC -DPIC
LDFLAGS	= -shared -Wl,-Bsymbolic -lc -lm -lrt

MODULES = $(wildcard *.C)

all: $(MODULES:%.C=%.so)

przem-change-tones.o: przem-change-tones.h

%.o: %.C ladspa.h
	$(CC) $(CFLAGS) $< -o $@

%.so: %.o
	$(CC) -o $@ $< $(LDFLAGS) `pkg-config --cflags --libs soundtouch`

#install: all
#	-mkdir -p          $(INSTALL_PLUGINS_DIR)
#	cp *.so            $(INSTALL_PLUGINS_DIR)

clean:
	-rm -f *.so *.o *~

.PHONY: all install clean
