// Protect.cpp: implementation of the CProtect class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "define_global.h"
#include "Protect.h"
#include "UserPanel.h"
#include "ServerInfo.h"
#include "ThemidaSDK.h"
#include "Log.h"
#include "Util.h"
#include "CustomMenu.h"

DWORD TimeDelay = 0;
bool DangGetAut = false;
int NumberAPI = 0;
int RecheckAPI = 180;			//Thoi gian thu lai neu mat ket noi
int CountRecheck = 3;			// Lon hon nay thi se thay doi API
int TimeRecheckLic = 1000;		// Thoi gian check lại Lic

CProtect gProtect;

#if (ISPREMIUN == 2)

CProtect::CProtect() // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

	VM_START

	srand((DWORD)time(0));

	this->m_socket = INVALID_SOCKET;

	memset(this->m_ComputerHardwareId, 0, sizeof(this->m_ComputerHardwareId));

	this->m_EncKey = rand() % 256;

	memset(&this->m_AuthInfo, 0, sizeof(this->m_AuthInfo));

	this->MemoryProtectionStarted = false;
	this->APIProtectionStarted = false;
	this->MaxUser = 10;
	this->PackageType = 1;
	this->LoDe = 1;
	this->AutoVIP = 1;
	this->TradeCoinEx = 1;
	this->USEITEMMAP = 1;
	this->QRBankCode = 1;
	this->TopEffect = 1;
	this->DoiItem = 1;
	this->DauGia = 1;
	this->DamCuoi = 1;
	this->ShopItem = 1;
	this->LogHunter = 1;
	this->MiniGameOTT = 1;
	this->VongQuayMoi = 1;
	this->BauCuaMoi = 1;
	this->MiniMap = 1;
	this->DungLuyen = 1;
	this->TradeMix = 1;
	this->QuestV2 = 1;
	this->TrieuTap = 1;
	this->EpHarmony = 1;
	this->Plugin1 = 1;
	this->Plugin2 = 1;
	this->Plugin3 = 1;
	this->Plugin4 = 1;
	this->Plugin5 = 1;
	this->Plugin6 = 1;
	this->Plugin7 = 1;
	this->Plugin8 = 1;
	this->Plugin9 = 1;
	this->Plugin10 = 1;
	this->Plugin11 = 1;
	this->Plugin12 = 1;
	this->Plugin13 = 1;
	this->Plugin14 = 1;
	this->Plugin15 = 1;
	this->Plugin16 = 1;
	this->Plugin17 = 1;
	this->Plugin18 = 1;
	this->Plugin19 = 1;
	this->Plugin20 = 1;
	this->NameCheck.clear();
	VM_END

		CLEAR_END

#endif
}

CProtect::~CProtect() // OK
{

}

bool CProtect::GetComputerHardwareId() // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

	VM_START

	DWORD VolumeSerialNumber;

	if (GetVolumeInformation(this->GetEncryptedString(gProtectString1, sizeof(gProtectString1)), 0, 0, &VolumeSerialNumber, 0, 0, 0, 0) == 0)
	{
		return 0;
	}

	UUID uuid;

	UuidCreateSequential(&uuid);

	SYSTEM_INFO SystemInfo;

	GetSystemInfo(&SystemInfo);

	DWORD ComputerHardwareId1 = VolumeSerialNumber ^ 0x12B586FE;

	DWORD ComputerHardwareId2 = *(DWORD*)(&uuid.Data4[2]) ^ 0x5D78A569;

	DWORD ComputerHardwareId3 = ((*(WORD*)(&uuid.Data4[6]) & 0xFFFF) | (SystemInfo.wProcessorArchitecture << 16)) ^ 0xF45BC123;

	DWORD ComputerHardwareId4 = ((SystemInfo.wProcessorLevel & 0xFFFF) | (SystemInfo.wProcessorRevision << 16)) ^ 0xB542D8E1;

	wsprintf(this->m_ComputerHardwareId, this->GetEncryptedString(gProtectString2, sizeof(gProtectString2)), ComputerHardwareId1, ComputerHardwareId2, ComputerHardwareId3, ComputerHardwareId4);

	VM_END

	CLEAR_END

	return 1;

#else

	return 0;

#endif
}
bool CProtect::GetSatus()
{
	if (!DangGetAut) return true;


	if (((GetTickCount() - this->TimeConnectAut) > (1000 * TimeRecheckLic) + 5000) || this->NameCheck.empty() || this->NameCheck.size() < KYTU_AUTHEN /* So luong ky tu*/)
	{
		return false;
	}
	return true;
}
bool CProtect::ConnectToAuthServer(char* IpAddress, WORD port) // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

		VM_START

		if (this->m_socket != INVALID_SOCKET)
		{
			return 0;
		}

	this->m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (this->m_socket == INVALID_SOCKET)
	{
		return 0;
	}

	SOCKADDR_IN target;

	target.sin_family = AF_INET;
	target.sin_port = htons(port);
	target.sin_addr.s_addr = inet_addr(IpAddress);

	if (target.sin_addr.s_addr == INADDR_NONE)
	{
		HOSTENT* host = gethostbyname(IpAddress);

		if (host != 0)
		{
			memcpy(&target.sin_addr.s_addr, *host->h_addr_list, host->h_length);
		}
	}

	if (connect(this->m_socket, (SOCKADDR*)&target, sizeof(target)) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != WSAEWOULDBLOCK)
		{
			return 0;
		}
	}
	this->TimeConnectAut = GetTickCount();
	VM_END

		CLEAR_END

		return 1;

