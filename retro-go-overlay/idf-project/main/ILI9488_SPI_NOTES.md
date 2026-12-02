# ILI9488 SPI pixel transport notes

The upstream Retro-Go renderer supplies RGB565 pixel buffers. The ILI9488 datasheet documents RGB666 (18-bit) pixel transfers for DBI Type-C serial interfaces (3-line and 4-line SPI); the 16-bit RGB565 modes are documented for parallel DBI modes. The transport therefore sends three bytes per pixel and expands each RGB565 channel to six bits.

Reference: ILITEK ILI9488 datasheet, sections 4.7.1.2 and 4.7.2.2:
- https://downloads.4dsystems.com.au/wp-downloads/2025/08/ILI9488-Datasheet.pdf

The actual breakout wiring/interface straps and panel initialization sequence have not been verified. This implementation is an experimental software path only. GPIOs remain unassigned and no display initialization is called by the diagnostic app.

The protocol core also accepts sequential partial pixel writes inside one address window. Retro-Go submits one window and then streams it in multiple line-buffer chunks, so requiring one full-window transfer was incompatible with its renderer.


## Shared SPI bus with the separate microSD module and XPT2046

The ILI9488 ESP-IDF adapter can now attach its display device to an SPI bus initialized by another peripheral. Set `bus_already_initialized=true` when the bus is already owned by the SD-card adapter; in that mode the display adapter will not initialize or free the shared bus. The XPT2046 adapter likewise attaches to an existing bus.

The SD and display adapters must use the same SPI host and matching SCLK/MOSI/MISO wiring. Each peripheral keeps its own chip-select. Initialize exactly one bus owner first, then attach the other devices. Remove/unmount all attached devices before deinitializing the bus owner.

ESP-IDF's SDSPI default bus transfer size is 4092 bytes when `max_transfer_sz` is zero. Therefore, when attaching the display to an existing default SDSPI bus, configure the display pixel buffer/maximum transfer size to no more than 4092 bytes. A display-owned bus may use the adapter's larger transfer size (up to 16384 bytes). These are software constraints; actual GPIOs and bus wiring remain unassigned pending physical verification.
