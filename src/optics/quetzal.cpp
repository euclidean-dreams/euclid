#include "quetzal.h"
#include <pigpio.h>

#define HEADER_SIZE 16
#define LED_COUNT (render_width * render_height)
#ifdef QUETZAL_DMX
#define SPI_PACKET_SIZE (HEADER_SIZE + 512)
#define FRAME_RATE 33333
#endif
#ifdef QUETZAL_KEYHOLE
#define SPI_PACKET_SIZE (HEADER_SIZE + LED_COUNT * 3)
#define FRAME_RATE 16000
#endif
#define BAUDRATE (8 * 1000 * 1000)

#define SPI_CHIP_SELECT_CHANNEL 0

namespace euclid {
SPIConnection::SPIConnection(sptr<Arbiter<QuetzalPacket>> observation_arbiter, sptr<Arbiter<Heading>> heading_arbiter)
    : send_buffer{},
      receive_buffer{},
      observation_arbiter{mv(observation_arbiter)},
      heading_arbiter{mv(heading_arbiter)} {
    spdlog::info("( ) spi connection");

    spdlog::info("opening SPI connection");
    send_buffer.resize(SPI_PACKET_SIZE, 0);
    receive_buffer.resize(SPI_PACKET_SIZE, 0);
    uint32_t flags = 3;
    spi_handle = spiOpen(SPI_CHIP_SELECT_CHANNEL, BAUDRATE, flags);
    if (spi_handle < 0) {
        spdlog::error("failed to open spi connection, error code: {}", spi_handle);
    }

    spdlog::info("offering SPI salutation!");
    vect<uint8_t> salutation;
    salutation.reserve(SPI_PACKET_SIZE);
    salutation.push_back(1);
    salutation.push_back(2);
    salutation.push_back(4);
    salutation.push_back(8);
    salutation.push_back(7);
    salutation.push_back(5);
    salutation.push_back(header_index);
    salutation.push_back(0);

    auto spi_packet_size_stamp = std::bit_cast<std::array<unsigned char, sizeof(int)>>(
        static_cast<uint32_t>(SPI_PACKET_SIZE));
    salutation.push_back(spi_packet_size_stamp[0]);
    salutation.push_back(spi_packet_size_stamp[1]);
    salutation.push_back(spi_packet_size_stamp[2]);
    salutation.push_back(spi_packet_size_stamp[3]);
    salutation.push_back(0);
    salutation.push_back(0);
    salutation.push_back(0);
    salutation.push_back(0);

    header_index++;
    header_index %= 256;

    for (int i = 0; i < 2; i++) {
        salutation.push_back(77);
        salutation.push_back(33);
        salutation.push_back(0);
    }
    for (int i = 0; i < 4; i++) {
        salutation.push_back(0);
        salutation.push_back(0);
        salutation.push_back(0);
    }
    for (int i = 0; i < 2; i++) {
        salutation.push_back(33);
        salutation.push_back(77);
        salutation.push_back(0);
    }
    for (int i = 0; i < LED_COUNT - 8; i++) {
        salutation.push_back(0);
        salutation.push_back(0);
        salutation.push_back(0);
    }
    exchange(salutation);
    spdlog::info("(*) spi connection");
}

vect<uint8_t> SPIConnection::exchange(vect<uint8_t> &transmission) {
    std::memcpy(send_buffer.data(), transmission.data(), SPI_PACKET_SIZE);
    auto spiResult = spiXfer(spi_handle, send_buffer.data(), receive_buffer.data(), SPI_PACKET_SIZE);
    if (spiResult != SPI_PACKET_SIZE) {
        spdlog::info("spi write failed, error code: {}", spiResult);
    }
    vect<uint8_t> reception;
    reception.reserve(SPI_PACKET_SIZE);
    std::memcpy(reception.data(), receive_buffer.data(), SPI_PACKET_SIZE);
    return reception;
}

void SPIConnection::activate() {
    if (observation_arbiter->ready()) {
        auto quetzal_packet = observation_arbiter->take();
        vect<unsigned char> spi_packet;
        spi_packet.reserve(SPI_PACKET_SIZE);

        // header
        spi_packet.push_back(1);
        spi_packet.push_back(2);
        spi_packet.push_back(4);
        spi_packet.push_back(8);
        spi_packet.push_back(7);
        spi_packet.push_back(5);
        spi_packet.push_back(header_index);
        spi_packet.push_back(0);

        auto spi_packet_size_stamp = std::bit_cast<std::array<unsigned char, sizeof(int)>>(
            static_cast<uint32_t>(SPI_PACKET_SIZE));
        spi_packet.push_back(spi_packet_size_stamp[0]);
        spi_packet.push_back(spi_packet_size_stamp[1]);
        spi_packet.push_back(spi_packet_size_stamp[2]);
        spi_packet.push_back(spi_packet_size_stamp[3]);
        spi_packet.push_back(0);
        spi_packet.push_back(0);
        spi_packet.push_back(0);
        spi_packet.push_back(0);

        header_index++;
        header_index %= 256;

        for (auto &sample: quetzal_packet->samples) {
            spi_packet.push_back(sample);
        }
        auto reception = exchange(spi_packet);

#ifndef QUETZAL_DMX
        auto heading = mkuptr<Heading>();
        auto activation = scflt(reception[0]) / 255;
        heading->add_fader_activation(0);
        heading->add_fader_activation(activation);
        heading->add_fader_activation(0.1);
        heading->add_fader_activation(0.1);
        heading->add_fader_activation(0.1);
        heading->add_fader_activation(0.1);
        heading->add_fader_activation(0.1);
        heading->add_fader_activation(0.1);
        heading_arbiter->give(mv(heading));
#endif
    }
}

uint64_t SPIConnection::get_tick_interval() {
    return FRAME_RATE;
}

Quetzal::Quetzal(sptr<Arbiter<Heading>> heading_arbiter) :
    observation_arbiter{} {
    observation_arbiter = mksptr<Arbiter<QuetzalPacket>>();
    auto spi_connection = mkuptr<SPIConnection>(observation_arbiter, heading_arbiter);
    spi_thread = Circlet::begin(mv(spi_connection));
}

void Quetzal::send(std::unique_ptr<QuetzalPacket> packet) {
    observation_arbiter->give(mv(packet));
}
}
