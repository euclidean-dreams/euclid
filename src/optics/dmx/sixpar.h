#pragma once

#include "paradigm.h"
#include "rig.h"


namespace euclid {
class Sixpar : public Fixture {
public:
    Sixpar(Coordinate watch_point, int address) :
        Fixture{
            watch_point,
            address
        } {
    }

    void interpret(Lattice &lattice, Signal<int> &dmx_frame) {
        auto pith = lattice.get_pith(watch_point.x, watch_point.y);
        auto red = pith.color.red;
        auto green = pith.color.green;
        auto blue = pith.color.blue;
        auto white = 0;
        auto amber = 0;
        auto uv = 0;
        dmx_frame.set_sample(address, red);
        dmx_frame.set_sample(address + 1, green);
        dmx_frame.set_sample(address + 2, blue);
        dmx_frame.set_sample(address + 3, white);
        dmx_frame.set_sample(address + 4, amber);
        dmx_frame.set_sample(address + 5, uv);
        dmx_frame.set_sample(address + 6, 255);
    }
};
}
