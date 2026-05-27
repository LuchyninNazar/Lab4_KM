#include <iostream>
#include <vector>
#include <windows.h>

using namespace std;

#define N 3

struct ThreadData {
    HANDLE hPipeWrite;
    HANDLE hPipeRead;
    HANDLE hEventFinished;
    HANDLE hMutex;
    double matrix[N][N + 1];
};

DWORD WINAPI Producer(LPVOID lpParam) {
    ThreadData* data = (ThreadData*)lpParam;

    WaitForSingleObject(data->hMutex, INFINITE);
    cout << "Producer: Processing matrix..." << endl;
    ReleaseMutex(data->hMutex);

    for (int i = 0; i < N; i++) {
        for (int k = i + 1; k < N; k++) {
            double c = -data->matrix[k][i] / data->matrix[i][i];
            for (int j = i; j <= N; j++) {
                if (i == j) data->matrix[k][j] = 0;
                else data->matrix[k][j] += c * data->matrix[i][j];
            }
        }
    }

    DWORD written;
    WriteFile(data->hPipeWrite, data->matrix, sizeof(data->matrix), &written, NULL);

    WaitForSingleObject(data->hMutex, INFINITE);
    cout << "Producer: Done. Data sent." << endl;
    ReleaseMutex(data->hMutex);

    SetEvent(data->hEventFinished);
    return 0;
}

DWORD WINAPI Consumer(LPVOID lpParam) {
    ThreadData* data = (ThreadData*)lpParam;

    WaitForSingleObject(data->hMutex, INFINITE);
    cout << "Consumer: Waiting..." << endl;
    ReleaseMutex(data->hMutex);

    WaitForSingleObject(data->hEventFinished, INFINITE);

    double receivedMatrix[N][N + 1];
    DWORD read;
    ReadFile(data->hPipeRead, receivedMatrix, sizeof(receivedMatrix), &read, NULL);

    double x[N];
    for (int i = N - 1; i >= 0; i--) {
        x[i] = receivedMatrix[i][N] / receivedMatrix[i][i];
        for (int k = i - 1; k >= 0; k--) {
            receivedMatrix[k][N] -= receivedMatrix[k][i] * x[i];
        }
    }

    WaitForSingleObject(data->hMutex, INFINITE);
    cout << "Consumer: Results:" << endl;
    for (int i = 0; i < N; i++) {
        cout << "  x" << i << " = " << x[i] << endl;
    }
    ReleaseMutex(data->hMutex);

    return 0;
}

int main() {
    ThreadData data;
    data.hMutex = CreateMutex(NULL, FALSE, NULL);
    data.hEventFinished = CreateEvent(NULL, TRUE, FALSE, NULL);
    CreatePipe(&data.hPipeRead, &data.hPipeWrite, NULL, 0);

    double initialMatrix[N][N + 1] = {
        {3, 2, -4, 3},
        {2, 3, 3, 15},
        {5, -3, 1, 14}
    };
    memcpy(data.matrix, initialMatrix, sizeof(initialMatrix));

    HANDLE hThreads[2];
    hThreads[0] = CreateThread(NULL, 0, Producer, &data, 0, NULL);
    hThreads[1] = CreateThread(NULL, 0, Consumer, &data, 0, NULL);

    WaitForMultipleObjects(2, hThreads, TRUE, INFINITE);

    cout << endl << "Finished." << endl;

    for (int i = 0; i < 2; i++) CloseHandle(hThreads[i]);
    CloseHandle(data.hPipeRead);
    CloseHandle(data.hPipeWrite);
    CloseHandle(data.hEventFinished);
    CloseHandle(data.hMutex);

    system("pause");
    return 0;
}