/*
 * midi_status.h
 *
 *  Created on: Nov 16, 2026
 *      Author: JAC0BIAN
 */

#ifndef SRC_MIDI_STATUS_H_
#define SRC_MIDI_STATUS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t midi_is_connected(void);

const char* midi_get_manufacturer(void);
const char* midi_get_product(void);
const char* midi_get_serial(void);
uint16_t    midi_get_vid(void);
uint16_t    midi_get_pid(void);

#ifdef __cplusplus
}
#endif

#endif /* SRC_MIDI_STATUS_H_ */
