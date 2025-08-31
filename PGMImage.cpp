#include "PGMImage.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>

static void skip_comments(FILE* f){
    int c = std::fgetc(f);
    while (c == '#'){
        while (c != '\n' && c != EOF) c = std::fgetc(f);
        c = std::fgetc(f);
    }
    while (c==' ' || c=='\n' || c=='\r' || c=='\t') c = std::fgetc(f);
    std::ungetc(c, f);
}

void PGMImage::loadWithMagic(FILE* f, const char* magic){
    if (std::strcmp(magic,"P2")!=0) std::exit(1);

    skip_comments(f);
    if (std::fscanf(f, "%d %d", &width, &height) != 2) std::exit(1);

    skip_comments(f);
    if (std::fscanf(f, "%d", &maxval) != 1) std::exit(1);

    delete[] pixels;
    pixels = new int[width*height];

    for (int i=0;i<width*height;i++){
        if (std::fscanf(f, "%d", &pixels[i]) != 1) std::exit(1);
    }
}

void PGMImage::load(const char* filename){
    FILE* f = std::fopen(filename,"r");
    if(!f){ std::perror("open"); std::exit(1); }
    char magic[3];
    if (std::fscanf(f,"%2s",magic) != 1){ std::fclose(f); std::exit(1); }
    loadWithMagic(f, magic);
    std::fclose(f);
}

void PGMImage::save(const char* filename) const{
    FILE* f = std::fopen(filename,"w");
    if(!f){ std::perror("save"); std::exit(1); }
    std::fprintf(f,"P2\n%d %d\n%d\n", width, height, maxval);
    for (int i=0;i<height;i++){
        for(int j=0;j<width;j++){
            std::fprintf(f, "%d ", pixels[i*width+j]);
        }
        std::fprintf(f,"\n");
    }
    std::fclose(f);
}

void PGMImage::applyFilter(const int K[3][3], int factor, int offset){
    const int n = width*height;
    int* out = new int[n];
    for (int i=0;i<n;i++) out[i]=pixels[i];

    for (int y=1;y<height-1;y++){
        for (int x=1;x<width-1;x++){
            int acc=0;
            acc += pixels[(y-1)*width + (x-1)] * K[0][0];
            acc += pixels[(y-1)*width + (x  )] * K[0][1];
            acc += pixels[(y-1)*width + (x+1)] * K[0][2];
            acc += pixels[(y  )*width + (x-1)] * K[1][0];
            acc += pixels[(y  )*width + (x  )] * K[1][1];
            acc += pixels[(y  )*width + (x+1)] * K[1][2];
            acc += pixels[(y+1)*width + (x-1)] * K[2][0];
            acc += pixels[(y+1)*width + (x  )] * K[2][1];
            acc += pixels[(y+1)*width + (x+1)] * K[2][2];
            acc = acc / factor + offset;
            if (acc<0) acc=0; if (acc>maxval) acc=maxval;
            out[y*width+x]=acc;
        }
    }
    delete[] pixels;
    pixels = out;
}

void PGMImage::setData(int* newbuf){
    delete[] pixels;
    pixels = newbuf;
}
