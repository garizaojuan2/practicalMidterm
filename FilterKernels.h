#ifndef FILTERKERNELS_H
#define FILTERKERNELS_H

static inline void kernel_blur(int K[3][3], int& factor, int& offset){
    K[0][0]=1; K[0][1]=1; K[0][2]=1;
    K[1][0]=1; K[1][1]=1; K[1][2]=1;
    K[2][0]=1; K[2][1]=1; K[2][2]=1;
    factor=9; offset=0;
}
static inline void kernel_laplace(int K[3][3], int& factor, int& offset){
    K[0][0]=0; K[0][1]=-1; K[0][2]=0;
    K[1][0]=-1; K[1][1]=4;  K[1][2]=-1;
    K[2][0]=0; K[2][1]=-1; K[2][2]=0;
    factor=1; offset=0;
}
static inline void kernel_sharpen(int K[3][3], int& factor, int& offset){
    K[0][0]=0; K[0][1]=-1; K[0][2]=0;
    K[1][0]=-1;K[1][1]=5;  K[1][2]=-1;
    K[2][0]=0; K[2][1]=-1; K[2][2]=0;
    factor=1; offset=0;
}

#endif
