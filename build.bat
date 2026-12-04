@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not exist build-qt mkdir build-qt
cd build-qt
qmake6 ..\PhoneBook.pro
if errorlevel 1 exit /b 1
mingw32-make -j2
if errorlevel 1 exit /b 1
echo Ready: build-qt\release\phonebook.exe. Start with run.bat
