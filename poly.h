//
// Created by nikolaj on 11/22/25.
//

#ifndef SHAPEFILELOADINGSDLLINES_POLYGON_H
#define SHAPEFILELOADINGSDLLINES_POLYGON_H
#include <utility>
#include <vector>
#include <cstdint>
#include <SDL2/SDL_render.h>

///Polygon or polyline
class poly {
public:
    poly(bool _close, double _xmin, double _xmax, double _ymin, double _ymax, const std::vector<int32_t>& parts, const std::vector<std::pair<double, double> >& points);

    void display(SDL_Renderer* renderer)const;

    ///Is this point inside the polygon. Only makes sense for closed shapes!!!
    [[nodiscard]] bool inside(double x, double y)const;

    [[nodiscard]] double distance(double x, double y)const;

private:
    bool close;
    double xmin, xmax, ymin, ymax;
    std::vector<std::vector<std::pair<double, double> > > shapes;
};


#endif //SHAPEFILELOADINGSDLLINES_POLYGON_H