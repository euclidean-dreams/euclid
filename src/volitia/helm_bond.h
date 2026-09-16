#pragma once

#include <iostream>

#include "paradigm.h"
#include "pigpio.h"

#define FADER_COUNT 8
#define BUTTON_COUNT 8
#define READING_COUNT (FADER_COUNT + BUTTON_COUNT)
#define CONSECUTIVE_FAILED_READS_THRESHOLD 333

#define MAX_PRIORS 2

namespace euclid {
class Heading : public Name {
public:
    // fader values range from 0.0 to 1.0
    vect<float> fader_activations{};
    vect<bool> button_states{};

    void add_fader_activation(float activation) {
        fader_activations.push_back(activation);
    }

    void add_button_state(bool state) {
        button_states.push_back(state);
    }
};


class HelmBond : public Circlet {
private:
    int i2c_handle;
    int consecutive_failed_reads = 0;
    bool active = true;
    lst<vect<char>> prior_fader_readings;
    sptr<Arbiter<Heading>> heading_arbiter;

public:
    explicit HelmBond(sptr<Arbiter<Heading>> heading_arbiter)
        : heading_arbiter{mv(heading_arbiter)} {
        int i2c_bus = 1;
        i2c_handle = i2cOpen(i2c_bus, 0x8, 0);
        if (i2c_handle < 0) {
            spdlog::info("(!) failed to open i2c connection, error: {}", i2c_handle);
            active = false;
        } else {
            spdlog::info("(~) helm i2c connection established");
        }
    }

    void activate() override {
        if (active) {
            vect<char> readings;
            readings.resize(READING_COUNT);
            auto result = i2cReadDevice(i2c_handle, readings.data(), READING_COUNT);
            if (result < 0) {
                consecutive_failed_reads++;
                spdlog::info("(!) failed to read from i2c connection, error: {}", result);
                if (consecutive_failed_reads > CONSECUTIVE_FAILED_READS_THRESHOLD) {
                    active = false;
                }
            } else {
                consecutive_failed_reads = 0;

                vect<char> fader_readings_quorum;
                fader_readings_quorum.resize(FADER_COUNT, 0);
                for (auto &prior: prior_fader_readings) {
                    for (int i = 0; i < fader_readings_quorum.size(); i++) {
                        fader_readings_quorum[i] += prior[i];
                    }
                }
                for (int i = 0; i < fader_readings_quorum.size(); i++) {
                    fader_readings_quorum[i] /= prior_fader_readings.size();
                }
                if (prior_fader_readings.size() > MAX_PRIORS) {
                    prior_fader_readings.pop_back();
                }
                prior_fader_readings.push_front(readings);

                auto heading = mkuptr<Heading>();
                for (int i = 0; i < FADER_COUNT; i++) {
                    auto activation = scflt(readings[i]) / 255;
                    heading->add_fader_activation(activation);
                }
                for (int i = FADER_COUNT; i < READING_COUNT; i++) {
                    auto activation = readings[i];
                    heading->add_button_state(activation);
                }
                heading_arbiter->give(mv(heading));
            }
        }
    }

    uint64_t get_tick_interval() override {
        return 2000;
    }
};
}
