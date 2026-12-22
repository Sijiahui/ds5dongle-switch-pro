#include <stdint.h>
#define USB_NOCACHE_RAM_SECTION
#define AUDIO_CONTROL_FEATURE_UNIT 6
struct audio_entity_info { uint8_t bEntityId,bDescriptorSubtype,ep; };
struct usbd_interface { int id; };
struct usbd_endpoint { uint8_t ep_addr; void (*ep_cb)(uint8_t,uint8_t,uint32_t); };
void usbd_audio_open(uint8_t,uint8_t);
void usbd_audio_close(uint8_t,uint8_t);
void usbd_audio_set_mute(uint8_t,uint8_t,uint8_t,bool);
void usbd_add_endpoint(uint8_t,struct usbd_endpoint *);
int usbd_ep_start_write(uint8_t,uint8_t,uint8_t *,uint32_t);
int usbd_ep_start_read(uint8_t,uint8_t,uint8_t *,uint32_t);
#define usbd_ep_close(bus,ep) ((void)(bus))
#define usbd_audio_init_intf(bus,i,v,t,n) ((void)(t), (i))
#define usbd_add_interface(bus,i) ((void)(i))
