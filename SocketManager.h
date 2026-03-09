// SocketManager.h: interface for the CSocketManager class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "CriticalSection.h"
#include "Queue.h"
#include <list>

#define MAX_MAIN_PACKET_SIZE			16384
#define MAX_SIDE_PACKET_SIZE			MAX_MAIN_PACKET_SIZE*2
#define MAX_SERVER_WORKER_THREAD		8
#define MAX_IO_OPERATION				2
#define IO_RECV							0
#define IO_SEND							1

struct IO_MAIN_BUFFER
{
	BYTE buff[MAX_MAIN_PACKET_SIZE];
	int size;
};


struct IO_SIDE_BUFFER {
	std::list<std::vector<BYTE>> packets;
	int total_size;            
};
struct IO_CONTEXT
{
	WSAOVERLAPPED overlapped;
	WSABUF wsabuf;
	int IoType;
	int IoSize;
};

struct IO_RECV_CONTEXT
{
	WSAOVERLAPPED overlapped;
	WSABUF wsabuf;
	int IoType;
	int IoSize;
	IO_MAIN_BUFFER IoMainBuffer;
};

struct IO_SEND_CONTEXT
{
	WSAOVERLAPPED overlapped;
	WSABUF wsabuf;
	int IoType;
	int IoSize;
	IO_MAIN_BUFFER IoMainBuffer;
	IO_SIDE_BUFFER IoSideBuffer;
};
enum TypeSection
{
	eRecv,
	eSend,
};
struct PER_SOCKET_CONTEXT
{
	SOCKET Socket;
	int Index;
	IO_RECV_CONTEXT IoRecvContext;
	IO_SEND_CONTEXT IoSendContext;
	CCriticalSection m_critical[2];
};

class CSocketManager
{
public:
	CSocketManager();
	virtual ~CSocketManager();
	bool Start(WORD port);
	void Clean();
	bool CreateListenSocket();
	bool CreateCompletionPort();
	bool CreateAcceptThread();
	bool CreateWorkerThread();
	bool CreateServerQueue();
	int DataRecv(int index, IO_MAIN_BUFFER* lpIoBuffer);
	bool DataSend(int index, BYTE* lpMsg, int size);
	void Disconnect(int index);
	void OnRecv(int index, DWORD IoSize, IO_RECV_CONTEXT* lpIoContext);
	void OnSend(int index, DWORD IoSize, IO_SEND_CONTEXT* lpIoContext);
	static int CALLBACK ServerAcceptCondition(IN LPWSABUF lpCallerId, IN LPWSABUF lpCallerData, IN OUT LPQOS lpSQOS, IN OUT LPQOS lpGQOS, IN LPWSABUF lpCalleeId, OUT LPWSABUF lpCalleeData, OUT GROUP FAR* g, CSocketManager* lpSocketManager);
	static DWORD WINAPI ServerAcceptThread(CSocketManager* lpSocketManager);
	static DWORD WINAPI ServerWorkerThread(CSocketManager* lpSocketManager);
	static DWORD WINAPI ServerQueueThread(CSocketManager* lpSocketManager);
	int GetQueueSize();
	void CSocketManager::GetTotalPendingSendSize();
	DWORD m_ByteSend;
	DWORD m_ByteRecv;
	void CSocketManager::SetSocketBufferSize(SOCKET sock, int sendBufSize, int recvBufSize);
	char* CSocketManager::GetName(int aIndex);
private:
	SOCKET m_listen;
	HANDLE m_CompletionPort;
	WORD m_port;
	HANDLE m_ServerAcceptThread;
	HANDLE m_ServerWorkerThread[MAX_SERVER_WORKER_THREAD];
	DWORD m_ServerWorkerThreadCount;
	CQueue m_ServerQueue;
	HANDLE m_ServerQueueSemaphore;
	HANDLE m_ServerQueueThread;
	CCriticalSection m_critical;

};

extern CSocketManager gSocketManager;
