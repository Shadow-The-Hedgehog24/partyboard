#include "game/object.h"
#include "game/dvd.h"
#include "game/memory.h"
#include "game/gamework_data.h"

#ifndef __MWERKS__
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL_filesystem.h>
#endif

#if defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
#include <dirent.h>
#include <dlfcn.h>
#endif

typedef s32 (*DLLProlog)(void);
typedef void (*DLLEpilog)(void);

#ifdef TARGET_PC
typedef void (*DLLObjectSetup)(void);

#ifdef _WIN32
#define PC_DLL_EXT ".dll"
static HMODULE TryLoadRelWin32(const char *relName)
{
    char path[1024];
    const char *base = SDL_GetBasePath();
    HMODULE h = NULL;
    if (base != NULL) {
        snprintf(path, sizeof(path), "%sdll\\%s", base, relName);
        h = LoadLibraryA(path);
        if (h != NULL) return h;
        snprintf(path, sizeof(path), "%s%s", base, relName);
        h = LoadLibraryA(path);
        if (h != NULL) return h;
    }
    snprintf(path, sizeof(path), "dll\\%s", relName);
    h = LoadLibraryA(path);
    if (h != NULL) return h;
    return LoadLibraryA(relName);
}
#elif defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
#ifdef __APPLE__
#define PC_DLL_EXT ".dylib"
#else
#define PC_DLL_EXT ".so"
#endif

