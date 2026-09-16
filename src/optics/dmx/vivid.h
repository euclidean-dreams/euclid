#pragma once

#include "paradigm.h"
#include "rig.h"


namespace euclid {
class Vivid : public Fixture {
public:
    Vivid(Coordinate watch_point, int address) :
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
        dmx_frame.set_sample(address, red);
        dmx_frame.set_sample(address + 1, red / 2);
        dmx_frame.set_sample(address + 2, red / 3);
        dmx_frame.set_sample(address + 3, green);
        dmx_frame.set_sample(address + 4, green / 2);
        dmx_frame.set_sample(address + 5, blue);
        dmx_frame.set_sample(address + 6, blue / 2);
        dmx_frame.set_sample(address + 7, DMX_DIMMER);
    }
};
}
