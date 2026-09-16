#pragma once

#include "paradigm.h"
#include "rig.h"


namespace euclid {
class GlamBar : public Fixture {
public:
    GlamBar(Coordinate watch_point, int address) :
        Fixture{
            watch_point,
            address
        } {
    }

    void interpret(Lattice &lattice, Signal<int> &dmx_frame) {
        auto offset = 0;
        for (int i = 0; i < 8; i++) {
            auto pith = lattice.get_pith(watch_point.x + i, watch_point.y);
            auto red = pith.color.red;
            auto green = pith.color.green;
            auto blue = pith.color.blue;
            auto amber = 0;

            dmx_frame.set_sample(address + offset, red);
            dmx_frame.set_sample(address + offset + 1, green);
            dmx_frame.set_sample(address + offset + 2, blue);
            dmx_frame.set_sample(address + offset + 3, amber);
            offset += 4;
        }
        dmx_frame.set_sample(address + offset + 1, DMX_STROBE);
        dmx_frame.set_sample(address + offset + 2, DMX_DIMMER);
    }
};
}
