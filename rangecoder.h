#ifndef _RANGECODER_H_
#define _RANGECODER_H_
#include<stdio.h>
//data型
typedef struct _coder_t coder_t;
typedef unsigned int freq_t;
//初期化/終了処理
extern coder_t *rangecoder_create(void);//記憶空間の確保だけを行います
extern void rangecoder_release(coder_t *coder);//記憶空間の解放だけを行います
extern int rangecoder_init(coder_t *coder,FILE *file,int initbuffer,int isencoder);//符号化器/復号化器の初期化
extern void rangecoder_flush(coder_t *coder);//符号化器/復号化器の終了処理
//符号化/復号化
extern void rangecoder_encode(coder_t *coder,freq_t freq,freq_t low,freq_t total);
extern freq_t rangecoder_decode_target(coder_t *coder,freq_t total);
extern void rangecoder_decode(coder_t *coder,freq_t freq,freq_t low,freq_t total);
#endif