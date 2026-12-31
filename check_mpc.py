import usb.core, usb.util
devs = list(usb.core.find(find_all=True, idVendor=0x09E8))
print('Found:', len(devs))
for d in devs:
    print(f'VID={hex(d.idVendor)} PID={hex(d.idProduct)}')
    for c in d:
        for i in c:
            print(f'  Intf {i.bInterfaceNumber} Alt {i.bAlternateSetting}')
            for e in i:
                dir_s = 'IN' if usb.util.endpoint_direction(e.bEndpointAddress)==usb.util.ENDPOINT_IN else 'OUT'
                print(f'    EP {hex(e.bEndpointAddress)} {dir_s} type={e.bmAttributes&3} max={e.wMaxPacketSize}')
