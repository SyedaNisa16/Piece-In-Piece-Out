@echo off
cd /d "%~dp0"

> dump.txt echo.

for %%F in (README.md include\*.h src\*.cpp) do (
    if exist "%%F" (
        >> dump.txt echo ===== %%F =====
        type "%%F" >> dump.txt
        >> dump.txt echo.
    )
)

echo dump.txt created