#else

	return 0;

#endif
}

bool CProtect::AuthServerDataSend(eAuthServerType ServerType) // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

		VM_START

		this->m_EncKey = rand() % 256;

	SDHP_AUTH_SERVER_DATA_SEND pMsg;

	pMsg.type = 0xC1;

	pMsg.size = sizeof(pMsg);

	pMsg.head = 0x00;

	pMsg.EncKey = this->m_EncKey;

	pMsg.ServerType = ServerType;

	pMsg.Online = gObjTotalUser;

	pMsg.ServerPort = gServerInfo.m_ServerPort;

	memcpy(pMsg.ServerVersion, gServerInfo.m_ServerVersion, sizeof(pMsg.ServerVersion));

	memcpy(pMsg.ServerSerial, gServerInfo.m_ServerSerial, sizeof(pMsg.ServerSerial));

	memcpy(pMsg.CustomerName, gServerInfo.m_CustomerName, sizeof(pMsg.CustomerName));

	memcpy(pMsg.CustomerHardwareId, gServerInfo.m_CustomerHardwareId, sizeof(pMsg.CustomerHardwareId));

	GenerateSignature(pMsg.CustomerName, pMsg.CustomerHardwareId, pMsg.ServerSerial, pMsg.Signature);


	// Obfuscate trước khi send
	this->ObfuscateString(pMsg.CustomerName, sizeof(pMsg.CustomerName));
	this->ObfuscateString(pMsg.CustomerHardwareId, sizeof(pMsg.CustomerHardwareId));


	for (int n = 4; n < sizeof(SDHP_AUTH_SERVER_DATA_SEND); n++)
	{
		((BYTE*)&pMsg)[n] ^= pMsg.EncKey + 0x9F;
		((BYTE*)&pMsg)[n] -= 0x69;
	}

	if (send(this->m_socket, (char*)&pMsg, pMsg.size, 0) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != WSAEWOULDBLOCK)
		{
			return 0;
		}
	}

	VM_END

		CLEAR_END

		return 1;

#else

	return 0;

#endif
}
void CProtect::BBErrorMessageBox(char* message, ...) // OK
{
	//gLog.Output(LOG_CONNECT, "gObjDel BBErrorMessageBox");
	gObjAllDisconnect(); //Lock Login

	char buff[256];

	memset(buff, 0, sizeof(buff));

	va_list arg;
	va_start(arg, message);
	vsprintf_s(buff, message, arg);
	va_end(arg);

	MessageBox(0, buff, "Error", MB_OK | MB_ICONERROR);

	//gLog.Output(LOG_CONNECT, "gObjDel ErrorMessageBox");

	gProtect.ErrorMessageBox();
}



