#include <iostream>
#include "PhoneBook.h"
#include "ConsoleInterface.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Русский текст в консоли Windows.
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        PhoneBook book("data/contacts.txt");
        ConsoleInterface menu(book);
        menu.run();
    } catch (const std::exception& error) {
        std::cerr << "Не удалось открыть справочник: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
