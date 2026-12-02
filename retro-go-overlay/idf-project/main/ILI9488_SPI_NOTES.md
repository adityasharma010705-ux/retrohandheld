# ILI9488 SPI pixel transport notes

The upstream Retro-Go renderer supplies RGB565 pixel buffers. The ILI9488 datasheet documents RGB666 (18-bit) pixel transfers for DBI Type-C serial interfaces (3-line and 4-line SPI); the 16-bit RGB565 modes are documented for parallel DBI modes. The transport therefore sends three bytes per pixel and expands each RGB565 channel to six bits.

Reference: ILITEK ILI9488 datasheet, sections 4.7.1.2 and 4.7.2.2:
- https://downloads.4dsystems.com.au/wp-downloads/2025/08/ILI9488-Datasheet.pdf

The actual breakout wiring/interface straps and panel initialization sequence have not been verified. This implementation is an experimental software path only. GPIOs remain unassigned and no display initialization is called by the diagnostic app.

The protocol core also accepts sequential partial pixel writes inside one address window. Retro-Go submits one window and then streams it in multiple line-buffer chunks, so requiring one full-window transfer was incompatible with its renderer.
