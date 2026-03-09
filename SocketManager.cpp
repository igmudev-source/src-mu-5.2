// SocketManager.cpp: implementation of the CSocketManager class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "SocketManager.h"
#include "HackCheck.h"
#include "IpManager.h"
#include "Log.h"
#include "PacketManager.h"
#include "Protect.h"
#include "Protocol.h"
#include "SerialCheck.h"
#include "User.h"
#include "Util.h"
#if(ANTIHACKGGNEW)
#include "APIGameGuard.h"
#endif
#include "ItemSerialLock.h"
#include "IGMU_CustomItemBank.h"

CSocketManager gSocketManager;
#include <string>
#include <sstream>
#include <iomanip>
//#include "AntiFlood.h"
std::string ConvertBytesToReadable(double bytes)
{
	std::ostringstream oss;
	oss << std::fixed << std::setprecision(2);

	if (bytes < 1024) {
		oss << bytes << " B";
	}
	else if (bytes < 1024 * 1024) {
		oss << (bytes / 1024.0) << " KB";
	}
	else {
		oss << (bytes / (1024.0 * 1024.0)) << " MB";
	}
	return oss.str();
}

DWORD CacheTimeSendRecv = 0;

CSocketManager::CSocketManager() // OK
{
	this->m_listen = INVALID_SOCKET;

	this->m_CompletionPort = 0;

	this->m_port = 0;

	this->m_ServerAcceptThread = 0;

	for (int n = 0; n < MAX_SERVER_WORKER_THREAD; n++)
	{
		this->m_ServerWorkerThread[n] = 0;
	}

	this->m_ServerWorkerThreadCount = 0;

	this->m_ServerQueueSemaphore = 0;

	this->m_ServerQueueThread = 0;

	this->m_ByteSend = 0;
	this->m_ByteRecv = 0;
}

CSocketManager::~CSocketManager() // OK
{
	this->Clean();
}

bool CSocketManager::Start(WORD port) // OK
{
	PROTECT_START

		this->m_port = port;

	if (this->CreateListenSocket() == 0)
	{
		this->Clean();
		return 0;
	}

	if (this->CreateCompletionPort() == 0)
	{
		this->Clean();
		return 0;
	}

	if (this->CreateAcceptThread() == 0)
	{
		this->Clean();
		return 0;
	}

	if (this->CreateWorkerThread() == 0)
	{
		this->Clean();
		return 0;
	}

	if (this->CreateServerQueue() == 0)
	{
		this->Clean();
		return 0;
	}

	PROTECT_FINAL

		gLog.Output(LOG_CONNECT, "[SocketManager] Server started at port [%d]", this->m_port);
	return 1;
}

void CSocketManager::Clean() // OK
{
	if (this->m_ServerQueueThread != 0)
	{
		TerminateThread(this->m_ServerQueueThread, 0);
		CloseHandle(this->m_ServerQueueThread);
		this->m_ServerQueueThread = 0;
	}

	if (this->m_ServerQueueSemaphore != 0)
	{
		CloseHandle(this->m_ServerQueueSemaphore);
		this->m_ServerQueueSemaphore = 0;
	}

	this->m_ServerQueue.ClearQueue();

	for (DWORD n = 0; n < MAX_SERVER_WORKER_THREAD; n++)
	{
		if (this->m_ServerWorkerThread[n] != 0)
		{
			TerminateThread(this->m_ServerWorkerThread[n], 0);
			CloseHandle(this->m_ServerWorkerThread[n]);
			this->m_ServerWorkerThread[n] = 0;
		}
	}

	if (this->m_ServerAcceptThread != 0)
	{
		TerminateThread(this->m_ServerAcceptThread, 0);
		CloseHandle(this->m_ServerAcceptThread);
		this->m_ServerAcceptThread = 0;
	}

	if (this->m_CompletionPort != 0)
	{
		CloseHandle(this->m_CompletionPort);
		this->m_CompletionPort = 0;
	}

	if (this->m_listen != INVALID_SOCKET)
	{
		closesocket(this->m_listen);
		this->m_listen = INVALID_SOCKET;
	}
}

