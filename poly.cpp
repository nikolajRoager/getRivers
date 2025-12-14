//
// Created by nikolaj on 11/22/25.
//

#include "poly.h"

#include <algorithm>
#include <iostream>


poly::poly(bool _close,double _xmin, double _xmax, double _ymin, double _ymax, const std::vector<int32_t> &parts, const std::vector<std::pair<double, double> > &points) {
    close=_close;
    xmin = _xmin;
    xmax = _xmax;
    ymin = _ymin;
    ymax = _ymax;


    shapes.clear();
    for (int i = 0; i < parts.size(); i++) {
        int endPoint = i+1<parts.size() ? parts[i+1] : points.size();
        shapes.emplace_back();
        for (int j = parts[i]; j < endPoint; j++) {
            auto p = points[j];
            p.first+=180;
            p.second=90-p.second;
            shapes[i].emplace_back(p);
        }
    }
}


bool segmentIntersectHorizontal(double segX0, double segY0, double segX1, double segY1, double XMax, double Y) {
    if (segY0>=Y && segY1>=Y) return false;
    if (segY0<Y && segY1<Y) return false;

    double DY = segY1 - segY0;
    //We already know segY0!=Y
    if (DY==0)
        return false;
    double fac=(Y-segY0)/DY;
    double X = segX0 + (segX1-segX0)*fac;

    return X<=XMax;
}


bool poly::inside(double x, double y) const {

    //Cast ray from edge, and count how many intersections there are
    bool inside = false;
    for (const auto& s : shapes) {
        for (int i = 0; i < s.size(); i++) {
            //If we intersect a segment, flip whether we are inside or outside
            if (segmentIntersectHorizontal(s[i].first,s[i].second,s[(i+1)%s.size()].first,s[(i+1)%s.size()].second,x,y)) {
                inside = !inside;
            }
        }
    }

    return inside;
}


double distancePointToSegment(double x, double y,
                              double x0, double y0,
                              double x1, double y1)
{
    double dx = x1 - x0;
    double dy = y1 - y0;

    // Handle degenerate case: segment is a point
    if (dx == 0 && dy == 0) {
        dx = x - x0;
        dy = y - y0;
        return std::sqrt(dx * dx + dy * dy);
    }

    // Parameter t of projection normalized to [0,1]
    double t = ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy);
    t = std::clamp(t, 0.0, 1.0);

    // Closest point on the segment
    double cx = x0 + t * dx;
    double cy = y0 + t * dy;

    // Distance to the closest point
    dx = x - cx;
    dy = y - cy;
    return std::sqrt(dx * dx + dy * dy);
}



double poly::distance(double x, double y) const {
    double distance=0.2;
    for (const auto& s : shapes) {
        for (int i = 0; i+1 < s.size(); i++) {
            distance = std::min(distance,distancePointToSegment(x,y,s[i].first,s[i].second,s[i].first,s[i].second)); //std::min(distance,sqrt(pow(x-s[i].first,2)+pow(y-s[i].second,2)));
        }
    }
    return distance;
}
