#pragma once
#include <iostream>

#include "PhoneBook.h"
class ConsoleInterface {
public:
    explicit ConsoleInterface(PhoneBook& book);
    void run();
private:
    PhoneBook& book_;

    std::string line(const std::string& prompt);
    std::uint64_t number(const std::string& prompt);
    Contact readContact(Contact contact, bool editing);
    void show(const std::vector<Contact>& contacts);
    ContactField readField();
};
