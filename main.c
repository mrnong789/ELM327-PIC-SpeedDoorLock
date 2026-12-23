/**
 * @file main.c
 * @brief Listen to vehicle speed broadcast on CAN ID 0x0B4 and send the
 *        door-lock CAN sequence once when speed reaches 20 km/h.
 *
 * Bus: 500 kbps, 11-bit IDs. Toyota Vios 2012.
 *
 * Speed source (passive, no OBD-II request is sent):
 *   ID 0x0B4, DLC 8
 *   speed [km/h] = ((Byte5 << 8) | Byte6) / 100
 *   Byte7 = checksum = (0x00 + 0xB4 + DLC + Byte0..Byte6) & 0xFF
 *
 * Speed is kept as a raw value (0.01 km/h units) so no division is needed.
 */

#include <xc.h>
#include <stdint.h>

#define _XTAL_FREQ 16000000UL

/* Speed broadcast frame */
#define SPEED_FRAME_ID          0x0B4U
#define SPEED_FRAME_MIN_DLC     8U
#define SPEED_CHECKSUM_ENABLE   1U      /* 1 = drop frames with bad checksum */

/* Door lock */
#define BODY_REQUEST_ID         0x750U
#define LOCK_SPEED_RAW          2000U   /* 20.00 km/h in 0.01 km/h units */
#define REARM_SPEED_RAW         0U      /* stopped: allow another lock   */
#define DOOR_LOCK_FRAME_COUNT   5U

#pragma config FOSC = INTIO2
#pragma config PLLCFG = OFF
#pragma config XINST = OFF
#pragma config WDTEN = OFF
#pragma config MCLRE = ON
#pragma config PWRTEN = OFF
#pragma config BOREN = SBORDIS
#pragma config BORV = 3
#pragma config BORPWR = ZPBORMV

/* Sequence captured from the tool: TesterPresent x2, lock x2, release */
static const uint8_t door_lock_sequence[DOOR_LOCK_FRAME_COUNT][8] = {
    { 0x4F, 0x01, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00 },
    { 0x3C, 0x01, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00 },
    { 0x40, 0x05, 0x30, 0x11, 0x00, 0x80, 0x00, 0x00 },
    { 0x40, 0x04, 0x30, 0x11, 0x00, 0x80, 0x00, 0x00 },
    { 0x40, 0x01, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00 }
};

/* Delay after each frame (ms), taken from the captured timing */
static const uint8_t door_lock_gap_ms[DOOR_LOCK_FRAME_COUNT] = {
    95U, 95U, 60U, 95U, 0U
};

static void delay_ms(uint16_t ms)
{
    while (ms-- != 0U)
    {
        __delay_ms(1);
    }
}

/**
 * Decode a received frame. Returns 1 and fills *speed_raw if it is a valid
 * speed frame (ID 0x0B4, standard, DLC >= 8, checksum OK), otherwise 0.
 */
static unsigned char decode_speed_frame(
    uint8_t sidh,
    uint8_t sidl,
    uint8_t dlc,
    const uint8_t *data,
    uint16_t *speed_raw)
{
    uint16_t can_id = ((uint16_t)sidh << 3) | (sidl >> 5);

    if ((sidl & 0x08U) != 0U ||             /* extended frame */
        can_id != SPEED_FRAME_ID ||
        (dlc & 0x0FU) < SPEED_FRAME_MIN_DLC)
    {
        return 0U;
    }

#if SPEED_CHECKSUM_ENABLE
    {
        uint8_t sum = (uint8_t)(0x00U + (SPEED_FRAME_ID & 0xFFU) + 8U);
        unsigned char i;

        for (i = 0U; i < 7U; ++i)
        {
            sum = (uint8_t)(sum + data[i]);
        }

        if (sum != data[7])
        {
            return 0U;
        }
    }
#endif

    *speed_raw = ((uint16_t)data[5] << 8) | data[6];
    return 1U;
}

/**
 * Check both receive buffers. For every buffer holding a speed frame the
 * value is stored in *speed_raw. Returns 1 if a new speed value was read.
 */
static unsigned char read_speed_frame(uint16_t *speed_raw)
{
    unsigned char found = 0U;
    uint8_t sidh;
    uint8_t sidl;
    uint8_t dlc;
    uint8_t data[8];

    if (RXB0CONbits.RXFUL != 0U)
    {
        sidh = RXB0SIDH;
        sidl = RXB0SIDL;
        dlc = RXB0DLC;
        data[0] = RXB0D0;
        data[1] = RXB0D1;
        data[2] = RXB0D2;
        data[3] = RXB0D3;
        data[4] = RXB0D4;
        data[5] = RXB0D5;
        data[6] = RXB0D6;
        data[7] = RXB0D7;
        RXB0CONbits.RXFUL = 0;
        if (decode_speed_frame(sidh, sidl, dlc, data, speed_raw) != 0U)
        {
            found = 1U;
        }
    }

    if (RXB1CONbits.RXFUL != 0U)
    {
        sidh = RXB1SIDH;
        sidl = RXB1SIDL;
        dlc = RXB1DLC;
        data[0] = RXB1D0;
        data[1] = RXB1D1;
        data[2] = RXB1D2;
        data[3] = RXB1D3;
        data[4] = RXB1D4;
        data[5] = RXB1D5;
        data[6] = RXB1D6;
        data[7] = RXB1D7;
        RXB1CONbits.RXFUL = 0;
        if (decode_speed_frame(sidh, sidl, dlc, data, speed_raw) != 0U)
        {
            found = 1U;
        }
    }

    return found;
}