bool CSocketManager::CreateListenSocket() // OK
{
	if ((this->m_listen = WSASocket(AF_INET, SOCK_STREAM, 0, 0, 0, WSA_FLAG_OVERLAPPED)) == INVALID_SOCKET)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] WSASocket() failed with error: %d", WSAGetLastError());
		return 0;
	}

	SetSocketBufferSize(this->m_listen, MAX_MAIN_PACKET_SIZE, MAX_MAIN_PACKET_SIZE);

	SOCKADDR_IN SocketAddr;

	SocketAddr.sin_family = AF_INET;
	SocketAddr.sin_addr.s_addr = htonl(0);
	SocketAddr.sin_port = htons(this->m_port);

	if (bind(this->m_listen, (sockaddr*)&SocketAddr, sizeof(SocketAddr)) == SOCKET_ERROR)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] bind() failed with error: %d", WSAGetLastError());
		return 0;
	}

	if (listen(this->m_listen, SOMAXCONN) == SOCKET_ERROR)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] listen() failed with error: %d", WSAGetLastError());
		return 0;
	}

	return 1;
}

bool CSocketManager::CreateCompletionPort() // OK
{
	SOCKET socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_IP);

	if (socket == INVALID_SOCKET)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] socket() failed with error: %d", WSAGetLastError());
		return 0;
	}

	if ((this->m_CompletionPort = CreateIoCompletionPort((HANDLE)socket, 0, 0, 0)) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] CreateIoCompletionPort() failed with error: %d", GetLastError());
		closesocket(socket);
		return 0;
	}

	closesocket(socket);
	return 1;
}

bool CSocketManager::CreateAcceptThread() // OK
{
	if ((this->m_ServerAcceptThread = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)this->ServerAcceptThread, this, 0, 0)) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] CreateThread() failed with error: %d", GetLastError());
		return 0;
	}

	if (SetThreadPriority(this->m_ServerAcceptThread, THREAD_PRIORITY_NORMAL) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] SetThreadPriority() failed with error: %d", GetLastError());
		return 0;
	}

	return 1;
}

bool CSocketManager::CreateWorkerThread() // OK
{
	SYSTEM_INFO SystemInfo;

	GetSystemInfo(&SystemInfo);

	this->m_ServerWorkerThreadCount = ((SystemInfo.dwNumberOfProcessors > MAX_SERVER_WORKER_THREAD) ? MAX_SERVER_WORKER_THREAD : SystemInfo.dwNumberOfProcessors);

	for (DWORD n = 0; n < this->m_ServerWorkerThreadCount; n++)
		//for (DWORD n = 0; n < 1; n++)
	{
		if ((this->m_ServerWorkerThread[n] = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)this->ServerWorkerThread, this, 0, 0)) == 0)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] CreateThread() failed with error: %d", GetLastError());
			return 0;
		}

		if (SetThreadPriority(this->m_ServerWorkerThread[n], THREAD_PRIORITY_ABOVE_NORMAL) == 0)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] SetThreadPriority() failed with error: %d", GetLastError());
			return 0;
		}
	}

	return 1;
}

bool CSocketManager::CreateServerQueue() // OK
{
	if ((this->m_ServerQueueSemaphore = CreateSemaphore(0, 0, MAX_QUEUE_SIZE, 0)) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] CreateSemaphore() failed with error: %d", GetLastError());
		return 0;
	}

	if ((this->m_ServerQueueThread = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)this->ServerQueueThread, this, 0, 0)) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] CreateThread() failed with error: %d", GetLastError());
		return 0;
	}

	if (SetThreadPriority(this->m_ServerQueueThread, THREAD_PRIORITY_ABOVE_NORMAL) == 0)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] SetThreadPriority() failed with error: %d", GetLastError());
		return 0;
	}

	return 1;
}


