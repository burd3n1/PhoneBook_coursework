@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not exist build mkdir build
g++ -std=c++17 -Wall -Wextra main.cpp PhoneBook.cpp File.cpp ContactValidator.cpp ConsoleInterface.cpp -static -o build\phonebook.exe
if errorlevel 1 exit /b 1
echo Ready: build\phonebook.exe
