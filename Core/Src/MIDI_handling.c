#include "MIDI_handling.h"
#include "audio_handling.h"
#include "main.h"       
#include "touchgfx_board.h"
#include "tusb.h"
#include "midi_status.h"
#include <stdio.h>

// - debug attempt -
//volatile uint8_t dbg_usb_irq_active = 0;
//volatile uint32_t dbg_dma_during_usb = 0;
// -----------------

//----------------------------- GUI MIDI data--------------------------
static volatile uint8_t midi_connected = 0;
static tusb_desc_device_t desc_dev;
static uint16_t str_buf[64];
static char     manufacturer[64];
static char     product[64];
static char     serial[64];

#define LANGID 0x0409

uint8_t 	midi_is_connected(void) 	{ return midi_connected; 	}
const char* midi_get_manufacturer(void) { return manufacturer; 		}
const char* midi_get_product(void)      { return product; 			}
const char* midi_get_serial(void)       { return serial; 			}
uint16_t    midi_get_vid(void)          { return desc_dev.idVendor; }
uint16_t    midi_get_pid(void)          { return desc_dev.idProduct;}
//---------------------------------------------------------------------

void MIDI_Init(void)
{
    if (tusb_init(BOARD_TUH_RHPORT))
    {
        TouchGFX_LogError("BOOT: TinyUSB init OK\r\n");
    }
    else
    {
        TouchGFX_LogError("BOOT ERROR: TinyUSB init failed\r\n");
    }
}

void MIDI_Process(void)
{
    tuh_task();
}

uint32_t tusb_time_millis_api(void)
{
  return HAL_GetTick();
}
// MIDI device data -------------------------------------------------------------------------------------------
static void utf16_to_ascii(const uint16_t *buf, char *out, size_t out_sz) {
  size_t len = ((buf[0] & 0xFF) - 2) / 2;
  if (len >= out_sz) len = out_sz - 1;
  for (size_t i = 0; i < len; i++) {
    uint16_t c = buf[1 + i];
    out[i] = (c < 0x80) ? (char)c : '?';
  }
  out[len] = 0;
}

static void log_all(void) { // Display in terminal
  char msg[200];
  snprintf(msg, sizeof(msg),
           "MIDI: %s | %s | SN: %s | VID:%04X PID:%04X | USB %x.%02x\r\n",
           manufacturer, product, serial,
           desc_dev.idVendor, desc_dev.idProduct,
           desc_dev.bcdUSB >> 8, desc_dev.bcdUSB & 0xFF);
  TouchGFX_LogError(msg);
}

static void serial_cb(tuh_xfer_t *xfer) {
  if (xfer->result == XFER_RESULT_SUCCESS)
    utf16_to_ascii(str_buf, serial, sizeof(serial));
  else
    strcpy(serial, "-");
  log_all();
}

static void product_cb(tuh_xfer_t *xfer) {
  if (xfer->result == XFER_RESULT_SUCCESS)
    utf16_to_ascii(str_buf, product, sizeof(product));
  else
    strcpy(product, "-");
  tuh_descriptor_get_serial_string(xfer->daddr, LANGID, str_buf, sizeof(str_buf), serial_cb, 0);
}

static void manufacturer_cb(tuh_xfer_t *xfer) {
  if (xfer->result == XFER_RESULT_SUCCESS)
    utf16_to_ascii(str_buf, manufacturer, sizeof(manufacturer));
  else
    strcpy(manufacturer, "-");
  tuh_descriptor_get_product_string(xfer->daddr, LANGID, str_buf, sizeof(str_buf), product_cb, 0);
}

static void device_desc_cb(tuh_xfer_t *xfer) {
  if (xfer->result != XFER_RESULT_SUCCESS) return;
  tuh_descriptor_get_manufacturer_string(xfer->daddr, LANGID, str_buf, sizeof(str_buf), manufacturer_cb, 0);
}

void tuh_midi_mount_cb(uint8_t idx, const tuh_midi_mount_cb_t *mount_cb_data)
{
  (void) idx;
  (void) mount_cb_data;


  midi_connected = 1;
  uint8_t dev_addr = mount_cb_data->daddr;
  //turn on LED when device is connected
  HAL_GPIO_WritePin(GPIOI, GPIO_PIN_1, GPIO_PIN_SET);
  tuh_descriptor_get_device(dev_addr, &desc_dev, sizeof(desc_dev), device_desc_cb, 0);
}

void tuh_midi_umount_cb(uint8_t idx)
{
  (void) idx;
  //turn off LED when device is disconnected
  midi_connected = 0;
  manufacturer[0] = product[0] = serial[0] = 0;
  HAL_GPIO_WritePin(GPIOI, GPIO_PIN_1, GPIO_PIN_RESET);
  audio_all_notes_off();
}

void tuh_midi_rx_cb(uint8_t idx, uint32_t xferred_bytes)
{
  (void) xferred_bytes;
  uint8_t packet[4];

  while (tuh_midi_packet_read(idx, packet))
  {
	uint8_t system  = packet[0] & 0x0F;
	uint8_t status 	= packet[1] & 0xF0;
    uint8_t data1 	= packet[2];
    uint8_t data2 	= packet[3];

    if (data1 >= 128 || data2 >= 128) // MIDI data bytes must be 7-bit
               continue;

    if (status == 0x90 && data2 > 0 && system == 0x9) // Note-On event (0x90 = 1001nnn status byte)
    {
    	audio_note_on(data1, data2);
    }
    else if ((status == 0x80 && system == 0x8) ||
    		 (status == 0x90 && system == 0x9 && data2 == 0)) // Note-Off event (0x80 = 1000nnn status byte)
    {
    	audio_note_off(data1);
    }
    else if (status == 0xE0 && system == 0xE) {
        uint16_t pitch_bend = data1 | (data2 << 7);
        audio_pitch_bend(pitch_bend);
    }
    else {
    	continue;
    }
  }
}
