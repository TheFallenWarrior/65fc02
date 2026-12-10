# 65FC02
# by TheFallenWarrior
# Licensed under the MIT license

CC65 = cl65
LD65 = ld65
CFLAGS65 = -Os -c -t nes --create-dep $(@:.o=.d)
LDFLAGS65 = -m $(@:.nes=.map)
NESEMU = nes

SRC_DIR = src
BLD_DIR = build
SOURCES = $(wildcard $(SRC_DIR)/*.c)

PLT_DIR_NES = platform/nes
OBJ_DIR_NES = $(BLD_DIR)/nes/obj
BIN_DIR_NES = $(BLD_DIR)/nes/bin

TARGET_NES = $(BIN_DIR_NES)/65FC02.nes

SOURCES_NES  = $(wildcard $(PLT_DIR_NES)/*.c)
ASSEMBLY_NES = $(wildcard $(PLT_DIR_NES)/*.s)
OBJECTS_NES  = \
	$(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR_NES)/%.o, $(SOURCES)) \
	$(patsubst $(PLT_DIR_NES)/%.c, $(OBJ_DIR_NES)/%.o, $(SOURCES_NES)) \
	$(patsubst $(PLT_DIR_NES)/%.s, $(OBJ_DIR_NES)/%.o, $(ASSEMBLY_NES))

.PHONY: all
all: $(TARGET_NES)

$(TARGET_NES): $(OBJECTS_NES) | $(BIN_DIR_NES)
	$(LD65) $(LDFLAGS65) -C $(PLT_DIR_NES)/nes.cfg -o $@ $(OBJECTS_NES) nes.lib

$(OBJ_DIR_NES)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR_NES)
	$(CC65) $(CFLAGS65) -o $@ $<

$(OBJ_DIR_NES)/%.o: $(PLT_DIR_NES)/%.c | $(OBJ_DIR_NES)
	$(CC65) $(CFLAGS65) -I$(SRC_DIR)/ -o $@ $<

$(OBJ_DIR_NES)/%.o: $(PLT_DIR_NES)/%.s | $(OBJ_DIR_NES)
	$(CC65) $(CFLAGS65) -o $@ $<

$(BIN_DIR_NES):
	mkdir -p $(BIN_DIR_NES)

$(OBJ_DIR_NES):
	mkdir -p $(OBJ_DIR_NES)

-include $(OBJECTS_NES:.o=.d)

.PHONY: run
run: $(TARGET_NES)
	$(NESEMU) $<

# Estimate free ROM space with https://github.com/TheFallenWarrior/fcinfo
.PHONY: free
free: $(TARGET_NES)
	fcinfo -s $<

.PHONY: clean
clean:
	rm -rf $(BLD_DIR)