void CSocketManager::Disconnect(int index) // OK
{
	this->m_critical.lock();

	if (OBJECT_USER_RANGE(index) == 0)
	{
		this->m_critical.unlock();
		return;
	}

	LPOBJ lpObj = &gObj[index];

	if (gObj[index].Socket == INVALID_SOCKET)
	{
		this->m_critical.unlock();
		return;
	}

	if (gObj[index].Connected == OBJECT_OFFLINE)
	{
		this->m_critical.unlock();
		return;
	}

	if (closesocket(gObj[index].Socket) == SOCKET_ERROR && WSAGetLastError() != WSAENOTSOCK)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] closesocket() failed with error: %d", WSAGetLastError());
		this->m_critical.unlock();
		return;
	}

	std::list<std::vector<BYTE>>().swap(gObj[index].PerSocketContext->IoSendContext.IoSideBuffer.packets);

	gItemSerialLock.UnlockByOwner(index);
	// clear pending + reset tx để không dính aIndex khi tái sử dụng
	gBCustomItemBank.BankPending_Clear(index);
	gBCustomItemBank.ForceResetOnLogout(index);

	gObj[index].Socket = INVALID_SOCKET;

#if(OFFLINE_MODE==TRUE)
	if (gObj[index].m_OfflineSocket == false)
	{
		gObjDel(index);
	}
#else
	gObjDel(index);
#endif
	this->m_critical.unlock();

}


void CSocketManager::OnRecv(int index, DWORD IoSize, IO_RECV_CONTEXT* lpIoContext)
{
	if (OBJECT_USER_RANGE(index) == 0) return;

	if (IoSize == 0)
	{
		this->Disconnect(index);
		return;
	}

	LPOBJ lpObj = &gObj[index];
	PER_SOCKET_CONTEXT* ctx = gObj[index].PerSocketContext;

	ctx->m_critical[eRecv].lock();

#if(ENCRYPT_STATE==1)
	DecryptData(&lpIoContext->IoMainBuffer.buff[lpIoContext->IoMainBuffer.size], IoSize);
#endif

	lpIoContext->IoMainBuffer.size += IoSize;


	int StatusRecv = this->DataRecv(index, &lpIoContext->IoMainBuffer);
	if (StatusRecv == 0)
	{
		ctx->m_critical[eRecv].unlock();
		this->Disconnect(index);
		return;
	}
	if (StatusRecv != 1)
	{
		gLog.Output(LOG_CONNECT, "[Onrecv] [%s] -> StatusRecv = %d", this->GetName(index), StatusRecv);
		ctx->m_critical[eRecv].unlock();
		return;
	}

	lpIoContext->wsabuf.buf = (char*)&lpIoContext->IoMainBuffer.buff[lpIoContext->IoMainBuffer.size];
	lpIoContext->wsabuf.len = MAX_MAIN_PACKET_SIZE - lpIoContext->IoMainBuffer.size;
	lpIoContext->IoType = IO_RECV;

	DWORD RecvSize = 0, Flags = 0;
	if (WSARecv(lpObj->Socket, &lpIoContext->wsabuf, 1, &RecvSize, &Flags, &lpIoContext->overlapped, 0) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != WSA_IO_PENDING)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] WSARecv() failed with error: %d", WSAGetLastError());
			ctx->m_critical[eRecv].unlock();
			this->Disconnect(index);
			return;
		}
	}

	ctx->m_critical[eRecv].unlock();
}


int CALLBACK CSocketManager::ServerAcceptCondition(IN LPWSABUF lpCallerId, IN LPWSABUF lpCallerData, IN OUT LPQOS lpSQOS, IN OUT LPQOS lpGQOS, IN LPWSABUF lpCalleeId, OUT LPWSABUF lpCalleeData, OUT GROUP FAR* g, CSocketManager* lpSocketManager) // OK
{
	SOCKADDR_IN* SocketAddr = (SOCKADDR_IN*)lpCallerId->buf;

	if (gIpManager.CheckIpAddress(inet_ntoa(SocketAddr->sin_addr)) == 0)
	{
		return CF_REJECT;
	}

	return CF_ACCEPT;
}


