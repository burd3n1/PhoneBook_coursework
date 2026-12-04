#!/bin/sh
set -eu
cd "$(dirname "$0")"

if ! command -v clang++ >/dev/null 2>&1; then
    echo 'Install Apple Command Line Tools: xcode-select --install' >&2
    exit 1
fi

mkdir -p build
clang++ -std=c++17 -Wall -Wextra \
    main.cpp PhoneBook.cpp File.cpp ContactValidator.cpp ConsoleInterface.cpp \
    -o build/phonebook

echo 'Ready. Run from the project directory: ./build/phonebook'
