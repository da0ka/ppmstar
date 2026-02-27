#include"ppmstar.h"
#include"rangecoder.h"
#include<time.h>
#include<limits.h>

static void encode(FILE *infile,FILE *outfile){
	int c,i=0;
	ppmstar_t *ppm=ppmstar_create();
	coder_t *coder=rangecoder_create();
	rangecoder_init(coder,outfile,0,1);
	while((c=fgetc(infile))!=EOF){
		ppmstar_encode_symbol(ppm,coder,c,i++);
		ppmstar_update(ppm,c);
	}
	ppmstar_encode_eof(ppm,coder,i);
	ppmstar_release(ppm);
	rangecoder_flush(coder);
	rangecoder_release(coder);
}
static void decode(FILE *infile,FILE *outfile){
	coder_t *coder=rangecoder_create();
	if(rangecoder_init(coder,infile,0,0)){
		fprintf(stderr,"could not suceessfully open input data\n");
		rangecoder_release(coder);
		return;
	}
	int c,i=0;
	ppmstar_t *ppm=ppmstar_create();
	while((c=ppmstar_decode_symbol(ppm,coder,i++))<256){
		fputc(c,outfile);
		ppmstar_update(ppm,c);
	}
	ppmstar_release(ppm);
	rangecoder_flush(coder);
	rangecoder_release(coder);
}
int main(int argc,const char *argv[]){
	FILE *infile,*outfile;
	int inn,outn;
	if(argc!=4||argv[1][0]!='e'&&argv[1][0]!='d'){
		fprintf(stderr,"usage : %s e|d infile outfile\n",argv[0]);
		return 1;
	}
	infile=fopen(argv[2],"rb");
	if(!infile){
		perror(argv[2]);
		return 1;
	}
	outfile=fopen(argv[3],"wb");
	if(!outfile){
		perror(argv[3]);
		fclose(infile);
		return 1;
	}
	clock_t start=clock();
	if(argv[1][0]=='e')
		encode(infile,outfile);
	else
		decode(infile,outfile);
	inn=ftell(infile);outn=ftell(outfile);
	fclose(infile);fclose(outfile);
	fprintf(stderr,"%s : %i byte -> %i byte",argv[2],inn,outn);
	if(argv[1][0]=='e')
		fprintf(stderr," ( %.4f bpc )",outn*8.0/(double)inn);
	fprintf(stderr," ( %.4f sec )\n",(double)(clock()-start)/(double)CLOCKS_PER_SEC);
	return 0;
}