@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /permissive- /Isrc /Fo:build\ /Fe:build\redbean.exe src\main.cpp src\core\crc64.cpp src\core\sha256.cpp src\vault\merkle_vault.cpp
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /permissive- /Isrc /Fo:build\ /Fe:build\test_crc64.exe tests\test_crc64.cpp src\core\crc64.cpp
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /permissive- /Isrc /Fo:build\ /Fe:build\test_sha256.exe tests\test_sha256.cpp src\core\sha256.cpp
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /permissive- /Isrc /Fo:build\ /Fe:build\test_merkle_vault.exe tests\test_merkle_vault.cpp src\vault\merkle_vault.cpp src\core\sha256.cpp
exit /b %errorlevel%