DWORD WINAPI CSocketManager::ServerAcceptThread(CSocketManager* lpSocketManager)
{
	SOCKADDR_IN SocketAddr;
	int SocketAddrSize = sizeof(SocketAddr);

	while (true)
	{
		SOCKET socket = WSAAccept(lpSocketManager->m_listen,
			(sockaddr*)&SocketAddr,
			&SocketAddrSize,
			(LPCONDITIONPROC)&lpSocketManager->ServerAcceptCondition,
			(DWORD)lpSocketManager);

		if (socket == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] WSAAccept() failed with error: %d", WSAGetLastError());
			continue;
		}

		lpSocketManager->m_critical.lock();
		//===
		/*gAntiFlood.AddIpAddress(inet_ntoa(SocketAddr.sin_addr));

		if (gAntiFlood.CheckFlood(inet_ntoa(SocketAddr.sin_addr)) == 0)
		{
			closesocket(socket);
			lpSocketManager->m_critical.unlock();
			continue;
		}*/
		//====
		int index = gObjAddSearch(socket, inet_ntoa(SocketAddr.sin_addr));

		if (index == -1)
		{
			closesocket(socket);
			lpSocketManager->m_critical.unlock();
			continue;
		}

#if(ANTIHACKGGNEW) 
		XTAntihackAddIpAddress(inet_ntoa(SocketAddr.sin_addr));

		if (XTAntihackCheckFlood(inet_ntoa(SocketAddr.sin_addr)) == 0)
		{
			closesocket(socket);
			lpSocketManager->m_critical.unlock();
			continue;
		}
#endif


		if (CreateIoCompletionPort((HANDLE)socket, lpSocketManager->m_CompletionPort, index, 0) == 0)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] CreateIoCompletionPort() failed with error: %d", GetLastError());
			closesocket(socket);
			lpSocketManager->m_critical.unlock();
			continue;
		}

		if (gObjAdd(socket, inet_ntoa(SocketAddr.sin_addr), index) == -1)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] gObjAdd() failed with error: %d", GetLastError());
			closesocket(socket);
			lpSocketManager->m_critical.unlock();
			continue;
		}


		PER_SOCKET_CONTEXT* ctx = gObj[index].PerSocketContext;
		

		ctx->Socket = socket;
		ctx->Index = index;


		memset(&ctx->IoRecvContext.overlapped, 0, sizeof(ctx->IoRecvContext.overlapped));
		ctx->IoRecvContext.wsabuf.buf = (char*)ctx->IoRecvContext.IoMainBuffer.buff;
		ctx->IoRecvContext.wsabuf.len = MAX_MAIN_PACKET_SIZE;
		ctx->IoRecvContext.IoType = IO_RECV;
		ctx->IoRecvContext.IoSize = 0;
		ctx->IoRecvContext.IoMainBuffer.size = 0;

		memset(&ctx->IoSendContext.overlapped, 0, sizeof(ctx->IoSendContext.overlapped));
		ctx->IoSendContext.wsabuf.buf = (char*)ctx->IoSendContext.IoMainBuffer.buff;
		ctx->IoSendContext.wsabuf.len = MAX_MAIN_PACKET_SIZE;
		ctx->IoSendContext.IoType = IO_SEND;
		ctx->IoSendContext.IoSize = 0;
		ctx->IoSendContext.IoMainBuffer.size = 0;
		//ctx->IoSendContext.IoSideBuffer.packets.clear();
		//std::list<std::vector<BYTE>>().swap(ctx->IoSendContext.IoSideBuffer.packets);
		ctx->IoSendContext.IoSideBuffer.total_size = 0;


		DWORD RecvSize = 0, Flags = 0;
		if (WSARecv(socket, &ctx->IoRecvContext.wsabuf, 1, &RecvSize, &Flags, &ctx->IoRecvContext.overlapped, 0) == SOCKET_ERROR)
		{
			if (WSAGetLastError() != WSA_IO_PENDING)
			{
				gLog.Output(LOG_CONNECT, "[SocketManager] WSARecv() failed with error: %d", WSAGetLastError());
				lpSocketManager->Disconnect(index);
				lpSocketManager->m_critical.unlock();
				continue;
			}
		}

		GCConnectClientSend(index, 1);
		lpSocketManager->m_critical.unlock();
	}

	return 0;
}