void CProtect::StartAuth(eAuthServerType ServerType) // OK
{
#if(BYPASS_LICTEST) 
	this->MaxUser = 1000;
	return;
#endif
#if(PROTECT_STATE==1)

	CLEAR_START

		VM_START

		if (GetTickCount() < TimeDelay || DangGetAut) return; //delay check dang de 15 giay check 1 lan !

	TimeDelay = GetTickCount() + (1000 * TimeRecheckLic);
	DangGetAut = true;
	static DWORD CheckProtectionValue;
	static int ReConnect = 0;

	CHECK_PROTECTION(CheckProtectionValue, 0x10000000)

		if (CheckProtectionValue != 0x10000000)
		{
			memset((void*)&gProtectTable[0], 0, sizeof(gProtectTable));
			memset((void*)&gProtectInsertStart[0], 0, sizeof(gProtectInsertStart));
			memset((void*)&gProtectInsertFinal[0], 0, sizeof(gProtectInsertFinal));
			memset((void*)&gProtectRemoveStart[0], 0, sizeof(gProtectRemoveStart));
			memset((void*)&gProtectRemoveFinal[0], 0, sizeof(gProtectRemoveFinal));
		}

	WSADATA wsa;

	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
	{
		//this->ErrorMessageBox();
		return;
	}



	//LogAdd(LOG_RED, "Debug Check API(%d) %s!", NumberAPI, this->GetEncryptedString(gProtectAPI[NumberAPI], sizeof(gProtectAPI[NumberAPI])));

	//LogAdd(LOG_RED, "[IGMU] Check API (%d) Connect Success !", NumberAPI);

	if (this->ConnectToAuthServer(this->GetEncryptedString(gProtectAPI[NumberAPI], sizeof(gProtectAPI[NumberAPI])), 1150) == 0)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;

		ReConnect++;
		if (ReConnect > CountRecheck)
		{
			ReConnect = 0;
			BBErrorMessageBox("ConnectToAuthServer !");
			return;
		}

		//LogAdd(LOG_RED, "[IGMU] Disconnect API [%d] count (%d), reconnect %ds !", NumberAPI, ReConnect, RecheckAPI);

		NumberAPI++;

		if (NumberAPI > 4)
		{
			NumberAPI = 0;
		}
		TimeDelay = GetTickCount() + (1000 * RecheckAPI);
		goto ActiveOK;
		return;
	}

	if (this->AuthServerDataSend(ServerType) == 0)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox("AuthServerDataSend !");
		return;
	}


	if (recv(this->m_socket, (char*)&this->m_AuthInfo, sizeof(this->m_AuthInfo), 0) != sizeof(SDHP_AUTH_SERVER_DATA_RECV))
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;

		ReConnect++;
		if (ReConnect > CountRecheck)
		{
			ReConnect = 0;
			BBErrorMessageBox("! SDHP_AUTH_SERVER_DATA_RECV !");
			return;
		}


		NumberAPI++;

		if (NumberAPI > 2)
		{
			NumberAPI = 0;
		}
		TimeDelay = GetTickCount() + (1000 * RecheckAPI);
		goto ActiveOK;
		return;
	}

	if (this->m_AuthInfo.EncKey != this->m_EncKey)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox("EncKey !");
		return;
	}

	for (int n = 4; n < sizeof(SDHP_AUTH_SERVER_DATA_RECV); n++)
	{
		((BYTE*)&this->m_AuthInfo)[n] += 0xDA;
		((BYTE*)&this->m_AuthInfo)[n] ^= this->m_AuthInfo.EncKey + 0x25;
	}
	//===Kiem Tra HSD
	if (this->m_AuthInfo.Status == 255)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox(this->GetEncryptedString(gProtectString6, sizeof(gProtectString6)));
		return;
	}

	if (strcmp(this->m_AuthInfo.CustomerName, gServerInfo.m_CustomerName) != 0)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox("CustomerName  [%s] ~ [%s]!", this->m_AuthInfo.CustomerName, gServerInfo.m_CustomerName);
		return;
	}
	//==
	this->NameCheck = this->m_AuthInfo.Name1;
	this->NameCheck += this->m_AuthInfo.Name2;
	this->NameCheck += this->m_AuthInfo.Name3;

	//check lic free
	if (this->m_AuthInfo.Status == 254)
	{
		goto ActiveOK;
		return;
	}

//Next:
	if (this->m_AuthInfo.Status != AUTH_SERVER_STATUS_SUCCESS)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox("Status !");
		return;
	}


	if (this->GetComputerHardwareId() == 0)
	{
		closesocket(this->m_socket);
		this->m_socket = INVALID_SOCKET;
		//this->ErrorMessageBox();
		BBErrorMessageBox("GetComputerHardwareId !");
		return;
	}

	if (!strcmp(gServerInfo.m_CustomerName, "IGMUTEST") == 0)
	{
		if (strcmp(this->m_AuthInfo.CustomerHardwareId, this->m_ComputerHardwareId) != 0)
		{
			closesocket(this->m_socket);
			this->m_socket = INVALID_SOCKET;
			//this->ErrorMessageBox();
			BBErrorMessageBox("CustomerHardwareId !");
			return;
		}
	}

	this->AntihackGS = this->m_AuthInfo.PackageType;
	this->MaxUser = this->m_AuthInfo.MaxUser;
	this->BauCuaMoi = this->m_AuthInfo.BauCuaMoi;
	this->LoDe = this->m_AuthInfo.LoDe;
	this->AutoVIP = this->m_AuthInfo.AutoVIP;
	this->TradeCoinEx = this->m_AuthInfo.TradeCoinEx;
	this->USEITEMMAP = this->m_AuthInfo.USEITEMMAP;
	this->QRBankCode = this->m_AuthInfo.QRBankCode;
	this->TopEffect = this->m_AuthInfo.TopEffect;
	this->DoiItem = this->m_AuthInfo.DoiItem;
	this->DauGia = this->m_AuthInfo.DauGia;
	this->DamCuoi = this->m_AuthInfo.DamCuoi;
	this->ShopItem = this->m_AuthInfo.ShopItem;
	this->LogHunter = this->m_AuthInfo.LogHunter;
	this->MiniGameOTT = this->m_AuthInfo.MiniGameOTT;
	this->VongQuayMoi = this->m_AuthInfo.VongQuayMoi;
	this->DungLuyen = this->m_AuthInfo.DungLuyen;
	this->TradeMix = this->m_AuthInfo.TradeMix;
	this->QuestV2 = this->m_AuthInfo.QuestV2;
	this->TrieuTap = this->m_AuthInfo.TrieuTap;
	this->EpHarmony = this->m_AuthInfo.EpHarmony;
	this->Plugin1 = this->m_AuthInfo.Plugin1;
	this->Plugin2 = this->m_AuthInfo.Plugin2;
	this->Plugin3 = this->m_AuthInfo.Plugin3;
	this->Plugin4 = this->m_AuthInfo.Plugin4;
	this->Plugin5 = this->m_AuthInfo.Plugin5;
	this->Plugin6 = this->m_AuthInfo.Plugin6;
	this->Plugin7 = this->m_AuthInfo.Plugin7;
	this->Plugin8 = this->m_AuthInfo.Plugin8;
	this->Plugin9 = this->m_AuthInfo.Plugin9;
	this->Plugin10 = this->m_AuthInfo.Plugin10;
	this->Plugin11 = this->m_AuthInfo.Plugin11;
	this->Plugin12 = this->m_AuthInfo.Plugin12;
	this->Plugin13 = this->m_AuthInfo.Plugin13;
	this->Plugin14 = this->m_AuthInfo.Plugin14;
	this->Plugin15 = this->m_AuthInfo.Plugin15;
	this->Plugin16 = this->m_AuthInfo.Plugin16;
	this->Plugin17 = this->m_AuthInfo.Plugin17;
	this->Plugin18 = this->m_AuthInfo.Plugin18;
	this->Plugin19 = this->m_AuthInfo.Plugin19;
	this->Plugin20 = this->m_AuthInfo.Plugin20;


	NumberAPI = 0;
