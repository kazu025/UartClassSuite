#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <zlib.h>

#include "protocol.h"

static void die_perror(const char* msg) {
    std::perror(msg);
    std::exit(1);
}

static void die_msg(const char* msg) {
    std::fprintf(stderr, "ERROR: %s\n", msg);
    std::exit(1);
}

static speed_t baud_to_speed(int baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        case 460800: return B460800;
        case 500000: return B500000;
        case 576000: return B576000;
        case 921600: return B921600;
#ifdef B1000000
        case 1000000: return B1000000;
#endif
#ifdef B1152000
        case 1152000: return B1152000;
#endif
#ifdef B1500000
        case 1500000: return B1500000;
#endif
#ifdef B2000000
        case 2000000: return B2000000;
#endif
#ifdef B2500000
        case 2500000: return B2500000;
#endif
#ifdef B3000000
        case 3000000: return B3000000;
#endif
        default:
            return 0;
    }
}

static int open_serial(const char* dev, int baud) {
    int fd = ::open(dev, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) die_perror("open(serial)");

    termios tio{};
    if (tcgetattr(fd, &tio) != 0) die_perror("tcgetattr");

    cfmakeraw(&tio);

    tio.c_cflag &= ~PARENB;
    tio.c_cflag &= ~CSTOPB;
    tio.c_cflag &= ~CSIZE;
    tio.c_cflag |= CS8;

    tio.c_cflag |= (CLOCAL | CREAD);

#ifdef CRTSCTS
    tio.c_cflag &= ~CRTSCTS;
#endif

    tio.c_cc[VMIN]  = 0;
    tio.c_cc[VTIME] = 1;

    speed_t spd = baud_to_speed(baud);
    if (spd == 0) {
        ::close(fd);
        die_msg("Unsupported baudrate (this build). Try a standard baud like 921600.");
    }
    if (cfsetispeed(&tio, spd) != 0) die_perror("cfsetispeed");
    if (cfsetospeed(&tio, spd) != 0) die_perror("cfsetospeed");

    if (tcsetattr(fd, TCSANOW, &tio) != 0) die_perror("tcsetattr");

    tcflush(fd, TCIOFLUSH);
    return fd;
}

static void write_all(int fd, const uint8_t* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = ::write(fd, data + sent, len - sent);
        if (n < 0) {
            if (errno == EINTR) continue;
            die_perror("write");
        }
        if (n == 0) die_msg("write returned 0 (unexpected)");
        sent += static_cast<size_t>(n);
    }
}

static int open_urandom() {
    int fd = ::open("/dev/urandom", O_RDONLY);
    if (fd < 0) die_perror("open(/dev/urandom)");
    return fd;
}

static void read_all(int fd, uint8_t* data, size_t len) {
    size_t got = 0;
    while (got < len) {
        ssize_t n = ::read(fd, data + got, len - got);
        if (n < 0) {
            if (errno == EINTR) continue;
            die_perror("read");
        }
        if (n == 0) die_msg("read returned 0 (unexpected)");
        got += static_cast<size_t>(n);
    }
}

int main(int argc, char** argv) {
    const char* dev = "/dev/ttyUSB0";
    int baud = 921600;
    int N = 480000;

    // args: ./tx_seqcrc32 /dev/ttyUSB0 921600 480000
    if (argc >= 2) dev = argv[1];
    if (argc >= 3) baud = std::atoi(argv[2]);
	if (argc >= 4) N = std::atoi(argv[3]);

    if (N <= 0) die_msg("N must be > 0");

    int ser = open_serial(dev, baud);
    int rnd = open_urandom();

    std::vector<uint8_t> frame((size_t)UD_FRAME_SIZE);

    uint8_t* header  = frame.data();                       // UD_HEADER_SIZE
    uint8_t* payload = frame.data() + UD_HEADER_SIZE;      // UD_PAYLOAD_SIZE
    uint8_t* crcpos  = frame.data() + UD_HEADER_SIZE + UD_PAYLOAD_SIZE; // UD_CRC_SIZE

    for (int seq = 0; seq < N; ++seq) {
        read_all(rnd, payload, (size_t)UD_PAYLOAD_SIZE);

        ud_le32_store(header + 0, (uint32_t)UD_MAGIC);
        ud_le32_store(header + 4, (uint32_t)seq);

        uLong crc = crc32(0L, Z_NULL, 0);
        crc = crc32(crc, header, (uInt)UD_HEADER_SIZE);
        crc = crc32(crc, payload, (uInt)UD_PAYLOAD_SIZE);
        ud_le32_store(crcpos, (uint32_t)crc);

        write_all(ser, frame.data(), frame.size());

        if ((seq + 1) % 1000 == 0) {
            std::printf("sent %d/%d\n", seq + 1, N);
            std::fflush(stdout);
        }
    }

    tcdrain(ser);
    std::puts("DONE");

    ::close(rnd);
    ::close(ser);
    return 0;
}
