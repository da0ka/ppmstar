#ifndef _PPMSTAR_H_
#define _PPMSTAR_H_
#include"rangecoder.h"
typedef struct _ppmstar_t ppmstar_t;
extern ppmstar_t *ppmstar_create();
extern void ppmstar_release(ppmstar_t *ppm);
extern void ppmstar_encode_symbol(ppmstar_t *ppm,coder_t *coder,int symbol,int id);/* symbolの範囲は[0,UCHAR_MAX]です */
extern void ppmstar_encode_eof(ppmstar_t *ppm,coder_t *coder, int id);
extern int ppmstar_decode_symbol(ppmstar_t *ppm,coder_t *coder,int id);/* eofはstdioのEOFを出力します */
extern void ppmstar_update(ppmstar_t *ppm,int symbol);/* symbolの範囲は[0,UCHAR_MAX]です */
#endif