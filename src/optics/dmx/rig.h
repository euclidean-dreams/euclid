#pragma once

#include "paradigm.h"

#define DMX_FRAME_SIZE 512

namespace euclid {
class Fixture : public Name {
protected:
    Coordinate watch_point;
    int address;

public:
    Fixture(Coordinate watch_point, int address) :
        watch_point{watch_point},
        address{address} {
    }

    virtual void interpret(Lattice &lattice, Signal<int> &dmx_frame) {
    }
};

class Rig : public Name {
private:
    vect<uptr<Fixture>> fixtures;

public:
    Rig() : fixtures{} {
    }

    void add_fixture(uptr<Fixture> fixture) {
        fixtures.push_back(mv(fixture));
    }

    uptr<Signal<int>> interpret(Lattice &lattice) {
        // accounts for dmx offset
        // our buffer starts at index 0, but dmx addresses start at 1
        // fixture definitions should write to their expected dmx address
        // this block manages the offset so we can transmit a 512 byte buffer

        auto dmx_frame = mkuptr<Signal<int>>();
        while (dmx_frame->size() <= DMX_FRAME_SIZE) {
            dmx_frame->push_back(0);
        }
        for (auto &fixture: fixtures) {
            fixture->interpret(lattice, *dmx_frame);
        }
        auto output_frame = mkuptr<Signal<int>>();
        for (int i = 1; i <= DMX_FRAME_SIZE; i++) {
            output_frame->push_back(dmx_frame->get_sample(i));
        }

        return output_frame;
    }
};
}
