#pragma once
#include <windows.h>

struct FileBuffer
{
    size_t capacity;
    size_t used;
    char*  memory;
};

struct ShaderBuffer
{
    size_t capacity;
    size_t used;
    uint32_t*  memory;
};

// (note to self: switch to arena allocation for files and shaders)

FileBuffer fileBuffer     {};
ShaderBuffer shaderBuffer {};

#define RESET_FILEBUFFER() do { \
fileBuffer.memory   = nullptr; \
fileBuffer.capacity = 0; \
fileBuffer.used     = 0;} \
while (false)

#define RESET_SHADERBUFFER() do { \
std::free(shaderBuffer.memory); \
shaderBuffer.memory =  nullptr;} \
while (false)

#define RESET_ALL_FILEMEMORY() do { \
RESET_SHADERBUFFER(); \
RESET_FILEBUFFER();} \
while (false)

#define ABORT_ERROR(...) do { \
OUTPUT_ERROR(__VA_ARGS__); \
RESET_ALL_FILEMEMORY(); \
} \
while(false)

inline bool allocateFileBuffer(size_t size)
{
    RESET_FILEBUFFER();

    fileBuffer.memory = static_cast<char*>(std::malloc(size));
    if(!fileBuffer.memory)
    {
        OUTPUT_ERROR("FileBuffer failed to allocate...");
        return false;
    }
    fileBuffer.capacity = size;
    memset(fileBuffer.memory,0, size);

    return true;
}

inline bool allocateShaderBuffer(size_t size)
{
    RESET_SHADERBUFFER();

    shaderBuffer.memory = static_cast<uint32_t*>(std::malloc(size));
    if(!shaderBuffer.memory)
    {
        OUTPUT_ERROR("ShadderBuffer failed to allocate...");
        return false;
    }
    shaderBuffer.capacity = size;
    memset(shaderBuffer.memory,0,size);

    return true;
}

inline bool checkFileSize(HANDLE file, LARGE_INTEGER* fileSizeOut)
{
    LARGE_INTEGER fileSize {};
    
    if(GetFileSizeEx(file,&fileSize) == 0)
    {
        OUTPUT_ERROR("Filesize acquired below 0...");

        CloseHandle(file);
        return false;
    }

    fileSizeOut[0] = fileSize;

    return true;
}



inline bool openProject(const wchar_t* name)
{
    // you can create a wide char by putting L infront of the first quotation mark

    if (std::wcspbrk(name, L"\\/:"))
    {
        OUTPUT_ERROR("Project name must not contain path separators.");
        return false;
    }

    auto dirPath = std::wstring(L"projects\\") + name;

    if (!CreateDirectoryW(dirPath.c_str(),NULL))
    {
        DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS)
        {
            OUTPUT_ERROR("Tried to create directory, failed for reason: " << error);
            return false;
        }
    }

    auto fileName = std::wstring(dirPath.c_str()) + L"\\" + name + L".iap";

    HANDLE file = CreateFileW(fileName.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        OUTPUT_ERROR("Tried to create .iap file in project directory, returning error: " << error);
        return false;
    }

    LARGE_INTEGER filesize {};

    if(!checkFileSize(file,&filesize))
    {
        ABORT_ERROR("Aborting...");
        CloseHandle(file);
        return false;
    }

    DWORD bytesRead = 0;

    if(!allocateFileBuffer(filesize.QuadPart))
    {
        ABORT_ERROR("Aborting...");
        CloseHandle(file);
        return false;
    }

    if(!ReadFile(file,fileBuffer.memory,static_cast<DWORD>(fileBuffer.capacity),&bytesRead,nullptr))
    {
        DWORD error = GetLastError();
        OUTPUT_ERROR("Tried to fill FileBuffer with file data, (hint: it failed) returning error: " << error);

        CloseHandle(file);
        RESET_FILEBUFFER();
        return false;
    }

    fileBuffer.used = bytesRead;

    CloseHandle(file);
    return true;
}

inline bool loadFontIntoFileBuffer(const wchar_t* name)
{
    auto filePath = std::wstring(L"libs\\Hyperion\\Fonts\\") + name;
    HANDLE file = CreateFileW(filePath.c_str(),GENERIC_READ | GENERIC_WRITE,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);

    if (file == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        // do shit
        OUTPUT_ERROR("Failed to initialise HANDLE object while loading font, (hint: " << error << ") aborting..."); 

        CloseHandle(file);
        return false;
    }

    LARGE_INTEGER filesize {};
    
    if(GetFileSizeEx(file,&filesize) == 0)
    {
        const DWORD error = GetLastError();
        OUTPUT_ERROR("Failed to fetch filesize, (hint: " << error << ") trying again..."); 
        if(GetFileSizeEx(file,&filesize) == 0)
        {
            const DWORD error2 = GetLastError();
            OUTPUT_ERROR("Failed to fetch filesize, (hint: " << error2 <<") trying again..."); 

            CloseHandle(file);
            return false;
        }
    }

    if(!allocateFileBuffer(filesize.QuadPart))
    {
        CloseHandle(file);
        return false;
    }

    DWORD bytesRead = 0;

    if(!ReadFile(file,fileBuffer.memory,static_cast<DWORD>(fileBuffer.capacity),&bytesRead,nullptr))
    {
        DWORD error = GetLastError();
        OUTPUT_ERROR("Tried to fill FileBuffer with file data, (hint: it failed) returning error: " << error);

        CloseHandle(file);
        fileBuffer.capacity = 0;
        fileBuffer.used = 0;
        return false;
    }

    fileBuffer.used = bytesRead;

    CloseHandle(file);
    return true;
}

inline uint32_t* loadShader(const wchar_t* filePath)
{
    HANDLE file = CreateFileW(filePath,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        OUTPUT_ERROR("Tried to open file, returning error: " << error);

        CloseHandle(file);
        return {};
    }

    LARGE_INTEGER fileSize {};
    if(!checkFileSize(file,&fileSize))
    {
        OUTPUT_ERROR("Aborting..."); // ABORT_ERROR would reset FileBuffer, which can destroy other systems 

        CloseHandle(file);
        return {};
    }

    if(fileSize.QuadPart % 4 == 3)
    {
        fileSize.QuadPart++;
    }
    if(fileSize.QuadPart % 4 == 2)
    {
        fileSize.QuadPart+=2;
    }
    if(fileSize.QuadPart % 4 == 1)
    {
        fileSize.QuadPart+=3;
    }

    size_t actualFileAllocationSize = fileSize.QuadPart/4;

    DWORD bytesRead = 0;

    if(!allocateShaderBuffer(actualFileAllocationSize))
    {
        OUTPUT_ERROR("Aborting..."); // ABORT_ERROR would reset FileBuffer, which can destroy other systems

        CloseHandle(file);
        return {};
    }

    if(!ReadFile(file,shaderBuffer.memory,static_cast<DWORD>(shaderBuffer.capacity),&bytesRead,nullptr))
    {
        DWORD error = GetLastError();
        OUTPUT_ERROR("Tried to fill ShaderBuffer with shader data, (hint: it failed) returning error: " << error);

        CloseHandle(file);
        return {};
    }

    CloseHandle(file);
    return shaderBuffer.memory;
}