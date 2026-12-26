#ifndef FUNC_RESOLVER_H
#define FUNC_RESOLVER_H

#include <stdint.h>

typedef struct {
    uint32_t r0, r1, r2, r3;
    uint32_t sp0, sp1, sp2;
} HleArgs;

typedef uint32_t (*HleHandler)(HleArgs *args);

typedef struct NidBase{
	uint32_t NID;
	char name[38];
	HleHandler handler;
} NidBase;

typedef int32_t SceUID;

typedef struct {
    void *stub_addr;      // real pointer, already base+(vaddr-native_base) converted
    HleHandler handler;
    uint32_t nid;
    const char *name;
} ResolvedStub;

uint32_t hle_unimplemented(HleArgs *args);

uint32_t sceIoOpen(HleArgs *args);
uint32_t sceIoGetstatByFd(HleArgs *args);
uint32_t sceIoWrite(HleArgs *args);
uint32_t sceIoClose(HleArgs *args);

uint32_t sceRtcGetTime_t(HleArgs *args);
uint32_t sceRtcGetTickResolution(HleArgs *args);
uint32_t sceRtcGetCurrentTick(HleArgs *args);
uint32_t sceKernelLibcGettimeofday(HleArgs *args);


uint32_t sceClibMemset(HleArgs *args);
uint32_t sceClibMemmove(HleArgs *args);
uint32_t sceClibMemcpy(HleArgs *args);

uint32_t sceKernelCreateLwMutex(HleArgs *args);
uint32_t sceKernelLockLwMutex(HleArgs *args);
uint32_t sceKernelUnlockLwMutex(HleArgs *args);
uint32_t sceKernelDeleteLwMutex(HleArgs *args);
uint32_t sceKernelCreateMutex(HleArgs *args);
uint32_t sceKernelLockMutex(HleArgs *args);
uint32_t sceKernelUnlockMutex(HleArgs *args);
uint32_t sceKernelDeleteMutex(HleArgs *args);
uint32_t _sceKernelGetThreadTLSAddr(HleArgs *args);
uint32_t sceKernelUnlockLwMutex2(HleArgs *args);

uint32_t sceKernelCreateThread(HleArgs *args);
uint32_t sceKernelStartThread(HleArgs *args);
uint32_t sceKernelDelayThread(HleArgs *args);

uint32_t sceKernelAllocMemBlock(HleArgs *args);
uint32_t sceKernelGetMemBlockBase(HleArgs *args);
uint32_t sceKernelFreeMemBlock(HleArgs *args);

uint32_t sceKernelGetThreadId(HleArgs *args);
uint32_t sceKernelGetTLSAddr(HleArgs *args);
uint32_t sceKernelExitProcess(HleArgs *args);  // declare the handler

// graphics and display
uint32_t sceDisplaySetFrameBuf(HleArgs *args);
uint32_t sceDisplayWaitVblankStart(HleArgs *args);

// controls

uint32_t sceCtrlPeekBufferPositive(HleArgs *args);
uint32_t sceTouchPeek(HleArgs *args);
uint32_t sceCtrlReadBufferPositive(HleArgs *args);

// Unit: SceGxm

uint32_t sceGxmInitialize(HleArgs *args);
uint32_t sceGxmColorSurfaceInit(HleArgs *args);
uint32_t sceGxmCreateContext(HleArgs *args);
uint32_t sceGxmCreateRenderTarget(HleArgs *args);
uint32_t sceGxmSyncObjectCreate(HleArgs *args);
uint32_t sceGxmBeginScene(HleArgs *args);
uint32_t sceGxmEndScene(HleArgs *args);
uint32_t sceGxmDisplayQueueAddEntry(HleArgs *args);
uint32_t sceGxmDisplayQueueFinish(HleArgs *args); 
uint32_t sceGxmSetVertexStream(HleArgs *args);
uint32_t sceGxmSetFragmentProgram(HleArgs *args);
uint32_t sceGxmSetVertexProgram(HleArgs *args);
uint32_t sceGxmShaderPatcherRegisterProgram(HleArgs *args);
uint32_t sceGxmShaderPatcherGetProgramFromId(HleArgs *args);
uint32_t sceGxmProgramParameterGetResourceIndex(HleArgs *args);
uint32_t sceGxmProgramFindParameterByName(HleArgs *args);
uint32_t sceGxmShaderPatcherCreateVertexProgram(HleArgs *args);
uint32_t sceGxmShaderPatcherCreateFragmentProgram(HleArgs *args);
uint32_t sceGxmDraw(HleArgs *args);
uint32_t sceGxmReserveFragmentDefaultUniformBuffer(HleArgs *args);
uint32_t sceGxmSetUniformDataF(HleArgs *args);
uint32_t sceGxmReserveVertexDefaultUniformBuffer(HleArgs *args);
uint32_t sceGxmSetFrontDepthFunc(HleArgs *args);
uint32_t sceGxmSetFragmentTexture(HleArgs *args);
uint32_t sceGxmTextureInitLinear(HleArgs *args);
uint32_t sceGxmSetFrontDepthWriteEnable(HleArgs *args);
uint32_t sceGxmSetFrontStencilRef(HleArgs *args);
uint32_t sceGxmSetFrontStencilFunc(HleArgs *args);
uint32_t sceGxmMapMemory(HleArgs *args);
uint32_t sceGxmTextureGetData(HleArgs *args);
uint32_t sceGxmMapUsseMemory(HleArgs *args);
uint32_t sceGxmShaderPatcherCreate(HleArgs *args);
uint32_t sceGxmProgramCheck(HleArgs *args);

extern NidBase niddata[];
extern const int niddata_count;
extern ResolvedStub *g_resolved;
extern int g_resolved_count;

//typedef uint32_t (*WrapperFn)(uint32_t, uint32_t, uint32_t, uint32_t);

typedef uint32_t (*WrapperFn)(uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3,
                               uint32_t sp0, uint32_t sp1, uint32_t sp2);
                               
extern WrapperFn wrappers[128];

#endif