DWORD WINAPI CSocketManager::ServerWorkerThread(CSocketManager* lpSocketManager) // OK
{
	DWORD IoSize;
	DWORD index;
	LPOVERLAPPED lpOverlapped;

	while (true)
	{
		if (GetQueuedCompletionStatus(lpSocketManager->m_CompletionPort, &IoSize, &index, &lpOverlapped, INFINITE) == 0)
		{
			if (lpOverlapped == 0 || (GetLastError() != ERROR_NETNAME_DELETED && GetLastError() != ERROR_CONNECTION_ABORTED && GetLastError() != ERROR_OPERATION_ABORTED && GetLastError() != ERROR_SEM_TIMEOUT))
			{
				lpSocketManager->m_critical.lock();
				gLog.Output(LOG_CONNECT, "[SocketManager] GetQueuedCompletionStatus() failed with error: %d", GetLastError());
				lpSocketManager->m_critical.unlock();
				return 0;
			}
		}

		lpSocketManager->m_critical.lock();

		if (IoSize == 0 && index == 0 && lpOverlapped == 0)
		{
			lpSocketManager->m_critical.unlock();
			return 0;
		}

		IO_CONTEXT* lpIoContext = (IO_CONTEXT*)lpOverlapped;

		switch (lpIoContext->IoType)
		{
		case IO_RECV:
			lpSocketManager->OnRecv(index, IoSize, (IO_RECV_CONTEXT*)lpIoContext);
			break;
		case IO_SEND:
			lpSocketManager->OnSend(index, IoSize, (IO_SEND_CONTEXT*)lpIoContext);
			break;
		}

		lpSocketManager->m_critical.unlock();
	}

	return 0;
}
DWORD GetTickcClear = 0;
DWORD WINAPI CSocketManager::ServerQueueThread(CSocketManager* lpSocketManager) // OK
{
	while (true)
	{
		if (GetTickCount() > GetTickcClear)
		{
			GetTickcClear = GetTickCount() + 1000;
			lpSocketManager->m_ByteSend = 0;
			lpSocketManager->m_ByteRecv = 0;
		}

		if (WaitForSingleObject(lpSocketManager->m_ServerQueueSemaphore, INFINITE) == WAIT_FAILED)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] WaitForSingleObject() failed with error: %d", GetLastError());
			break;
		}

		QUEUE_INFO QueueInfo;

		if (lpSocketManager->m_ServerQueue.GetFromQueue(&QueueInfo) != 0)
		{
			if (OBJECT_RANGE(QueueInfo.index) != 0 && gObj[QueueInfo.index].Connected != OBJECT_OFFLINE)
			{
				ProtocolCore(QueueInfo.head, QueueInfo.buff, QueueInfo.size, QueueInfo.index, QueueInfo.encrypt, QueueInfo.serial);
			}
		}

	}

	return 0;
}

int CSocketManager::GetQueueSize() // OK
{

	return (int)this->m_ServerQueue.GetQueueSize();
}


void CSocketManager::GetTotalPendingSendSize()
{
	DWORD totalSend = 0;
	DWORD totalRecv = 0;

	for (int i = 0; i < MAX_OBJECT; i++)
	{
		if (OBJECT_USER_RANGE(i) && gObj[i].Connected != OBJECT_OFFLINE)
		{
			totalSend += (int)gObj[i].PerSocketContext->IoSendContext.IoSideBuffer.total_size;
			totalRecv += (int)(gObj[i].PerSocketContext->IoRecvContext.IoSize + gObj[i].PerSocketContext->IoRecvContext.IoMainBuffer.size);
		}
	}
	this->m_ByteSend = totalSend;
	this->m_ByteRecv = totalRecv;
}


