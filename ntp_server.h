#pragma once
#include "esphome.h"
#include "lwip/sockets.h"
#include "esp_timer.h"
#include <sys/time.h>
#include <string.h>

int ntp_sock = -1;
const int NTP_PORT = 123;
const uint32_t SEVENTY_YEARS = 2208988800UL;

volatile uint64_t last_pps_micros = 0;
volatile uint32_t pps_count = 0;
volatile time_t gps_unix_epoch = 0;
volatile bool time_valid = false;

void IRAM_ATTR on_pps_isr() {
  last_pps_micros = esp_timer_get_time();
  pps_count++;
  if (gps_unix_epoch > 0) {
    gps_unix_epoch++;
  }
}

void setup_ntp_server(int pps_pin) {
  pinMode(pps_pin, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(pps_pin), on_pps_isr, RISING);

  ntp_sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (ntp_sock >= 0) {
    int flags = fcntl(ntp_sock, F_GETFL, 0);
    fcntl(ntp_sock, F_SETFL, flags | O_NONBLOCK);

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(NTP_PORT);

    ::bind(ntp_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
  }
}

void sync_gps_epoch(time_t new_epoch) {
  uint64_t now_us = esp_timer_get_time();
  if (pps_count == 0) {
    last_pps_micros = now_us;
    gps_unix_epoch = new_epoch;
    time_valid = true;
  } else {
    uint64_t since_pps = now_us - last_pps_micros;
    if (since_pps > 50000 && since_pps < 950000) {
      gps_unix_epoch = new_epoch + 1;
      time_valid = true;
    }
  }
}

void write_be32(uint8_t *dst, uint32_t val) {
  *(dst + 0) = (val >> 24) & 0xFF;
  *(dst + 1) = (val >> 16) & 0xFF;
  *(dst + 2) = (val >> 8) & 0xFF;
  *(dst + 3) = val & 0xFF;
}

void handle_ntp_packets() {
  if (ntp_sock < 0) return;

  uint8_t packetBuffer[48];
  struct sockaddr_in client_addr;
  socklen_t addr_len = sizeof(client_addr);

  int len = recvfrom(ntp_sock, packetBuffer, 48, 0, (struct sockaddr *)&client_addr, &addr_len);
  if (len >= 48) {
    uint64_t now_us = esp_timer_get_time();

    uint64_t pps_us = last_pps_micros;
    time_t epoch = gps_unix_epoch;
    bool valid = time_valid && ((now_us - pps_us) < 2500000ULL);

    uint64_t delta_us = now_us - pps_us;
    uint32_t current_sec = (uint32_t)epoch + (delta_us / 1000000ULL) + SEVENTY_YEARS;
    uint32_t current_us = delta_us % 1000000ULL;
    uint32_t current_frac = (uint32_t)(((uint64_t)current_us << 32) / 1000000ULL);

    uint8_t reply[48];
    memset(reply, 0, 48);

    *(reply + 0) = valid ? 0x24 : 0xE4;
    *(reply + 1) = valid ? 1 : 16;
    *(reply + 2) = *(packetBuffer + 2);
    *(reply + 3) = (uint8_t)-20;

    *(reply + 10) = 0x00;
    *(reply + 11) = 0x40;

    *(reply + 12) = 'G';
    *(reply + 13) = 'P';
    *(reply + 14) = 'S';
    *(reply + 15) = 0;

    uint32_t ref_sec = (uint32_t)epoch + SEVENTY_YEARS;
    write_be32(reply + 16, ref_sec);

    memcpy(reply + 24, packetBuffer + 40, 8);

    write_be32(reply + 32, current_sec);
    write_be32(reply + 36, current_frac);
    write_be32(reply + 40, current_sec);
    write_be32(reply + 44, current_frac);

    sendto(ntp_sock, reply, 48, 0, (struct sockaddr *)&client_addr, addr_len);
  }
}
