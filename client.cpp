#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <thread>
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

volatile bool isRunning = true;

void receiveMessages(SOCKET sock) {
    char buffer[4096];
    while (isRunning) {
        memset(buffer, 0, sizeof(buffer));
        int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);
        
        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            print_to_console(string(buffer) + "\n");
        } else if (bytesReceived == 0) {
            print_to_console("Соединение с сервером потеряно\n");
            isRunning = false;
            break;
        }
    }
}

int main() {
    // Установка кодировки консоли
    SetConsoleOutputCP(866);
    SetConsoleCP(866);
    
    string serverIP;
    string userName;
    
    print_to_console("Введите IP адрес сервера: ");
    serverIP = read_from_console();
    
    print_to_console("Введите ваше имя: ");
    userName = read_from_console();
    
    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        print_to_console("Ошибка инициализации Winsock\n");
        return 1;
    }
    
    // Создание сокета
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        print_to_console("Ошибка создания сокета\n");
        WSACleanup();
        return 1;
    }
    
    // Настройка адреса сервера
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8888);
    serverAddr.sin_addr.s_addr = inet_addr(serverIP.c_str());
    
    // Подключение к серверу
    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        print_to_console("Ошибка подключения к серверу\n");
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }
    
    print_to_console("Подключено к серверу!\n");
    
    // Отправляем имя серверу
    send(clientSocket, userName.c_str(), userName.size(), 0);
    
    // Создаем поток для получения сообщений
    thread receiver(receiveMessages, clientSocket);
    
    // Отправка сообщений
    string message;
    print_to_console("Введите сообщение (или 'exit' для выхода):\n");
    
    while (isRunning) {
        message = read_from_console();
        
        if (message == "exit") {
            isRunning = false;
            break;
        }
        
        if (!message.empty()) {
            send(clientSocket, message.c_str(), message.size(), 0);
        }
    }
    
    // Очистка
    isRunning = false;
    receiver.join();
    closesocket(clientSocket);
    WSACleanup();
    
    return 0;
}