# USB export to a PC

`usb_export.py` receives dumps from Kefir Hub over a USB cable (from Fire 1.1.2).

1. Install Python 3 and the packages: `pip install -r requirements.txt`.
   On Windows, the Switch also needs the libusbK driver (Zadig).
2. Run `python usb_export.py D:\Dumps`.
   Add `--library D:\Games` (more than once if needed) to skip titles you already have.
   A title counts as present when a `.nsp`/`.nsz` named `[TitleID][vVersion]` with the same or a newer version exists there or in the export folder.
3. On the console: dump a game and pick "USB export to PC (usb_export.py)".

A file arrives as `name.temp` and is renamed when complete; a cancelled export keeps the `.temp`.
Tests: `python -m unittest discover -s tests`.