static inline int BuildSendChunk(IO_SEND_CONTEXT* sendCtx, BYTE* outBuff, int outBuffCap)
{
	int total = 0;

	while (!sendCtx->IoSideBuffer.packets.empty())
	{
		const std::vector<BYTE>& pkt = sendCtx->IoSideBuffer.packets.front();
		int pktSize = (int)pkt.size();

		if (pktSize > MAX_MAIN_PACKET_SIZE)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] Single packet exceeds 16KB (Size: %d)", pktSize);
			return -1; 
		}


		if (total + pktSize > MAX_MAIN_PACKET_SIZE)
		{
			break; 
		}


		memcpy(outBuff + total, pkt.data(), pktSize);
		total += pktSize;

		sendCtx->IoSideBuffer.total_size -= pktSize;
		sendCtx->IoSideBuffer.packets.pop_front();
	}

	return total;
}


bool CSocketManager::DataSend(int index, BYTE* lpMsg, int size)
{
	if (OBJECT_USER_RANGE(index) == 0) return 0;
	if (gObj[index].Socket == INVALID_SOCKET) return 0;
	if (gObj[index].Connected == OBJECT_OFFLINE) return 0;

	PER_SOCKET_CONTEXT* ctx = gObj[index].PerSocketContext;
	ctx->m_critical[eSend].lock();

	BYTE raw[MAX_MAIN_PACKET_SIZE];
	BYTE send[MAX_MAIN_PACKET_SIZE];


	memcpy(raw, lpMsg, size);
	memcpy(send, lpMsg, size);

	if (raw[0] == 0xC3)
	{
		raw[1] = gSerialCheck[index].GetSendSerial();
		send[0] = 0xC3;
		size = gPacketManager.Encrypt(&send[2], &raw[1], size - 1) + 2;
		send[1] = size;
	}
	else if (raw[0] == 0xC4)
	{
		raw[2] = gSerialCheck[index].GetSendSerial();
		send[0] = 0xC4;
		size = gPacketManager.Encrypt(&send[3], &raw[2], size - 2) + 3;
		send[1] = HIBYTE(size);
		send[2] = LOBYTE(size);
	}


	if (size > MAX_MAIN_PACKET_SIZE)
	{
		gLog.Output(LOG_CONNECT, "[SocketManager] Max msg size (Type: 1, Index: %d, Size: %d)", index, size);
		ctx->m_critical[eSend].unlock();
		this->Disconnect(index);
		return 0;
	}

#if(ENCRYPT_STATE==1)
	EncryptData(send, size);
#endif

	IO_SEND_CONTEXT* io = &ctx->IoSendContext;


	this->m_ByteSend += size;


	io->IoSideBuffer.packets.push_back(std::vector<BYTE>(send, send + size));
	io->IoSideBuffer.total_size += size;


	if (io->IoSize > 0)
	{
		ctx->m_critical[eSend].unlock();
		return true;
	}


	int chunkSize = BuildSendChunk(io, io->IoMainBuffer.buff, MAX_MAIN_PACKET_SIZE);
	if (chunkSize < 0)
	{
		ctx->m_critical[eSend].unlock();
		this->Disconnect(index);
		return false;
	}

	io->wsabuf.buf = (char*)io->IoMainBuffer.buff;
	io->wsabuf.len = chunkSize;
	io->IoType = IO_SEND;
	io->IoSize = chunkSize;
	io->IoMainBuffer.size = 0;

	DWORD SendSize = 0, Flags = 0;
	if (WSASend(gObj[index].Socket, &io->wsabuf, 1, &SendSize, Flags, &io->overlapped, 0) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != WSA_IO_PENDING)
		{
			gLog.Output(LOG_CONNECT, "[SocketManager] WSASend() failed with error: %d -> index [%d]", WSAGetLastError(), index);
			ctx->m_critical[eSend].unlock();
			this->Disconnect(index);
			return 0;
		}
	}

	ctx->m_critical[eSend].unlock();
	return 1;
}
void CSocketManager::OnSend(int index, DWORD IoSize, IO_SEND_CONTEXT* lpIoContext)
{
	if (OBJECT_USER_RANGE(index) == 0) return;

	if (IoSize == 0)
	{
		this->Disconnect(index);
		return;
	}

	PER_SOCKET_CONTEXT* ctx = gObj[index].PerSocketContext;
	ctx->m_critical[eSend].lock();

	lpIoContext->IoMainBuffer.size += IoSize;

	if (lpIoContext->IoMainBuffer.size >= lpIoContext->IoSize)
	{
		if (!lpIoContext->IoSideBuffer.packets.empty())
		{
			int chunkSize = BuildSendChunk(lpIoContext, lpIoContext->IoMainBuffer.buff, MAX_MAIN_PACKET_SIZE);
			if (chunkSize < 0)
			{
				ctx->m_critical[eSend].unlock();
				this->Disconnect(index);
				return;
			}

			lpIoContext->wsabuf.buf = (char*)lpIoContext->IoMainBuffer.buff;
			lpIoContext->wsabuf.len = (ULONG)chunkSize;
			lpIoContext->IoType = IO_SEND;
			lpIoContext->IoSize = (int)chunkSize;
			lpIoContext->IoMainBuffer.size = 0;

			DWORD SendSize = 0, Flags = 0;
			if (WSASend(ctx->Socket, &lpIoContext->wsabuf, 1, &SendSize, Flags, &lpIoContext->overlapped, 0) == SOCKET_ERROR)
			{
				if (WSAGetLastError() != WSA_IO_PENDING)
				{
					gLog.Output(LOG_CONNECT, "[SocketManager] WSASend() failed with error: %d", WSAGetLastError());
					ctx->m_critical[eSend].unlock();
					this->Disconnect(index);
					return;
				}
			}
		}
		else
		{

			lpIoContext->IoSize = 0;
		}
	}
	else
	{
		lpIoContext->wsabuf.buf = (char*)&lpIoContext->IoMainBuffer.buff[lpIoContext->IoMainBuffer.size];
		lpIoContext->wsabuf.len = lpIoContext->IoSize - lpIoContext->IoMainBuffer.size;
		lpIoContext->IoType = IO_SEND;

		DWORD SendSize = 0, Flags = 0;
		if (WSASend(ctx->Socket, &lpIoContext->wsabuf, 1, &SendSize, Flags, &lpIoContext->overlapped, 0) == SOCKET_ERROR)
		{
			if (WSAGetLastError() != WSA_IO_PENDING)
			{
				gLog.Output(LOG_CONNECT, "[SocketManager] WSASend() failed with error: %d", WSAGetLastError());
				ctx->m_critical[eSend].unlock();
				this->Disconnect(index);
				return;
			}
		}
	}

	ctx->m_critical[eSend].unlock();
}
char* CSocketManager::GetName(int aIndex)
{
	if (OBJECT_USER_RANGE(aIndex) && gObj[aIndex].Connected != OBJECT_OFFLINE)
	{
		return gObj[aIndex].Name;
	}
	return "NoName";
}

