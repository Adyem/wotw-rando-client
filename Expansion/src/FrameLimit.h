#pragma once
#include <algorithm>
#include <cmath>

namespace genesis::frame_limit {
constexpr int minimum=30, maximum=250, step=5;
constexpr int unlimited=maximum+step;
// Ori stores 201 for Off and sends -1 to Unity. Keep that save encoding.
constexpr int nativeOff=201;
constexpr bool extended(int fps){return fps>nativeOff && fps<=maximum && fps%step==0;}
constexpr int display(int stored){
    return stored==-1 || stored==nativeOff || stored>maximum ? unlimited : std::max(minimum,stored);
}
inline int snap(float value){
    if(!std::isfinite(value))return unlimited;
    return int(std::round(std::clamp(value,float(minimum),float(unlimited))/step))*step;
}
constexpr int save(int position){return position>=unlimited?nativeOff:position;}
constexpr int target(int position){return position>=unlimited?-1:position;}
}
