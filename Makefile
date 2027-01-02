SHELL = /bin/sh
CXX := g++ -std=c++11
SRC_DIR := src
COMMON_DIR := common
OBJ_DIR := obj
BIN_DIR := bin
INC_DIR := .

EXE := $(BIN_DIR)/biketrail

# Procura todos os .cpp em src/ e em common/
SRC := $(wildcard $(SRC_DIR)/*.cpp) $(wildcard $(COMMON_DIR)/*.cpp)
OBJ := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(notdir $(SRC)))

# Permite ao make encontrar os .cpp tanto em src/ como em common/
vpath %.cpp $(SRC_DIR) $(COMMON_DIR)

# Flags para gerar ficheiros .d automaticamente (-MMD -MP) e incluir headers
CXXFLAGS += -Wall -I$(INC_DIR) -I$(SRC_DIR) -I$(COMMON_DIR) -I/usr/include/imgui -I/usr/include/imgui/backends -MMD -MP

SYSTEM_UNAME := $(shell uname -s)
ifeq ($(SYSTEM_UNAME),Linux)
	LDLIBS := -limgui -lstb -lm -lGLU -lGL -lGLEW -lglfw -lassimp
endif
ifeq ($(SYSTEM_UNAME),Darwin)
	LDLIBS := -lm -framework OpenGL -L/opt/local/lib/ -lglm -lGLEW -lglfw -lassimp
endif

.PHONY: all clean run

all: $(EXE)

$(EXE): $(OBJ) | $(BIN_DIR)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OBJ_DIR)/%.o: %.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN_DIR) $(OBJ_DIR):
	mkdir -p $@

run: all
	./$(EXE)

clean:
	@$(RM) -rv $(BIN_DIR)/* $(OBJ_DIR)/*

-include $(OBJ:.o=.d)