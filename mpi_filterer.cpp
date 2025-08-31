#include "Image.h"
#include "PGMImage.h"
#include "PPMImage.h"
#include "FilterKernels.h"
#include "timing.h"

#include <mpi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void load_on_root_and_bcast(const char* in, const char* fname,
    int& w, int& h, int& M, int& ch,
    int K[3][3], int& factor, int& offset,
    int*& full_src, Image*& img, int rank)
    {
    if (rank == 0){
        FILE* f = std::fopen(in,"r");
        if(!f){ std::perror("open"); std::exit(1); }
        char magic[3]; if (std::fscanf(f,"%2s",magic)!=1){ std::fclose(f); std::exit(1); }
        std::fclose(f);
        if (std::strcmp(magic,"P2")==0){ img = new PGMImage(); ch = 1; }
        else if (std::strcmp(magic,"P3")==0){ img = new PPMImage(); ch = 3; }
        else { std::fprintf(stderr,"Formato no soportado: %s\n", magic); std::exit(1); }
        img->load(in);
        w = img->getWidth(); h = img->getHeight(); M = img->getMaxval();
        full_src = img->data();

        if (std::strcmp(fname,"blur")==0)      kernel_blur(K,factor,offset);
        else if (std::strcmp(fname,"laplace")==0) kernel_laplace(K,factor,offset);
        else if (std::strcmp(fname,"sharpen")==0) kernel_sharpen(K,factor,offset);
        else { std::fprintf(stderr,"Filtro desconocido\n"); std::exit(1); }
    }

    MPI_Bcast(&w,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(&h,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(&M,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(&ch,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(&factor,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(&offset,1,MPI_INT,0,MPI_COMM_WORLD);
    MPI_Bcast(K,9,MPI_INT,0,MPI_COMM_WORLD);
}

static void convolve_block(const int* in, int* out, int w, int h_local, int M,
    const int K[3][3], int factor, int offset, int ch)
    {
    if (w < 3 || h_local < 1){ return; }
    const int row = w*ch;
    if (ch == 1){
        for (int y=1; y<=h_local; ++y){
            for (int x=1; x<w-1; ++x){
                int acc=0;
                acc += in[(y-1)*row + (x-1)] * K[0][0];
                acc += in[(y-1)*row + (x  )] * K[0][1];
                acc += in[(y-1)*row + (x+1)] * K[0][2];
                acc += in[(y  )*row + (x-1)] * K[1][0];
                acc += in[(y  )*row + (x  )] * K[1][1];
                acc += in[(y  )*row + (x+1)] * K[1][2];
                acc += in[(y+1)*row + (x-1)] * K[2][0];
                acc += in[(y+1)*row + (x  )] * K[2][1];
                acc += in[(y+1)*row + (x+1)] * K[2][2];
                acc = acc / factor + offset;
                if (acc<0) acc=0; if (acc>M) acc=M;
                out[(y-1)*row + x] = acc;
            }
        }
    } else { // ch==3
        for (int y=1; y<=h_local; ++y){
            for (int x=1; x<w-1; ++x){
                long r=0,g=0,b=0;
                for (int dy=-1; dy<=1; ++dy){
                    for (int dx=-1; dx<=1; ++dx){
                        const int wgt = K[dy+1][dx+1];
                        const int idx = ((y+dy)*row + (x+dx)*3);
                        r += (long)in[idx  ] * wgt;
                        g += (long)in[idx+1] * wgt;
                        b += (long)in[idx+2] * wgt;
                    }
                }
                r = r/factor + offset; if (r<0) r=0; if (r>M) r=M;
                g = g/factor + offset; if (g<0) g=0; if (g>M) g=M;
                b = b/factor + offset; if (b<0) b=0; if (b>M) b=M;
                const int o = (y-1)*row + x*3;
                out[o  ] = (int)r; out[o+1] = (int)g; out[o+2] = (int)b;
            }
        }
    }
}

int main(int argc, char* argv[]){
    MPI_Init(&argc, &argv);
    int rank, nprocs;
    MPI_Comm_rank(MPI_COMM_WORLD,&rank);
    MPI_Comm_size(MPI_COMM_WORLD,&nprocs);

    if (argc < 5){
        if (rank==0) std::fprintf(stderr,"Uso: mpirun -np P ./mpi_filterer <in> <out> --f <blur|laplace|sharpen>\n");
        MPI_Finalize(); return 1;
    }
    const char* in  = argv[1];
    const char* out = argv[2];
    if (std::strcmp(argv[3],"--f")!=0){ if(rank==0) std::fprintf(stderr,"Falta --f\n"); MPI_Finalize(); return 1; }
    const char* fname = argv[4];

    int w=0,h=0,M=255,ch=1;
    int K[3][3]; int factor=1, offset=0;
    int* full_src = 0;
    Image* img = 0;

    load_on_root_and_bcast(in, fname, w,h,M,ch, K,factor,offset, full_src, img, rank);

    const int row = w*ch;
    int* sendcounts = 0;
    int* displs     = 0;

    if (rank==0){
        sendcounts = (int*)std::malloc(sizeof(int)*nprocs);
        displs     = (int*)std::malloc(sizeof(int)*nprocs);
        int base = h / nprocs, rem = h % nprocs, y=0;
        for (int p=0;p<nprocs;p++){
            int take = base + (p<rem?1:0);
            sendcounts[p] = take * row;
            displs[p]     = y * row;
            y += take;
        }
    }

    int my_rows = 0;
    if (rank==0){
        int base = h / nprocs, rem = h % nprocs;
        for (int p=0;p<nprocs;p++){
            int take = base + (p<rem?1:0);
            if (p==0) my_rows = take;
            else MPI_Send(&take,1,MPI_INT,p,99,MPI_COMM_WORLD);
        }
    } else {
        MPI_Recv(&my_rows,1,MPI_INT,0,99,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
    }

    int* local_in  = new int[(my_rows+2)*row];
    int* local_out = new int[ (my_rows  )*row];

    MPI_Scatterv(full_src, sendcounts, displs, MPI_INT,
                 local_in + row, my_rows*row, MPI_INT, 0, MPI_COMM_WORLD);

    const int up   = (rank==0) ? MPI_PROC_NULL : rank-1;
    const int down = (rank==nprocs-1) ? MPI_PROC_NULL : rank+1;

    MPI_Sendrecv(local_in + row, row, MPI_INT, up,   10,
                 local_in + 0,   row, MPI_INT, up,   20, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    MPI_Sendrecv(local_in + my_rows*row, row, MPI_INT, down, 20,
                 local_in + (my_rows+1)*row, row, MPI_INT, down, 10, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (rank==0){
        std::memcpy(local_in + 0, local_in + row, row*sizeof(int));
    }
    if (rank==nprocs-1){
        std::memcpy(local_in + (my_rows+1)*row, local_in + my_rows*row, row*sizeof(int));
    }

    struct timespec cpu0; std::chrono::high_resolution_clock::time_point w0;
    tic(cpu0, w0);

    convolve_block(local_in, local_out, w, my_rows, M, K, factor, offset, ch);

    Timings tm = toc(cpu0, w0);

    int* full_dst = 0;
    if (rank==0) full_dst = new int[w*h*ch];

    MPI_Gatherv(local_out, my_rows*row, MPI_INT,
                full_dst, sendcounts, displs, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank==0){
        if (ch==1) ((PGMImage*)img)->setData(full_dst);
        else       ((PPMImage*)img)->setData(full_dst);
        img->save(out);
    }

    std::printf("RANK %d  CPU_ms=%.3f  Wall_ms=%.3f  rows=%d\n", rank, tm.cpu_ms, tm.wall_ms, my_rows);

    delete[] local_in;
    delete[] local_out;
    if (rank==0){
        delete img;
        std::free(sendcounts);
        std::free(displs);
    }

    MPI_Finalize();
    return 0;
}
