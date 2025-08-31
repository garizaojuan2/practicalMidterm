#include "PPMImage.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void skip_comments(FILE* f){
    int c = std::fgetc(f);
    while (c == '#'){
        while (c != '\n' && c != EOF) c = std::fgetc(f);
        c = std::fgetc(f);
    }
    while (c==' ' || c=='\n' || c=='\r' || c=='\t') c = std::fgetc(f);
    std::ungetc(c, f);
}

void PPMImage::loadWithMagic(FILE* f, const char* magic){
    if (std::strcmp(magic,"P3")!=0) std::exit(1);

    skip_comments(f);
    if (std::fscanf(f, "%d %d", &width, &height) != 2) std::exit(1);

    skip_comments(f);
    if (std::fscanf(f, "%d", &maxval) != 1) std::exit(1);

    delete[] pixels;
    pixels = new int[width*height*3];

    for (int i=0;i<width*height*3;i++){
        if (std::fscanf(f, "%d", &pixels[i]) != 1) std::exit(1);
    }
}

void PPMImage::load(const char* filename){
    FILE* f = std::fopen(filename,"r");
    if(!f){ std::perror("open"); std::exit(1); }
    char magic[3];
    if (std::fscanf(f,"%2s",magic) != 1){ std::fclose(f); std::exit(1); }
    loadWithMagic(f, magic);
    std::fclose(f);
}

void PPMImage::save(const char* filename) const{
    FILE* f = std::fopen(filename,"w");
    if(!f){ std::perror("save"); std::exit(1); }
    std::fprintf(f,"P3\n%d %d\n%d\n", width, height, maxval);
    for (int i=0;i<height;i++){
        for(int j=0;j<width;j++){
            const int idx = (i*width+j)*3;
            std::fprintf(f, "%d %d %d\n", pixels[idx], pixels[idx+1], pixels[idx+2]);
        }
    }
    std::fclose(f);
}

void PPMImage::applyFilter(const int K[3][3], int factor, int offset){
    const int N = width*height;
    int* out = new int[N*3];
    for (int i=0;i<N*3;i++) out[i]=pixels[i];

    for (int y=1;y<height-1;y++){
        for (int x=1;x<width-1;x++){
            long r=0,g=0,b=0;
            for (int dy=-1; dy<=1; dy++){
                for (int dx=-1; dx<=1; dx++){
                    const int wgt = K[dy+1][dx+1];
                    const int idx = ((y+dy)*width + (x+dx))*3;
                    r += pixels[idx  ] * wgt;
                    g += pixels[idx+1] * wgt;
                    b += pixels[idx+2] * wgt;
                }
            }
            r = r / factor + offset;
            g = g / factor + offset;
            b = b / factor + offset;
            if (r<0) r=0; if (r>maxval) r=maxval;
            if (g<0) g=0; if (g>maxval) g=maxval;
            if (b<0) b=0; if (b>maxval) b=maxval;
            const int out_idx = (y*width + x)*3;
            out[out_idx  ] = (int)r;
            out[out_idx+1] = (int)g;
            out[out_idx+2] = (int)b;
        }
    }
    delete[] pixels;
    pixels = out;
}

void PPMImage::setData(int* newbuf){
    delete[] pixels;
    pixels = newbuf;
}
