#ifdef _WIN32
#include <windows.h>
void use_executable_folder(void)
{
    static WCHAR path[32768];
    DWORD n=GetModuleFileNameW(NULL,path,32768);
    if (!n || n>=32768) return;
    while(n && path[n-1]!=L'\\') --n;
    if(n){path[n]=0; SetCurrentDirectoryW(path);}
}
int replace_file(const char *from, const char *to)
{
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
}
#else
#include <stdio.h>
int replace_file(const char *from, const char *to) { return rename(from, to); }
#endif
