/**********************************************************************\
* AUTHOR : HILLAIRE Sébastien
*
* MAIL   : hillaire_sebastien@yahoo.fr
* SITE   : sebastien.hillaire.free.fr
*
*	You are free to totally or partially use this file/code.
* If you do, please credit me in your software or demo and leave this
* note.
*	Share your work and your ideas as much as possible!
\*********************************************************************/

#include "render/TextureManager/ImageTGA.h"

#include <vector>

#ifdef __linux__
#include <cstdio>
#endif

#define TGA_RGB 2   // RGB
#define TGA_A 3     // Alpha channel
#define TGA_RLE 10  // RLE compressed TGA

ImageTGA::ImageTGA() : bpp(0), width(0), height(0) {
    datas = nullptr;
}

ImageTGA::~ImageTGA() {
    delete[] datas;
}

bool ImageTGA::load(const char* filepath) {
    unsigned short awidth = 0, aheight = 0;
    unsigned char length = 0;     // pixel offset from file begin
    unsigned char imageType = 0;  // image type
    unsigned char bits = 0;       // bpp
    FILE* pFile = fopen(filepath, "rb");

    if (pFile == nullptr) {
        return false;
    }

    fread(&length, sizeof(unsigned char), 1, pFile);

    // skip on byte...
    fseek(pFile, 1, SEEK_CUR);

    fread(&imageType, sizeof(unsigned char), 1, pFile);

    // skip info we don't need
    fseek(pFile, 9, SEEK_CUR);

    fread(&awidth, sizeof(unsigned short), 1, pFile);
    fread(&aheight, sizeof(unsigned short), 1, pFile);
    fread(&bits, sizeof(unsigned char), 1, pFile);

    // save attribute
    width = awidth;
    height = aheight;
    bpp = bits;

    // move to pixel datas
    fseek(pFile, length + 1, SEEK_CUR);

    if (imageType != TGA_RLE) {
        if (bits == 24 || bits == 32) {
            int channels = bits / 8;
            int stride = channels * width;

            delete[] datas;
            datas = new unsigned char[stride * height];

            // load all pixel line by line
            for (int y = 0; y < height; y++) {
                unsigned char* line = &datas[stride * y];

                fread(line, stride, 1, pFile);

                // swap R and B channel to have RGB format
                for (int i = 0; i < stride; i += channels) {
                    int temp = line[i];
                    line[i] = line[i + 2];
                    line[i + 2] = temp;
                }
            }
        } else if (bits == 16) {
            unsigned short pixels = 0;
            int channels = 3;
            int stride = channels * width;
            delete[] datas;
            datas = new unsigned char[stride * height];

            // we load pixel by pixel
            for (int idx = 0; idx < width * height; idx++) {
                fread(&pixels, sizeof(unsigned short), 1, pFile);

                int b = (pixels & 0x1f) << 3;
                int g = ((pixels >> 5) & 0x1f) << 3;
                int r = ((pixels >> 10) & 0x1f) << 3;

                datas[idx * 3 + 0] = r;
                datas[idx * 3 + 1] = g;
                datas[idx * 3 + 2] = b;
            }
        } else {
            fclose(pFile);
            return false;
        }
    } else {
        // RLE compressed TGA
        unsigned char rleID = 0;
        int colorsRead = 0;
        int channels = bits / 8;
        int stride = channels * width;
        int pixelCount = 0;

        delete[] datas;
        datas = new unsigned char[stride * height];
        std::vector<unsigned char> colors(static_cast<size_t>(channels));

        while (pixelCount < width * height) {
            fread(&rleID, sizeof(unsigned char), 1, pFile);

            if (rleID < 128) {
                rleID++;
                while (rleID) {
                    fread(colors.data(), sizeof(unsigned char) * static_cast<size_t>(channels), 1, pFile);

                    datas[colorsRead + 0] = colors[2];
                    datas[colorsRead + 1] = colors[1];
                    datas[colorsRead + 2] = colors[0];

                    if (bits == 32) datas[colorsRead + 3] = colors[3];

                    pixelCount++;
                    rleID--;
                    colorsRead += channels;
                }
            } else {
                rleID -= 127;
                fread(colors.data(), sizeof(unsigned char) * static_cast<size_t>(channels), 1, pFile);

                while (rleID) {
                    datas[colorsRead + 0] = colors[2];
                    datas[colorsRead + 1] = colors[1];
                    datas[colorsRead + 2] = colors[0];

                    if (bits == 32) datas[colorsRead + 3] = colors[3];

                    pixelCount++;
                    rleID--;
                    colorsRead += channels;
                }
            }
        }
    }

    fclose(pFile);

    this->format = GL_RGB;
    this->type = GL_UNSIGNED_BYTE;

    return true;
}

unsigned int ImageTGA::getWidth() {
    return static_cast<unsigned int>(width);
}

unsigned int ImageTGA::getHeight() {
    return static_cast<unsigned int>(height);
}

unsigned short ImageTGA::getBPP() {
    return static_cast<unsigned int>(bpp);
}

unsigned char* ImageTGA::getDatasPointer() {
    return &datas[0];
}

void ImageTGA::setBPP(int newBpp) {
    bpp = newBpp;
}
