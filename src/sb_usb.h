/*
 * The original Steel Battalion controller on a USB port (sb_usb.c), through
 * Windows' own WinUSB driver.
 */
#ifndef TL_SB_USB_H
#define TL_SB_USB_H

#include <stdint.h>

/* The settings row; before the launcher. Starts the thread that looks for
 * the controller. */
void tl_sbc_init(void);

/* The controller's last 26-byte report, exactly as it sent it. 0 while it
 * isn't connected (or has sent nothing yet). */
int tl_sbc_report(uint8_t *report);

/* The lamps as the game wants them now: 20 bytes, two lamps a byte. Sent on
 * when they change. */
void tl_sbc_lamps(const uint8_t *lamps);

enum {
    TL_SBC_ABSENT,          /* not on USB, or turned off */
    TL_SBC_NO_DRIVER,       /* on USB, but without WinUSB */
    TL_SBC_BUSY,            /* WinUSB is there, but it wouldn't open */
    TL_SBC_WAITING,         /* open, no report yet */
    TL_SBC_ACTIVE
};
int tl_sbc_state(void);

/* The window is about to end the process: lamps off first. */
void tl_sbc_at_window_exit(const char *why);

#endif /* TL_SB_USB_H */
