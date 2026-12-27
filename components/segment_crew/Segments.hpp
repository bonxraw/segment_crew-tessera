#pragma once
#include <stdint.h>
namespace scene {
enum SegmentId : uint8_t { A,B,C,D,E,F,G };
using Mask = uint8_t;
constexpr Mask masks[] = {0x3f,6,0x5b,0x4f,0x66,0x6d,0x7d,7,0x7f,0x6f};
struct Face { Mask digits[4]; };
constexpr Face format(unsigned h, unsigned m) {
    return {{masks[h/10], masks[h%10], masks[m/10], masks[m%10]}};
}
struct Change { Mask removed, added, unchanged; };
constexpr Change diff(Mask from, Mask to) {
    return {Mask(from & ~to & 127), Mask(to & ~from & 127), Mask(from & to & 127)};
}
struct Point { int x,y; };
constexpr Point shapes[7][6] = {
    {{9,0},{43,0},{49,6},{43,12},{9,12},{3,6}},
    {{46,9},{52,15},{52,42},{46,48},{40,42},{40,15}},
    {{46,52},{52,58},{52,85},{46,91},{40,85},{40,58}},
    {{9,88},{43,88},{49,94},{43,100},{9,100},{3,94}},
    {{6,52},{12,58},{12,85},{6,91},{0,85},{0,58}},
    {{6,9},{12,15},{12,42},{6,48},{0,42},{0,15}},
    {{9,44},{43,44},{49,50},{43,56},{9,56},{3,50}}
};
// One pixel thinner, with clearance at the mitres for individual erases.
constexpr Point slim[7][6] = {
    {{10,0},{42,0},{48,6},{42,11},{10,11},{4,6}},
    {{46,10},{52,16},{52,41},{46,47},{41,41},{41,16}},
    {{46,53},{52,59},{52,84},{46,90},{41,84},{41,59}},
    {{10,89},{42,89},{48,94},{42,100},{10,100},{4,94}},
    {{6,53},{11,59},{11,84},{6,90},{0,84},{0,59}},
    {{6,10},{11,16},{11,41},{6,47},{0,41},{0,16}},
    {{10,44},{42,44},{48,50},{42,55},{10,55},{4,50}}
};
// Live crew bars have a 9-pixel coordinate span, centered on each job.
constexpr Point crewBars[7][6] = {
    {{10,1},{42,1},{48,6},{42,10},{10,10},{4,6}},
    {{46,10},{51,16},{51,41},{46,47},{42,41},{42,16}},
    {{46,53},{51,59},{51,84},{46,90},{42,84},{42,59}},
    {{10,90},{42,90},{48,94},{42,99},{10,99},{4,94}},
    {{6,53},{10,59},{10,84},{6,90},{1,84},{1,59}},
    {{6,10},{10,16},{10,41},{6,47},{1,41},{1,16}},
    {{10,45},{42,45},{48,50},{42,54},{10,54},{4,50}}
};
constexpr int origins[] = {22,82,186,246};
struct Piece {
    unsigned digit;
    SegmentId id;
    Point offset;
    bool visible;
    Point vertex(unsigned i, bool narrow = false) const {
        const Point p = narrow ? slim[id][i] : shapes[id][i];
        return {origins[digit]+p.x+offset.x,65+p.y+offset.y};
    }
};
struct Scene {
    Piece pieces[4][7];
    explicit Scene(Face target) {
        for(unsigned d=0; d<4; ++d)
            for(unsigned i=0; i<7; ++i)
                pieces[d][i] = {d,SegmentId(i),{0,0},bool(target.digits[d] & (1u<<i))};
    }
};
}
