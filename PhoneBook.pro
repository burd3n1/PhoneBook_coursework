QT += widgets sql
CONFIG += c++17
TEMPLATE = app
TARGET = phonebook
SOURCES += main.cpp MainWindow.cpp PhoneBook.cpp File.cpp Database.cpp ContactValidator.cpp
HEADERS += MainWindow.h PhoneBook.h Contact.h ContactValidator.h
