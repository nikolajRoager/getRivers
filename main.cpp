#include <algorithm>
#include <atomic>
#include <iostream>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <numeric>
#include <vector>
#include <execution>
#include <png.h>

#include "poly.h"

int32_t readBigEndianInt32(std::ifstream &f) {
    uint8_t b[4];
    f.read(reinterpret_cast<char*>(b), 4);
    return (b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3];
}

int32_t readLittleEndianInt32(std::ifstream &f) {
    uint8_t b[4];
    f.read(reinterpret_cast<char*>(b), 4);
    return (b[3] << 24) | (b[2] << 16) | (b[1] << 8) | b[0];
}

double readLittleEndianDouble(std::ifstream &f) {
    uint8_t b[8];
    f.read(reinterpret_cast<char*>(b), 8);
    uint64_t v =
        (uint64_t)b[7] << 56 | (uint64_t)b[6] << 48 |
        (uint64_t)b[5] << 40 | (uint64_t)b[4] << 32 |
        (uint64_t)b[3] << 24 | (uint64_t)b[2] << 16 |
        (uint64_t)b[1] << 8  | (uint64_t)b[0];

    double d;
    std::memcpy(&d, &v, 8);
    return d;
}

int main() {
    //Load shapes
    std::vector<poly> polys;

    std::string path = "ne_10m_rivers_europe.shp";
    std::cout << "Hello, World! we will load "<<path << std::endl;

    std::ifstream f(path, std::ios::binary);
    if (!f.is_open()) {
        std::cout << "Can't open file" << std::endl;
        return 1;
    }

    int32_t filecode = readBigEndianInt32(f);
    if (filecode!=0x0000270a) {
        std::cout << "Invalid file code" << std::endl;
        f.close();
        return 1;
    }
    else
        std::cout << "File code is ok" << std::endl;

    //Load unused
    readBigEndianInt32(f);
    readBigEndianInt32(f);
    readBigEndianInt32(f);
    readBigEndianInt32(f);
    readBigEndianInt32(f);

    int32_t fileLengthBytes = readBigEndianInt32(f)*2;
    std::cout << "File length is " << fileLengthBytes << " bytes "<< std::endl;

    int32_t version = readLittleEndianInt32(f);
    std::cout<<"Version is "<<version<<std::endl;
    int32_t shapeType = readLittleEndianInt32(f);

    switch (shapeType) {
        default:
            std::cout << "Unsupported shape type "<<shapeType << std::endl;
            f.close();
            return 1;
        case 3:
            std::cout<<"Polyline"<<std::endl;
        case 5:
            std::cout<<"Polygon"<<std::endl;
    }

    double xmin = readLittleEndianDouble(f);
    double ymin = readLittleEndianDouble(f);
    double xmax = readLittleEndianDouble(f);
    double ymax = readLittleEndianDouble(f);

    std::cout<<"Bounding box x: "<<xmin<<" degrees "<<xmax<<" degrees "<<std::endl;
    std::cout<<"Bounding box y: "<<ymin<<" degrees "<<ymax<<" degrees "<<std::endl;

    //I don't care about these
    double zmin = readLittleEndianDouble(f);
    double zmax = readLittleEndianDouble(f);
    double mmin = readLittleEndianDouble(f);
    double mmax = readLittleEndianDouble(f);


    //Expected file length from header, minus the 100 byte header
    int32_t remainingLengthBytes= fileLengthBytes - 100;

    //We also break the loop when we get obvious giberish
    while (!f.eof() && remainingLengthBytes>0)
    {
        std::cout<<"\n======================================"<<std::endl;

        std::cout<<"remaining Length in Bytes: "<<remainingLengthBytes<<std::endl;
        int32_t recordNumber = readBigEndianInt32(f);
        int32_t recordLengthBytes = readBigEndianInt32(f)*2+8/*8 byte record header*/;
        int32_t thisShapeType = readLittleEndianInt32(f);
        std::cout << "Record number is "<<recordNumber<<std::endl;
        std::cout<<"Length "<<recordLengthBytes << " bytes " << std::endl;


        if (thisShapeType==0) {
            std::cout<<"Skipping shape type 0"<<std::endl;
        }
        else if (thisShapeType==shapeType) {
            double this_xmin = readLittleEndianDouble(f);
            double this_ymin = readLittleEndianDouble(f);
            double this_xmax = readLittleEndianDouble(f);
            double this_ymax = readLittleEndianDouble(f);

            std::cout<<"Bounding box x: "<<this_xmin<<" degrees "<<this_xmax<<" degrees "<<std::endl;
            std::cout<<"Bounding box y: "<<this_ymin<<" degrees "<<this_ymax<<" degrees "<<std::endl;

            int32_t numParts = readLittleEndianInt32(f);
            int32_t numPoints = readLittleEndianInt32(f);

            std::cout<<"Number of parts "<<numParts<<std::endl;
            std::cout<<"Number of points "<<numPoints<<std::endl;

            std::vector<int32_t> parts(numParts);
            for (int j = 0; j < numParts; ++j) {
                parts[j] = readLittleEndianInt32(f);
                //       std::cout<<"parts["<<j<<"]="<<parts[j]<<std::endl;
            }
            std::vector<std::pair<double,double>> points(numPoints);
            for (int i = 0; i < numPoints; ++i) {
                points[i].first = readLittleEndianDouble(f);
                points[i].second = readLittleEndianDouble(f);
                //      std::cout<<"("<<points[i].first<<","<<points[i].second<<")"<<std::endl;
            }

            polys.emplace_back(shapeType==5,this_xmin,this_xmax,this_ymin,this_ymax,parts,points);
        }
        else {
            std::cout << "Unsupported shape type "<<thisShapeType << std::endl;
            f.close();
            return 1;
        }
        remainingLengthBytes -= recordLengthBytes;
    }


    f.close();



    int height =16384;
    int width = height;
    std::vector<unsigned char> data(width * height * 3);

    std::atomic<int> rowsCompleted =0;

    //This roughly coincides with Europe, my favourite continent
    double long0 = 180-13;
    double long1 = 180+44;
    double lat0 =90-75;
    double lat1 =lat0+long1-long0;

    double scaleX = (long1-long0)/width;
    double scaleY = (lat1-lat0)/height;

    //Fence of image generation logic, since some of the names (rows) will be reused when we generate the png
    {

        std::atomic<int> rowsCompleted =0;


        std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();

        std::vector<int> rows(height);
        std::iota(rows.begin(), rows.end(), 0);

        std::for_each(std::execution::par, rows.begin(), rows.end(),
            [&](int y){
            for (int x = 0; x < width; ++x) {
                int i = (y * width + x) * 3;
                //bool inside = false;

                double distance = 0.1;

                for (const auto& p : polys)
                    distance= std::min(distance,p.distance(long0+x*scaleX , lat0+y*scaleY ));
                //    inside = inside || p.inside(x*scale , y*scale );

                data[i] = data[i+1] = data[i+2] = static_cast<unsigned char>(distance * 255.0 / 0.1);
            }
            ++rowsCompleted;
            //We are highly unlikely to have threads finishing at the same time, and if they do we just get a messed up print, it doesn't hurt anybody
            std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
            auto duration = end-begin;
            auto fullSeconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
            int estEnding = (fullSeconds.count()*height)/rowsCompleted;
            std::cout<<rowsCompleted<<" time = "<< fullSeconds.count()<<" s; est ends in "<<(estEnding-fullSeconds.count())<<" s = "<<(estEnding-fullSeconds.count())/(3600)<<" h "<<std::endl;
        }
        );
    }


    //Save as png
    FILE* fp = fopen("riverDistance.png", "wb");
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);

    png_init_io(png, fp);

    png_set_IHDR(png, info, width, height, 8,
        PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

    png_write_info(png, info);

    std::vector<png_bytep> rows(height);
    for (int y = 0; y < height; ++y)
        rows[y] = (png_bytep)&data[y * width * 3];

    png_write_image(png, rows.data());
    png_write_end(png, nullptr);

    fclose(fp);
    return 0;
}