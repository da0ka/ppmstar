/*
References:
1. M. Crochemore and C. Hancart. Automata for matching patterns. in Handbook of Formal Languages, G. Rosenberg and A. Salomaa, eds., volume 2, Linear Modeling, Springer-Verlag, 1997, 399--462.
2. J. Chleary and W. Teahan. Unbounded length contexts for PPM. The Computer Journal, 40(2/3):67-75, 1997.
*/
#ifndef _SUFFIXAUTOMATON_H_
#define _SUFFIXAUTOMATON_H_
typedef struct _suffixautomaton_t suffixautomaton_t;
typedef struct _sainfo_t sainfo_t;
typedef struct _state_t state_t;
typedef struct _edge_t edge_t;
#pragma pack(1)
struct _state_t{
	edge_t *edges;
	state_t *suffix;
	int length;
	unsigned short total;
	unsigned char numedges;
};
struct _edge_t{
	state_t *successor;
	edge_t *next;
	unsigned char count;
	unsigned char symbol;
};
#pragma pack()
struct _sainfo_t{
	state_t *max,*med,*min;
	edge_t **found;
};
extern suffixautomaton_t *suffixautomaton_create();
extern void suffixautomaton_release(suffixautomaton_t *sa);
extern void suffixautomaton_getinfo(suffixautomaton_t *sa,sainfo_t *info);
extern void suffixautomaton_update(suffixautomaton_t *sa,sainfo_t *info,int symbol);
#endif