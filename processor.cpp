#include "Image.h"
#include "PGMImage.h"
#include "PPMImage.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc, char* argv[]){
    (void)argv;
    if (argc < 1) return 1;

    char magic[3];
    if (std::fscanf(stdin, "%2s", magic) != 1) return 1;

    Image* img = 0;
    if (std::strcmp(magic,"P2")==0) img = new PGMImage();
    else if (std::strcmp(magic,"P3")==0) img = new PPMImage();
    else return 1;

    img->loadWithMagic(stdin, magic);
    std::printf("Formato: %s\nAncho: %d\nAlto: %d\nMaxval: %d\n",
                magic, img->getWidth(), img->getHeight(), img->getMaxval());
    delete img;
    return 0;
}
