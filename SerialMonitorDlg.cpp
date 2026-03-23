#include "pch.h"
#include "SerialMonitor.h"
#include "SerialMonitorDlg.h"
#include "afxdialogex.h"

BEGIN_MESSAGE_MAP(CSerialMonitorDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_CONNECT, &CSerialMonitorDlg::OnBtnConnect)
    ON_BN_CLICKED(IDC_BTN_DISCONNECT, &CSerialMonitorDlg::OnBtnDisconnect)
    ON_BN_CLICKED(IDC_BTN_SEND, &CSerialMonitorDlg::OnBtnSend)
    ON_BN_CLICKED(IDC_BTN_SAVE, &CSerialMonitorDlg::OnBtnSave)
    ON_MESSAGE(WM_SERIAL_DATA, &CSerialMonitorDlg::OnSerialData)
END_MESSAGE_MAP()

CSerialMonitorDlg::CSerialMonitorDlg(CWnd* pParent)
    : CDialogEx(IDD, pParent)
    , m_hSerial(INVALID_HANDLE_VALUE)
    , m_pReaderThread(nullptr)
    , m_bRunning(false)
{
}

CSerialMonitorDlg::~CSerialMonitorDlg()
{
    CloseSerialPort();
}

void CSerialMonitorDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_PORT, m_comboPort);
    DDX_Control(pDX, IDC_COMBO_BAUD, m_comboBaud);
    DDX_Control(pDX, IDC_COMBO_PARITY, m_comboParity);
    DDX_Control(pDX, IDC_LIST_LOG, m_listLog);
    DDX_Control(pDX, IDC_EDIT_SEND, m_editSend);
    DDX_Control(pDX, IDC_STATIC_STATUS, m_staticStatus);
}

BOOL CSerialMonitorDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // Populate COM ports
    for (int i = 1; i <= 20; i++) {
        CString port;
        port.Format(L"COM%d", i);
        m_comboPort.AddString(port);
    }
    m_comboPort.SetCurSel(0);

    // Populate baud rates
    const wchar_t* bauds[] = {
        L"9600", L"19200", L"38400", L"57600", L"115200"
    };
    for (auto b : bauds) m_comboBaud.AddString(b);
    m_comboBaud.SetCurSel(4); // default 115200

    // Populate parity
    m_comboParity.AddString(L"None");
    m_comboParity.AddString(L"Odd");
    m_comboParity.AddString(L"Even");
    m_comboParity.SetCurSel(0);

    // Initial UI state
    GetDlgItem(IDC_BTN_DISCONNECT)->EnableWindow(FALSE);
    GetDlgItem(IDC_BTN_SEND)->EnableWindow(FALSE);

    UpdateStatus(L"Status: Disconnected");
    return TRUE;
}

// -------------------------------------------------------
// Open the COM port with the selected settings
// -------------------------------------------------------
bool CSerialMonitorDlg::OpenSerialPort(const CString& port,
    DWORD baud, BYTE parity)
{
    // Prefix needed for COM ports above COM9
    CString portPath = L"\\\\.\\" + port;

    m_hSerial = CreateFile(
        portPath,
        GENERIC_READ | GENERIC_WRITE,
        0, nullptr,
        OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED,   // Overlapped I/O for non-blocking reads
        nullptr
    );

    if (m_hSerial == INVALID_HANDLE_VALUE) {
        LogMessage(L"[ERROR] Failed to open " + port);
        return false;
    }

    // Configure port parameters
    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(DCB);
    if (!GetCommState(m_hSerial, &dcb)) {
        LogMessage(L"[ERROR] GetCommState failed");
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
        return false;
    }

    dcb.BaudRate = baud;
    dcb.ByteSize = 8;
    dcb.Parity = parity;   // NOPARITY / ODDPARITY / EVENPARITY
    dcb.StopBits = ONESTOPBIT;

    if (!SetCommState(m_hSerial, &dcb)) {
        LogMessage(L"[ERROR] SetCommState failed");
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
        return false;
    }

    // Set timeouts — read returns immediately with whatever is in the buffer
    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    SetCommTimeouts(m_hSerial, &timeouts);

    return true;
}

void CSerialMonitorDlg::CloseSerialPort()
{
    // Signal the reader thread to stop
    m_bRunning = false;

    if (m_hSerial != INVALID_HANDLE_VALUE) {
        // Unblock any pending ReadFile by cancelling I/O
        CancelIo(m_hSerial);
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
    }

    // Wait for thread to exit cleanly
    if (m_pReaderThread) {
        WaitForSingleObject(m_pReaderThread->m_hThread, 2000);
        m_pReaderThread = nullptr;
    }
}

// -------------------------------------------------------
// Thread-safe log: called from ANY thread
// -------------------------------------------------------
void CSerialMonitorDlg::LogMessage(const CString& msg)
{
    // PostMessage is thread-safe; never call UI directly from worker thread
    CString* pMsg = new CString(msg);
    PostMessage(WM_SERIAL_DATA, (WPARAM)pMsg, 0);
}

void CSerialMonitorDlg::UpdateStatus(const CString& status)
{
    m_staticStatus.SetWindowText(status);
}

// -------------------------------------------------------
// WM_SERIAL_DATA handler — runs on the UI thread
// -------------------------------------------------------
LRESULT CSerialMonitorDlg::OnSerialData(WPARAM wParam, LPARAM lParam)
{
    CString* pMsg = reinterpret_cast<CString*>(wParam);
    if (pMsg) {
        m_listLog.AddString(*pMsg);
        // Auto-scroll to bottom
        int count = m_listLog.GetCount();
        m_listLog.SetTopIndex(count - 1);
        delete pMsg;
    }
    return 0;
}

