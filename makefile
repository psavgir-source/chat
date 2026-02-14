# Makefile для консольного чата (Windows + mingw-w64)
# Использование:
#   make          - сборка релиза (по умолчанию)
#   make debug    - сборка с отладочной информацией
#   make clean    - очистка артефактов
#   make rebuild  - полная пересборка

# Компилятор и флаги
CXX       := g++
CXXFLAGS  := -std=c++17 -Wall -Wextra -O2
LDFLAGS   := -lws2_32
DBGFLAGS  := -g -O0 -D_DEBUG

# Исходники и цели
SRCS      := server.cpp client.cpp
SERVER_EXE := server.exe
CLIENT_EXE := client.exe
OBJS      := $(SRCS:.cpp=.o)

# Цель по умолчанию
.PHONY: all debug clean rebuild
all: $(SERVER_EXE) $(CLIENT_EXE)

# Релизная сборка
$(SERVER_EXE): server.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

$(CLIENT_EXE): client.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

# Отладочная сборка
debug: CXXFLAGS += $(DBGFLAGS)
debug: clean all

# Очистка
clean:
	-del /Q $(SERVER_EXE) $(CLIENT_EXE) *.o 2>NUL || exit 0
	@echo Очистка завершена

# Пересборка
rebuild: clean all

# Утилиты (для совместимости с GNU Make)
ifeq ($(OS),Windows_NT)
  RM := del /Q 2>NUL || exit 0
else
  RM := rm -f
endif

# Отключаем встроенные правила
.SUFFIXES:
.SUFFIXES: .cpp .o

# Зависимости (автоматические)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@