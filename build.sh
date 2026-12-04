#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build-qt
cd build-qt
qmake6 ../PhoneBook.pro
make -j2
echo 'Run from the project directory: ./build-qt/phonebook.app/Contents/MacOS/phonebook config.ini'
