#include "func_resolver.h"


NidBase niddata[] = {
    {0x16512F59, "sceIoSyncByFd", hle_unimplemented},
    {0x34EFD876, "sceIoWrite", sceIoWrite},
    {0x422A221A, "sceIoDclose", hle_unimplemented},
    {0x49252B9B, "sceIoLseek32", hle_unimplemented},
    {0xC70B8886, "sceIoClose", sceIoClose},
    {0xFDB32293, "sceIoRead", hle_unimplemented},
    
    {0x04B30CB2, "sceIoDevctl", hle_unimplemented},
    {0x0CA71EA2, "sceKernelSendMsgPipe", hle_unimplemented},
    {0x0FB972F9, "sceKernelGetThreadId", sceKernelGetThreadId},
    {0x14E9DBD7, "sceClibMemcpy", sceClibMemcpy},
    {0x1D8D7945, "sceKernelLockMutex", sceKernelLockMutex},
    {0x244E76D2, "sceKernelDeleteLwMutex", sceKernelDeleteLwMutex},
    {0x29482F7F, "sceIoChstat", hle_unimplemented},
    {0x46E7BE7B, "sceKernelLockLwMutex", sceKernelLockLwMutex},
    {0x4E81DD5C, "sceKernelReceiveMsgPipe", hle_unimplemented},
    {0x57F8CD25, "sceIoGetstatByFd", sceIoGetstatByFd},
    {0x632980D7, "sceClibMemset", sceClibMemset},
    {0x6C60AC61, "sceIoOpen", sceIoOpen},
    {0x6E903AB2, "sceIoChstatByFd", hle_unimplemented},
    {0x736753C8, "sceClibMemmove", sceClibMemmove},
    {0x7595D9AA, "sceKernelExitProcess", sceKernelExitProcess},
    {0x8D9C5461, "sceKernelGetThreadInfo", hle_unimplemented},
    {0x91FA6614, "sceKernelUnlockLwMutex", sceKernelUnlockLwMutex},
    {0x9670D39F, "sceIoMkdir", hle_unimplemented},
    {0x99BA173E, "sceIoLseek", hle_unimplemented},
    {0xA9283DD0, "sceIoDopen", hle_unimplemented},
    {0xB295EB61, "sceKernelGetTLSAddr", sceKernelGetTLSAddr},
    {0xBCA5B623, "sceIoGetstat", hle_unimplemented},
    {0xDA6EC8EF, "sceKernelCreateLwMutex", sceKernelCreateLwMutex},
    {0xE20ED0F3, "sceIoRemove", hle_unimplemented},
    {0xE9F91EC8, "sceIoRmdir", hle_unimplemented},
    {0xE9F973B1, "sceKernelGetProcessTimeLow", hle_unimplemented},
    {0xED53334A, "sceKernelCreateMutex", sceKernelCreateMutex},
    {0xF737E369, "sceIoRename", hle_unimplemented},
    {0xFA26BC62, "sceClibPrintf", hle_unimplemented}, 
    {0x1A372EC8, "sceKernelUnlockMutex", sceKernelUnlockMutex},
    
    {0x1A372EC8, "_sceKernelCancelMutex", hle_unimplemented},
    {0x1D17DECF, "sceKernelExitDeleteThread", hle_unimplemented},
    {0x9DCB4B7A, "sceKernelGetProcessIdForKernel", hle_unimplemented},
    {0xBACA6891, "_sceKernelGetThreadTLSAddr", hle_unimplemented},
    {0xCB78710D, "sceKernelDeleteMutex", sceKernelDeleteMutex},
    {0xE78BCCF7, "sceKernelDeleteMsgPipe", hle_unimplemented}, 
    
    {0xC5C11EE7, "sceKernelCreateThread", sceKernelCreateThread},
    {0xF08DE149, "sceKernelStartThread", sceKernelStartThread},
    {0x4B675D05, "sceKernelDelayThread", sceKernelDelayThread},
    
    {0x023643B7, "sceNetRecv", hle_unimplemented},
    {0x29822B4D, "sceNetSocketClose", hle_unimplemented},
    {0xE3DD8CD9, "sceNetSend", hle_unimplemented},

    {0x8DE6FEB7, "sceRtcGetTime_t", sceRtcGetTime_t},

    {0x0C8A38E1, "sceKernelExitThread", hle_unimplemented}, 

    {0xA91E15EE, "sceKernelFreeMemBlock", sceKernelFreeMemBlock},
    {0xB8EF5818, "sceKernelGetMemBlockBase", sceKernelGetMemBlockBase},
    {0xB9D5EBDE, "sceKernelAllocMemBlock", sceKernelAllocMemBlock},

    {0x4B879059, "sceKernelLibcGettimeofday", hle_unimplemented},

    // display and graphics
    {0x7A410B64, "sceDisplaySetFrameBuf", sceDisplaySetFrameBuf},

    // SceGxm - Graphics
    {0xB0F1E4EC, "sceGxmInitialize", sceGxmInitialize},
    {0xED0F6E25, "sceGxmColorSurfaceInit", sceGxmColorSurfaceInit},
    {0xE84CE5B4, "sceGxmCreateContext", sceGxmCreateContext},
    {0x207AF96B, "sceGxmCreateRenderTarget", sceGxmCreateRenderTarget},
    {0x6A6013E1, "sceGxmSyncObjectCreate", sceGxmSyncObjectCreate},
    {0x8734FF4E, "sceGxmBeginScene", sceGxmBeginScene},
    {0xFE300E2F, "sceGxmEndScene", sceGxmEndScene},
    {0xEC5C26B5, "sceGxmDisplayQueueAddEntry", sceGxmDisplayQueueAddEntry},
    {0xB98C5B0D, "sceGxmDisplayQueueFinish", sceGxmDisplayQueueFinish},
    {0x828C68E8, "sceGxmUnmapMemory", hle_unimplemented},
    {0xB627DE66, "sceGxmTerminate", hle_unimplemented},
    {0xC61E34FC, "sceGxmMapMemory", sceGxmMapMemory},
    {0x008402C6, "sceGxmMapFragmentUsseMemory", hle_unimplemented},
    {0x05032658, "sceGxmShaderPatcherCreate", hle_unimplemented},
    {0x0733D8AE, "sceGxmFinish", hle_unimplemented},
    {0x099134F5, "sceGxmUnmapVertexUsseMemory", hle_unimplemented},
    {0x0B94C50A, "sceGxmDestroyRenderTarget", hle_unimplemented},
    {0x277794C4, "sceGxmProgramFindParameterByName", sceGxmProgramFindParameterByName},
    {0x2B528462, "sceGxmShaderPatcherRegisterProgram", sceGxmShaderPatcherRegisterProgram},
    {0x31FF8ABD, "sceGxmSetVertexProgram", sceGxmSetVertexProgram},
    {0x3D25FCE9, "sceGxmPadHeartbeat", hle_unimplemented},
    {0x4ED2E49D, "sceGxmShaderPatcherCreateFragmentProgram", sceGxmShaderPatcherCreateFragmentProgram},
    {0x5C79D59A, "sceGxmProgramParameterGetResourceIndex", sceGxmProgramParameterGetResourceIndex},
    {0x65DD0C84, "sceGxmSetUniformDataF", sceGxmSetUniformDataF},
    {0x7B1FABB6, "sceGxmReserveFragmentDefaultUniformBuffer", sceGxmReserveFragmentDefaultUniformBuffer},
    {0x80CCEDBB, "sceGxmUnmapFragmentUsseMemory", hle_unimplemented},
    {0x889AE88C, "sceGxmSyncObjectDestroy", hle_unimplemented},
    {0x895DF2E9, "sceGxmSetVertexStream", sceGxmSetVertexStream},
    {0xA949A803, "sceGxmShaderPatcherGetProgramFromId", sceGxmShaderPatcherGetProgramFromId},
    {0xAC1FF2DA, "sceGxmShaderPatcherReleaseVertexProgram", hle_unimplemented},
    {0xAD2F48D9, "sceGxmSetFragmentProgram", sceGxmSetFragmentProgram},
    {0xB7BBA6D5, "sceGxmShaderPatcherCreateVertexProgram", sceGxmShaderPatcherCreateVertexProgram},
    {0xBC059AFC, "sceGxmDraw", sceGxmDraw},
    {0xBE2743D1, "sceGxmShaderPatcherReleaseFragmentProgram", hle_unimplemented},
    {0xCA9D41D1, "sceGxmDepthStencilSurfaceInit", hle_unimplemented},
    {0xEAA5B100, "sceGxmShaderPatcherDestroy", hle_unimplemented},
    {0xEDDC5FB2, "sceGxmDestroyContext", hle_unimplemented},
    {0xF103AF8A, "sceGxmShaderPatcherUnregisterProgram", hle_unimplemented},
    {0xFA437510, "sceGxmMapVertexUsseMemory", hle_unimplemented},
    {0x97118913, "sceGxmReserveVertexDefaultUniformBuffer", sceGxmReserveVertexDefaultUniformBuffer},
    {0x14BD831F, "sceGxmSetFrontDepthFunc", sceGxmSetFrontDepthFunc},
    {0x4811AECB, "sceGxmTextureInitLinear", sceGxmTextureInitLinear},
    {0x29C34DF5, "sceGxmSetFragmentTexture", sceGxmSetFragmentTexture},
    {0x8FA6FE44, "sceGxmSetFrontStencilRef", sceGxmSetFrontStencilRef},
    {0xB8645A9A, "sceGxmSetFrontStencilFunc", sceGxmSetFrontStencilFunc},
    {0xF32CBF34, "sceGxmSetFrontDepthWriteEnable", sceGxmSetFrontDepthWriteEnable},
    
    //sceCtrl
    {0xA497B150, "sceCtrlSetSamplingMode", hle_unimplemented},
    {0xA9C3CED6, "sceCtrlPeekBufferPositive", hle_unimplemented},

    {0xB110C123, "sceKernelGetProcessTimeWide", hle_unimplemented},
    {0x5795E898, "sceDisplayWaitVblankStart", sceDisplayWaitVblankStart},
    {0x1B9C5D14, "sceTouchSetSamplingState", hle_unimplemented},
    {0xFF082DF0, "sceTouchPeek", hle_unimplemented},
    
    
    
};

const int niddata_count = sizeof(niddata) / sizeof(niddata[0]);