ActiveOK:
	DangGetAut = false;
	this->ReleaseBlock(0);

	closesocket(this->m_socket);

	this->m_socket = INVALID_SOCKET;

	memset(this->m_ComputerHardwareId, 0, sizeof(this->m_ComputerHardwareId));

	ZeroMemory(&this->m_AuthInfo, sizeof(this->m_AuthInfo));

	memset(this->m_AuthInfo.CustomerName, 0, sizeof(this->m_AuthInfo.CustomerName));

	memset(this->m_AuthInfo.CustomerHardwareId, 0, sizeof(this->m_AuthInfo.CustomerHardwareId));


	VM_END
		CLEAR_END

#endif
}

inline void CProtect::ErrorMessageBox() // OK
{
#if(PROTECT_STATE==1)

	memset(this->m_ComputerHardwareId, 0, sizeof(this->m_ComputerHardwareId));

	memset(&this->m_AuthInfo, 0, sizeof(this->m_AuthInfo));

	/*Conectar = 1;*/
	//if( Conectar == 1 )
	//{
		//MessageBox(0,"Could not authenticate the machine.","Error",MB_ICONSTOP|MB_OK);
		gObjAllDisconnect();
		this->SafeExitProcess();
	//}
#endif
}

inline void CProtect::SafeExitProcess() // OK
{
#if(PROTECT_STATE==1)

	while (true)
	{
		TerminateProcess(GetCurrentProcess(), 0);
		CRASH_APPLICATION_MACRO
	}

#endif
}

void CProtect::ProtectBlock(DWORD size) // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

		VM_START

		static DWORD CheckProtectionValue;

	CHECK_PROTECTION(CheckProtectionValue, 0x10000000)

		if (CheckProtectionValue != 0x10000000)
		{
			memset((void*)&gProtectTable[0], 0, sizeof(gProtectTable));
			memset((void*)&gProtectInsertStart[0], 0, sizeof(gProtectInsertStart));
			memset((void*)&gProtectInsertFinal[0], 0, sizeof(gProtectInsertFinal));
			memset((void*)&gProtectRemoveStart[0], 0, sizeof(gProtectRemoveStart));
			memset((void*)&gProtectRemoveFinal[0], 0, sizeof(gProtectRemoveFinal));
		}

	MODULEINFO ModuleInfo;

	memset(&ModuleInfo, 0, sizeof(ModuleInfo));

	GetModuleInformation(GetCurrentProcess(), GetModuleHandle(0), &ModuleInfo, sizeof(ModuleInfo));

	DWORD start_offset = (DWORD)ModuleInfo.lpBaseOfDll;

	DWORD final_offset = (DWORD)ModuleInfo.lpBaseOfDll + ModuleInfo.SizeOfImage;

	DWORD start_block, final_block;

	while (this->GetInsertStartBlock(start_offset, final_offset, &start_block) != 0 && this->GetInsertFinalBlock(start_block, final_offset, &final_block) != 0)
	{
		this->InsertMemoryMacro((BYTE*)start_block, (BYTE*)&gProtectRemoveStart[0], sizeof(gProtectRemoveStart));

		this->InsertMemoryMacro((BYTE*)final_block, (BYTE*)&gProtectRemoveFinal[0], sizeof(gProtectRemoveFinal));

		this->EncryptBlock((BYTE*)(start_block + sizeof(gProtectInsertStart)), (final_block - (start_block + sizeof(gProtectInsertStart))));

		start_offset = final_block + sizeof(gProtectInsertFinal);
	}

	VM_END

		CLEAR_END

#endif
}

