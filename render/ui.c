// Build without camera, D3D11, logging or changed presentation paths.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "path.h"
static BYTE *imageBase;
static BYTE *image(void){
    if(!imageBase)imageBase=(BYTE*)GetModuleHandleW(NULL);
    return imageBase;
}
#define ADDR(type,rva) (*(type*)(image()+(rva)))
#include "flow.h"
