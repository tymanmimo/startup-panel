# Startup Panel

[![Release](https://img.shields.io/github/v/release/tymanmimo/startup-panel?style=flat&color=#00ff7f)](https://github.com/tymanmimo/startup-panel/releases)

A lightweight and functional startup manager for Windows, written in **C++** using the pure **Win32 API**. The application allows you to manage programs that launch automatically when the system starts.



## Features

* **Deep Scanning:** Collects entries from four main sources:
    * User registry (`HKCU\...\Run`)
    * System registry (`HKLM\...\Run`)
    * User-specific Startup folder.
    * Common Startup folder (All Users).
* **Dual Interface:** Can be built either as a standard `.exe` application or as a Control Panel applet (`.cpl`).
* **Native Look & Feel:**
    * Uses modern system fonts (Segoe UI).
    * Dynamically extracts icons from executable files.
    * Supports column sorting with visual indicators in headers.
* **Management:**
    * Instantly delete existing entries.
    * Add new programs via a file selection dialog.

## Technical Details

* **Language:** C++11 / Win32 API
* **Compiler:** MinGW / GCC
* **Libraries:** `comctl32`, `shlwapi`, `advapi32`, `shell32`, `comdlg32`.
* **Encoding:** Полная поддержка Unicode.

## Building the Project

The included `.bat` scripts are used for building. Make sure the path to your compiler (g++) is added to the system `PATH` variable.

### 1. Standard Application (EXE)
Run `build_exe.bat`. This will generate `StartupManager.exe`.

### 2. Control Panel Applet (CPL)
Run `build_cpl.bat`. This will generate `StartupManager.cpl`.
> To make it appear in the Control Panel, place the `.cpl` file in the `C:\Windows\System32` directory.

## Usage

The program provides a simple table-based interface:
1.  **Add New:** Select an `.exe` or `.bat` file to add it to the current user’s startup.
2.  **Delete:** Remove the selected entry from the registry or the corresponding startup folder.
3.  **Refresh:** Rescan the system to update the list.

> **Note:** Administrator privileges are required to remove entries from the system registry (HKLM) or the common startup folders.

## Code Structure

* `main.cpp` — Message loop, registry handling, and GUI logic
* `StartupItem` — Data structure for storing startup entry information
* `CPlApplet` — Entry point for Control Panel extension mode
* `CompareItems` — Sorting logic for different list criteria

---
Developed using the pure Win32 API for maximum performance and minimal binary size.
