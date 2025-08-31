#ifndef PPMIMAGE_H
#define PPMIMAGE_H

#include "Image.h"

class PPMImage : public Image {
    int* pixels; // RGB contiguo
public:
    PPMImage(): pixels(0) {}
    ~PPMImage(){ delete[] pixels; }

    void load(const char* filename) override;
    void save(const char* filename) const override;
    void loadWithMagic(FILE* f, const char* magic) override;
    void applyFilter(const int kernel[3][3], int factor, int offset) override;

    int*       data()       override { return pixels; }
    const int* data() const override { return pixels; }

    void setData(int* newbuf) override;
};

#endif