void CProtect::ReleaseBlock(DWORD size) // OK
{
#if(PROTECT_STATE==1)

	CLEAR_START

		VM_START

		static DWORD CheckProtectionValue;

	CHECK_PROTECTION(CheckProtectionValue, 0x10000000)

		if (CheckProtectionValue != 0x10000000)
		{
			memset((void*)&gProtectTable[0], 0, sizeof(gProtectTable));
			memset((void*)&gProtectInsertStart[0], 0, sizeof(gProtectInsertStart));
			memset((void*)&gProtectInsertFinal[0], 0, sizeof(gProtectInsertFinal));
			memset((void*)&gProtectRemoveStart[0], 0, sizeof(gProtectRemoveStart));
			memset((void*)&gProtectRemoveFinal[0], 0, sizeof(gProtectRemoveFinal));
		}

	MODULEINFO ModuleInfo;

	memset(&ModuleInfo, 0, sizeof(ModuleInfo));

	GetModuleInformation(GetCurrentProcess(), GetModuleHandle(0), &ModuleInfo, sizeof(ModuleInfo));

	DWORD start_offset = (DWORD)ModuleInfo.lpBaseOfDll;

	DWORD final_offset = (DWORD)ModuleInfo.lpBaseOfDll + ModuleInfo.SizeOfImage;

	DWORD start_block, final_block;

	while (this->GetRemoveStartBlock(start_offset, final_offset, &start_block) != 0 && this->GetRemoveFinalBlock(start_block, final_offset, &final_block) != 0)
	{
		this->RemoveMemoryMacro((BYTE*)start_block, (BYTE*)&gProtectInsertStart[0], sizeof(gProtectInsertStart));

		this->RemoveMemoryMacro((BYTE*)final_block, (BYTE*)&gProtectInsertFinal[0], sizeof(gProtectInsertFinal));

		this->DecryptBlock((BYTE*)(start_block + sizeof(gProtectRemoveStart)), (final_block - (start_block + sizeof(gProtectRemoveStart))));

		start_offset = final_block + sizeof(gProtectRemoveFinal);
	}

	VM_END

		CLEAR_END

#endif
}

void CProtect::DecryptBlock(BYTE* data, int size) // OK
{
#if(PROTECT_STATE==1)

	VM_START

		DWORD OldProtect;

	VirtualProtect((void*)data, size, PAGE_EXECUTE_READWRITE, &OldProtect);

	for (int n = 0; n < size; n++)
	{
		data[n] = (data[n] ^ gProtectTable[(n % sizeof(gProtectTable))]) - (0xAF ^ (this->m_ComputerHardwareId[(n % sizeof(this->m_ComputerHardwareId))] ^ this->m_AuthInfo.CustomerHardwareId[(n % sizeof(this->m_AuthInfo.CustomerHardwareId))]));
	}

	VirtualProtect((void*)data, size, OldProtect, &OldProtect);

	VM_END

#endif
}

void CProtect::EncryptBlock(BYTE* data, int size) // OK
{
#if(PROTECT_STATE==1)

	VM_START

		DWORD OldProtect;

	VirtualProtect((void*)data, size, PAGE_EXECUTE_READWRITE, &OldProtect);

	for (int n = 0; n < size; n++)
	{
		data[n] = (data[n] + (0xAF ^ (this->m_ComputerHardwareId[(n % sizeof(this->m_ComputerHardwareId))] ^ this->m_AuthInfo.CustomerHardwareId[(n % sizeof(this->m_AuthInfo.CustomerHardwareId))]))) ^ gProtectTable[(n % sizeof(gProtectTable))];
	}

	VirtualProtect((void*)data, size, OldProtect, &OldProtect);

	VM_END

#endif
}

inline void CProtect::InsertMemoryMacro(BYTE* data, BYTE* info, int size) // OK
{
#if(PROTECT_STATE==1)

	DWORD OldProtect;

	VirtualProtect((void*)data, size, PAGE_EXECUTE_READWRITE, &OldProtect);

	for (int n = 0; n < size; n++)
	{
		data[n] = info[n] ^ 0x9F;
	}

	VirtualProtect((void*)data, size, OldProtect, &OldProtect);

#endif
}

inline void CProtect::RemoveMemoryMacro(BYTE* data, BYTE* info, int size) // OK
{
#if(PROTECT_STATE==1)

	DWORD OldProtect;

	VirtualProtect((void*)data, size, PAGE_EXECUTE_READWRITE, &OldProtect);

	for (int n = 0; n < size; n++)
	{
		data[n] = info[n] ^ 0x9F;
	}

	VirtualProtect((void*)data, size, OldProtect, &OldProtect);

#endif
}

inline bool CProtect::VerifyMemoryMacro(BYTE* data, BYTE* info, int size) // OK
{
#if(PROTECT_STATE==1)

	for (int n = 0; n < size; n++)
	{
		if (data[n] != (info[n] ^ 0x9F))
		{
			return 0;
		}
	}

	return 1;

#else

	return 0;

#endif
}