static unsigned char send_can_frame(uint16_t can_id, const uint8_t *payload)
{
    unsigned char index;

    if (TXB0CONbits.TXREQ != 0U)
    {
        return 0U;
    }

    TXB0SIDH = (uint8_t)(can_id >> 3);
    TXB0SIDL = (uint8_t)((can_id & 0x07U) << 5);
    TXB0EIDH = 0;
    TXB0EIDL = 0;
    TXB0DLC = 8;
    TXB0D0 = payload[0];
    TXB0D1 = payload[1];
    TXB0D2 = payload[2];
    TXB0D3 = payload[3];
    TXB0D4 = payload[4];
    TXB0D5 = payload[5];
    TXB0D6 = payload[6];
    TXB0D7 = payload[7];
    TXB0CONbits.TXPRI = 0b11;
    TXB0CONbits.TXREQ = 1;

    for (index = 0U; index < 8U; ++index)
    {
        if (TXB0CONbits.TXREQ == 0U)
        {
            return 1U;
        }
        __delay_ms(1);
    }

    if (TXB0CONbits.TXREQ == 0U)
    {
        return 1U;
    }

    /* Not sent (no ACK / bus problem): abort so TXB0 is free again */
    TXB0CONbits.TXREQ = 0;
    return 0U;
}

static unsigned char send_door_lock_sequence(void)
{
    unsigned char i;

    for (i = 0U; i < DOOR_LOCK_FRAME_COUNT; ++i)
    {
        if (send_can_frame(BODY_REQUEST_ID, door_lock_sequence[i]) == 0U)
        {
            return 0U;
        }
        delay_ms(door_lock_gap_ms[i]);
    }

    return 1U;
}

static void can_init(void)
{
    ANCON0 = 0;
    ANCON1 = 0;
    TRISBbits.TRISB2 = 0;
    TRISBbits.TRISB3 = 1;

    CANCONbits.REQOP = 0b100;
    while (CANSTATbits.OPMODE != 0b100)
    {
    }

    ECANCONbits.MDSEL = 0;
    ECANCONbits.EWIN = 0;
    CIOCON = 0x20;

    BRGCON1bits.BRP = 0;
    BRGCON1bits.SJW = 0;
    BRGCON2bits.SEG2PHTS = 1;
    BRGCON2bits.SAM = 0;
    BRGCON2bits.PRSEG = 4;
    BRGCON2bits.SEG1PH = 7;
    BRGCON3bits.SEG2PH = 1;

    /* Receive all frames; the 0x0B4 filter is done in software.
     * RB0DBEN: RXB0 overflows into RXB1 so two frames can be buffered. */
    RXB0CON = 0;
    RXB0CONbits.RB0DBEN = 1;
    RXB0CONbits.RXM0 = 1;
    RXB0CONbits.RXM1 = 1;
    RXB1CON = 0;
    RXB1CONbits.RXM0 = 1;
    RXB1CONbits.RXM1 = 1;

    CANCONbits.REQOP = 0;
    while (CANSTATbits.OPMODE != 0)
    {
    }

    CANCONbits.WIN0 = 0;
    CANCONbits.WIN1 = 0;
    CANCONbits.WIN2 = 1;
    TXB0CON = 0;
}

void main(void)
{
    uint16_t speed_raw = 0U;
    uint8_t lock_sent = 0U;   /* latch: send the lock sequence once per trip */

    OSCCONbits.IRCF = 7;
    OSCCONbits.SCS = 2;
    can_init();

    while (1)
    {
        /* No delay here: the bus carries ~500 frames/s and only two RX
         * buffers exist, so they must be emptied continuously. */
        if (read_speed_frame(&speed_raw) != 0U)
        {
            if (speed_raw <= REARM_SPEED_RAW)
            {
                lock_sent = 0U;                    /* stopped: re-arm */
            }
            else if (lock_sent == 0U && speed_raw >= LOCK_SPEED_RAW)
            {
                if (send_door_lock_sequence() != 0U)
                {
                    lock_sent = 1U;                /* retry next frame if failed */
                }
            }
        }
    }
}