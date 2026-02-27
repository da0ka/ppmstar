/*
Reference:
M. Crochemore and C. Hancart. Automata for matching patterns. in Handbook of Formal Languages,
G. Rosenberg and A. Salomaa, eds., volume 2, Linear Modeling, Springer-Verlag, 1997, 399--462.
*/
#include"suffixautomaton.h"
#include"memorypool.h"
#include<stdlib.h>
#include<limits.h>
//#define DISABLE_UPDATE_EXCLUSIONS
struct _suffixautomaton_t{
	state_t *root,*point;
	memorypool_t *pool_states;
	memorypool_t *pool_edges;
};
#pragma mark -
// edgeを新規作成
static edge_t *_edge_create(suffixautomaton_t *sa,int symbol,state_t *successor){
	edge_t *edge=memorypool_malloc(sa->pool_edges);
	edge->successor=successor;
	edge->next=NULL;
	edge->count=0;
	edge->symbol=symbol;
	return edge;
}
// stateを新規作成
static state_t *_state_create(suffixautomaton_t *sa,int length){
	state_t *state=memorypool_malloc(sa->pool_states);
	state->edges=NULL;
	state->suffix=NULL;
	state->length=length;
	state->total=0;
	state->numedges=UCHAR_MAX;
	return state;
}
// stateを複製
static inline state_t *_state_copy(suffixautomaton_t *sa,int length,state_t *from){
	state_t *state=memorypool_malloc(sa->pool_states);
	edge_t *src=from->edges,**dst=&(state->edges);
	state->suffix=from->suffix;
	state->length=length;
	state->total=from->total;
	state->numedges=from->numedges;
	do // edgeを複製
		(*dst)=memorypool_malloc(sa->pool_edges),
		(*dst)->successor=src->successor,
		(*dst)->count=src->count,
		(*dst)->symbol=src->symbol,
		(*dst)->next=0,dst=&((*dst)->next);
	while(src=src->next);
	return state;
}
#pragma mark -
// stateからsymbolのedgeを探索
static edge_t **_state_search(state_t *state,int symbol){
	edge_t **e=&(state->edges);
	for(;*e&&(*e)->symbol!=symbol;e=&((*e)->next));
	return e;
}
// stateとedgeの頻度を更新
static void _state_update(state_t *s,edge_t ***e, int up){
	edge_t *t;
	if((**e)->count+up>UCHAR_MAX)// rescale
		for(t=s->edges,s->total=0;s->total+=t->count>>=1,t=t->next;);
	s->total+=up;
	// 最大頻度のedgeは常に先頭に移動
	if(s->edges->count<((**e)->count+=up))
		t=(**e),(**e)=t->next,t->next=s->edges,
		s->edges=t,(*e)=&t;
}
#pragma mark -
// Suffix Automatonの初期化を行います
suffixautomaton_t *suffixautomaton_create(){
	suffixautomaton_t *sa=malloc(sizeof(suffixautomaton_t));
	if(sa){
		// 記憶空間の確保
		sa->pool_states=memorypool_create(sizeof(state_t),1<<10);
		sa->pool_edges=memorypool_create(sizeof(edge_t),1<<10);
		// 初期化
		sa->root=sa->point=_state_create(sa,0);// rootを作成
	}
	return sa;
}
// Suffix Automatonの終了処理を行います
void suffixautomaton_release(suffixautomaton_t *sa){
	if(sa){
		// 記憶空間の解放
		memorypool_release(sa->pool_states);
		memorypool_release(sa->pool_edges);
		free(sa);
	}
}
// 現在のpointを出力・infoの初期化
void suffixautomaton_getinfo(suffixautomaton_t *sa,sainfo_t *info){
	info->max=sa->point;
	info->med=info->min=NULL;
	info->found=NULL;
}
void suffixautomaton_update(suffixautomaton_t *sa,sainfo_t *info,int symbol){
	state_t *min=info->min;
	state_t *p=info->max,*s,*q=info->med,*r,*newmin;
	edge_t **found=info->found;
	edge_t *t,**e,**newfound;
	s=_state_create(sa,p->length+1);
	// maxからmedまでのstateに、新しいedgeを追加する
	for(p;p!=q;p=p->suffix){
		t=_edge_create(sa,symbol,s);
		e=p->edges?&(p->edges->next):&(p->edges);
		t->next=*e;*e=t;
		p->numedges++;
	}
	if(!p)s->suffix=sa->root;
	else{
		newmin=min;
		newfound=found;
		// medからminまでのstateが、symbolのedgeを持っていないか探索
		// 無ければ新しいedgeを追加する
		for(;p!=min;p=p->suffix){
			e=_state_search(p,symbol);
			if(*e){
				newmin=p;
				newfound=e;
				break;
			}
			*e=_edge_create(sa,symbol,s);
			p->numedges++;
		}
//		p=newmin;
		e=newfound;q=(*e)->successor;
		if(q->length==p->length+1)s->suffix=q;
		else{// eのsuccessor qが不正なものなら、qを複製する
			r=_state_copy(sa,p->length+1,q);
			q->suffix=s->suffix=r;
			do{// successorがqのedgeを修正する
				(*e)->successor=r;
				p=p->suffix;
				if(p==NULL)break;
				e=_state_search(p,symbol);
			}while((*e)->successor==q);
		}
		// 頻度の更新
		if(newmin!=min)
			for(p=newmin,e=newfound;;e=_state_search(p,symbol)){
				_state_update(p,&e,1);
				p=p->suffix;
				if(p==min)break;
			}
		_state_update(min,&found,2);
#ifdef DISABLE_UPDATE_EXCLUSIONS
		// rootまで頻度の更新を行う
		for(p=min->suffix;p;p=p->suffix){
			e=_state_search(p,symbol);
			_state_update(p,&e,1);
		}
#endif
	}
	sa->point=s;
}