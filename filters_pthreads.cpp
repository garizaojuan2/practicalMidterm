#include "Image.h"
#include "PGMImage.h"
#include "PPMImage.h"
#include "FilterKernels.h"
#include "timing.h"

#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Task {
    int y0, y1;
    int width, height, maxval;
    int channels;           // 1 = PGM, 3 = PPM
    const int* in;          // buffer de entrada
    int* out;               // buffer de salida
    int K[3][3];
    int factor, offset;
};

static void* run(void* arg){
    Task* t = (Task*)arg;
    const int w = t->width;
    const int h = t->height;
    const int M = t->maxval;

    const int y_start = (t->y0 < 1) ? 1 : t->y0;
    const int y_end   = (t->y1 > h-1) ? (h-1) : t->y1;

    if (t->channels == 1){
        for (int y = y_start; y < y_end; ++y){
            for (int x = 1; x < w-1; ++x){
                int acc = 0;
                acc += t->in[(y-1)*w + (x-1)] * t->K[0][0];
                acc += t->in[(y-1)*w + (x  )] * t->K[0][1];
                acc += t->in[(y-1)*w + (x+1)] * t->K[0][2];
                acc += t->in[(y  )*w + (x-1)] * t->K[1][0];
                acc += t->in[(y  )*w + (x  )] * t->K[1][1];
                acc += t->in[(y  )*w + (x+1)] * t->K[1][2];
                acc += t->in[(y+1)*w + (x-1)] * t->K[2][0];
                acc += t->in[(y+1)*w + (x  )] * t->K[2][1];
                acc += t->in[(y+1)*w + (x+1)] * t->K[2][2];
                acc = acc / t->factor + t->offset;
                if (acc < 0) acc = 0; if (acc > M) acc = M;
                t->out[y*w + x] = acc;
            }
        }
    } else {
        for (int y = y_start; y < y_end; ++y){
            for (int x = 1; x < w-1; ++x){
                long r=0, g=0, b=0;
                for (int dy = -1; dy <= 1; ++dy){
                    for (int dx = -1; dx <= 1; ++dx){
                        const int wgt = t->K[dy+1][dx+1];
                        const int idx = ((y+dy)*w + (x+dx)) * 3;
                        r += (long)t->in[idx  ] * wgt;
                        g += (long)t->in[idx+1] * wgt;
                        b += (long)t->in[idx+2] * wgt;
                    }
                }
                r = r / t->factor + t->offset;
                g = g / t->factor + t->offset;
                b = b / t->factor + t->offset;
                if (r < 0) r = 0; if (r > M) r = M;
                if (g < 0) g = 0; if (g > M) g = M;
                if (b < 0) b = 0; if (b > M) b = M;
                const int out_idx = (y*w + x) * 3;
                t->out[out_idx  ] = (int)r;
                t->out[out_idx+1] = (int)g;
                t->out[out_idx+2] = (int)b;
            }
        }
    }
    return 0;
}

static Image* load_any(const char* filename, char* kind){
    FILE* f = std::fopen(filename, "r");
    if (!f){ std::perror("open"); std::exit(1); }
    char magic[3];
    if (std::fscanf(f, "%2s", magic) != 1){ std::fclose(f); std::exit(1); }
    std::fclose(f);

    Image* img = 0;
    if (std::strcmp(magic, "P2") == 0){
        img = new PGMImage(); *kind = 'g';
    } else if (std::strcmp(magic, "P3") == 0){
        img = new PPMImage(); *kind = 'c';
    } else {
        std::fprintf(stderr, "Formato no soportado: %s\n", magic);
        std::exit(1);
    }
    img->load(filename);
    return img;
}

int main(int argc, char* argv[]){
    if (argc < 6){
        std::fprintf(stderr, "Uso: %s <in> <out> --f <blur|laplace|sharpen> <threads>\n", argv[0]);
        return 1;
    }
    const char* in  = argv[1];
    const char* out = argv[2];
    if (std::strcmp(argv[3], "--f") != 0) return 1;
    const char* fname = argv[4];
    int T = std::atoi(argv[5]);
    if (T <= 0) T = 1;

    int K[3][3]; int factor=1, offset=0;
    if (std::strcmp(fname, "blur") == 0)      kernel_blur(K, factor, offset);
    else if (std::strcmp(fname, "laplace")==0) kernel_laplace(K, factor, offset);
    else if (std::strcmp(fname, "sharpen")==0) kernel_sharpen(K, factor, offset);
    else return 1;

    char kind = 0;
    Image* img = load_any(in, &kind);
    const int w = img->getWidth();
    const int h = img->getHeight();
    const int M = img->getMaxval();
    const int ch = (kind == 'g') ? 1 : 3;

    const int* src = img->data();
    int* dst = new int[w*h*ch];
    for (int i=0; i<w*h*ch; ++i) dst[i] = src[i]; // conservar bordes

    struct timespec cpu0; std::chrono::high_resolution_clock::time_point w0;
    tic(cpu0, w0);

    pthread_t* th  = (pthread_t*)std::malloc(sizeof(pthread_t)*T);
    Task*      job = (Task*)     std::malloc(sizeof(Task)     *T);

    const int base = h / T;
    const int rem  = h % T;
    int y = 0;
    for (int t=0; t<T; ++t){
        const int take = base + (t < rem ? 1 : 0);
        job[t].y0 = y;
        job[t].y1 = y + take;
        job[t].width   = w;
        job[t].height  = h;
        job[t].maxval  = M;
        job[t].channels= ch;
        job[t].in      = src;
        job[t].out     = dst;
        job[t].factor  = factor;
        job[t].offset  = offset;
        for (int i=0;i<3;i++) for (int j=0;j<3;j++) job[t].K[i][j] = K[i][j];
        pthread_create(&th[t], 0, run, &job[t]);
        y += take;
    }
    for (int t=0; t<T; ++t) pthread_join(th[t], 0);

    Timings tm = toc(cpu0, w0);

    if (kind == 'g'){
        ((PGMImage*)img)->setData(dst);
    } else {
        ((PPMImage*)img)->setData(dst);
    }
    img->save(out);
    std::printf("CPU_ms=%.3f Wall_ms=%.3f Threads=%d\n", tm.cpu_ms, tm.wall_ms, T);

    delete img;
    std::free(th);
    std::free(job);
    return 0;
}