CCriticalSection gServerQueueLock; 

int CSocketManager::DataRecv(int index, IO_MAIN_BUFFER* lpIoBuffer)
{

	if (lpIoBuffer->size < 3)
		return 2;

	BYTE* lpMsg = lpIoBuffer->buff;
	int count = 0;

	while (lpIoBuffer->size > 0)
	{
		int size = 0;
		BYTE header = lpMsg[count];
		BYTE head = 0;

		if (header == 0xC1 || header == 0xC3)
		{
			if (lpIoBuffer->size < 2) return 2;
			size = lpMsg[count + 1];
			head = lpMsg[count + 2];
		}
		else if (header == 0xC2 || header == 0xC4)
		{
			if (lpIoBuffer->size < 3) return 2; 
			size = MAKEWORD(lpMsg[count + 2], lpMsg[count + 1]);
			head = lpMsg[count + 3];
		}
		else
		{
			if (OBJECT_USER_RANGE(index) && gObj[index].Connected != OBJECT_OFFLINE)
			{
				gLog.Output(LOG_CONNECT, "[DataRecv] Protocol header error (Index:%d, Header:0x%02X)", index, header);
			}
			else
			{
				gLog.Output(LOG_CONNECT, "[DataRecv] Protocol header error (Index:%d, Header:0x%02X) -> %s", index, header, this->GetName(index));
				return 2;
			}
			return 0;
		}

		if (size < 3 || size > MAX_MAIN_PACKET_SIZE)
		{
			gLog.Output(LOG_CONNECT, "[DataRecv] Invalid packet size (Index:%d, Size:%d)", index, size);
			return 0;
		}


		if (size > lpIoBuffer->size)
			return 2;

		BYTE DecBuff[MAX_MAIN_PACKET_SIZE];
		int DecSize = 0;
		int DecSerial = -1;

		if (header == 0xC3 || header == 0xC4)
		{
		
			if (header == 0xC3)
			{
				DecSize = gPacketManager.Decrypt(&DecBuff[1], &lpMsg[count + 2], (size - 2)) + 1;
				DecSerial = DecBuff[1];
				DecBuff[0] = 0xC1;
				DecBuff[1] = DecSize;
				head = DecBuff[2];
			}
			else
			{
				DecSize = gPacketManager.Decrypt(&DecBuff[2], &lpMsg[count + 3], (size - 3)) + 2;
				DecSerial = DecBuff[2];
				DecBuff[0] = 0xC2;
				DecBuff[1] = HIBYTE(DecSize);
				DecBuff[2] = LOBYTE(DecSize);
				head = DecBuff[3];
			}


			if (DecSize < 3 || DecSize > MAX_MAIN_PACKET_SIZE)
			{
				gLog.Output(LOG_CONNECT, "[DataRecv] Decrypt size error (Index:%d, Size:%d)", index, DecSize);
				return 0;
			}

			if (gPacketManager.AddData(DecBuff, DecSize) == 0 || gPacketManager.ExtractPacket(DecBuff) == 0)
			{
				gLog.Output(LOG_CONNECT, "[DataRecv] Decrypt/Extract lỗi (Index:%d, Header:0x%02X)", index, header);
				return 0;
			}


			QUEUE_INFO QueueInfo;
			QueueInfo.index = index;
			QueueInfo.head = head;
			memcpy(QueueInfo.buff, DecBuff, DecSize);
			QueueInfo.size = DecSize;
			QueueInfo.encrypt = 1;
			QueueInfo.serial = DecSerial;

	
			if (this->m_ServerQueue.AddToQueue(&QueueInfo) != 0)
			{
				gServerQueueLock.lock();
				ReleaseSemaphore(this->m_ServerQueueSemaphore, 1, 0);
				gServerQueueLock.unlock();
			}


		}
		else
		{

			if (gPacketManager.AddData(&lpMsg[count], size) == 0 || gPacketManager.ExtractPacket(DecBuff) == 0)
			{
				gLog.Output(LOG_CONNECT, "[DataRecv] Extract Error (Index:%d, Header:0x%02X) Size(%d)  -> Check (%d) (%d)", index, header, size, gPacketManager.AddData(DecBuff, DecSize), gPacketManager.ExtractPacket(DecBuff));
				return 0;
			}

			QUEUE_INFO QueueInfo;
			QueueInfo.index = index;
			QueueInfo.head = head;
			memcpy(QueueInfo.buff, DecBuff, size);
			QueueInfo.size = size;
			QueueInfo.encrypt = 0;
			QueueInfo.serial = -1;


			if (this->m_ServerQueue.AddToQueue(&QueueInfo) != 0)
			{
				gServerQueueLock.lock();
				ReleaseSemaphore(this->m_ServerQueueSemaphore, 1, 0);
				gServerQueueLock.unlock();
			}

		}

		count += size;
		lpIoBuffer->size -= size;
		this->m_ByteRecv += size;
	}

	if (lpIoBuffer->size > 0 && count > 0)
		memmove(lpMsg, &lpMsg[count], lpIoBuffer->size);

	return 1;
}

void CSocketManager::SetSocketBufferSize(SOCKET sock, int sendBufSize, int recvBufSize)
{
	setsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char*)&sendBufSize, sizeof(sendBufSize));
	setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char*)&recvBufSize, sizeof(recvBufSize));


	int actualSendBuf, actualRecvBuf;
	int optLen = sizeof(int);
	getsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char*)&actualSendBuf, &optLen);
	getsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char*)&actualRecvBuf, &optLen);

}
