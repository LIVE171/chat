#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include <thread>
#include <algorithm>
#include <string>
#include <locale>
#include <codecvt>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Функция для конвертации UTF-8 в ANSI (CP866)
string utf8_to_cp866(const string& utf8_str) {
    if (utf8_str.empty()) return "";
    
    // Получаем размер буфера для широких символов
    int wide_size = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, nullptr, 0);
    if (wide_size == 0) return utf8_str;
    
    // Конвертируем UTF-8 в UTF-16 (широкие символы)
    wchar_t* wide_str = new wchar_t[wide_size];
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, wide_str, wide_size);
    
    // Конвертируем UTF-16 в CP866
    int cp866_size = WideCharToMultiByte(866, 0, wide_str, -1, nullptr, 0, nullptr, nullptr);
    if (cp866_size == 0) {
        delete[] wide_str;
        return utf8_str;
    }
    
    char* cp866_str = new char[cp866_size];
    WideCharToMultiByte(866, 0, wide_str, -1, cp866_str, cp866_size, nullptr, nullptr);
    
    string result(cp866_str);
    
    delete[] wide_str;
    delete[] cp866_str;
    
    return result;
}

// Функция для конвертации ANSI (CP866) в UTF-8
string cp866_to_utf8(const string& cp866_str) {
    if (cp866_str.empty()) return "";
    
    // Получаем размер буфера для широких символов
    int wide_size = MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, nullptr, 0);
    if (wide_size == 0) return cp866_str;
    
    // Конвертируем CP866 в UTF-16 (широкие символы)
    wchar_t* wide_str = new wchar_t[wide_size];
    MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, wide_str, wide_size);
    
    // Конвертируем UTF-16 в UTF-8
    int utf8_size = WideCharToMultiByte(CP_UTF8, 0, wide_str, -1, nullptr, 0, nullptr, nullptr);
    if (utf8_size == 0) {
        delete[] wide_str;
        return cp866_str;
    }
    
    char* utf8_str = new char[utf8_size];
    WideCharToMultiByte(CP_UTF8, 0, wide_str, -1, utf8_str, utf8_size, nullptr, nullptr);
    
    string result(utf8_str);
    
    delete[] wide_str;
    delete[] utf8_str;
    
    return result;
}

// Перегруженная функция для вывода в консоль
void print_to_console(const string& utf8_message) {
    string cp866_message = utf8_to_cp866(utf8_message);
    cout << cp866_message;
}

// Перегруженная функция для ввода из консоли
string read_from_console() {
    string cp866_input;
    getline(cin, cp866_input);
    return cp866_to_utf8(cp866_input);
}

vector<SOCKET> clients;
CRITICAL_SECTION cs;

void broadcastMessage(const string& message, SOCKET sender) {
    EnterCriticalSection(&cs);
    for (SOCKET client : clients) {
        if (client != sender) {
            send(client, message.c_str(), message.size(), 0);
        }
    }
    LeaveCriticalSection(&cs);
}

void handleClient(SOCKET clientSocket) {
    char buffer[4096];
    string clientName;
    
    // Получаем имя клиента
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        clientName = buffer;
        
        string joinMsg = clientName + " присоединился к чату!";
        print_to_console(joinMsg + "\n");
        broadcastMessage(joinMsg, clientSocket);
    }
    
    // Обрабатываем сообщения
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        
        if (bytesReceived <= 0) {
            // Клиент отключился
            string leaveMsg = clientName + " покинул чат.";
            print_to_console(leaveMsg + "\n");
            broadcastMessage(leaveMsg, clientSocket);
            
            EnterCriticalSection(&cs);
            auto it = find(clients.begin(), clients.end(), clientSocket);
            if (it != clients.end()) {
                clients.erase(it);
            }
            LeaveCriticalSection(&cs);
            
            closesocket(clientSocket);
            break;
        }
        
        buffer[bytesReceived] = '\0';
        string message = clientName + ": " + buffer;
        print_to_console(message + "\n");
        broadcastMessage(message, clientSocket);
    }
}

int main() {
    // Установка кодировки консоли
    SetConsoleOutputCP(866);
    SetConsoleCP(866);
    
    // Инициализация критической секции
    InitializeCriticalSection(&cs);
    
    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        print_to_console("Ошибка инициализации Winsock\n");
        return 1;
    }
    
    // Создание сокета
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        print_to_console("Ошибка создания сокета\n");
        WSACleanup();
        return 1;
    }
    
    // Настройка адреса сервера
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8888);
    
    // Привязка сокета
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        print_to_console("Ошибка привязки сокета\n");
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    
    // Прослушивание порта
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        print_to_console("Ошибка прослушивания\n");
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    
    print_to_console("Сервер запущен на порту 8888\n");
    print_to_console("Ожидание подключений...\n");
    
    // Принимаем подключения
    while (true) {
        sockaddr_in clientAddr;
        int clientAddrSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrSize);
        
        if (clientSocket == INVALID_SOCKET) {
            print_to_console("Ошибка принятия подключения\n");
            continue;
        }
        
        print_to_console("Новое подключение!\n");
        
        EnterCriticalSection(&cs);
        clients.push_back(clientSocket);
        LeaveCriticalSection(&cs);
        
        // Создаем поток для обработки клиента
        thread clientThread(handleClient, clientSocket);
        clientThread.detach();
    }
    
    // Очистка
    DeleteCriticalSection(&cs);
    closesocket(serverSocket);
    WSACleanup();
    
    return 0;
}