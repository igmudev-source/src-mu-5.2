//==================== CrossAccountValidation.cpp ======================//

#include "stdafx.h"
#include "CrossAccountValidation.h"
#include "Log.h"
#include "Util.h"
#include "ServerInfo.h"

bool CrossAccountValidator(LPOBJ lpObj, LPOBJ lpTarget)
{
    // 1. Kiểm tra IP
    if (gServerInfo.CrossIPBlock)
    {
        if (strcmp(lpObj->IpAddr, lpTarget->IpAddr) == 0)
        {
            LogAdd(LOG_RED, "[CrossAccountValidation] Same IP detected: %s vs %s", lpObj->Name, lpTarget->Name);
            return false;
        }
    }

    // 2. Kiểm tra HWID
    if (gServerInfo.CrossHWIDBlock)
    {
        if (strcmp(lpObj->m_HardwareId, lpTarget->m_HardwareId) == 0)
        {
            LogAdd(LOG_RED, "[CrossAccountValidation] Same HWID detected: %s vs %s", lpObj->Name, lpTarget->Name);
            return false;
        }
    }

    // 3. Có thể thêm nhiều điều kiện khác ở đây nếu muốn
    return true;
}