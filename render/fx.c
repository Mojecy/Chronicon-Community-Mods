#if FX_BASIC & 1
#include "camera.c"
#elif FX_BASIC == 2
#include "ui.c"
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
static BYTE *imageBase;
static BYTE *image(void){
    if(!imageBase)imageBase=(BYTE*)GetModuleHandleW(NULL);
    return imageBase;
}
typedef struct {union{double real; int number;}; unsigned flags,kind;} UiValue;
extern UiValue *dispatch(void*,void*,UiValue*,int,unsigned,UiValue**);
#endif
#include "fx_owner.h"
#include "friendly.h"
#include "particles.h"
#include "scope.h"
#include "ground5.h"
