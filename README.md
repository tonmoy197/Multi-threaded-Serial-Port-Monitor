# MFC Serial Port Monitor

A multi-threaded Windows desktop app for real-time serial communication, built with C++, MFC, and Win32 API.

---

## Quick Start

**Requirements:** Visual Studio 2022 + `C++ MFC for latest v143 build tools (x86 & x64)`

```
1. Open SerialMonitor.sln in Visual Studio 2022
2. Press Ctrl+Shift+B to build
3. Press F5 to run
```

---

## Features

| Feature | Detail |
|---|---|
| COM Ports | COM1–COM20 |
| Baud Rates | 9600 / 19200 / 38400 / 57600 / 115200 |
| Parity | None / Odd / Even |
| Threading | UI thread + background CWinThread reader |
| I/O Mode | OVERLAPPED (async) via Win32 ReadFile |
| Thread Safety | PostMessage + WM_USER custom messages |
| Send | Write to port with CRLF termination |
| Save | Export full session log to .txt |

---

## Project Structure

```
SerialMonitor/
├── SerialMonitor.h/cpp      ← App entry point (don't modify)
├── SerialMonitorDlg.h       ← Dialog class: variables & declarations
├── SerialMonitorDlg.cpp     ← All logic: connect, thread, send, save
├── SerialMonitor.rc         ← Dialog layout (can edit via designer)
├── resource.h               ← Control ID numbers
└── pch.h / framework.h      ← Precompiled headers (don't modify)
```

---

## Architecture

```
UI Thread                      Reader Thread (CWinThread)
─────────────────────          ──────────────────────────
OnBtnConnect()                 ReaderThread()
  → OpenSerialPort()             → ReadFile() [OVERLAPPED]
  → AfxBeginThread() ──────────→ WaitForSingleObject(100ms)
                                 → GetOverlappedResult()
                                 → LogMessage()
                                      ↓
                    PostMessage(WM_SERIAL_DATA, pCString*)
                                      ↓
OnSerialData() ←───────────────────────
  → m_listLog.AddString()
  → delete pMsg
```

---

## Key Concepts

**Why `FILE_FLAG_OVERLAPPED`?**
ReadFile returns immediately instead of blocking. The thread uses `WaitForSingleObject(100ms)` so it can check the stop flag and exit cleanly when disconnecting.

**Why `PostMessage` not `AddString` directly?**
MFC controls are NOT thread-safe. Calling `AddString()` from a worker thread causes crashes. `PostMessage` is the only Win32 API safe to call cross-thread — it queues the message for the UI thread to handle.

**Why `volatile bool m_bRunning`?**
Without `volatile`, the compiler may cache the value in a CPU register. The reader thread would never see the updated `false` written by the UI thread. `volatile` forces a RAM read every time.

---

## Test Without Hardware (com0com)

```bash
# 1. Install com0com (search: com0com sourceforge)
# 2. Open "Setup command prompt for com0com" from Start Menu
# 3. Create a virtual COM pair:
install PortName=COM5 PortName=COM6

# 4. SerialMonitor → COM5 → Connect
# 5. PuTTY → Serial → COM6 → 115200 → Open
# Type in PuTTY → appears in SerialMonitor as [RECV] ...
# Type in SerialMonitor → appears in PuTTY
```

---

## Common Build Errors

| Error | Fix |
|---|---|
| `cannot open afxwin.h` | Install MFC via Visual Studio Installer → Individual Components |
| `IDC_BTN_CONNECT undeclared` | Set control IDs in resource editor (Step 4) |
| `IDC_STATIC_STATUS undeclared` | Change default `IDC_STATIC` to `IDC_STATIC_STATUS` in Properties |
| `LNK2019 unresolved external` | Project Properties → General → Use of MFC → "Use MFC in a Shared DLL" |

---

## Stack

- **Language:** C++17
- **Framework:** MFC (Microsoft Foundation Classes)
- **IDE:** Visual Studio 2022
- **Win32 APIs used:** `CreateFile`, `ReadFile`, `WriteFile`, `CreateEvent`, `WaitForSingleObject`, `GetOverlappedResult`, `PostMessage`, `CancelIo`

---

*Part of the Industrial Automation C++ Portfolio — Project 1 of 3*
