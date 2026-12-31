# ==============================================================================
# Mi Pomodoro - Makefile multiplataforma (Linux + Windows via MinGW)
# Genera ejecutables portables de un solo archivo (assets embebidos).
# ==============================================================================

APP_NAME        := pomodoro
CXX             := g++
WIN_CXX         := x86_64-w64-mingw32-g++
WIN_CC          := x86_64-w64-mingw32-gcc
WIN_AR          := x86_64-w64-mingw32-ar
PYTHON          := python3

CXXFLAGS        := -std=c++17 -O2 -Wall -Wextra -Isrc -Ibuild
LINUX_LIBS      := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
WIN_LIBS        := -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -static

SRC_DIR         := src
BUILD_DIR       := build
DIST_DIR        := dist
RAYLIB_SRC      ?= /home/hack/raylib/src
RAYLIB_WIN_DIR  ?= third_party/raylib-win

ASSET_FILES     := assets/alarma.mp3 assets/font_regular.ttf assets/font_bold.ttf assets/font_mono.ttf
EMBED_HPP       := $(BUILD_DIR)/embedded_assets.hpp
EMBED_CPP       := $(BUILD_DIR)/embedded_assets.cpp

SRCS            := $(wildcard $(SRC_DIR)/*.cpp)
LINUX_OBJS      := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/linux/%.o,$(SRCS)) $(BUILD_DIR)/linux/embedded_assets.o
WIN_OBJS        := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/windows/%.o,$(SRCS)) $(BUILD_DIR)/windows/embedded_assets.o

LINUX_BIN       := $(BUILD_DIR)/$(APP_NAME)
WIN_BIN         := $(BUILD_DIR)/$(APP_NAME).exe

RAYLIB_WIN_LIB  := $(RAYLIB_WIN_DIR)/lib/libraylib.a
RAYLIB_WIN_C    := rcore rshapes rtextures rtext rmodels raudio rglfw

.PHONY: all linux windows raylib-win dist run clean help

all: linux

$(EMBED_CPP) $(EMBED_HPP): $(ASSET_FILES) tools/embed_assets.py
	$(PYTHON) tools/embed_assets.py .

linux: $(LINUX_BIN)

$(LINUX_BIN): $(LINUX_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(LINUX_OBJS) -o $@ $(LINUX_LIBS)
	@echo "✓ Compilado Linux portable: $@"

$(BUILD_DIR)/linux/%.o: $(SRC_DIR)/%.cpp $(EMBED_HPP) | $(BUILD_DIR)/linux
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/linux/embedded_assets.o: $(EMBED_CPP) $(EMBED_HPP) | $(BUILD_DIR)/linux
	$(CXX) -std=c++17 -O2 -Ibuild -c $< -o $@

$(BUILD_DIR)/linux:
	@mkdir -p $@

# Compila Raylib estático para Windows (x86_64-w64-mingw32) desde $(RAYLIB_SRC)
raylib-win: $(RAYLIB_WIN_LIB)

$(RAYLIB_WIN_LIB):
	@if [ ! -d "$(RAYLIB_SRC)" ]; then \
		echo "Error: no se encontró RAYLIB_SRC=$(RAYLIB_SRC)."; \
		echo "Define RAYLIB_WIN_DIR=/ruta/a/raylib-win64-mingw o RAYLIB_SRC=/ruta/a/raylib/src"; \
		exit 1; \
	fi
	@echo "Compilando Raylib para Windows (MinGW)..."
	@mkdir -p $(RAYLIB_WIN_DIR)/obj $(RAYLIB_WIN_DIR)/lib $(RAYLIB_WIN_DIR)/include
	@mods="$(RAYLIB_WIN_C)"; \
	if [ -f "$(RAYLIB_SRC)/utils.c" ]; then mods="$$mods utils"; fi; \
	objs=""; \
	for mod in $$mods; do \
		echo "  CC  $$mod.c"; \
		$(WIN_CC) -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 \
			-I$(RAYLIB_SRC) -I$(RAYLIB_SRC)/external/glfw/include \
			-c $(RAYLIB_SRC)/$$mod.c -o $(RAYLIB_WIN_DIR)/obj/$$mod.o || exit 1; \
		objs="$$objs $(RAYLIB_WIN_DIR)/obj/$$mod.o"; \
	done; \
	$(WIN_AR) rcs $@ $$objs
	cp $(RAYLIB_SRC)/raylib.h $(RAYLIB_SRC)/raymath.h $(RAYLIB_SRC)/rlgl.h $(RAYLIB_WIN_DIR)/include/
	@echo "✓ Raylib Windows listo en $(RAYLIB_WIN_DIR)"

windows: $(RAYLIB_WIN_LIB) $(WIN_BIN)

$(WIN_BIN): $(WIN_OBJS) $(RAYLIB_WIN_LIB)
	@mkdir -p $(BUILD_DIR)
	$(WIN_CXX) $(WIN_OBJS) -o $@ -L$(RAYLIB_WIN_DIR)/lib $(WIN_LIBS)
	@echo "✓ Compilado Windows portable: $@"

$(BUILD_DIR)/windows/%.o: $(SRC_DIR)/%.cpp $(EMBED_HPP) $(RAYLIB_WIN_LIB) | $(BUILD_DIR)/windows
	$(WIN_CXX) $(CXXFLAGS) -I$(RAYLIB_WIN_DIR)/include -c $< -o $@

$(BUILD_DIR)/windows/embedded_assets.o: $(EMBED_CPP) $(EMBED_HPP) | $(BUILD_DIR)/windows
	$(WIN_CXX) -std=c++17 -O2 -Ibuild -c $< -o $@

$(BUILD_DIR)/windows:
	@mkdir -p $@

dist: linux windows
	@rm -rf $(DIST_DIR)
	@mkdir -p $(DIST_DIR)
	cp $(LINUX_BIN) $(DIST_DIR)/$(APP_NAME)-linux
	cp $(WIN_BIN) $(DIST_DIR)/$(APP_NAME).exe
	@echo "✓ Ejecutables portables generados en $(DIST_DIR)/"
	@ls -lh $(DIST_DIR)/

run: linux
	./$(LINUX_BIN)

clean:
	rm -rf $(BUILD_DIR) $(DIST_DIR)
	@echo "✓ Limpieza completada"

help:
	@echo "Objetivos disponibles:"
	@echo "  make / make linux    Compila binario portable de Linux (build/pomodoro)"
	@echo "  make windows         Compila ejecutable portable de Windows (build/pomodoro.exe)"
	@echo "  make dist            Genera dist/pomodoro.exe y dist/pomodoro-linux"
	@echo "  make run             Compila y ejecuta la versión de Linux"
	@echo "  make clean           Elimina build/ y dist/"
