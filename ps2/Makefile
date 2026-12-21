# Pizza Delivery PS2 - basado en la estructura del Makefile de slendytubbies-ps2 (MIT)
# Requiere variables PS2SDK y GSKIT (ver ../build_ps2.sh)
EE_BIN  = build/PIZZA.ELF
EE_OBJS = build/ps2_main.o build/pz_world.o build/pz_grid.o build/pz_player.o build/pz_text.o build/pz_solids.o build/story.o build/enemy.o build/story_c.o build/assets.o
EE_INCS = -Isrc -Igenerated -I$(GSKIT)/include
EE_CFLAGS  = -std=gnu99 -O2 -fno-math-errno -fno-trapping-math -ffunction-sections -fdata-sections -Wextra
EE_LDFLAGS = -L$(GSKIT)/lib -Wl,--gc-sections -Wl,-Map,build/PIZZA.map
EE_LIBS = -lgskit -ldmakit -lpad -laudsrv -lpatches -lm

all: $(EE_BIN)

build/pz_world.o: EE_CFLAGS += -O3 -ffast-math
build/ps2_main.o: EE_CFLAGS += -O3

build/%.o: src/%.c src/*.h Makefile
	mkdir -p build
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@


# C++ (solo historia y enemigo): sin excepciones, sin RTTI, sin STL ni 'new' -> no hace falta libstdc++
EE_CXXFLAGS_PZ = -std=gnu++11 -O2 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffunction-sections -fdata-sections -Wextra
build/%.o: src/%.cpp src/*.h Makefile
	mkdir -p build
	$(or $(EE_CXX),$(subst gcc,g++,$(EE_CC))) $(EE_CXXFLAGS_PZ) $(EE_INCS) -c $< -o $@

# Embebe los drivers IOP (pad, audio) dentro del ELF, igual que el repo de referencia.
# Cuando existan, aqui se añaden tambien generated/*.bin (mundo convertido desde Unity).
build/assets.S: generated/level1_world.bin generated/level1_grid.bin
	mkdir -p build
	printf '.section .rodata\n.balign 128\n.global world_start, world_end\nworld_start:\n.incbin "generated/level1_world.bin"\nworld_end:\n' > $@
	printf '.balign 128\n.global grid_start, grid_end\ngrid_start:\n.incbin "generated/level1_grid.bin"\ngrid_end:\n' >> $@
	printf '.balign 64\n.global sio2_start,sio2_end\nsio2_start:\n.incbin "$(PS2SDK)/iop/irx/freesio2.irx"\nsio2_end:\n' >> $@
	printf '.balign 64\n.global pad_start,pad_end\npad_start:\n.incbin "$(PS2SDK)/iop/irx/freepad.irx"\npad_end:\n' >> $@
	printf '.balign 64\n.global audsrv_start,audsrv_end\naudsrv_start:\n.incbin "$(PS2SDK)/iop/irx/audsrv.irx"\naudsrv_end:\n' >> $@

build/assets.o: build/assets.S
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@

clean:
	rm -rf build

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
