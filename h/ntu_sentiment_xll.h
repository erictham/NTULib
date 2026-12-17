/* ntu_sentiment_xll.h - C-callable entry points of xll_sentiment.cpp.
   Include from your existing C xlAutoOpen / xlAutoClose. */
#ifndef NTU_SENTIMENT_XLL_H
#define NTU_SENTIMENT_XLL_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "xlcall.h"
#ifdef __cplusplus
extern "C" {
#endif
int  __stdcall ntu_sentiment_register(LPXLOPER12 xDLL); /* returns # functions registered */
void __stdcall ntu_sentiment_shutdown(void);            /* frees trained models */
#ifdef __cplusplus
}
#endif
#endif
