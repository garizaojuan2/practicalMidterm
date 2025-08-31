#include "Image.h"
#include "PGMImage.h"
#include "PPMImage.h"
#include "FilterKernels.h"
#include "timing.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

static Image* load_any(const char* filename){
    FILE* f = std::fopen(filename,"r");
    if(!f){ std::perror("open"); std::exit(1); }
    char magic[3]; if (std::fscanf(f,"%2s",magic)!=1) std::exit(1);
    std::fclose(f);
    Image* img = 0;
    if (std::strcmp(magic,"P2")==0) img = new PGMImage();
    else if (std::strcmp(magic,"P3")==0) img = new PPMImage();
    else std::exit(1);
    img->load(filename);
    return img;
}

int main(int argc, char* argv[]){
    if (argc < 5) return 1;
    const char* in = argv[1];
    const char* out = argv[2];
    const char* flag = argv[3];
    const char* fname = argv[4];
    if (std::strcmp(flag,"--f")!=0) return 1;

    int K[3][3]; int factor=1, offset=0;
    if (std::strcmp(fname,"blur")==0) kernel_blur(K,factor,offset);
    else if (std::strcmp(fname,"laplace")==0) kernel_laplace(K,factor,offset);
    else if (std::strcmp(fname,"sharpen")==0) kernel_sharpen(K,factor,offset);
    else return 1;

    Image* img = load_any(in);
    struct timespec cpu0; std::chrono::high_resolution_clock::time_point w0;
    tic(cpu0, w0);
    img->applyFilter(K, factor, offset);
    Timings t = toc(cpu0, w0);
    img->save(out);
    std::printf("CPU_ms=%.3f Wall_ms=%.3f\n", t.cpu_ms, t.wall_ms);
    delete img;
    return 0;
}