bool CProtect::GetInsertStartBlock(DWORD start_offset, DWORD final_offset, DWORD* start_block) // OK
{
#if(PROTECT_STATE==1)

	ENCODE_START

		bool result = 0;

	MEMORY_BASIC_INFORMATION mbi;

	memset(&mbi, 0, sizeof(MEMORY_BASIC_INFORMATION));

	for (DWORD offset = start_offset; offset < final_offset; offset++)
	{
		if (offset <= (((DWORD)mbi.BaseAddress) + mbi.RegionSize) || VirtualQuery((void*)offset, &mbi, sizeof(mbi)) != 0)
		{
			if ((final_offset - offset) >= sizeof(gProtectInsertStart) && ((((DWORD)mbi.BaseAddress) + mbi.RegionSize) - offset) >= sizeof(gProtectInsertStart))
			{
				if ((mbi.Protect & PAGE_READONLY) != 0 || (mbi.Protect & PAGE_READWRITE) != 0 || (mbi.Protect & PAGE_EXECUTE_READ) != 0 || (mbi.Protect & PAGE_EXECUTE_READWRITE) != 0)
				{
					if (this->VerifyMemoryMacro((BYTE*)offset, (BYTE*)&gProtectInsertStart[0], sizeof(gProtectInsertStart)) != 0)
					{
						(*start_block) = offset;
						result = 1;
						break;
					}
				}
			}
		}
	}

	ENCODE_END

		return result;

#else

	return 0;

#endif
}

bool CProtect::GetInsertFinalBlock(DWORD start_offset, DWORD final_offset, DWORD* final_block) // OK
{
#if(PROTECT_STATE==1)

	//ENCODE_START
	//VM_START
	bool result = 0;

	MEMORY_BASIC_INFORMATION mbi;

	memset(&mbi, 0, sizeof(MEMORY_BASIC_INFORMATION));

	for (DWORD offset = start_offset; offset < final_offset; offset++)
	{
		if (offset <= (((DWORD)mbi.BaseAddress) + mbi.RegionSize) || VirtualQuery((void*)offset, &mbi, sizeof(mbi)) != 0)
		{
			if ((final_offset - offset) >= sizeof(gProtectInsertFinal) && ((((DWORD)mbi.BaseAddress) + mbi.RegionSize) - offset) >= sizeof(gProtectInsertFinal))
			{
				if ((mbi.Protect & PAGE_READONLY) != 0 || (mbi.Protect & PAGE_READWRITE) != 0 || (mbi.Protect & PAGE_EXECUTE_READ) != 0 || (mbi.Protect & PAGE_EXECUTE_READWRITE) != 0)
				{
					if (this->VerifyMemoryMacro((BYTE*)offset, (BYTE*)&gProtectInsertFinal[0], sizeof(gProtectInsertFinal)) != 0)
					{
						(*final_block) = offset;
						result = 1;
						break;
					}
				}
			}
		}
	}
	//VM_END
	//ENCODE_END

	return result;

#else

	return 0;

#endif
}

bool CProtect::GetRemoveStartBlock(DWORD start_offset, DWORD final_offset, DWORD* start_block) // OK
{
#if(PROTECT_STATE==1)

	//ENCODE_START
	//VM_START
	bool result = 0;

	MEMORY_BASIC_INFORMATION mbi;

	memset(&mbi, 0, sizeof(MEMORY_BASIC_INFORMATION));

	for (DWORD offset = start_offset; offset < final_offset; offset++)
	{
		if (offset <= (((DWORD)mbi.BaseAddress) + mbi.RegionSize) || VirtualQuery((void*)offset, &mbi, sizeof(mbi)) != 0)
		{
			if ((final_offset - offset) >= sizeof(gProtectRemoveStart) && ((((DWORD)mbi.BaseAddress) + mbi.RegionSize) - offset) >= sizeof(gProtectRemoveStart))
			{
				if ((mbi.Protect & PAGE_READONLY) != 0 || (mbi.Protect & PAGE_READWRITE) != 0 || (mbi.Protect & PAGE_EXECUTE_READ) != 0 || (mbi.Protect & PAGE_EXECUTE_READWRITE) != 0)
				{
					if (this->VerifyMemoryMacro((BYTE*)offset, (BYTE*)&gProtectRemoveStart[0], sizeof(gProtectRemoveStart)) != 0)
					{
						(*start_block) = offset;
						result = 1;
						break;
					}
				}
			}
		}
	}
	//VM_END
	//ENCODE_END

	return result;

#else

	return 0;

#endif
}

bool CProtect::GetRemoveFinalBlock(DWORD start_offset, DWORD final_offset, DWORD* final_block) // OK
{
#if(PROTECT_STATE==1)

	//ENCODE_START
	//VM_START
	bool result = 0;

	MEMORY_BASIC_INFORMATION mbi;

	memset(&mbi, 0, sizeof(MEMORY_BASIC_INFORMATION));

	for (DWORD offset = start_offset; offset < final_offset; offset++)
	{
		if (offset <= (((DWORD)mbi.BaseAddress) + mbi.RegionSize) || VirtualQuery((void*)offset, &mbi, sizeof(mbi)) != 0)
		{
			if ((final_offset - offset) >= sizeof(gProtectRemoveFinal) && ((((DWORD)mbi.BaseAddress) + mbi.RegionSize) - offset) >= sizeof(gProtectRemoveFinal))
			{
				if ((mbi.Protect & PAGE_READONLY) != 0 || (mbi.Protect & PAGE_READWRITE) != 0 || (mbi.Protect & PAGE_EXECUTE_READ) != 0 || (mbi.Protect & PAGE_EXECUTE_READWRITE) != 0)
				{
					if (this->VerifyMemoryMacro((BYTE*)offset, (BYTE*)&gProtectRemoveFinal[0], sizeof(gProtectRemoveFinal)) != 0)
					{
						(*final_block) = offset;
						result = 1;
						break;
					}
				}
			}
		}
	}
	//VM_END
	//ENCODE_END

	return result;

#else

	return 0;

#endif
}

