#include "PhoneBook.h"
#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>

// Получаем значение поля для поиска или сортировки.
static std::string fieldValue(const Contact& contact, ContactField field) {
    switch (field) {
        case ContactField::FirstName: return contact.firstName;
        case ContactField::LastName: return contact.lastName;
        case ContactField::Patronymic: return contact.patronymic;
        case ContactField::Address: return contact.address;
        case ContactField::BirthDate: return contact.birthDate;
        case ContactField::Email: return contact.email;
        case ContactField::Phone: return contact.phones.empty() ? "" : contact.phones[0].number;
    }
    return "";
}

PhoneBook::PhoneBook(const std::filesystem::path& file, bool database) : path_(file), database_(database) {
    store_ = database_ ? loadDatabase() : load();
    std::set<std::uint64_t> usedIds;
    if (store_.nextId == 0) throw std::runtime_error("В файле неверный следующий ID.");
    for (Contact& contact : store_.contacts) {
        if (contact.id == 0 || contact.id >= store_.nextId || usedIds.count(contact.id) != 0)
            throw std::runtime_error("В файле неверные или повторяющиеся ID.");
        usedIds.insert(contact.id);
        contact = validator_.normalize(contact);
    }
}

const std::vector<Contact>& PhoneBook::getContacts() const {
    return store_.contacts;
}

const Contact& PhoneBook::getContact(std::uint64_t id) const {
    for (const Contact& contact : store_.contacts) {
        if (contact.id == id) return contact;
    }
    throw std::invalid_argument("Контакт с таким ID не найден.");
}

void PhoneBook::saveChanges(const ContactStore& changed) {
    // Если запись не удалась, прежний список в памяти остаётся на месте.
    if (database_) saveDatabase(changed); else save(changed);
    store_ = changed;
}

std::uint64_t PhoneBook::addContact(Contact contact) {
    contact = validator_.normalize(contact);
    if (store_.nextId == std::numeric_limits<std::uint64_t>::max())
        throw std::runtime_error("Закончились свободные ID.");
    ContactStore changed = store_;
    contact.id = changed.nextId;
    changed.nextId++;
    changed.contacts.push_back(contact);
    saveChanges(changed);
    return contact.id;
}

void PhoneBook::updateContact(std::uint64_t id, Contact contact) {
    getContact(id);
    contact = validator_.normalize(contact);
    contact.id = id;
    ContactStore changed = store_;
    for (Contact& current : changed.contacts) {
        if (current.id == id) {
            current = contact;
            break;
        }
    }
    saveChanges(changed);
}

void PhoneBook::deleteContact(std::uint64_t id) {
    getContact(id);
    ContactStore changed = store_;
    for (std::size_t i = 0; i < changed.contacts.size(); i++) {
        if (changed.contacts[i].id == id) {
            changed.contacts.erase(changed.contacts.begin() + i);
            break;
        }
    }
    saveChanges(changed);
}

std::vector<Contact> PhoneBook::searchContacts(const std::vector<SearchCondition>& conditions) const {
    std::vector<SearchCondition> prepared = conditions;
    for (SearchCondition& condition : prepared) {
        condition.value = ContactValidator::trim(condition.value);
        if (condition.field == ContactField::Phone && !condition.value.empty())
            condition.value = ContactValidator::normalizePhone(condition.value);
        else
            condition.value = ContactValidator::foldCase(condition.value);
    }

    std::vector<Contact> result;
    for (const Contact& contact : store_.contacts) {
        bool matches = true;
        for (const SearchCondition& condition : prepared) {
            if (condition.value.empty()) continue;
            if (condition.field == ContactField::Phone) {
                matches = false;
                for (const PhoneNumber& phone : contact.phones) {
                    if (phone.number == condition.value) matches = true;
                }
            } else {
                std::string value = ContactValidator::foldCase(fieldValue(contact, condition.field));
                matches = value.find(condition.value) != std::string::npos;
            }
            if (!matches) break;
        }
        if (matches) result.push_back(contact);
    }
    return result;
}

void PhoneBook::sortContacts(std::vector<Contact>& contacts, ContactField field, bool ascending) {
    std::stable_sort(contacts.begin(), contacts.end(), [field, ascending](const Contact& a, const Contact& b) {
        std::string left = fieldValue(a, field);
        std::string right = fieldValue(b, field);
        if (field == ContactField::BirthDate) {
            // Пустые даты ставим в конец. ГГГГММДД удобно сравнивать как строки.
            if (left.empty() != right.empty()) return !left.empty();
            if (!left.empty()) left = left.substr(6) + left.substr(3, 2) + left.substr(0, 2);
            if (!right.empty()) right = right.substr(6) + right.substr(3, 2) + right.substr(0, 2);
        } else {
            left = ContactValidator::foldCase(left);
            right = ContactValidator::foldCase(right);
        }
        if (ascending) return left < right;
        return left > right;
    });
}
