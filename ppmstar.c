#include"ppmstar.h"
#include"suffixautomaton.h"
#include<stdlib.h>
#include<limits.h>
//#define DISABLE_EXCLUSIONS
#define CHAR_SIZE (1<<CHAR_BIT)
typedef struct _contextdata_t contextdata_t;
struct _contextdata_t{
	int numsymbols, numexclusions;
	int s2r[CHAR_SIZE], r2s[CHAR_SIZE], exclusions[CHAR_SIZE+1];
	edge_t **edges[CHAR_SIZE];
	freq_t counts[CHAR_SIZE+1], escape;
};
// state pの情報を取得
static void _contextdata_get(state_t *p,contextdata_t *data, int id){
	edge_t **e=&(p->edges);
	int u=0;
	for(;*e;e=&((*e)->next))
#ifndef DISABLE_EXCLUSIONS
		if(data->exclusions[(*e)->symbol]^id)
#endif
		{
			data->exclusions[(*e)->symbol]=id;
			data->s2r[data->r2s[u]=(*e)->symbol]=u;
			data->counts[u+1]=data->counts[u]+(*e)->count+1;
			data->edges[u++]=e;
		}
	data->numexclusions
#ifdef DISABLE_EXCLUSIONS
=
#else
+=
#endif
	data->numsymbols=u;
	data->escape=u;//* Method C
}
#pragma mark -
// 符号化・復号化を行う次数の選択
static state_t *_ppmstar_chooseorder(state_t *p){
	state_t *q=p;
	// Simple LOE
	for(;((q=q->suffix)!=NULL)&&(((p->edges->count+1)*(q->total+((q->numedges+1)<<1)))<=((q->edges->count+1)*(p->total+((p->numedges+1)<<1))));p=q);
	// SDC
//  for(;((q=q->suffix)!=NULL)&&(q->numedges==p->numedges);p=q);
	return p;
}
static int _bsearch(freq_t target,freq_t *counts,int high){
	int low=0,mid;
	while(low<=high)counts[mid=low+high>>1]>target?high=mid-1:(low=mid+1);
	return high;
}
#pragma mark -
struct _ppmstar_t{
	sainfo_t info;
	contextdata_t data;
	suffixautomaton_t *sa;
};
ppmstar_t *ppmstar_create(){
	ppmstar_t *ppm=malloc(sizeof(ppmstar_t));
	if(ppm){
		ppm->sa=suffixautomaton_create();
		int i=CHAR_SIZE;
		for(;ppm->data.exclusions[i]=-1,i--;);
	}return ppm;
}
void ppmstar_release(ppmstar_t *ppm){
	if(ppm)suffixautomaton_release(ppm->sa), free(ppm);
}
// 記号の符号化
void ppmstar_encode_symbol(ppmstar_t *ppm,coder_t *coder,int symbol, int id){
	sainfo_t *info=&(ppm->info);
	contextdata_t *data=&(ppm->data);
	state_t *p,*med;
	freq_t low,total,escape;
	int rank;
	// まず初期化
	suffixautomaton_getinfo(ppm->sa,info);
	data->counts[0]=data->numexclusions=0;
	// 符号化開始
	for(p=info->max;p=p->suffix;){
		med=p;
		p=_ppmstar_chooseorder(p);// 符号化を行う次数を決める
		_contextdata_get(p,data,id); // その決めた次数のdataを取得
		total=data->counts[data->numsymbols];
		if(0<data->escape){
			escape=p->numedges+1;
			if(data->exclusions[symbol]==id){// 対象の記号があれば、その記号を符号化
				low=data->counts[rank=data->s2r[symbol]];
				rangecoder_encode(coder,data->counts[rank+1]-low,low,total+escape);
				info->min=p;
				info->med=med;
				info->found=data->edges[rank];
				return;// 終了
			}
			// 無ければ、Escape Symbolを符号化して、次の次数へ
			rangecoder_encode(coder,escape,total,total+escape);
		}
	}
	// 最後まで対象の記号が見つからなかった場合、Order(-1)を用いて符号化
	total=CHAR_SIZE-data->numexclusions;
	for(low=0;symbol;)if(data->exclusions[--symbol]^id)++low;
	rangecoder_encode(coder,1,low,total+1);
}
// EOF記号の符号化
void ppmstar_encode_eof(ppmstar_t *ppm,coder_t *coder, int id){
	sainfo_t *info=&(ppm->info);
	contextdata_t *data=&(ppm->data);
	state_t *p;
	freq_t total,escape;
	suffixautomaton_getinfo(ppm->sa,info);
	data->counts[0]=data->numexclusions=0;
	for(p=info->max->suffix;p;p=p->suffix){
		p=_ppmstar_chooseorder(p);// 符号化を行う次数を決める
		_contextdata_get(p,data,id); // その決めた次数のdataを取得
		total=data->counts[data->numsymbols];
		escape=data->escape;
		// EOFはどの次数も持っていないので、Escape Symbolを符号化して、次の次数へ
		if(0<escape)
			rangecoder_encode(coder,escape,total,total+escape);
	}
	// Order(-1)を用いて符号化
	total=CHAR_SIZE-data->numexclusions;
	rangecoder_encode(coder,1,total,total+1);
}
// 記号の復号化
int ppmstar_decode_symbol(ppmstar_t *ppm,coder_t *coder, int id){
	sainfo_t *info=&(ppm->info);
	contextdata_t *data=&(ppm->data);
	state_t *p,*med;
	freq_t freq,low,total,escape,target;
	int rank;
	// まず初期化
	suffixautomaton_getinfo(ppm->sa,info);
	data->counts[0]=data->numexclusions=0;
	// 復号化開始
	for(p=info->max->suffix;p;p=p->suffix){
		med=p;
		p=_ppmstar_chooseorder(p);// 符号化と同じように復号化を行う次数を決める
		_contextdata_get(p,data,id); // その決めた次数のdataを取得
		total=data->counts[data->numsymbols];
		if(0<data->escape){
			escape=p->numedges+1;
			target=rangecoder_decode_target(coder,total+escape);
			if(target<total){// 対象がEscape Symbolではないなら、記号を探して、復号化
				rank=_bsearch(target,data->counts,data->numsymbols-1);
				low=data->counts[rank];
				freq=data->counts[rank+1]-low;
				rangecoder_decode(coder,freq,low,total+escape);
				info->min=p;
				info->med=med;
				info->found=data->edges[rank];
				return data->r2s[rank];// 終了
			}
			// Escape Symbolを復号化して次の次数へ
			rangecoder_decode(coder,escape,total,total+escape);
		}
	}
	// 最後まで対象の記号が見つからなかった場合、Order(-1)を用いて復号化
	total=CHAR_SIZE+1-data->numexclusions;
	target=rangecoder_decode_target(coder,total);
	for(rank=low=-1;data->exclusions[++rank]==id||target>++low;);
	rangecoder_decode(coder,1,low,total);
	return rank;
}
// SuffixAutomatonの更新
void ppmstar_update(ppmstar_t *ppm,int symbol){
	suffixautomaton_update(ppm->sa,&(ppm->info),symbol);
}