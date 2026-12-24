/* ntu_ml_xll.h - C-callable entry points of xll_ml.cpp.
   Include from your existing C xlAutoOpen / xlAutoClose. */
#ifndef NTU_ML_XLL_H
#define NTU_ML_XLL_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "xlcall.h"
#ifdef __cplusplus
extern "C" {
#endif
int  __stdcall ntu_ml_register(LPXLOPER12 xDLL); /* returns # functions registered */
void __stdcall ntu_ml_shutdown(void);            /* frees trained models */
#ifdef __cplusplus
}
#endif
#endif
