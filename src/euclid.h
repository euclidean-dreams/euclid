#pragma once

#include <iostream>

#include "paradigm.h"
#include "perception/equalizer.h"
#include "cosmology.h"
#include "optics/dmx/sixpar.h"

// acoustics
#ifdef SDL_AUDIO

#include "acoustics/sdl_input.h"

#endif
#ifdef PORT_AUDIO

#include "acoustics/portaudio_input.h"

#endif

#ifdef KFR_FFT

#include "perception/kfr_fft_transformer.h"

#endif
#ifdef KISS_FFT

#include "perception/kiss_fft_transformer.h"

#endif


// optics
#ifdef OPUS

#include "optics/opus.h"
#include "interaction/fascia.h"
#include "impressions/juice.h"

#endif
#ifdef QUETZAL

#include <pigpio.h>
#include "optics/dmx/rig.h"
#include "optics/quetzal.h"
#include "volitia/helm_bond.h"

#endif

namespace euclid {
int RENDER_TICK_INTERVAL = 9000;
int render_width;
int render_height;
bool running = true;
int DMX_DIMMER = 0;
int DMX_STROBE = 0;

uptr<Equalizer> equalizer;
uptr<FourierTransform> fourier_transform;
vect<uptr<Cosmology>> cosmos;
#ifdef SDL_AUDIO
uptr<SDLAudioInput> audio_input;
#endif
#ifdef PORT_AUDIO
uptr<PortaudioInput> audio_input;
#endif

#ifdef MAC
uptr<Fascia> fascia;
#endif

#ifdef OPUS
uptr<Opus> opus;
uptr<TextureCache> texture_cache;
SDL_Window *window;
SDL_Renderer *renderer;
#endif
#ifdef QUETZAL
uptr<Rig> rig;
uptr<Quetzal> quetzal;
sptr<Arbiter<Heading>> heading_arbiter;
uptr<HelmBond> helm_bond;
uptr<std::thread> volitia_thread;

#endif

uint64_t last_render_time = 0;

class Euclid : public Name {
private:
    bool already_logged_first_audio_signal = false;
    int tick = 0;

    void process_input() {
        auto audio = audio_input->ring_buffer.get_next_signal();
        if (not already_logged_first_audio_signal) {
            spdlog::info("received first audio signal:");
            spdlog::info("    {}, {}, {}, {}, {}, {}, {}",
                         audio->get_sample(0), audio->get_sample(1), audio->get_sample(2), audio->get_sample(3),
                         audio->get_sample(4), audio->get_sample(5), audio->get_sample(6));
            already_logged_first_audio_signal = true;
        }
        tick++;
        tick %= 33;
#ifdef DEBUG
        if (tick == 0) {
            std::cout << "(~) ticking... current premise: " <<
                " DIMMER:  " << DMX_DIMMER <<
                " GAIN:  " << GAIN <<

                " TWIST:  " << TWIST <<
                " RESONANCE:  " << RESONANCE <<

                " COLOR:  " << COLOR <<
                " ACCENT:  " << ACCENT <<

                " MOVEMENT:  " << MOVEMENT <<
                " CHAOS:  " << CHAOS <<
                "\n";
        }
#endif
        auto equalized = equalizer->equalize(mv(audio));
        auto stft = fourier_transform->stft(mv(equalized));
        if (stft == nullptr) {
            return;
        }

        auto stft_magnitudes = mksptr<Signal<float>>();
        for (auto &sample: *stft) {
            auto magnitude = scast<float>(std::sqrt(std::pow(sample.real(), 2) + std::pow(sample.imag(), 2)));
            stft_magnitudes->push_back(magnitude);
        }
        for (auto &cosmology: cosmos) {
            cosmology->experience(stft_magnitudes);
        }
    }

public:
    void activate() {
#ifdef QUETZAL
        if (heading_arbiter->ready()) {
            auto heading = heading_arbiter->take();

            DMX_DIMMER = floor(255 * heading->fader_activations[0]);
            GAIN = 10 * heading->fader_activations[1];

            TWIST = 10 * heading->fader_activations[2];
            RESONANCE = 10 * heading->fader_activations[3];

            COLOR = 10 * heading->fader_activations[4];
            ACCENT = 10 * heading->fader_activations[5];

            MOVEMENT = 10 * heading->fader_activations[6];
            CHAOS = 10 * heading->fader_activations[7];

            Impressions new_impression_choice;
            auto all_unpressed = true;
            for (int button_index = 0; button_index < heading->button_states.size(); button_index++) {
                if (heading->button_states[button_index]) {
                    if (button_index == 0) {
                        new_impression_choice = variegation;
                    } else if (button_index == 1) {
                        new_impression_choice = fireflies;
                    } else {
                        new_impression_choice = variegation;
                    }
                    all_unpressed = false;
                }
            }

            if (!all_unpressed) {
                cosmos.pop_back();
                cosmos.push_back(mkuptr<Cosmology>(render_width, render_height, STFT_SIZE, new_impression_choice));
            }
        }
#endif
        while (audio_input->ring_buffer.next_signal_is_ready()) {
            process_input();
        }
        if (get_current_time() - last_render_time > RENDER_TICK_INTERVAL) {
            last_render_time = get_current_time();

            for (auto &cosmology: cosmos) {
                auto lattice = cosmology->observe();
#ifdef OPUS
                if (lattice != nullptr) {
                    opus->fill(lattice->null_pith.color);
                    if (lattice->tessellate) {
                        Tesselation tesselation{*lattice, *texture_cache};
                        opus->blit(tesselation.finalize(), tesselation.area);
                    } else {
                        Canvas canvas{*lattice};
                        opus->blit(canvas.finalize(), canvas.area);
                    }
                }
            }
#ifdef MAC
                auto canvas = fascia->observe();
                opus->blit(canvas->finalize(), canvas->area);
                fascia->handle_events();
#endif
                opus->render();
#endif
#ifdef QUETZAL_DMX
                auto frame = rig->interpret(*lattice);
                auto quetzal_packet = mkuptr<QuetzalPacket>(*frame);
                quetzal->send(mv(quetzal_packet));
            }
#endif
#ifdef QUETZAL_KEYHOLE
                auto quetzal_packet = mkuptr<QuetzalPacket>(*lattice);
                quetzal->send(mv(quetzal_packet));
            }
#endif
        }
    }
};

