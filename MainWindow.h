#pragma once
#include <QMainWindow>
#include <QLineEdit>
#include <QTableWidget>
#include <QComboBox>
#include "PhoneBook.h"
#include <QDialog>
#include <QVBoxLayout>

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(PhoneBook& book, const QString& storage);
private:
    PhoneBook& book_;
    QTableWidget* table_;
    QLineEdit* filters_[7];
    QComboBox* sortField_;
    QComboBox* direction_;
    void refresh();
    void editContact(bool existing);
    void createFields(QVBoxLayout* layout, QLineEdit* inputs[], const Contact& contact);
    QTableWidget* createPhones(QVBoxLayout* layout, QDialog* dialog, const Contact& contact);
    Contact readForm(QLineEdit* inputs[], QTableWidget* phones, std::uint64_t id);
    void deleteContact();
    std::uint64_t selectedId() const;
};
