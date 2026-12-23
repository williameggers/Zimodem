/*
   Copyright 2016-2026 Bo Zimmerman

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

     http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
*/

#if ZIMODEM_USB_MSC
// Presents the SD card to the USB host as a removable drive.  This is the only
// code that touches the card.  It moves raw sectors and never mounts the card,
// because the host owns the filesystem.

#include "USB.h"
#include "USBMSC.h"
#include "driver/sdmmc_host.h"
#include "sdmmc_cmd.h"

#define ZUSBMSC_SECTOR_SIZE 512
#define ZUSBMSC_POLL_MS 3000 // also how long a swapped card is seen as absent

static USBMSC zmsc; // must exist before USB.begin() to be in the descriptor
static sdmmc_card_t zmscCard;
static sdmmc_slot_config_t zmscSlot = SDMMC_SLOT_CONFIG_DEFAULT();
static SemaphoreHandle_t zmscCardLock = NULL; // held while using the card
static TaskHandle_t zmscTask = NULL;
static portMUX_TYPE zmscStateMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool zmscReady = false;
// Ejected by the host, until the card is removed or the dongle is re-plugged (which
// restarts it).  Not cleared when USB reconnects, as hosts also reset the bus.
static volatile bool zmscEjected = false;

static void zmscSetReady(bool ready)
{
  portENTER_CRITICAL(&zmscStateMux);
  zmscReady = ready;
  zmscEjected = false;
  zmsc.mediaPresent(ready);
  portEXIT_CRITICAL(&zmscStateMux);
}

static void zmscSetEjected(bool ejected)
{
  portENTER_CRITICAL(&zmscStateMux);
  zmscEjected = ejected;
  zmsc.mediaPresent(zmscReady && !ejected);
  portEXIT_CRITICAL(&zmscStateMux);
}

// Resets and identifies the card.  Call with zmscCardLock held.
static bool zmscInitCard()
{
  static const int widths[] = {4, 1}; // fall back to 1-bit if 4-bit is unreliable
  for(int i=0;i<2;i++)
  {
    // sdmmc_card_init() resets the card to a slow 1-bit bus but leaves the
    // controller as it was, so put the controller back to match first.
    esp_err_t err = sdmmc_host_init_slot(SDMMC_HOST_SLOT_1, &zmscSlot);
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.flags = (widths[i] == 4) ? SDMMC_HOST_FLAG_4BIT : SDMMC_HOST_FLAG_1BIT;
    host.slot = SDMMC_HOST_SLOT_1;
    if(err == ESP_OK)
      err = sdmmc_card_init(&host, &zmscCard);
#if ZIMODEM_USB_TRACE
    zusbTraceInit(widths[i], err);
#endif
    if(err == ESP_OK)
      return zmscCard.csd.sector_size == ZUSBMSC_SECTOR_SIZE;
    if(zmscCard.csd.capacity == 0)
      return false; // no card answered, so another bus width will not help
  }
  return false;
}

// Recovers from a failed transfer.  Fails if the card is gone or was swapped, as
// the host must not carry on with a different card.
static bool zmscRecoverCard()
{
  sdmmc_cid_t cid = zmscCard.cid;
  if(zmscInitCard() && (memcmp(&cid, &zmscCard.cid, sizeof(cid)) == 0))
    return true;
  zmscSetReady(false);
#if ZIMODEM_USB_TRACE
  zusbTraceLost('T');
#endif
  return false;
}

// One failed status check can be noise, so ask again before giving up on the card.
static bool zmscCardAnswers()
{
  for(int i=0;i<3;i++)
  {
    if(sdmmc_get_status(&zmscCard) == ESP_OK)
      return true;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  return false;
}

static int32_t zmscTransfer(bool writing, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize)
{
  esp_err_t err = ESP_ERR_INVALID_ARG;
  if((offset == 0) && ((bufsize % ZUSBMSC_SECTOR_SIZE) == 0))
  {
    size_t count = bufsize / ZUSBMSC_SECTOR_SIZE;
    xSemaphoreTake(zmscCardLock, portMAX_DELAY);
#if ZIMODEM_USB_TRACE
    unsigned long startUs = micros();
#endif
    err = ESP_ERR_INVALID_STATE;
    for(int tries=0;zmscReady && (err != ESP_OK) && (tries < 2);tries++)
    {
      if((tries > 0) && !zmscRecoverCard())
        break;
      if(writing)
        err = sdmmc_write_sectors(&zmscCard, buffer, lba, count);
      else
        err = sdmmc_read_sectors(&zmscCard, buffer, lba, count);
    }
#if ZIMODEM_USB_TRACE
    zusbTraceCard(writing, micros()-startUs, err);
#endif
    xSemaphoreGive(zmscCardLock);
  }
  if(err == ESP_OK)
    return bufsize;
  debugPrintf("USB drive: %s failed at sector %u: %s\r\n",
              writing?"write":"read",(unsigned)lba,esp_err_to_name(err));
  // medium error: write fault, or unrecovered read error
  tud_msc_set_sense(0, SCSI_SENSE_MEDIUM_ERROR, writing?0x03:0x11, 0x00);
  xTaskNotifyGive(zmscTask); // find out now whether the card has gone
  return -1;
}

static int32_t zmscOnRead(uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize)
{
  return zmscTransfer(false, lba, offset, buffer, bufsize);
}

static int32_t zmscOnWrite(uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize)
{
  return zmscTransfer(true, lba, offset, buffer, bufsize);
}

static bool zmscOnStartStop(uint8_t powerCondition, bool start, bool loadEject)
{
  (void)powerCondition;
  if(loadEject) // nothing to flush; writes finish before they are acknowledged
    zmscSetEjected(!start);
  return true;
}

// Linked in place of the Arduino core's versions (see platformio.ini), which
// return 0 when there is no card.  TinyUSB takes 0 as "busy, ask again at once",
// so its task would spin until a card appeared, freezing the modem port as well.
extern "C" int32_t __wrap_tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize)
{
  if(!zmscReady || zmscEjected)
    return -1; // TinyUSB reports medium not present
  return zmscOnRead(lba, offset, buffer, bufsize);
}