uptr<Euclid> euclid;

void tick() {
    euclid->activate();
}

void bootstrap() {
    spdlog::info("( ) Initializing euclid");
    euclid = mkuptr<Euclid>();

    spdlog::info("( ) dimensions");
#ifdef WASM
    render_width = EM_ASM_INT(return screen.width);
    render_height = EM_ASM_INT(return screen.height);
#else
    render_width = COMPILED_RENDER_WIDTH;
    render_height = COMPILED_RENDER_HEIGHT;
#endif
    spdlog::info("render_width {}, render_height: {}", render_width, render_height);
    spdlog::info("(~) dimensions");

    spdlog::info("( ) acoustics");
#ifdef SDL_AUDIO
    SDL_Init(SDL_INIT_AUDIO);
    audio_input = mkuptr<SDLAudioInput>(FFT_FRAME_SIZE);
#endif
#ifdef PORT_AUDIO
    audio_input = mkuptr<PortaudioInput>(FFT_FRAME_SIZE);
#endif
    equalizer = mkuptr<Equalizer>();
    fourier_transform = mkuptr<FourierTransform>();
    spdlog::info("(~) acoustics");

    spdlog::info("( ) cosmos");
#ifdef QUETZAL
    cosmos.push_back(mkuptr<Cosmology>(render_width, render_height, STFT_SIZE, Impressions::helix));
#else
    cosmos.push_back(mkuptr<Cosmology>(render_width, render_height, STFT_SIZE, Impressions::spherics));
#endif
    spdlog::info("(~) cosmos");

    spdlog::info("( ) optics");
#ifdef OPUS
    spdlog::info("( ) renderer");
    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
    Uint32 window_flags = SDL_WINDOW_BORDERLESS;
    window = SDL_CreateWindow(
        "euclid",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        render_width,
        render_height,
        window_flags
    );
    Uint32 rendererFlags = SDL_RENDERER_ACCELERATED;
    renderer = SDL_CreateRenderer(window, -1, rendererFlags);
    spdlog::info("(~) renderer");
    opus = mkuptr<Opus>();
    texture_cache = mkuptr<TextureCache>();
#endif
#ifdef MAC
    fascia = mkuptr<Fascia>();
#endif
#ifdef QUETZAL
    spdlog::info("initializing pigpio");
    auto init_result = gpioInitialise();
    if (init_result < 0) {
        spdlog::error("failed to initialize pigpio - failed with error code: {}", init_result);
    }
    heading_arbiter = mksptr<Arbiter<Heading>>();
    quetzal = mkuptr<Quetzal>(heading_arbiter);

#ifdef QUETZAL_DMX
    rig = mkuptr<Rig>();

    uptr<Sixpar> sixpar;
    sixpar = mkuptr<Sixpar>(Coordinate{0, 0}, 1);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{1, 0}, 8);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{2, 0}, 15);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{3, 0}, 22);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{4, 0}, 29);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{5, 0}, 36);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{6, 0}, 43);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{7, 0}, 50);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{8, 0}, 57);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{9, 0}, 64);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{10, 0}, 71);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{11, 0}, 78);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{12, 0}, 85);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{13, 0}, 92);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{14, 0}, 99);
    rig->add_fixture(mv(sixpar));
    sixpar = mkuptr<Sixpar>(Coordinate{15, 0}, 106);
    rig->add_fixture(mv(sixpar));

    helm_bond = mkuptr<HelmBond>(heading_arbiter);
    volitia_thread = Circlet::begin(mv(helm_bond));
#endif

#endif
    spdlog::info("(~) optics");
    spdlog::info("(~) Initialized euclid");

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(tick, 0, true);
#else
    while (running) {
        tick();
    }
#endif
};
}
