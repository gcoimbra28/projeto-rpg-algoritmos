CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Isrc
PKG_CONFIG ?= pkg-config
BUILD ?= build

ifeq ($(OS),Windows_NT)
EXT = .exe
RAYLIB_PADRAO = -lraylib -lopengl32 -lgdi32 -lwinmm
else
RAYLIB_PADRAO = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

RAYLIB_CFLAGS ?= $(shell $(PKG_CONFIG) --cflags raylib 2>$(NULO))
RAYLIB_LIBS ?= $(or $(shell $(PKG_CONFIG) --libs raylib 2>$(NULO)),$(RAYLIB_PADRAO))

EXEC ?= rpg$(EXT)
TESTES = $(BUILD)/testes$(EXT)
TESTE_INTERFACE = $(BUILD)/teste-interface$(EXT)
MOTOR = $(wildcard src/batalha/*.c src/campanha/*.c src/classesPerson/*.c \
                 src/combatente/*.c src/estruturas/*.c src/historico/*.c \
                 src/inimigos/*.c src/personagens/*.c src/savegame/*.c)
OBJ_MOTOR = $(patsubst %.c,$(BUILD)/%.o,$(MOTOR))
OBJ_APP = $(BUILD)/src/main.o $(BUILD)/src/interface/interface.o
OBJ_TESTES = $(BUILD)/tests/testes.o

ifeq ($(SHELL),cmd.exe)
NULO = NUL
CRIAR_PASTA = if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
RODAR_TESTES = "$(subst /,\,$(TESTES))"
RODAR_INTERFACE = "$(subst /,\,$(TESTE_INTERFACE))"
LIMPAR = if exist "build" rmdir /S /Q "build"
LIMPAR_EXEC = if exist "rpg$(EXT)" del /Q "rpg$(EXT)"
else
NULO = /dev/null
CRIAR_PASTA = mkdir -p $(dir $@)
RODAR_TESTES = ./$(TESTES)
RODAR_INTERFACE = ./$(TESTE_INTERFACE)
LIMPAR = rm -rf -- build
LIMPAR_EXEC = rm -f -- rpg$(EXT)
endif

.PHONY: all test test-interface clean debug memcheck
all: $(EXEC)

$(EXEC): $(OBJ_MOTOR) $(OBJ_APP)
	$(CC) $(LDFLAGS) $^ $(RAYLIB_LIBS) $(LDLIBS) -o $@

$(TESTES): $(OBJ_MOTOR) $(OBJ_TESTES)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(TESTE_INTERFACE): $(OBJ_MOTOR) $(BUILD)/tests/teste_interface.o
	$(CC) $(LDFLAGS) $^ $(RAYLIB_LIBS) $(LDLIBS) -o $@

$(BUILD)/src/interface/interface.o $(BUILD)/tests/teste_interface.o: CPPFLAGS += $(RAYLIB_CFLAGS)

$(BUILD)/%.o: %.c
	@$(CRIAR_PASTA)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

test: $(TESTES)
	$(RODAR_TESTES)

test-interface: $(TESTE_INTERFACE)
	$(RODAR_INTERFACE)

debug:
	$(MAKE) BUILD=build/debug EXEC=build/debug/rpg$(EXT) CFLAGS="$(CFLAGS) -O0 -g3" all

memcheck:
	$(MAKE) BUILD=build/sanitizers CFLAGS="$(CFLAGS) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined" LDFLAGS="$(LDFLAGS) -fsanitize=address,undefined" test

clean:
	$(LIMPAR)
	$(LIMPAR_EXEC)

-include $(OBJ_MOTOR:.o=.d) $(OBJ_APP:.o=.d) $(OBJ_TESTES:.o=.d) $(BUILD)/tests/teste_interface.d
