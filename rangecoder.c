/*
References:
1. Arturo Campos. Range coder. 1999. <http://www.arturocampos.com/ac_range.html>
2. Michael Schindler. Range coder. 1999. <http://www.compressconsult.com/rangecoder/>
*/
#include"rangecoder.h"
#include<stdlib.h>
#include<assert.h>
//macro定義
#define CODE_BITS ((freq_t)32)
#define TOP_VALUE ((freq_t)1<<(CODE_BITS-1))
#define BOTTOM_VALUE (TOP_VALUE>>8)
#define SHIFT_BITS (CODE_BITS-9)
#define EXTRA_BITS ((CODE_BITS-2)%8+1)
//data型
struct _coder_t{
	FILE *file;
	freq_t low,range,help;
	unsigned char buffer;
	int isencoder;
};
#pragma mark -
//private function : encoderの正規化
static void _rangecoder_encoder_normalize(coder_t *coder){
	while(coder->range<=BOTTOM_VALUE){
		if(coder->low<(0xff<<SHIFT_BITS)){
			fputc(coder->buffer,coder->file);
			for(;coder->help;coder->help--)
				fputc(0xff,coder->file);
			coder->buffer=(coder->low>>SHIFT_BITS);
		}
		else if(coder->low&TOP_VALUE){
			fputc(coder->buffer+1,coder->file);
			for(;coder->help;coder->help--)
				fputc(0x00,coder->file);
			coder->buffer=(coder->low>>SHIFT_BITS);
		}
		else
			coder->help++;
		coder->range<<=8;
		coder->low=(coder->low<<8)&(TOP_VALUE-1);
	}
}
//private function : decoderの正規化
static void _rangecoder_decoder_normalize(coder_t *coder){
	while(coder->range<=BOTTOM_VALUE){
		coder->low=(coder->low<<8) | ((coder->buffer<<EXTRA_BITS)&0xff);
		coder->low|=(coder->buffer=fgetc(coder->file))>>(8-EXTRA_BITS);
		coder->range<<=8;
	}
}
#pragma mark -
//初期化
coder_t *rangecoder_create(void){
	coder_t *coder;
	coder=malloc(sizeof(coder_t));
	if(coder!=NULL){
		coder->file=NULL;
		coder->isencoder=-1;
	}
	return coder;
}
//終了処理
void rangecoder_release(coder_t *coder){
	if(coder!=NULL){//メモリを解放
		free(coder);
	}
}
//符号化器/復号化器の初期化を行います
int rangecoder_init(coder_t *coder,FILE *file,int initbuffer,int isencoder){
	assert(coder!=NULL);
	assert((isencoder==0)||(isencoder==1));
	if(file==NULL)
		return 1;
	if(coder->file!=NULL)
		rangecoder_flush(coder);
	coder->file=file;
	coder->isencoder=isencoder;
	coder->help=0;
	if(coder->isencoder!=0){//符号化器の初期化
		coder->low=0;
		coder->range=TOP_VALUE;
		coder->buffer=initbuffer;
	}
	else{//復号化器の初期化
		coder->buffer=fgetc(coder->file);
		if(coder->buffer!=initbuffer)
			return 2;
		coder->buffer=fgetc(coder->file);
		coder->low=coder->buffer>>(8-EXTRA_BITS);
		coder->range=1<<EXTRA_BITS;
	}
	return 0;
}
//符号化器/復号化器の終了処理を行います
void rangecoder_flush(coder_t *coder){
	assert(coder!=NULL);
	if(coder->file!=NULL){
		if(coder->isencoder!=0){//符号化の終了処理
			unsigned char carry;
			_rangecoder_encoder_normalize(coder);
			freq_t tmp=coder->low>>SHIFT_BITS;
			carry=(0xff<tmp);
			fputc(coder->buffer+carry,coder->file);
			carry+=0xff;
			for(;coder->help;coder->help--)
				fputc(carry,coder->file);
			fputc(tmp&0xff,coder->file);
			fputc((coder->low>>(SHIFT_BITS-8))&0xff,coder->file);
			fputc((coder->low>>(SHIFT_BITS-16))&0xff,coder->file);
			fputc((coder->low<<1)&0xff,coder->file);
			fflush(coder->file);
		}
		else if(coder->isencoder==0)//復号化器の終了処理
			_rangecoder_decoder_normalize(coder);
		coder->file=NULL;
		coder->isencoder=-1;
	}
}
#pragma mark -
//符号化
void rangecoder_encode(coder_t *coder,freq_t freq,freq_t low,freq_t total){
	freq_t r,tmp;
	assert((coder!=NULL)&&(coder->file!=NULL)&&(coder->isencoder!=0));
	assert((0<freq)&&(0<total)&&((freq+low)<=total));
	_rangecoder_encoder_normalize(coder);
	r=coder->range/total;
	tmp=r*low;
	if((freq+low)<total)
		coder->range=r*freq;
	else
		coder->range-=tmp;
	coder->low+=tmp;
}
//復号化
freq_t rangecoder_decode_target(coder_t *coder,freq_t total){
	freq_t tmp;
	assert((coder!=NULL)&&(coder->file!=NULL)&&(coder->isencoder==0));
	assert(0<total);
	_rangecoder_decoder_normalize(coder);
	tmp=coder->low/(coder->help=coder->range/total);
	return(total<=tmp)?total-1:tmp;
}
void rangecoder_decode(coder_t *coder,freq_t freq,freq_t low,freq_t total){
	freq_t tmp=coder->help*low;
	assert((coder!=NULL)&&(coder->file!=NULL)&&(coder->isencoder==0));
	assert((0<freq)&&(0<total)&&((freq+low)<=total));
	if((freq+low)<total)
		coder->range=coder->help*freq;
	else
		coder->range-=tmp;
	coder->low-=tmp;
}