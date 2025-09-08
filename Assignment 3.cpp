#include <iostream>
#include <windows.h>
#include <string>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    // Check if this is the child process
    if (argc > 1 && string(argv[1]) == "child") {
        // Child process code
        cout << "Child Process ID: " << GetCurrentProcessId() << endl;

        // Get the pipe handle passed from parent
        HANDLE hPipe = (HANDLE)atoll(argv[2]);

        // Reconstruct the array from command line arguments
        int array[20];
        for (int i = 0; i < 20; i++) {
            array[i] = atoi(argv[3 + i]);
        }

        // Find minimum in second half (elements 10-19)
        int childMin = array[10];
        for (int i = 11; i < 20; i++) {
            if (array[i] < childMin) {
                childMin = array[i];
            }
        }

        cout << "Child Process - Minimum in second half: " << childMin << endl;

        // Write the minimum to the pipe
        DWORD bytesWritten;
        if (!WriteFile(hPipe, &childMin, sizeof(int), &bytesWritten, NULL)) {
            cerr << "Child: Failed to write to pipe. Error: " << GetLastError() << endl;
        }

        // Close the pipe handle
        CloseHandle(hPipe);

        return 0;
    }

    // Parent process code
    cout << "Parent Process ID: " << GetCurrentProcessId() << endl;

    // Initialize random number generator
    srand(time(0));

    // Create and fill array with random numbers
    int array[20];
    cout << "\nGenerated Array: ";
    for (int i = 0; i < 20; i++) {
        array[i] = rand() % 100 + 1; // Random numbers between 1 and 100
        cout << array[i] << " ";
    }
    cout << endl << endl;

    // Create anonymous pipe
    HANDLE hReadPipe, hWritePipe;
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) {
        cerr << "Failed to create pipe. Error: " << GetLastError() << endl;
        return 1;
    }

    // Prepare command line for child process
    stringstream cmdLine;
    cmdLine << argv[0] << " child " << (unsigned long long)hWritePipe;

    // Add array elements to command line
    for (int i = 0; i < 20; i++) {
        cmdLine << " " << array[i];
    }

    // Create child process
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // Convert stringstream to char array for CreateProcess
    string cmdStr = cmdLine.str();
    vector<char> cmdBuffer(cmdStr.begin(), cmdStr.end());
    cmdBuffer.push_back('\0');

    if (!CreateProcessA(
        NULL,                   // Application name
        cmdBuffer.data(),       // Command line
        NULL,                   // Process security attributes
        NULL,                   // Thread security attributes
        TRUE,                   // Inherit handles
        0,                      // Creation flags
        NULL,                   // Environment
        NULL,                   // Current directory
        &si,                    // Startup info
        &pi                     // Process info
    )) {
        cerr << "Failed to create child process. Error: " << GetLastError() << endl;
        CloseHandle(hReadPipe);
        CloseHandle(hWritePipe);
        return 1;
    }

    // Close the write end of the pipe in parent (not needed)
    CloseHandle(hWritePipe);

    // Find minimum in first half (elements 0-9)
    int parentMin = array[0];
    for (int i = 1; i < 10; i++) {
        if (array[i] < parentMin) {
            parentMin = array[i];
        }
    }

    cout << "Parent Process - Minimum in first half: " << parentMin << endl;

    // Wait for child process to complete
    WaitForSingleObject(pi.hProcess, INFINITE);

    // Read the minimum from child through pipe
    int childMin;
    DWORD bytesRead;
    if (!ReadFile(hReadPipe, &childMin, sizeof(int), &bytesRead, NULL)) {
        cerr << "Parent: Failed to read from pipe. Error: " << GetLastError() << endl;
        CloseHandle(hReadPipe);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return 1;
    }

    // Calculate overall minimum
    int overallMin = (parentMin < childMin) ? parentMin : childMin;

    cout << "\n========== RESULTS ==========" << endl;
    cout << "Parent found minimum: " << parentMin << " (PID: " << GetCurrentProcessId() << ")" << endl;
    cout << "Child found minimum: " << childMin << " (from child process)" << endl;
    cout << "Overall minimum of the array: " << overallMin << endl;

    // Clean up
    CloseHandle(hReadPipe);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    return 0;
}
