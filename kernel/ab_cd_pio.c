/*
 * ab_cd_pio - CD/DVD drives on the PlayStation Classic's rear (OTG) port, without a new kernel
 *
 * Copyright (C) 2026 Cobain Lee
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the GNU General
 * Public License version 2 as published by the Free Software Foundation.
 *
 * The console's 4.4.22 kernel reads USB bulk data through the DMA of MediaTek's musb-hdrc (the rear port). For a
 * CD drive that DMA hangs whenever a long read ends in a short packet - which is every raw 2352-byte sector read
 * that is not a multiple of 512 - and usb-storage resets the drive every few seconds. AutoBleem's newer kernels
 * send such a drive's transfers by PIO (psc-kernel 5346766b, 7ff99d52: musb_hdrc.pio_devs); this module does the
 * same for the kernel that is on the console already, so nothing has to be flashed.
 *
 * How: the driver asks its struct dma_controller for a channel (->channel_alloc) each time an endpoint with no
 * channel is programmed, and goes by PIO when it gets none - its own fallback for "all channels taken". The
 * pointer is in kmalloc'ed memory; it is pointed here, and a drive's transfer is answered with "none". Everything
 * else (sticks, Wi-Fi, Bluetooth, pads) goes on to the driver's own function, untouched.
 *
 * It looks into the driver's private structures, so it is built from the very sources of one kernel and refuses
 * any other (AB_KERNEL_VERSION), and checks what it finds before it writes the one pointer.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kallsyms.h>
#include <linux/usb.h>
#include <linux/usb/hcd.h>
#include <linux/usb/storage.h>
#include <linux/utsname.h>
#include <linux/spinlock.h>
#include <scsi/scsi_device.h>
#include <scsi/scsi_host.h>
#include "musb_core.h"
#include "musb_host.h"
#include "musb_dma.h"

#define AB_KERNEL_VERSION "#1 SMP PREEMPT Sun Oct 11 01:04:18 UTC 2026"
#define AB_HCD_NAME "musb-hcd"
#define AB_MAX_DRIVES 8

static bool enabled = true;
module_param(enabled, bool, 0644);
MODULE_PARM_DESC(enabled, "CD/DVD drives on the rear port go by PIO (0: by DMA, as without this module)");

static unsigned int pio_transfers;
module_param(pio_transfers, uint, 0444);
MODULE_PARM_DESC(pio_transfers, "endpoint programmings of a drive sent by PIO so far");

static unsigned int dma_left;
module_param(dma_left, uint, 0444);
MODULE_PARM_DESC(dma_left, "a drive's transfers left to the DMA: their memory has no kernel mapping");

static int drives;
module_param(drives, int, 0444);
MODULE_PARM_DESC(drives, "CD/DVD drives on the rear port now");

static bool hooked;
module_param(hooked, bool, 0444);
MODULE_PARM_DESC(hooked, "the rear port's driver was found and asks this module");

extern struct bus_type scsi_bus_type;	/* exported; declared in drivers/scsi/scsi_priv.h only */

typedef struct dma_channel *(*alloc_fn)(struct dma_controller *, struct musb_hw_ep *, u8);

static DEFINE_SPINLOCK(list_lock);		/* also taken with the driver's lock held, interrupts off */
static struct usb_device *drive[AB_MAX_DRIVES];	/* compared, never followed */
static struct dma_controller *hooked_ctrl;
static alloc_fn real_alloc;

static bool is_drive(const struct usb_device *udev)
{
	unsigned long flags;
	bool found = false;
	int i;

	spin_lock_irqsave(&list_lock, flags);
	for (i = 0; i < AB_MAX_DRIVES; i++)
		if (drive[i] == udev)
			found = true;
	spin_unlock_irqrestore(&list_lock, flags);
	return found;
}

