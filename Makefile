EE_BIN = ash-infinite-journey.elf
EE_OBJS = src/main.o src/opening_video.o
EE_LIBS = -lpad -ldebug -ldraw -lgraph -ldma -lpacket -lmpeg -laudsrv

all: $(EE_BIN)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
