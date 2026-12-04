#pragma once
#include <filesystem>
#include "Contact.h"
#include "ContactValidator.h"

enum class ContactField { FirstName, LastName, Patronymic, Address, BirthDate, Email, Phone };
struct SearchCondition {
    ContactField field;
    std::string value;
};

class PhoneBook {
public:
    explicit PhoneBook(const std::filesystem::path& file, bool database = false);
    const std::vector<Contact>& getContacts() const;
    const Contact& getContact(std::uint64_t id) const;
    std::uint64_t addContact(Contact contact);
    void updateContact(std::uint64_t id, Contact contact);
    void deleteContact(std::uint64_t id);
    std::vector<Contact> searchContacts(const std::vector<SearchCondition>& conditions) const;
    static void sortContacts(std::vector<Contact>& contacts, ContactField field, bool ascending);

private:
    // Вместе с контактами сохраняем следующий ID, чтобы не повторять старые номера.
    struct ContactStore {
        std::uint64_t nextId = 1;
        std::vector<Contact> contacts;
    };
    ContactStore store_;
    std::filesystem::path path_;
    ContactValidator validator_;

    bool database_;
    ContactStore loadDatabase();
    void saveDatabase(const ContactStore& store);
    ContactStore load();
    void save(const ContactStore& store);
    void saveChanges(const ContactStore& changed);
};