/* in place of the driver's dma_channel_allocate(); the caller holds musb->lock */
static struct dma_channel *cd_channel_alloc(struct dma_controller *c, struct musb_hw_ep *hw_ep, u8 transmit)
{
	if (enabled && drives > 0 && hw_ep->musb->is_host) {
		/* musb_start_urb() has set the endpoint's qh before it programs the endpoint for the qh's first urb */
		struct musb_qh *qh = transmit ? hw_ep->out_qh : hw_ep->in_qh;
		struct urb *urb = next_urb(qh);

		if (urb != NULL && is_drive(urb->dev)) {
			if (urb->transfer_buffer != NULL) {
				pio_transfers++;
				return NULL;
			}
			/* highmem pages: this kernel's PIO of those is not safe. sg's own buffers never are */
			dma_left++;
		}
	}
	return real_alloc(c, hw_ep, transmit);
}

static bool symbol_is(const void *addr, const char *name)
{
	char sym[KSYM_SYMBOL_LEN];
	size_t n = strlen(name);

	sprint_symbol(sym, (unsigned long)addr);
	return strncmp(sym, name, n) == 0 && strncmp(sym + n, "+0x0/", 5) == 0;
}

/* the rear port's host controller, or NULL for a device on another one */
static struct usb_hcd *rear_hcd(struct usb_device *udev)
{
	struct usb_hcd *hcd;

	if (udev == NULL || udev->bus == NULL)
		return NULL;
	hcd = bus_to_hcd(udev->bus);
	if (hcd->driver == NULL || hcd->driver->description == NULL ||
	    strcmp(hcd->driver->description, AB_HCD_NAME) != 0)
		return NULL;
	return hcd;
}

static DEFINE_MUTEX(hook_mutex);

static void hook(struct usb_hcd *hcd)
{
	struct musb *musb = hcd_to_musb(hcd);
	struct dma_controller *c;
	unsigned long flags;

	mutex_lock(&hook_mutex);
	c = musb->dma_controller;
	if (hooked || c == NULL)
		goto out;
	/* the structures are what this was built for? */
	if (!virt_addr_valid(c) || musb->controller != hcd->self.controller || musb->endpoints[0].musb != musb ||
	    musb->endpoints[1].musb != musb || musb->endpoints[1].epnum != 1 ||
	    !symbol_is(c->channel_alloc, "dma_channel_allocate") ||
	    !symbol_is(c->channel_release, "dma_channel_release")) {
		pr_warn("ab_cd_pio: the rear port's driver is not the one expected, it is left alone\n");
		goto out;
	}
	spin_lock_irqsave(&musb->lock, flags);
	real_alloc = c->channel_alloc;
	smp_wmb();	/* real_alloc before the pointer that makes it used */
	ACCESS_ONCE(c->channel_alloc) = cd_channel_alloc;
	spin_unlock_irqrestore(&musb->lock, flags);
	hooked_ctrl = c;
	hooked = true;
	pr_info("ab_cd_pio: a CD/DVD drive on the rear port goes by PIO\n");
out:
	mutex_unlock(&hook_mutex);
}

static void add_drive(struct usb_device *udev, const char *how)
{
	struct usb_hcd *hcd = rear_hcd(udev);
	unsigned long flags;
	bool added = false, known = false;
	int i;

	if (hcd == NULL) {
		pr_info("ab_cd_pio: CD/DVD drive %s (%s) is not on the rear port, nothing to do\n",
			dev_name(&udev->dev), how);
		return;
	}
	hook(hcd);
	spin_lock_irqsave(&list_lock, flags);
	for (i = 0; i < AB_MAX_DRIVES; i++)
		if (drive[i] == udev)
			known = true;
	for (i = 0; i < AB_MAX_DRIVES && !known && !added; i++)
		if (drive[i] == NULL) {
			drive[i] = udev;
			drives++;
			added = true;
		}
	spin_unlock_irqrestore(&list_lock, flags);
	if (added)
		pr_info("ab_cd_pio: CD/DVD drive %s (%s) on the rear port, %s\n", dev_name(&udev->dev), how,
			hooked ? "by PIO" : "by DMA: the driver was not recognised");
}