static int StrEqNoCase(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static void *TryDlopenDir(const char *dirPath, const char *relName)
{
    char full[1024];
    void *h;
    DIR *d;
    struct dirent *ent;

    snprintf(full, sizeof(full), "%s/%s", dirPath, relName);
    h = dlopen(full, RTLD_LAZY);
    if (h != NULL) {
        return h;
    }
    d = opendir(dirPath);
    if (d == NULL) {
        return NULL;
    }
    while ((ent = readdir(d)) != NULL) {
        if (StrEqNoCase(ent->d_name, relName)) {
            snprintf(full, sizeof(full), "%s/%s", dirPath, ent->d_name);
            closedir(d);
            return dlopen(full, RTLD_LAZY);
        }
    }
    closedir(d);
    return NULL;
}

static void *TryLoadRelPosix(const char *relName)
{
    char dirBuf[1024];
    const char *base = SDL_GetBasePath();
    void *h = NULL;

    if (base != NULL) {
        size_t n = strlen(base);
        snprintf(dirBuf, sizeof(dirBuf), "%sdll", base);
        h = TryDlopenDir(dirBuf, relName);
        if (h != NULL) return h;

        snprintf(dirBuf, sizeof(dirBuf), "%s../lib", base);
        h = TryDlopenDir(dirBuf, relName);
        if (h != NULL) return h;

        snprintf(dirBuf, sizeof(dirBuf), "%s", base);
        if (n > 1 && (dirBuf[n - 1] == '/' || dirBuf[n - 1] == '\\')) {
            dirBuf[n - 1] = '\0';
        }
        h = TryDlopenDir(dirBuf, relName);
        if (h != NULL) return h;
    }
    h = TryDlopenDir("dll", relName);
    if (h != NULL) return h;
    h = TryDlopenDir(".", relName);
    if (h != NULL) return h;
    return dlopen(relName, RTLD_LAZY);
}
#endif
#endif

omDllData *omDLLinfoTbl[OM_DLL_MAX];
static FileListEntry *omDLLFileList;

void omDLLDBGOut(void)
{
}

void omDLLInit(FileListEntry *ovl_list)
{
    s32 i;
    for (i = 0; i < OM_DLL_MAX; i++) {
        omDLLinfoTbl[i] = NULL;
    }
    omDLLFileList = ovl_list;
}

static const char *omDLLW01PartName(s16 overlay, const char *name)
{
    const char *partRel = NULL;
    const char *partPc = NULL;
    s32 custom;

    if (overlay != DLL_w01dll) {
        return name;
    }
    custom = GWBoardCustomGet();
    if (GWBoardCustomIsSMJ()) {
        partRel = "dll/w01smjdll.rel";
        partPc  = "w01smjdll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMPS()) {
        partRel = "dll/w01mpsdll.rel";
        partPc  = "w01mpsdll" PC_DLL_EXT;
    } else if (GWBoardCustomIsSMP()) {
        partRel = "dll/w01smpdll.rel";
        partPc  = "w01smpdll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP7()) {
        partRel = "dll/w01mp7dll.rel";
        partPc  = "w01mp7dll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP6()) {
        partRel = "dll/w01mp6dll.rel";
        partPc  = "w01mp6dll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP5()) {
        partRel = "dll/w01mp5dll.rel";
        partPc  = "w01mp5dll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP3()) {
        partRel = "dll/w01mp3dll.rel";
        partPc  = "w01mp3dll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP2()) {
        partRel = "dll/w01mp2dll.rel";
        partPc  = "w01mp2dll" PC_DLL_EXT;
    } else if (GWBoardCustomIsMP1()) {
        partRel = "dll/w01mp1dll.rel";
        partPc  = "w01mp1dll" PC_DLL_EXT;
    } else if (custom == GW_BOARD_CUSTOM_NONE) {
        partRel = "dll/w01mp4dll.rel";
        partPc  = "w01mp4dll" PC_DLL_EXT;
    } else {
        return name;
    }
#ifdef TARGET_PC
    (void)partRel;
    return partPc;
#else
    if (DVDConvertPathToEntrynum((char *)partRel) == -1) {
        return name;
    }
    return partRel;
#endif
}

s32 omDLLStart(s16 overlay, s16 flag)
{
    s32 dllno = omDLLSearch(overlay);
    if (dllno >= 0 && !flag) {
        omDllData *dll = omDLLinfoTbl[dllno];
        omDLLUnlink(dll, 1);
        omDLLinfoTbl[dllno] = NULL;
        if (omDLLLink(&omDLLinfoTbl[dllno], overlay, TRUE) == NULL) {
            return -1;
        }
        return dllno;
    } else {
        for (dllno = 0; dllno < OM_DLL_MAX; dllno++) {
            if (omDLLinfoTbl[dllno] == NULL) {
                break;
            }
        }
        if (dllno == OM_DLL_MAX) {
            return -1;
        }
        if (omDLLLink(&omDLLinfoTbl[dllno], overlay, TRUE) == NULL) {
            return -1;
        }
        return dllno;
    }
}

void omDLLNumEnd(s16 overlay, s16 flag)
{
    s16 dllno;
    if (overlay < 0) {
        return;
    }
    dllno = omDLLSearch(overlay);
    if (dllno < 0) {
        return;
    }
    omDLLEnd(dllno, flag);
}

void omDLLEnd(s16 dllno, s16 flag)
{
    if (flag == 1) {
        omDLLUnlink(omDLLinfoTbl[dllno], 1);
        omDLLinfoTbl[dllno] = NULL;
    }
}

omDllData *omDLLLink(omDllData **dll_ptr, s16 overlay, s16 flag)
{
    omDllData *dll;
    FileListEntry *dllFile = &omDLLFileList[overlay];
    const char *dllName = omDLLW01PartName(overlay, dllFile->name);

    OSReport("objdll>Link DLL:%s\n", dllName);
    dll = HuMemDirectMalloc(HEAP_SYSTEM, sizeof(omDllData));
    *dll_ptr = dll;
    if (dll == NULL) {
        return NULL;
    }
    memset(dll, 0, sizeof(*dll));
    dll->name = (char *)dllName;
#ifdef _WIN32
    dll->hModule = TryLoadRelWin32(dllName);
    if (dll->hModule == NULL && dllName != dllFile->name) {
        dllName = dllFile->name;
        dll->name = (char *)dllName;
        dll->hModule = TryLoadRelWin32(dllName);
    }
    if (dll->hModule == NULL) {
        OSReport("objdll>++++++++++++++++ DLL Link Failed (%s)\n", dllName);
    }
#elif defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
    dll->handle = TryLoadRelPosix(dllName);
    if (dll->handle == NULL && dllName != dllFile->name) {
        dllName = dllFile->name;
        dll->name = (char *)dllName;
        dll->handle = TryLoadRelPosix(dllName);
    }
    if (dll->handle == NULL) {
        OSReport("objdll>++++++++++++++++ DLL Link Failed (%s): %s\n", dllName, dlerror());
    }
#endif
    if (flag == 1) {
#ifdef _WIN32
        if (dll->hModule != NULL) {
            DLLObjectSetup objectSetup = (DLLObjectSetup)GetProcAddress(dll->hModule, "ObjectSetup");
            if (objectSetup != NULL) {
                objectSetup();
            } else {
                OSReport("objdll> ObjectSetup missing in %s\n", dllName);
            }
        }
#elif defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
        if (dll->handle != NULL) {
            DLLObjectSetup objectSetup = (DLLObjectSetup)dlsym(dll->handle, "ObjectSetup");
            if (objectSetup != NULL) {
                objectSetup();
            } else {
                OSReport("objdll> ObjectSetup missing in %s\n", dllName);
            }
        }
#endif
    }
    return dll;
}

void omDLLUnlink(omDllData *dll_ptr, s16 flag)
{
    extern void PpcRegisterEraSync(void (*toPpc)(void), void (*fromPpc)(void));
    (void)flag;
    if (dll_ptr == NULL) {
        return;
    }
#ifdef _WIN32
    if (dll_ptr->hModule != NULL) {
        DLLObjectSetup epilog = (DLLObjectSetup)GetProcAddress(dll_ptr->hModule, "ModuleEpilog");
        if (epilog != NULL) {
            epilog();
        }
        PpcRegisterEraSync(NULL, NULL);
        FreeLibrary(dll_ptr->hModule);
        dll_ptr->hModule = NULL;
    }
#elif defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
    if (dll_ptr->handle != NULL) {
        DLLObjectSetup epilog = (DLLObjectSetup)dlsym(dll_ptr->handle, "ModuleEpilog");
        if (epilog != NULL) {
            epilog();
        }
        PpcRegisterEraSync(NULL, NULL);
        dlclose(dll_ptr->handle);
        dll_ptr->handle = NULL;
    }
#endif
    HuMemDirectFree(dll_ptr);
}

s32 omDLLSearch(s16 overlay)
{
    s32 i;
    FileListEntry *dllFile = &omDLLFileList[overlay];
    const char *want = omDLLW01PartName(overlay, dllFile->name);
    for (i = 0; i < OM_DLL_MAX; i++) {
        omDllData *dll = omDLLinfoTbl[i];
        if (dll != NULL && (strcmp(dll->name, want) == 0 || strcmp(dll->name, dllFile->name) == 0)) {
            return i;
        }
    }
    return -1;
}

void omDLLInfoDump(OSModuleInfo *module)
{
    (void)module;
}

void omDLLHeaderDump(OSModuleHeader *module)
{
    (void)module;
}
