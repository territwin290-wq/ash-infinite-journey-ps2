EE_BIN = quantum-angel-boot.elf
EE_OBJS = standalone.o ../src/quantum_boot.o
EE_LIBS = -ldebug

all: $(EE_BIN)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
