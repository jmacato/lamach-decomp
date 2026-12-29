#include "network_board.h"

/* Writes the start values of the chips. */
void chips_init(void)
{
    register const u32 *row A1;
    register volatile u8 *port A2;
    register s16 count D0;

    row = chip_start_values;
    d0 = *row++;
    do {
        port = (volatile u8 *)*row++;
        d1 = *row++;
        *port = d1;
    } while (--count != -1);
}

/* The next message that arrives is also the next one that leaves. */
void dma_set_relay(void)
{
    register volatile u8 *port A1;
    register volatile u8 *command A2;

    command = &dma_chip.command.port;
    *command = DMA_OFF;
    port = &dma_chip.receive_start.port;
    *port = 0x10;
    *port = 0xF0;
    port = &dma_chip.receive_length.port;
    *port = 8;
    *port = 0;
    port = &dma_chip.send_start.port;
    *port = 0x10;
    *port = 0xF0;
    port = &dma_chip.send_length.port;
    *port = 4;
    *port = 0;
    dma_chip.mask.port = 0;
    port = &dma_chip.mode.port;
    *port = DMA_RECEIVE;
    *port = DMA_SEND;
    *command = DMA_ON;
    link_chip.dma_mask.port = 0;
}

/* Receives to `place_in` and sends from `place_out`. */
void dma_set_message(void)
{
    register volatile u8 *port A1;
    register volatile u8 *command A2;

    command = &dma_chip.command.port;
    *command = DMA_OFF;
    port = &dma_chip.receive_start.port;
    *port = 0x10;
    *port = 0xF0;
    port = &dma_chip.receive_length.port;
    *port = 8;
    *port = 0;
    port = &dma_chip.send_start.port;
    *port = 0;
    *port = 0xF0;
    port = &dma_chip.send_length.port;
    *port = 4;
    *port = 0;
    dma_chip.mask.port = 0;
    port = &dma_chip.mode.port;
    *port = DMA_RECEIVE;
    *port = DMA_SEND;
    *command = DMA_ON;
    link_chip.dma_mask.port = 0;
}

void packets_size_set(void)
{
    register u16 size D0;
    register u16 players D1;

    size = settings.packet_size;
    players = 0;
    d1b = last_player;
    d1b += 1;
    d0 = size * players;
    settings.packets_size = size;
}

/* A player sends its own packet first, and puts the packets of the others behind it. */
void dma_table_set_player(void)
{
    register DmaTable *table A1;
    register u16 size D0;
    register u16 value D1;

    table = &dma_table;
    size = settings.packet_size;
    value = size;
    value += PACKETS_OFFSET;
    value = SWAPPED(value);
    table->receive_start = value;
    value = settings.packets_size;
    value = SWAPPED(value);
    table->receive_length = value;
    value = PACKETS_OFFSET;
    value = SWAPPED(value);
    table->send_start = value;
    value = settings.packets_size;
    value += 0x80;
    value = SWAPPED(value);
    table->send_length = value;
}

/* A satellite sends the packets that it received. */
void dma_table_set_satellite(void)
{
    register DmaTable *table A1;
    register u16 start D0;
    register u16 value D1;

    table = &dma_table;
    start = PACKETS_OFFSET;
    start = SWAPPED(start);
    table->receive_start = start;
    table->send_start = start;
    value = settings.packets_size;
    value = SWAPPED(value);
    table->receive_length = value;
    value = settings.packets_size;
    value += 0x80;
    value = SWAPPED(value);
    table->send_length = value;
}

void dma_set_packets(void)
{
    register u8 *port A1;
    register volatile u8 *command A2;
    register u8 *table A5;

    command = &dma_chip.command.port;
    table = (u8 *)&dma_table;
    *command = DMA_OFF;
    port = (u8 *)&dma_chip.receive_start.port;
    *port = *table++;
    *port = *table++;
    port = (u8 *)&dma_chip.receive_length.port;
    *port = *table++;
    *port = *table++;
    port = (u8 *)&dma_chip.send_start.port;
    *port = *table++;
    *port = *table++;
    port = (u8 *)&dma_chip.send_length.port;
    *port = *table++;
    *port = *table++;
    dma_chip.mask.port = 0;
    port = (u8 *)&dma_chip.mode.port;
    *(volatile u8 *)port = DMA_RECEIVE;
    *port = DMA_SEND;
    *command = DMA_ON;
    link_chip.dma_mask.port = 0;
}