char* CProtect::GetEncryptedString(BYTE* string, int size) // OK
{
#if(PROTECT_STATE==1)

	VM_START

		static char buff[256];

	memset(buff, 0, sizeof(buff));

	for (int n = 0; n < size; n++)
	{
		buff[n] = string[n] ^ 0xB0;
	}

	VM_END

		return buff;

#else

	return 0;

#endif
}

typedef struct
{
	const char* ModuleName;
	const char* FunctionName;
} HookCheckEntry;

// Danh sách các API cần kiểm tra
static HookCheckEntry g_HookCheckList[] =
{
	{ "kernel32.dll", "WriteProcessMemory" },
	{ "kernel32.dll", "CreateRemoteThread" },
	{ "kernel32.dll", "VirtualProtect" },
	{ "kernel32.dll", "VirtualAlloc" },
	{ "kernel32.dll", "LoadLibraryA" },
	{ "kernel32.dll", "LoadLibraryW" },
	{ "kernel32.dll", "CreateThread" },
	{ "kernel32.dll", "TerminateProcess" },
	{ "ntdll.dll", "NtWriteVirtualMemory" },
	{ "ntdll.dll", "NtCreateThreadEx" },
	{ "kernel32.dll", "OpenProcess" },
	{ "kernel32.dll", "SuspendThread" },

};

void CProtect::CheckAPIMemoryIntegrity()
{
	for (int i = 0; i < sizeof(g_HookCheckList) / sizeof(g_HookCheckList[0]); i++)
	{
		HMODULE hMod = GetModuleHandleA(g_HookCheckList[i].ModuleName);
		if (hMod == NULL)
			continue;

		FARPROC pFunc = GetProcAddress(hMod, g_HookCheckList[i].FunctionName);
		if (pFunc == NULL)
			continue;

		// Đọc 1 byte đầu tiên
		BYTE firstByte = *(BYTE*)(pFunc);

		// Nếu là 0xE9 (JMP Relative), hoặc 0xE8 (CALL), hoặc 0xC3 (RET fake), nghi ngờ bị hook
		if (firstByte == 0xE9 || firstByte == 0xE8 || firstByte == 0xC3 || firstByte == 0x90 || firstByte == 0xCC)
		{
			/*LogAdd(LOG_RED, "[AntiHook] API bị hook/phá hoại: %s -> %s (Opcode=0x%02X)",
				g_HookCheckList[i].ModuleName,
				g_HookCheckList[i].FunctionName,
				firstByte);*/

			closesocket(this->m_socket);
			this->m_socket = INVALID_SOCKET;
			BBErrorMessageBox("MemoryIntegrity !");
			return;
		}

	}
}

// Thread kiểm tra liên tục
DWORD WINAPI CProtect::APIProtectionThread(LPVOID lpParam)
{
	while (true)
	{
		gProtect.CheckAPIMemoryIntegrity();
		Sleep(180000); // Kiểm tra mỗi 3 phút
	}
	return 0;
}

// Hàm khởi tạo thread
void CProtect::StartAPIProtectionThread()
{
	DWORD ThreadID;
	HANDLE hThread = CreateThread(NULL, 0, CProtect::APIProtectionThread, NULL, 0, &ThreadID);
	if (hThread)
	{
		CloseHandle(hThread);
		//LogAdd(LOG_RED, "[AntiHook] Bắt đầu giám sát Hook API Runtime.");
	}
	else
	{
	//	LogAdd(LOG_RED, "[AntiHook] Không thể tạo Thread giám sát Hook!");
	}
}

void CProtect::StartHeartbeatThread()
{
	DWORD ThreadID;
	HANDLE hThread = CreateThread(NULL, 0, HeartbeatThread, NULL, 0, &ThreadID);
	if (hThread)
	{
		CloseHandle(hThread);
		//LogAdd(LOG_RED, "[Heartbeat] Bắt đầu giám sát Auth Server đa server.");
	}
	else
	{
		//LogAdd(LOG_RED, "[Heartbeat] Không thể tạo Thread Heartbeat!");
	}
}

DWORD WINAPI CProtect::HeartbeatThread(LPVOID lpParam)
{
	while (true)
	{
		gProtect.CheckHeartbeatMultiServer();
		Sleep(180000); // Kiểm tra mỗi 3 phút
	}
	return 0;
}

