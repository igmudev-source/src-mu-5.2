//==================== CrossAccountValidation.h ======================//

#pragma once

#include "User.h"

// Đây là switch tổng (bạn có thể bật/tắt từng cái trong ServerInfo hoặc Hardcode)
extern bool gServerInfo_CrossIPBlock;
extern bool gServerInfo_CrossHWIDBlock;

// Hàm chính thực hiện kiểm tra
bool CrossAccountValidator(LPOBJ lpObj, LPOBJ lpTarget);