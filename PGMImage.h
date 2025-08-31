#ifndef PGMIMAGE_H
#define PGMIMAGE_H

#include "Image.h"

class PGMImage : public Image {
    int* pixels;
public:
    PGMImage(): pixels(0) {}
    ~PGMImage(){ delete[] pixels; }
    void load(const char* filename) override;
    void save(const char* filename) const override;
    void loadWithMagic(FILE* f, const char* magic) override;
    void applyFilter(const int kernel[3][3], int factor, int offset) override;

    int*data() override { return pixels; }
    const int* data() const override { return pixels; }

    void setData(int* newbuf) override;
};

#endif