// -------------------------------------------------------
// CONNECT button
// -------------------------------------------------------
void CSerialMonitorDlg::OnBtnConnect()
{
    CString port, baudStr, parityStr;
    m_comboPort.GetWindowText(port);
    m_comboBaud.GetWindowText(baudStr);
    m_comboParity.GetWindowText(parityStr);

    DWORD baud = (DWORD)_wtoi(baudStr);

    BYTE parity = NOPARITY;
    if (parityStr == L"Odd")  parity = ODDPARITY;
    if (parityStr == L"Even") parity = EVENPARITY;

    if (!OpenSerialPort(port, baud, parity)) return;

    LogMessage(L"[INFO] Connected to " + port +
        L" @ " + baudStr + L" baud");
    UpdateStatus(L"Status: Connected — " + port);

    // Start reader thread
    m_bRunning = true;
    m_pReaderThread = AfxBeginThread(ReaderThread, this);

    // Update UI state
    GetDlgItem(IDC_BTN_CONNECT)->EnableWindow(FALSE);
    GetDlgItem(IDC_BTN_DISCONNECT)->EnableWindow(TRUE);
    GetDlgItem(IDC_BTN_SEND)->EnableWindow(TRUE);
}

// -------------------------------------------------------
// DISCONNECT button
// -------------------------------------------------------
void CSerialMonitorDlg::OnBtnDisconnect()
{
    CloseSerialPort();
    UpdateStatus(L"Status: Disconnected");
    LogMessage(L"[INFO] Disconnected.");

    GetDlgItem(IDC_BTN_CONNECT)->EnableWindow(TRUE);
    GetDlgItem(IDC_BTN_DISCONNECT)->EnableWindow(FALSE);
    GetDlgItem(IDC_BTN_SEND)->EnableWindow(FALSE);
}

// -------------------------------------------------------
// SEND button — write data to the port
// -------------------------------------------------------
void CSerialMonitorDlg::OnBtnSend()
{
    if (m_hSerial == INVALID_HANDLE_VALUE) return;

    CString text;
    m_editSend.GetWindowText(text);
    if (text.IsEmpty()) return;

    // Convert to bytes and write
    CStringA narrow(text);
    narrow += "\r\n";

    DWORD written = 0;
    WriteFile(m_hSerial, narrow.GetString(),
        narrow.GetLength(), &written, nullptr);

    LogMessage(L"[SENT] " + text);
    m_editSend.SetWindowText(L"");
}

// -------------------------------------------------------
// SAVE button — dump log to a text file
// -------------------------------------------------------
void CSerialMonitorDlg::OnBtnSave()
{
    CFileDialog dlg(FALSE, L"txt", L"serial_log.txt",
        OFN_OVERWRITEPROMPT,
        L"Text Files (*.txt)|*.txt||");

    if (dlg.DoModal() != IDOK) return;

    CStdioFile file;
    if (!file.Open(dlg.GetPathName(),
        CFile::modeCreate | CFile::modeWrite |
        CFile::typeText)) {
        AfxMessageBox(L"Could not open file for writing.");
        return;
    }

    int count = m_listLog.GetCount();
    for (int i = 0; i < count; i++) {
        CString line;
        m_listLog.GetText(i, line);
        file.WriteString(line + L"\n");
    }

    file.Close();
    AfxMessageBox(L"Log saved successfully.");
}

// -------------------------------------------------------
// READER THREAD — runs in background, reads serial data
// This is the key multithreading concept for the interview
// -------------------------------------------------------
UINT CSerialMonitorDlg::ReaderThread(LPVOID pParam)
{
    CSerialMonitorDlg* pDlg = static_cast<CSerialMonitorDlg*>(pParam);

    char buffer[256];
    DWORD bytesRead = 0;

    // OVERLAPPED struct required for FILE_FLAG_OVERLAPPED
    OVERLAPPED ov = { 0 };
    ov.hEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);

    while (pDlg->m_bRunning &&
        pDlg->m_hSerial != INVALID_HANDLE_VALUE)
    {
        ZeroMemory(buffer, sizeof(buffer));
        bytesRead = 0;

        BOOL result = ReadFile(
            pDlg->m_hSerial,
            buffer,
            sizeof(buffer) - 1,
            &bytesRead,
            &ov           // Overlapped I/O
        );

        if (!result) {
            DWORD err = GetLastError();
            if (err == ERROR_IO_PENDING) {
                // Wait up to 100ms for data; loop again if nothing arrives
                DWORD wait = WaitForSingleObject(ov.hEvent, 100);
                if (wait == WAIT_OBJECT_0) {
                    GetOverlappedResult(
                        pDlg->m_hSerial, &ov, &bytesRead, FALSE);
                }
                else {
                    ResetEvent(ov.hEvent);
                    continue; // timeout — check m_bRunning again
                }
            }
            else {
                // Real error (e.g. port unplugged)
                break;
            }
        }

        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            CString received(buffer);
            received.TrimRight(L"\r\n");
            if (!received.IsEmpty()) {
                // Post to UI thread — NEVER update UI directly from here
                pDlg->LogMessage(L"[RECV] " + received);
            }
        }

        ResetEvent(ov.hEvent);
    }

    CloseHandle(ov.hEvent);
    return 0;
}