static void remove_drive(const struct usb_device *udev)
{
	unsigned long flags;
	int i;

	spin_lock_irqsave(&list_lock, flags);
	for (i = 0; i < AB_MAX_DRIVES; i++)
		if (drive[i] == udev) {
			drive[i] = NULL;
			drives--;
		}
	spin_unlock_irqrestore(&list_lock, flags);
}

/* a mass storage interface whose protocol only optical drives speak; most say plain "SCSI" and are known by the
 * SCSI type below */
static bool says_optical(struct usb_device *udev)
{
	int i;

	if (udev->actconfig == NULL)
		return false;
	for (i = 0; i < udev->actconfig->desc.bNumInterfaces; i++) {
		struct usb_interface *intf = udev->actconfig->interface[i];

		if (intf != NULL && intf->cur_altsetting != NULL &&
		    intf->cur_altsetting->desc.bInterfaceClass == USB_CLASS_MASS_STORAGE &&
		    intf->cur_altsetting->desc.bInterfaceSubClass == USB_SC_8020)
			return true;
	}
	return false;
}

static int see_usb(struct usb_device *udev, void *unused)
{
	if (rear_hcd(udev) != NULL && says_optical(udev))
		add_drive(udev, "ATAPI");
	return 0;
}

static int usb_event(struct notifier_block *nb, unsigned long action, void *data)
{
	if (action == USB_DEVICE_ADD)
		see_usb(data, NULL);
	else if (action == USB_DEVICE_REMOVE)
		remove_drive(data);
	return NOTIFY_OK;
}

/* the SCSI device's USB device: the interface is among the parents of its host */
static int see_scsi(struct device *dev, void *unused)
{
	struct scsi_device *sdev;

	if (!scsi_is_sdev_device(dev))
		return 0;
	sdev = to_scsi_device(dev);
	if (sdev->type != TYPE_ROM && sdev->type != TYPE_WORM)
		return 0;
	for (dev = dev->parent; dev != NULL; dev = dev->parent)
		if (dev->type != NULL && dev->type->name != NULL && strcmp(dev->type->name, "usb_interface") == 0) {
			add_drive(interface_to_usbdev(to_usb_interface(dev)), "SCSI");
			break;
		}
	return 0;
}

static int scsi_event(struct notifier_block *nb, unsigned long action, void *data)
{
	/* the type is known (INQUIRY is done) and no reader has seen the device yet */
	if (action == BUS_NOTIFY_ADD_DEVICE)
		see_scsi(data, NULL);
	return NOTIFY_OK;
}

static struct notifier_block usb_nb = { .notifier_call = usb_event };
static struct notifier_block scsi_nb = { .notifier_call = scsi_event };

static int __init ab_cd_pio_init(void)
{
	int ret;

	if (strcmp(init_utsname()->version, AB_KERNEL_VERSION) != 0) {
		pr_info("ab_cd_pio: made for the kernel \"" AB_KERNEL_VERSION "\", this is \"%s\": not loaded\n",
			init_utsname()->version);
		return -ENODEV;
	}
	ret = bus_register_notifier(&scsi_bus_type, &scsi_nb);
	if (ret != 0)
		return ret;
	usb_register_notify(&usb_nb);
	/* what is plugged in already */
	usb_for_each_dev(NULL, see_usb);
	bus_for_each_dev(&scsi_bus_type, NULL, NULL, see_scsi);
	pr_info("ab_cd_pio: ready, %d CD/DVD drive(s) on the rear port\n", drives);
	return 0;
}

/* only for a kernel that can unload modules - the console's cannot; enabled=0 turns it off there */
static void __exit ab_cd_pio_exit(void)
{
	bus_unregister_notifier(&scsi_bus_type, &scsi_nb);
	usb_unregister_notify(&usb_nb);
	if (hooked)
		ACCESS_ONCE(hooked_ctrl->channel_alloc) = real_alloc;
	synchronize_sched();
}

module_init(ab_cd_pio_init);
module_exit(ab_cd_pio_exit);
MODULE_AUTHOR("Cobain Lee");
MODULE_DESCRIPTION("CD/DVD drives on the PlayStation Classic's rear USB port by PIO");
MODULE_LICENSE("GPL");
