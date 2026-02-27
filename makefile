# Компилятор и флаги
CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra
LDFLAGS = -lws2_32 -pthread

# Имена исполняемых файлов
SERVER = server.exe
CLIENT = client.exe

# Исходные файлы
SERVER_SRC = server.cpp
CLIENT_SRC = client.cpp

# Объектные файлы (опционально)
SERVER_OBJ = server.o
CLIENT_OBJ = client.o

# Цель по умолчанию
all: $(SERVER) $(CLIENT)

# Сборка сервера
$(SERVER): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

# Альтернативный вариант с объектными файлами
# $(SERVER): $(SERVER_OBJ)
# 	$(CXX) $(SERVER_OBJ) -o $@ $(LDFLAGS)
# 
# $(SERVER_OBJ): $(SERVER_SRC)
# 	$(CXX) $(CXXFLAGS) -c $< -o $@

# Сборка клиента
$(CLIENT): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

# Альтернативный вариант с объектными файлами
# $(CLIENT): $(CLIENT_OBJ)
# 	$(CXX) $(CLIENT_OBJ) -o $@ $(LDFLAGS)
# 
# $(CLIENT_OBJ): $(CLIENT_SRC)
# 	$(CXX) $(CXXFLAGS) -c $< -o $@

# Очистка
clean:
	del /Q *.o *.exe 2>nul || rm -f *.o *.exe

# Полная пересборка
rebuild: clean all

# Запуск сервера
run-server: $(SERVER)
	$(SERVER)

# Запуск клиента
run-client: $(CLIENT)
	$(CLIENT)

# Псевдонимы
.PHONY: all clean rebuild run-server run-client