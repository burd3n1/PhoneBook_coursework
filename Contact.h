#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum class PhoneType { Work, Home, Service };

struct PhoneNumber {
    std::string number;
    PhoneType type = PhoneType::Home;
};

struct Contact {
    std::uint64_t id = 0;
    std::string firstName;
    std::string lastName;
    std::string patronymic;
    std::string address;
    std::string birthDate;
    std::string email;
    std::vector<PhoneNumber> phones;
};