void CProtect::CheckHeartbeatMultiServer()
{
	bool Connected = false;

	int RandomStart = GetLargeRand() % 5; // Bắt đầu random trong danh sách
	for (int i = 0; i < 5; i++)
	{
		int ServerIndex = (RandomStart + i) % 5;

		char szDomain[64] = { 0 };
		strncpy(szDomain, gProtect.GetEncryptedString(gProtectAPI[ServerIndex], sizeof(gProtectAPI[ServerIndex])), sizeof(szDomain) - 1);

		char ip_str[32] = { 0 };
		if (this->ConnectAuthServerByDomain(szDomain, ip_str, sizeof(ip_str)))
		{
			NumberAPI = ServerIndex; // ✅ Ghi nhận chính xác server nào connect
			// ✅ Chỉ log tại đây khi kết nối thực sự thành công
			/*LogAdd(LOG_BLUE, "[IGMU] Kết nối thành công Auth Server [%d]: %s [%s]",
				ServerIndex + 1, szDomain, ip_str);*/

			Connected = true;
			break;
		}
		//else
		//{
		//	// Log thêm server fail để dễ debug
		//	LogAdd(LOG_RED, "[IGMU] Không thể kết nối: %s", szDomain);
		//}
	}

	if (!Connected)
	{
		//LogAdd(LOG_RED, "[IGMU] Tất cả Auth Server đều không thể kết nối! Server sẽ shutdown.");
		gObjAllDisconnect();
		SafeExitProcess();
	}
}

//void CProtect::CheckHeartbeatMultiServer()
//{
//	bool Connected = false;
//
//	int RandomStart = GetLargeRand() % 5; // Bắt đầu từ api random
//	for (int i = 0; i < 5; i++)
//	{
//		int ServerIndex = (RandomStart + i) % 5;
//
//		char szDomain[64] = { 0 };
//		strncpy(szDomain, gProtect.GetEncryptedString(gProtectAPI[ServerIndex], sizeof(gProtectAPI[ServerIndex])), sizeof(szDomain) - 1);
//
//		if (this->ConnectAuthServerByDomain(szDomain))
//		{
//			//LogAdd(LOG_BLUE, "[IGMU] Kết nối thành công Auth Server: %s", szDomain);
//			LogAdd(LOG_BLUE, "[IGMU] Kết nối thành công Auth Server");
//			Connected = true;
//			break;
//		}
//	}
//
//	if (!Connected)
//	{
//		LogAdd(LOG_RED, "[IGMU] Tất cả Auth Server đều không thể kết nối! Server sẽ shutdown.");
//		gObjAllDisconnect();
//		SafeExitProcess();
//	}
//}

bool CProtect::ConnectAuthServerByDomain(const char* domain, char* outIP /*=0*/, int outIPSize /*=0*/)
{
	SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (sock == INVALID_SOCKET)
	{
		return false;
	}

	sockaddr_in server;
	server.sin_family = AF_INET;
	server.sin_port = htons(1150);

	struct hostent* he = gethostbyname(domain);
	if (he == NULL)
	{
		closesocket(sock);
		return false;
	}

	memcpy(&server.sin_addr, he->h_addr_list[0], he->h_length);

	// Nếu cần IP dạng string thì copy ra ngoài
	if (outIP && outIPSize > 0)
	{
		strncpy(outIP, inet_ntoa(*(struct in_addr*)he->h_addr_list[0]), outIPSize - 1);
		outIP[outIPSize - 1] = 0;
	}

	bool result = (connect(sock, (sockaddr*)&server, sizeof(server)) != SOCKET_ERROR);

	closesocket(sock);
	return result;
}

//bool CProtect::ConnectAuthServerByDomain(const char* domain)
//{
//	SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
//	if (sock == INVALID_SOCKET)
//	{
//		return false;
//	}
//
//	sockaddr_in server;
//	server.sin_family = AF_INET;
//	server.sin_port = htons(1150);
//
//	struct hostent* he = gethostbyname(domain);
//	if (he == NULL)
//	{
//		closesocket(sock);
//		return false;
//	}
//
//	memcpy(&server.sin_addr, he->h_addr_list[0], he->h_length);
//
//	bool result = (connect(sock, (sockaddr*)&server, sizeof(server)) != SOCKET_ERROR);
//
//	closesocket(sock);
//	return result;
//}

void CProtect::ObfuscateString(char* str, int len)
{
	for (int i = 0; i < len; i++)
	{
		str[i] ^= (BYTE)(i * 31 + 192); // XOR biến thiên theo vị trí
	}
}

void CProtect::GenerateSignature(const char* customerName, const char* hwid, const char* serial, char* outSignature)
{
	char temp[256] = { 0 };

	// Ghép thông tin bằng sprintf thay vì snprintf
	sprintf(temp, "%s|%s|%s|KjHXCBRVgf1ABWl", customerName, hwid, serial);

	unsigned int signature = 0;

	// Hash đơn giản XOR từng ký tự
	for (int i = 0; temp[i] != 0; i++)
	{
		signature ^= (unsigned int)(temp[i] * (i + 7));
	}

	// Ghi signature thành chuỗi HEX 8 ký tự
	sprintf(outSignature, "%08X", signature);
}
int CProtect::GetSafeMaxUser()
{
	if (this->m_AuthInfo.MaxUser > 0)
	{
		return this->m_AuthInfo.MaxUser;
	}
	return 10; // fallback
}


#endif
