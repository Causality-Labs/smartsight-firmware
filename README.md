# pantilt-mount

Pan-tilt mount for the i.MX8M Plus (FRDM-IMX8MP): Cortex-M7 firmware, Linux kernel driver, and userspace library.

| Folder | Contents | Build |
|---|---|---|
| `firmware/` | Cortex-M7 firmware (MCUXpresso SDK, FreeRTOS) | west in Docker, see [firmware/README.md](firmware/README.md) |
| `kernel/` | `pantilt-mount` Linux driver | `make driver` |
| `userland/lib/` | `libpantilt`, the C library applications use | `make lib` |
| `userland/test/` | `pantilt-test`, driver and library tests | `make test` |
| `include/` | Headers shared between components | - |
| `tools/` | Python tests that talk to the firmware over RPMsg | `python3 tools/run_tests.py` on the target |
| `docker/` | Firmware build environment | `./docker/dev.sh` |

## Shared headers

- `include/pantilt_message.h`: RPMsg messages between the M7 and Linux. `tools/pt_protocol.py` mirrors it, so change both together.
- `include/pantilt-mount-ioctl.h`: ioctls between the driver and userspace. Applications should use `libpantilt` instead of including this.

The driver does not talk to the M7 yet. It only stores the position it is given.

## Building the driver and userland

Install the cross compiler with `sudo apt install gcc-aarch64-linux-gnu`, then:

```bash
make          # library and test program, for aarch64

# Driver, against the target's kernel build tree
make driver KERNEL_SRC=/path/to/kernel/build ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
```

Without `KERNEL_SRC`, the driver is built for the machine you are on.
`make test` only builds `pantilt-test`; copy it to the target and run it there with the driver loaded.
