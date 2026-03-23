# Serial Port Monitor

A multi-threaded Windows desktop application for real-time serial port communication monitoring, built with MFC (Microsoft Foundation Classes) and Win32 APIs in Visual Studio.

![Platform](https://img.shields.io/badge/platform-Windows-blue)
![Language](https://img.shields.io/badge/language-C%2B%2B-00599C)
![Framework](https://img.shields.io/badge/framework-MFC-0078D4)
![IDE](https://img.shields.io/badge/IDE-Visual%20Studio-5C2D91)

---

## Overview

Serial Port Monitor connects to any COM port on a Windows machine and displays incoming data in real time. A dedicated background thread handles all serial I/O using `OVERLAPPED` (non-blocking) reads, keeping the UI fully responsive at all times. Data can be sent back through the port and the full session log can be saved to a text file.

This project demonstrates core Windows systems programming concepts: Win32 file I/O on COM ports, MFC dialog-based application architecture, multi-threaded design with `CWinThread`, and thread-safe UI communication via `PostMessage`.

---

## Features

- Connect to any COM port (COM1–COM20) with configurable settings
- Supported baud rates: 9600, 19200, 38400, 57600, 115200
- Parity options: None, Odd, Even
- Real-time scrolling receive log
- Send text data back through the open port
- Save full session log to a `.txt` file
- Non-blocking `OVERLAPPED` I/O — UI never freezes during data streaming
- Thread-safe UI updates via custom `WM_USER` message and `PostMessage`

---

## Architecture

```
┌─────────────────────────────────────┐
│           UI Thread (MFC)           │
│  CSerialMonitorDlg (CDialogEx)      │
│  - Controls: ComboBox, ListBox,     │
│    Edit, Button, Static             │
│  - Handles WM_SERIAL_DATA message   │
│  - Writes to COM port on Send       │
└──────────────┬──────────────────────┘
               │ PostMessage(WM_SERIAL_DATA)
               │ (thread-safe, never direct UI call)
┌──────────────▼──────────────────────┐
│        Worker Thread (CWinThread)   │
│  ReaderThread()                     │
│  - ReadFile() with OVERLAPPED I/O   │
│  - WaitForSingleObject (100ms)      │
│  - Signals UI on new data           │
│  - Exits cleanly on m_bRunning=false│
└──────────────┬──────────────────────┘
               │ CreateFile / ReadFile / WriteFile
┌──────────────▼──────────────────────┐
│         Win32 COM Port              │
│  (\\.\COMx — FILE_FLAG_OVERLAPPED)  │
└─────────────────────────────────────┘
```

### Key design decisions

**OVERLAPPED I/O** — The COM port is opened with `FILE_FLAG_OVERLAPPED` so `ReadFile` returns immediately rather than blocking. The worker thread calls `WaitForSingleObject` with a 100 ms timeout on the `OVERLAPPED` event handle, allowing it to check the `m_bRunning` flag regularly and exit cleanly without deadlocking.

**Thread-safe UI updates** — MFC controls must only be accessed from the thread that created them (the UI thread). The worker thread never touches any control directly. Instead it heap-allocates a `CString`, passes it as `WPARAM` via `PostMessage(WM_SERIAL_DATA, ...)`, and the UI thread's message handler owns the pointer and deletes it after use.

**Graceful shutdown** — On disconnect, `m_bRunning` is set to `false`, `CancelIo` unblocks any pending read, the port handle is closed, and `WaitForSingleObject` waits up to 2 seconds for the thread to exit before returning.

---

## Requirements

- Windows 10 or later
- Visual Studio 2019 or 2022 (any edition — Community is free)
  - Workload required: **Desktop development with C++**
  - Component required: **MFC for latest v143 build tools** (or v142 for VS 2019)

---

## Build Instructions

1. Clone the repository:
   ```bash
   git clone https://github.com/tonmoy197/SerialMonitor.git
   cd SerialMonitor
   ```

2. Open `SerialMonitor.sln` in Visual Studio.

3. Select configuration: **Debug | x64** (or Release).

4. Build → **Build Solution** (`Ctrl+Shift+B`).

5. Run with `F5` or find the binary at `x64/Debug/SerialMonitor.exe`.

---

## Testing Without Hardware

No physical serial device is needed. Use **com0com** to create a virtual null-modem cable between two COM ports on the same machine.

1. Download and install [com0com](https://sourceforge.net/projects/com0com/)
2. In the com0com setup utility, create a port pair — e.g. **COM5 ↔ COM6**
3. Open Serial Monitor, connect to **COM5**
4. Open PuTTY (or Arduino Serial Monitor) and connect to **COM6** at the same baud rate
5. Type in PuTTY → the text appears in Serial Monitor's log
6. Type in Serial Monitor's Send box → the text appears in PuTTY

---

## Usage

| Step | Action |
|------|--------|
| 1 | Select the COM port from the dropdown |
| 2 | Select baud rate and parity |
| 3 | Click **Connect** |
| 4 | Incoming data appears in the log automatically |
| 5 | Type in the Send box and click **Send** to write to the port |
| 6 | Click **Save Log** to export the session to a `.txt` file |
| 7 | Click **Disconnect** when done |

---

## Project Structure

```
SerialMonitor/
├── SerialMonitor.sln          # Visual Studio solution
├── SerialMonitor/
│   ├── SerialMonitor.cpp      # App entry point (CWinApp)
│   ├── SerialMonitor.h
│   ├── SerialMonitorDlg.cpp   # Main dialog + all logic
│   ├── SerialMonitorDlg.h     # Class declaration + WM_SERIAL_DATA
│   ├── SerialMonitor.rc       # Dialog resource (UI layout)
│   ├── resource.h             # Control IDs (IDC_*)
│   └── pch.h                  # Precompiled header
└── README.md
```

---

## Key APIs Used

| API | Purpose |
|-----|---------|
| `CreateFile(\\\\.\\COMx, FILE_FLAG_OVERLAPPED)` | Open COM port for overlapped I/O |
| `GetCommState` / `SetCommState` | Configure baud rate, parity, stop bits via `DCB` struct |
| `SetCommTimeouts` | Set read timeout behaviour |
| `ReadFile` with `OVERLAPPED` | Non-blocking read from serial port |
| `WaitForSingleObject` | Wait on overlapped event with timeout |
| `WriteFile` | Send data to the port |
| `CancelIo` | Unblock pending overlapped read on shutdown |
| `AfxBeginThread` | Spawn the `CWinThread` reader thread |
| `PostMessage` | Thread-safe data delivery to UI thread |

---

## Author

**Tonmoy Das**
BSc. Electronics and Telecommunication Engineering, CUET
- GitHub: [@tonmoy197](https://github.com/tonmoy197)
- LinkedIn: [tonmoy-das](https://www.linkedin.com/in/tonmoy-das-4a399a1b8/)
- Email: tonmoy.das.cuet@gmail.com

---

## License

MIT License — free to use, modify, and distribute.
