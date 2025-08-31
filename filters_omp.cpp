#include "Image.h"
#include "PGMImage.h"
#include "PPMImage.h"
#include "FilterKernels.h"
#include "timing.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <omp.h>

static Image* load_any(const char* filename, char* kind){
    FILE* f = std::fopen(filename,"r");
    if(!f){ std::perror("open"); std::exit(1); }
    char magic[3];
    if (std::fscanf(f,"%2s",magic) != 1){ std::fclose(f); std::exit(1); }
    std::fclose(f);

    Image* img = 0;
    if (std::strcmp(magic,"P2")==0){ img = new PGMImage(); *kind='g'; }
    else if (std::strcmp(magic,"P3")==0){ img = new PPMImage(); *kind='c'; }
    else { std::fprintf(stderr,"Formato no soportado: %s\n", magic); std::exit(1); }
    img->load(filename);
    return img;
}

int main(int argc, char* argv[]){
    if (argc < 6){
        std::fprintf(stderr,"Uso: %s <in> <out> --f <blur|laplace|sharpen> <threads>\n", argv[0]);
        return 1;
    }
    const char* in  = argv[1];
    const char* out = argv[2];
    if (std::strcmp(argv[3],"--f")!=0) return 1;
    const char* fname = argv[4];
    int T = std::atoi(argv[5]);
    if (T<=0) T=1;

    int K[3][3]; int factor=1, offset=0;
    if (std::strcmp(fname,"blur")==0)      kernel_blur(K,factor,offset);
    else if (std::strcmp(fname,"laplace")==0) kernel_laplace(K,factor,offset);
    else if (std::strcmp(fname,"sharpen")==0) kernel_sharpen(K,factor,offset);
    else return 1;

    char kind=0;
    Image* img = load_any(in, &kind);
    const int w = img->getWidth();
    const int h = img->getHeight();
    const int M = img->getMaxval();
    const int ch = (kind=='g')? 1 : 3;

    const int* src = img->data();
    int* dst = new int[w*h*ch];
    for (int i=0;i<w*h*ch;i++) dst[i]=src[i]; // conservar bordes

    struct timespec cpu0; std::chrono::high_resolution_clock::time_point w0;
    tic(cpu0, w0);

    omp_set_num_threads(T);
    if (ch==1){
        #pragma omp parallel for schedule(static)
        for (int y=1; y<h-1; y++){
            for (int x=1; x<w-1; x++){
                int acc=0;
                acc += src[(y-1)*w + (x-1)] * K[0][0];
                acc += src[(y-1)*w + (x  )] * K[0][1];
                acc += src[(y-1)*w + (x+1)] * K[0][2];
                acc += src[(y  )*w + (x-1)] * K[1][0];
                acc += src[(y  )*w + (x  )] * K[1][1];
                acc += src[(y  )*w + (x+1)] * K[1][2];
                acc += src[(y+1)*w + (x-1)] * K[2][0];
                acc += src[(y+1)*w + (x  )] * K[2][1];
                acc += src[(y+1)*w + (x+1)] * K[2][2];
                acc = acc / factor + offset;
                if (acc<0) acc=0; if (acc>M) acc=M;
                dst[y*w + x] = acc;
            }
        }
    } else {
        #pragma omp parallel for schedule(static)
        for (int y=1; y<h-1; y++){
            for (int x=1; x<w-1; x++){
                long r=0,g=0,b=0;
                for (int dy=-1; dy<=1; dy++){
                    for (int dx=-1; dx<=1; dx++){
                        const int wgt = K[dy+1][dx+1];
                        const int idx = ((y+dy)*w + (x+dx))*3;
                        r += (long)src[idx  ] * wgt;
                        g += (long)src[idx+1] * wgt;
                        b += (long)src[idx+2] * wgt;
                    }
                }
                r = r / factor + offset; if (r<0) r=0; if (r>M) r=M;
                g = g / factor + offset; if (g<0) g=0; if (g>M) g=M;
                b = b / factor + offset; if (b<0) b=0; if (b>M) b=M;
                const int out_idx = (y*w + x)*3;
                dst[out_idx  ] = (int)r;
                dst[out_idx+1] = (int)g;
                dst[out_idx+2] = (int)b;
            }
        }
    }

    Timings tm = toc(cpu0, w0);

    if (kind=='g') ((PGMImage*)img)->setData(dst);
    else           ((PPMImage*)img)->setData(dst);

    img->save(out);
    std::printf("CPU_ms=%.3f Wall_ms=%.3f Threads=%d\n", tm.cpu_ms, tm.wall_ms, T);

    delete img; // libera el buffer dentro del destructor
    return 0;
}