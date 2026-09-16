#pragma once

#include "paradigm.h"
#include "rig.h"


namespace euclid {
class ShredBar : public Fixture {
public:
    ShredBar(Coordinate watch_point, int address) :
        Fixture{
            watch_point,
            address
        } {
    }

    void interpret(Lattice &lattice, Signal<int> &dmx_frame) {
        // movement + delta
        dmx_frame.set_sample(address, 255 * MOVEMENT / 10);
        dmx_frame.set_sample(address + 1, 128);

        // preset
        dmx_frame.set_sample(address + 2, 0);
        dmx_frame.set_sample(address + 3, 0);

        dmx_frame.set_sample(address + 4, DMX_DIMMER);
        dmx_frame.set_sample(address + 5, DMX_STROBE);

        auto offset = address + 6;
        for (int i = 0; i < 8; i++) {
            auto pith = lattice.get_pith(watch_point.x + i, watch_point.y);
            auto red = pith.color.red;
            auto green = pith.color.green;
            auto blue = pith.color.blue;
            auto white = 0;

            dmx_frame.set_sample(address + offset, red);
            dmx_frame.set_sample(address + offset + 1, green);
            dmx_frame.set_sample(address + offset + 2, blue);
            dmx_frame.set_sample(address + offset + 3, white);
            offset += 4;
        }
    }
};
}