extern "C" int32_t __wrap_tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize)
{
  if(!zmscReady || zmscEjected)
    return -1;
  return zmscOnWrite(lba, offset, buffer, bufsize);
}

// Handles the SCSI commands that TinyUSB does not.  Linked in place of the
// Arduino core's version (see platformio.ini), which keeps its -1 failure result
// in a uint16_t and so answers unsupported commands with leftover buffer data.
extern "C" int32_t __wrap_tud_msc_scsi_cb(uint8_t lun, uint8_t const scsi_cmd[16], void *buffer, uint16_t bufsize)
{
  switch(scsi_cmd[0])
  {
    case SCSI_CMD_PREVENT_ALLOW_MEDIUM_REMOVAL:
      if(zmscReady && !zmscEjected)
        return 0;
      tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3A, 0x00); // medium not present
      return -1;
    case 0x35: // SYNCHRONIZE CACHE(10): writes finish before they are acknowledged
    case 0x2F: // VERIFY(10): accepted without re-reading, as the core does
      return 0;
    default:
      debugPrintf("USB drive: unsupported SCSI command 0x%02x\r\n",scsi_cmd[0]);
      tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00); // invalid command
      return -1;
  }
}

// The slot has no card detect signal, so poll for the card coming and going.
static void zmscCardTask(void *arg)
{
  for(;;)
  {
    xSemaphoreTake(zmscCardLock, portMAX_DELAY);
    if(zmscReady)
    {
      if(!zmscCardAnswers())
      {
        zmscSetReady(false);
#if ZIMODEM_USB_TRACE
        zusbTraceLost('S');
#endif
        debugPrintf("USB drive: SD card removed\r\n");
      }
    }
    else
    {
      if(zmscInitCard()
      &&(zmsc.begin((uint32_t)zmscCard.csd.capacity, ZUSBMSC_SECTOR_SIZE)))
      {
        zmscSetReady(true);
        debugPrintf("USB drive: SD card ready, %u sectors\r\n",(unsigned)zmscCard.csd.capacity);
      }
    }
    bool ready = zmscReady;
    xSemaphoreGive(zmscCardLock);
    if(ready)
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(ZUSBMSC_POLL_MS));
    else
      vTaskDelay(pdMS_TO_TICKS(ZUSBMSC_POLL_MS));
  }
}

// The USB interrupt still uses an endpoint just after reporting it finished.  If
// the USB task runs on the other core it can start the next transfer in that gap,
// which can hang the endpoint.  The Arduino core leaves the task free to move, so
// pin it here to the core that calls USB.begin(), where the interrupt also lives.
// It also gets more stack, because it re-initialises the card after an error.
extern "C" BaseType_t __real_xTaskCreatePinnedToCore(TaskFunction_t code, const char *const name,
  const uint32_t stack, void *const arg, UBaseType_t priority, TaskHandle_t *const handle, const BaseType_t core);
extern "C" BaseType_t __wrap_xTaskCreatePinnedToCore(TaskFunction_t code, const char *const name,
  const uint32_t stack, void *const arg, UBaseType_t priority, TaskHandle_t *const handle, const BaseType_t core)
{
  bool usbTask = (name != NULL) && (strcmp(name, "usbd") == 0);
  return __real_xTaskCreatePinnedToCore(code, name, usbTask ? stack+2048 : stack, arg, priority, handle,
                                        usbTask ? xPortGetCoreID() : core);
}

void zusbmscBegin()
{
  zmsc.vendorID("Zimodem");
  zmsc.productID("SD Card");
  zmsc.productRevision("1.0");
  zmsc.onRead(zmscOnRead);
  zmsc.onWrite(zmscOnWrite);
  zmsc.onStartStop(zmscOnStartStop);

  zmscSlot.clk = (gpio_num_t)ZUSBMSC_PIN_CLK;
  zmscSlot.cmd = (gpio_num_t)ZUSBMSC_PIN_CMD;
  zmscSlot.d0 = (gpio_num_t)ZUSBMSC_PIN_D0;
  zmscSlot.d1 = (gpio_num_t)ZUSBMSC_PIN_D1;
  zmscSlot.d2 = (gpio_num_t)ZUSBMSC_PIN_D2;
  zmscSlot.d3 = (gpio_num_t)ZUSBMSC_PIN_D3;
  zmscSlot.width = 4;
  zmscCardLock = xSemaphoreCreateMutex();
  esp_err_t err = sdmmc_host_init();
  if((err != ESP_OK)
  ||(xTaskCreate(zmscCardTask, "zusbmsc", 4096, NULL, 1, &zmscTask) != pdPASS))
    debugPrintf("USB drive: SD card slot failed to start (%s)\r\n",esp_err_to_name(err));

  // Not the USB Serial/JTAG id (303A:1001), so hosts can tell the two apart.
  USB.PID(0x4003);
  USB.manufacturerName("Zimodem");
  USB.productName("Zimodem");
  USB.usbAttributes(0); // bus powered
#if ZIMODEM_USB_TRACE
  zusbTraceBegin();
#endif
  if(!USB.begin()) // the modem port needs this even if the card slot failed
    debugPrintf("USB failed to start\r\n");
}

#endif
