#pragma once
#include <afxwin.h>

// Custom Windows message for thread-safe UI update
#define WM_SERIAL_DATA (WM_USER + 1)

class CSerialMonitorDlg : public CDialogEx
{
public:
    CSerialMonitorDlg(CWnd* pParent = nullptr);
    ~CSerialMonitorDlg();

    enum { IDD = IDD_SERIALMONITOR_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()

public:
    // UI Controls
    CComboBox   m_comboPort;
    CComboBox   m_comboBaud;
    CComboBox   m_comboParity;
    CListBox    m_listLog;
    CEdit       m_editSend;
    CStatic     m_staticStatus;

    // Serial port handle
    HANDLE      m_hSerial;

    // Reader thread
    CWinThread* m_pReaderThread;

    // Flag to signal thread to stop
    volatile bool m_bRunning;

    // Methods
    bool OpenSerialPort(const CString& port, DWORD baud, BYTE parity);
    void CloseSerialPort();
    void LogMessage(const CString& msg);
    void UpdateStatus(const CString& status);

    // Button handlers
    afx_msg void OnBtnConnect();
    afx_msg void OnBtnDisconnect();
    afx_msg void OnBtnSend();
    afx_msg void OnBtnSave();

    // Handler for data arriving from reader thread
    afx_msg LRESULT OnSerialData(WPARAM wParam, LPARAM lParam);

    // Static thread function
    static UINT ReaderThread(LPVOID pParam);
};