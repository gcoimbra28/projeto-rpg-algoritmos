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
OBJ_VISUAL = $(patsubst %.c,$(BUILD)/%.o,$(filter-out src/interface/interface.c,$(wildcard src/interface/*.c)))
OBJ_APP = $(BUILD)/src/main.o $(BUILD)/src/interface/interface.o $(OBJ_VISUAL)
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

.PHONY: web all test test-interface clean debug memcheck
all: $(EXEC)

$(EXEC): $(OBJ_MOTOR) $(OBJ_APP)
	$(CC) $(LDFLAGS) $^ $(RAYLIB_LIBS) $(LDLIBS) -o $@

$(TESTES): $(OBJ_MOTOR) $(OBJ_TESTES)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(TESTE_INTERFACE): $(OBJ_MOTOR) $(OBJ_VISUAL) $(BUILD)/tests/teste_interface.o
	$(CC) $(LDFLAGS) $^ $(RAYLIB_LIBS) $(LDLIBS) -o $@

$(OBJ_VISUAL) $(BUILD)/src/interface/interface.o $(BUILD)/tests/teste_interface.o: CPPFLAGS += $(RAYLIB_CFLAGS)
# O shader do cenário é um texto longo (mais de 4095 letras).
$(BUILD)/src/interface/cenario.o: CFLAGS += -Wno-overlength-strings

$(BUILD)/%.o: %.c
	@$(CRIAR_PASTA)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# Testes e versao web ficam so na maquina de quem desenvolve (ver .gitignore).
ifneq ($(wildcard tests/testes.c),)
test: $(TESTES)
	$(RODAR_TESTES)

test-interface: $(TESTE_INTERFACE)
	$(RODAR_INTERFACE)

memcheck:
	$(MAKE) BUILD=build/sanitizers CFLAGS="$(CFLAGS) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined" LDFLAGS="$(LDFLAGS) -fsanitize=address,undefined" test
endif

debug:
	$(MAKE) BUILD=build/debug EXEC=build/debug/rpg$(EXT) CFLAGS="$(CFLAGS) -O0 -g3" all

clean:
	$(LIMPAR)
	$(LIMPAR_EXEC)

ifneq ($(wildcard web/shell.html),)
# Versão para o navegador: precisa do Emscripten e da Raylib compilada para web.
EMCC ?= emcc
RAYLIB_WEB ?= ../libs/raylib-6.2_webassembly
web:
	$(EMCC) src/main.c $(wildcard src/interface/*.c) $(MOTOR) -o web/index.html -Os -Wall -Wextra -std=gnu11 -DPLATFORM_WEB -Isrc \
	-I$(RAYLIB_WEB)/include -s USE_GLFW=3 -s ALLOW_MEMORY_GROWTH=1 -s STACK_SIZE=1048576 -s FORCE_FILESYSTEM=1 \
	-lidbfs.js --preload-file assets --shell-file web/shell.html $(RAYLIB_WEB)/lib/libraylib.web.a
endif

-include $(OBJ_MOTOR:.o=.d) $(OBJ_APP:.o=.d) $(OBJ_TESTES:.o=.d) $(BUILD)/tests/teste_interface.d
