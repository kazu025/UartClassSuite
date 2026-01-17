#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

#include "UartDma.h"
#include "protocol.h"

static constexpr uint32_t PRINT_INTERVAL_MS = 30 * 1000;

static uint32_t crc32_table[256];
static bool crc32_init_done = false;

static void crc32_init() {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        crc32_table[i] = c;
    }
    crc32_init_done = true;
}

static inline uint32_t crc32_update(uint32_t crc, const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        uint8_t idx = (uint8_t)((crc ^ data[i]) & 0xFFu);
        crc = crc32_table[idx] ^ (crc >> 8);
    }
    return crc;
}

static inline uint32_t xorshift32(uint32_t& x) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

int main() {
    stdio_init_all();
    sleep_ms(1000);

    if (!crc32_init_done) crc32_init();

    // uart0: TX=GPIO0, RX=GPIO1
    static uint32_t const UART_BAUD = 921600;
    UartDma uart(uart0, UART_BAUD, 0, 1, 16384, 1024); // 送信バッファ大きめ
    uart.init();

    constexpr uint32_t N = 480000;

    uint8_t payload[UD_PAYLOAD_SIZE];
    uint8_t header[UD_HEADER_SIZE];
    uint8_t crc4[UD_CRC_SIZE];

    sleep_ms(1000);

    printf("=== TX SEQ+CRC32 baud:%lu N:%lu payload:%u frame:%u ===\n",
           UART_BAUD, (unsigned long)N, (unsigned)UD_PAYLOAD_SIZE, (unsigned)UD_FRAME_SIZE);

    absolute_time_t next_print = make_timeout_time_ms(PRINT_INTERVAL_MS);

    for (uint32_t seq = 0; seq < N; seq++) {
        // header8: MAGIC + SEQ (little-endian)
        ud_le32_store(&header[0], (uint32_t)UD_MAGIC);
        ud_le32_store(&header[4], seq);

        // payload生成（決定論的：seqから作る）
        uint32_t r = 0x12345678u ^ seq;
        for (size_t i = 0; i < UD_PAYLOAD_SIZE; i++) {
            payload[i] = (uint8_t)(xorshift32(r) & 0xFFu);
        }

        // CRC32 計算(header + payload)
        uint32_t crc = 0xFFFFFFFFu;
        crc = crc32_update(crc, header, UD_HEADER_SIZE);
        crc = crc32_update(crc, payload, UD_PAYLOAD_SIZE);
        crc ^= 0xFFFFFFFFu;

        ud_le32_store(crc4, crc);

        // 送信
        uart.write_buffer_blocking(header, UD_HEADER_SIZE);
        uart.write_buffer_blocking(payload, UD_PAYLOAD_SIZE);
        uart.write_buffer_blocking(crc4, UD_CRC_SIZE);

        // 定期表示
        if (absolute_time_diff_us(get_absolute_time(), next_print) < 0) {
            printf("Tx seq: %lu/%lu\n", (unsigned long)seq, (unsigned long)N);
            next_print = make_timeout_time_ms(PRINT_INTERVAL_MS);
        }
    }

    // 最後の送信待ち（UARTからできるまで待つ flush APIがない前提の安全策）
    sleep_ms(2000);

    printf("=== TX SEQ+CRC32 send done No.:%lu drop:%lu ===\n",
           (unsigned long)N, (unsigned long)uart.get_tx_full_hit_count());

    while (1) sleep_ms(1000);
    return 0;
}
